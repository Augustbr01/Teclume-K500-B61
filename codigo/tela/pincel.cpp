#include "tela/pincel.h"
#include "nucleo/idioma.h"
#include <algorithm>
#include <cmath>

namespace {
D2D1_ROUNDED_RECT redonda(Caixa c, float r) { return { { c.x, c.y, c.x + c.w, c.y + c.h }, r, r }; }
}

bool Pincel::iniciar() {
    return SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, d2d_.GetAddressOf()))
        && SUCCEEDED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(dw_.GetAddressOf())));
}

void Pincel::soltar() { cor_.Reset(); mancha_.Reset(); degrades_.clear(); rt_ = nullptr; }

void Pincel::usar(ID2D1RenderTarget* alvo) {
    if (rt_ == alvo) return;
    soltar();
    rt_ = alvo;
    rt_->CreateSolidColorBrush(D2D1::ColorF(0), &cor_);
    constexpr int L = 64;  // uma mancha redonda e macia, pintada com a cor de cada tecla
    std::vector<BYTE> a(L * L);
    for (int y = 0; y < L; y++)
        for (int x = 0; x < L; x++) {
            const float d = std::clamp(1 - std::hypot(x - L / 2 + .5f, y - L / 2 + .5f) / (L / 2.f), 0.f, 1.f);
            a[y * L + x] = static_cast<BYTE>(255 * d * d * (3 - 2 * d));
        }
    rt_->CreateBitmap(D2D1::SizeU(L, L), a.data(), L, D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)), &mancha_);
}

void Pincel::caixa(Caixa c, uint32_t cor, float raio, float alfa) {
    cor_->SetColor(D2D1::ColorF(cor, alfa));
    if (raio > 0) rt_->FillRoundedRectangle(redonda(c, raio), cor_.Get());
    else rt_->FillRectangle({ c.x, c.y, c.x + c.w, c.y + c.h }, cor_.Get());
}
void Pincel::borda(Caixa c, uint32_t cor, float raio, float g, float alfa) {
    cor_->SetColor(D2D1::ColorF(cor, alfa));
    rt_->DrawRoundedRectangle(redonda(c.menor(g / 2), raio), cor_.Get(), g);
}
void Pincel::circulo(float x, float y, float r, uint32_t cor, float alfa) {
    cor_->SetColor(D2D1::ColorF(cor, alfa));
    rt_->FillEllipse({ { x, y }, r, r }, cor_.Get());
}
void Pincel::anel(float x, float y, float r, uint32_t cor, float g) {
    cor_->SetColor(D2D1::ColorF(cor));
    rt_->DrawEllipse({ { x, y }, r, r }, cor_.Get(), g);
}
void Pincel::brilho(Caixa c, uint32_t cor, float alfa) {
    if (!mancha_) return;
    cor_->SetColor(D2D1::ColorF(cor, alfa));
    rt_->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);  // exigência do FillOpacityMask
    const D2D1_RECT_F r{ c.x, c.y, c.x + c.w, c.y + c.h };
    rt_->FillOpacityMask(mancha_.Get(), cor_.Get(), D2D1_OPACITY_MASK_CONTENT_GRAPHICS, &r, nullptr);
    rt_->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
}

void Pincel::degrade(Caixa c, const std::vector<Parada>& cores, float raio, bool deitado) {
    if (cores.empty()) return;
    if (degrades_.size() > 80) degrades_.clear();
    auto& b = degrades_[cores];
    if (!b) {
        std::vector<D2D1_GRADIENT_STOP> p;
        for (size_t i = 0; i < cores.size(); i++)
            p.push_back({ cores.size() > 1 ? static_cast<float>(i) / (cores.size() - 1) : 0, D2D1::ColorF(cores[i].cor, cores[i].alfa) });
        Ptr<ID2D1GradientStopCollection> s;
        if (FAILED(rt_->CreateGradientStopCollection(p.data(), static_cast<UINT32>(p.size()), &s))) return;
        if (FAILED(rt_->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({}, {}), s.Get(), &b))) return;
    }
    b->SetStartPoint({ c.x, c.y });
    b->SetEndPoint(deitado ? D2D1_POINT_2F{ c.x + c.w, c.y } : D2D1_POINT_2F{ c.x, c.y + c.h });
    rt_->FillRoundedRectangle(redonda(c, raio), b.Get());
}

IDWriteTextFormat* Pincel::letra(float tamanho, int peso, Lado lado, bool quebrar, bool simbolos) {
    auto& f = letras_[{ static_cast<int>(tamanho * 10), peso, static_cast<int>(lado), quebrar, simbolos }];
    if (f) return f.Get();
    dw_->CreateTextFormat(simbolos ? L"Segoe Fluent Icons" : L"Segoe UI Variable Text", nullptr, static_cast<DWRITE_FONT_WEIGHT>(peso),
                          DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, tamanho, L"pt-BR", &f);
    if (!f) return nullptr;
    f->SetTextAlignment(lado == Lado::Meio ? DWRITE_TEXT_ALIGNMENT_CENTER : lado == Lado::Direita ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_LEADING);
    f->SetParagraphAlignment(quebrar ? DWRITE_PARAGRAPH_ALIGNMENT_NEAR : DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    f->SetWordWrapping(quebrar ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
    if (!simbolos) {
        Ptr<IDWriteInlineObject> tres;
        const DWRITE_TRIMMING corte{ DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
        if (SUCCEEDED(dw_->CreateEllipsisTrimmingSign(f.Get(), &tres))) f->SetTrimming(&corte, tres.Get());
    }
    return f.Get();
}

void Pincel::texto(const std::wstring& s, Caixa c, float tamanho, uint32_t cor, int peso, Lado lado, bool quebrar) {
    IDWriteTextFormat* f = letra(tamanho, peso, lado, quebrar, false);
    if (!f || s.empty()) return;
    const std::wstring t = naTela(s);
    if (olho) { const auto m = medir(t, f, quebrar ? c.w : 4000); olho->push_back({ s, t, c, m.width, m.height, lado, quebrar }); }
    cor_->SetColor(D2D1::ColorF(cor));
    rt_->DrawTextW(t.c_str(), static_cast<UINT32>(t.size()), f, { c.x, c.y, c.x + c.w, c.y + c.h }, cor_.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
}
void Pincel::icone(wchar_t simbolo, Caixa c, float tamanho, uint32_t cor) {
    IDWriteTextFormat* f = letra(tamanho, 400, Lado::Meio, false, true);
    if (!f) return;
    cor_->SetColor(D2D1::ColorF(cor));
    rt_->DrawTextW(&simbolo, 1, f, { c.x, c.y, c.x + c.w, c.y + c.h }, cor_.Get());
}
DWRITE_TEXT_METRICS Pincel::medir(const std::wstring& s, IDWriteTextFormat* f, float cabe) {
    Ptr<IDWriteTextLayout> l;
    DWRITE_TEXT_METRICS m{};
    if (f && SUCCEEDED(dw_->CreateTextLayout(s.c_str(), static_cast<UINT32>(s.size()), f, cabe, 100, &l))) l->GetMetrics(&m);
    return m;
}
float Pincel::largura(const std::wstring& s, float tamanho, int peso) { return medir(naTela(s), letra(tamanho, peso, Lado::Esquerda, false, false), 4000).widthIncludingTrailingWhitespace; }
