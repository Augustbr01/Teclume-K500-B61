#include "entrada/album.h"
#include <windows.h>
#include <shcore.h>
#include <wincodec.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>

using namespace winrt::Windows::Media::Control;

namespace {
constexpr UINT LADO = 48;

std::vector<unsigned char> abrirCapa(const winrt::Windows::Storage::Streams::IRandomAccessStreamReference& ref) {
    std::vector<unsigned char> px;
    if (!ref) return px;
    const auto fluxo = ref.OpenReadAsync().get();
    winrt::com_ptr<IStream> s;
    winrt::check_hresult(CreateStreamOverRandomAccessStream(winrt::get_unknown(fluxo), IID_PPV_ARGS(s.put())));
    const auto wic = winrt::create_instance<IWICImagingFactory>(CLSID_WICImagingFactory);
    winrt::com_ptr<IWICBitmapDecoder> d;
    winrt::com_ptr<IWICBitmapFrameDecode> q;
    winrt::com_ptr<IWICBitmapScaler> e;
    winrt::com_ptr<IWICFormatConverter> c;
    winrt::check_hresult(wic->CreateDecoderFromStream(s.get(), nullptr, WICDecodeMetadataCacheOnDemand, d.put()));
    winrt::check_hresult(d->GetFrame(0, q.put()));
    winrt::check_hresult(wic->CreateBitmapScaler(e.put()));
    winrt::check_hresult(e->Initialize(q.get(), LADO, LADO, WICBitmapInterpolationModeFant));
    winrt::check_hresult(wic->CreateFormatConverter(c.put()));
    winrt::check_hresult(c->Initialize(e.get(), GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom));
    px.resize(LADO * LADO * 4);
    winrt::check_hresult(c->CopyPixels(nullptr, LADO * 4, static_cast<UINT>(px.size()), px.data()));
    return px;
}
}

// As três cores mais fortes e diferentes entre si; capa sem cor vira branco azulado.
Tons coresDaCapa(const std::vector<unsigned char>& bgra) {
    struct Grupo { float peso = 0, x = 0, y = 0, s = 0; };
    std::array<Grupo, 24> g{};
    for (size_t i = 0; i + 3 < bgra.size(); i += 4) {
        const Hsv c = paraHsv(static_cast<uint32_t>(bgra[i + 2]) << 16 | static_cast<uint32_t>(bgra[i + 1]) << 8 | bgra[i]);
        const float croma = c.s * c.v;
        if (croma < .08f) continue;
        Grupo& k = g[static_cast<size_t>(c.h * 24) % 24];
        const float w = croma * croma;
        k.peso += w; k.s += c.s * w;
        k.x += std::cos(c.h * 6.2831853f) * w; k.y += std::sin(c.h * 6.2831853f) * w;
    }
    Tons cores;
    std::vector<int> usados;
    for (int n = 0; n < 3; n++) {
        int melhor = -1;
        for (int i = 0; i < 24; i++) {
            const bool perto = std::any_of(usados.begin(), usados.end(), [&](int u) { const int d = std::abs(i - u); return std::min(d, 24 - d) < 3; });
            if (!perto && g[i].peso > 4 && (melhor < 0 || g[i].peso > g[melhor].peso)) melhor = i;
        }
        if (melhor < 0 || (n && g[melhor].peso < g[usados[0]].peso * .06f)) break;
        usados.push_back(melhor);
        const Grupo& k = g[melhor];
        cores.push_back(deHex(hsv(std::atan2(k.y, k.x) / 6.2831853f, std::min(1.f, k.s / k.peso * 1.25f), 1)));
    }
    if (cores.empty()) cores = { deHex(0xFFFFFF), deHex(0x9CB8FF) };
    if (cores.size() == 1) cores.push_back(misturar(cores[0], Luz{ 1, 1, 1 }, .25f));
    return cores;
}

void Album::ligar(bool sim) {
    ativo_ = sim;
    if (sim && !thread_.joinable()) thread_ = std::thread([this] { laco(); });
}

void Album::laco() {
    winrt::init_apartment();
    try {
        const auto gerente = GlobalSystemMediaTransportControlsSessionManager::RequestAsync().get();
        std::wstring vista;
        int tentativas = 0;
        while (!sair_) {
            if (!ativo_) { Sleep(60); continue; }
            try {
                if (const auto sessao = gerente.GetCurrentSession()) {
                    const auto m = sessao.TryGetMediaPropertiesAsync().get();
                    const std::wstring chave = std::wstring(m.Title()) + L"\n" + std::wstring(m.Artist());
                    if (chave != vista) { vista = chave; tentativas = 0; }
                    if (tentativas < 4) {  // a capa às vezes chega depois do nome
                        const auto px = abrirCapa(m.Thumbnail());
                        tentativas = px.empty() ? tentativas + 1 : tentativas + 2;
                        std::scoped_lock t(trava_);
                        faixa_.titulo = m.Title(); faixa_.artista = m.Artist();
                        if (!px.empty()) faixa_.cores = coresDaCapa(px);
                    }
                } else { std::scoped_lock t(trava_); faixa_.titulo.clear(); faixa_.artista.clear(); vista.clear(); }
            } catch (const winrt::hresult_error&) { tentativas++; }
            for (int i = 0; i < 10 && !sair_; i++) Sleep(100);
        }
    } catch (const winrt::hresult_error&) {}
    winrt::uninit_apartment();
}
