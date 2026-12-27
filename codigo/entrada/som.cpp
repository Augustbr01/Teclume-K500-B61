#include "entrada/som.h"
#include "nucleo/idioma.h"
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <endpointvolume.h>
#include <functiondiscoverykeys_devpkey.h>
#include <wrl/client.h>
#include <complex>
#include <cstring>

namespace {
using Microsoft::WRL::ComPtr;
constexpr int TAXA = 48000, JANELA = 2048, SALTO = 800;  // uma análise a cada 1/60 s

void fft(std::vector<std::complex<float>>& a) {
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; i++) {
        size_t b = n >> 1;
        for (; j & b; b >>= 1) j ^= b;
        j ^= b;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (size_t t = 2; t <= n; t <<= 1) {
        const std::complex<float> w = std::polar(1.f, -6.2831853f / t);
        for (size_t i = 0; i < n; i += t) {
            std::complex<float> k = 1;
            for (size_t j = 0; j < t / 2; j++, k *= w) {
                const auto u = a[i + j], v = a[i + j + t / 2] * k;
                a[i + j] = u + v;
                a[i + j + t / 2] = u - v;
            }
        }
    }
}
}

void Ouvido::ligar(bool sim) {
    ativo_ = sim;
    if (sim && !thread_.joinable()) thread_ = std::thread([this] { laco(); });
}

void Ouvido::saida(const std::wstring& id) {
    std::scoped_lock t(trava_);
    if (id == saida_) return;
    saida_ = id;
    trocou_ = true;
}

void Ouvido::laco() {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    while (!sair_) {
        if (!ativo_) { Sleep(60); continue; }
        escutar();  // volta quando a saída de som muda, some ou deixa de ser usada
        ouvindo_ = false;
        {
            std::scoped_lock t(trava_);
            som_.barras.fill(0);
            som_.grave = 0;
        }
        for (int i = 0; i < 10 && !sair_ && ativo_ && !trocou_; i++) Sleep(100);
    }
    CoUninitialize();
}

void Ouvido::escutar() {
    ComPtr<IMMDeviceEnumerator> lista;
    ComPtr<IMMDevice> saida;
    ComPtr<IAudioClient> cliente;
    ComPtr<IAudioCaptureClient> leitor;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&lista)))) return;
    std::wstring escolhida;
    {
        std::scoped_lock t(trava_);
        escolhida = saida_;
        trocou_ = false;
    }
    // Escolhida e desligada: espera ela voltar, sem trocar de saída por conta própria.
    if (FAILED(escolhida.empty() ? lista->GetDefaultAudioEndpoint(eRender, eConsole, &saida) : lista->GetDevice(escolhida.c_str(), &saida))) return;
    if (FAILED(saida->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &cliente))) return;
    WAVEFORMATEX f{ WAVE_FORMAT_IEEE_FLOAT, 2, TAXA, TAXA * 8, 8, 32, 0 };
    if (FAILED(cliente->Initialize(AUDCLNT_SHAREMODE_SHARED,
            AUDCLNT_STREAMFLAGS_LOOPBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,
            2000000, 0, &f, nullptr))) return;
    if (FAILED(cliente->GetService(IID_PPV_ARGS(&leitor))) || FAILED(cliente->Start())) return;
    LPWSTR id = nullptr;
    saida->GetId(&id);
    ouvindo_ = true;

    std::vector<float> fila(JANELA, 0.f);
    size_t novas = 0;
    ULONGLONG chegou = GetTickCount64(), conferiu = chegou;
    bool vivo = true;
    while (!sair_ && ativo_ && vivo && !trocou_) {
        Sleep(8);
        UINT32 quadros = 0;
        while (SUCCEEDED(leitor->GetNextPacketSize(&quadros)) && quadros) {
            BYTE* dados; DWORD marcas;
            if (FAILED(leitor->GetBuffer(&dados, &quadros, &marcas, nullptr, nullptr))) { vivo = false; break; }
            const float* s = reinterpret_cast<const float*>(dados);
            for (UINT32 i = 0; i < quadros; i++) fila.push_back(marcas & AUDCLNT_BUFFERFLAGS_SILENT ? 0.f : (s[i * 2] + s[i * 2 + 1]) * .5f);
            novas += quadros;
            leitor->ReleaseBuffer(quadros);
            chegou = GetTickCount64();
        }
        if (fila.size() > JANELA) fila.erase(fila.begin(), fila.end() - JANELA);
        const ULONGLONG t = GetTickCount64();
        if (novas >= SALTO) { analisar(fila, static_cast<float>(novas) / TAXA); novas = 0; }
        else if (t - chegou > 60) {  // sem nada tocando, o Windows para de mandar: as barras descem
            std::fill(fila.begin(), fila.end(), 0.f);
            analisar(fila, .016f);
        }
        if (t - conferiu > 2000) {
            conferiu = t;
            ComPtr<IMMDevice> atual;
            LPWSTR outro = nullptr;
            DWORD estado = 0;
            if (!escolhida.empty()) vivo = vivo && SUCCEEDED(saida->GetState(&estado)) && estado == DEVICE_STATE_ACTIVE;
            else if (FAILED(lista->GetDefaultAudioEndpoint(eRender, eConsole, &atual)) || FAILED(atual->GetId(&outro))) vivo = false;
            else { vivo = vivo && id && !wcscmp(id, outro); CoTaskMemFree(outro); }
        }
    }
    cliente->Stop();
    CoTaskMemFree(id);
}

void Ouvido::analisar(const std::vector<float>& x, float dt) {
    static const std::vector<float> suaviza = [] { std::vector<float> h(JANELA); for (int i = 0; i < JANELA; i++) h[i] = .5f - .5f * std::cos(6.2831853f * i / JANELA); return h; }();
    std::vector<std::complex<float>> a(JANELA);
    for (int i = 0; i < JANELA; i++) a[i] = x[i] * suaviza[i];
    fft(a);
    std::array<float, 14> e{};
    for (int b = 0; b < 14; b++) {  // de 40 Hz a 12 kHz, em passos iguais ao ouvido
        const auto pos = [](float n) { return 40 * std::pow(300.f, n / 14) * JANELA / TAXA; };
        const int de = std::max(1, static_cast<int>(pos(static_cast<float>(b)))), ate = std::max(de + 1, static_cast<int>(pos(b + 1.f)));
        float m = 0;
        for (int i = de; i < ate; i++) m = std::max(m, std::abs(a[i]));
        e[b] = m / (JANELA / 4) * (1 + b * .28f);  // o agudo tem menos energia: compensa
    }
    const float pico = *std::max_element(e.begin(), e.end());
    teto_ = std::max({ pico, teto_ * std::exp(-dt / 6), .002f });  // acompanha músicas baixas e altas
    const float grave = std::pow(prender((e[0] + e[1] + e[2]) / 3 / teto_ * 1.35f), 1.3f);
    descanso_ -= dt;
    std::scoped_lock t(trava_);
    for (int b = 0; b < 14; b++) {
        const float v = std::pow(prender(e[b] / teto_), .6f);
        som_.barras[b] = v > som_.barras[b] ? misturar({ som_.barras[b] }, { v }, .75f).r : std::max(v, som_.barras[b] - dt * 1.9f);
    }
    if (grave > .38f && grave > graveMedio_ * 1.35f && descanso_ <= 0) { som_.batidas++; descanso_ = .2f; }
    graveMedio_ += (grave - graveMedio_) * (1 - std::exp(-dt / .5f));
    som_.grave = grave > som_.grave ? grave : std::max(grave, som_.grave - dt * 2.6f);
}

void Saidas::ligar(bool sim) {
    ativo_ = sim;
    if (sim && !thread_.joinable()) thread_ = std::thread([this] { laco(); });
}

void Saidas::laco() {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    while (!sair_) {
        if (!ativo_) { Sleep(60); continue; }
        std::vector<SaidaDeSom> nova{ { L"", L"Padrão do Windows", 0 } };
        std::vector<ComPtr<IAudioMeterInformation>> medidor(1);
        ComPtr<IMMDeviceEnumerator> todos;
        ComPtr<IMMDeviceCollection> ligadas;
        ComPtr<IMMDevice> padrao;
        LPWSTR idPadrao = nullptr;
        UINT n = 0;
        if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&todos)))) {
            if (SUCCEEDED(todos->GetDefaultAudioEndpoint(eRender, eConsole, &padrao))) padrao->GetId(&idPadrao);
            if (SUCCEEDED(todos->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &ligadas))) ligadas->GetCount(&n);
        }
        for (UINT i = 0; i < n; i++) {
            ComPtr<IMMDevice> d;
            ComPtr<IPropertyStore> ficha;
            ComPtr<IAudioMeterInformation> m;
            LPWSTR id = nullptr;
            if (FAILED(ligadas->Item(i, &d)) || FAILED(d->GetId(&id))) continue;
            SaidaDeSom s{ id, tr(L"Saída sem nome"), 0 };
            CoTaskMemFree(id);
            PROPVARIANT v;
            PropVariantInit(&v);
            if (SUCCEEDED(d->OpenPropertyStore(STGM_READ, &ficha)) && SUCCEEDED(ficha->GetValue(PKEY_Device_DeviceDesc, &v)) && v.vt == VT_LPWSTR) s.nome = v.pwszVal;
            PropVariantClear(&v);
            d->Activate(__uuidof(IAudioMeterInformation), CLSCTX_ALL, nullptr, &m);
            if (idPadrao && s.id == idPadrao) { nova[0].nome = trf(L"Padrão: {}", s.nome); medidor[0] = m; }
            nova.push_back(s);
            medidor.push_back(m);
        }
        CoTaskMemFree(idPadrao);
        for (int k = 0; k < 50 && !sair_ && ativo_; k++) {  // a lista em si é refeita a cada 2,5 s
            for (size_t i = 0; i < nova.size(); i++) {
                float p = 0;
                if (medidor[i]) medidor[i]->GetPeakValue(&p);
                nova[i].nivel = std::max(std::sqrt(prender(p)), nova[i].nivel * .8f);
            }
            {
                std::scoped_lock t(trava_);
                lista_ = nova;
            }
            Sleep(50);
        }
    }
    CoUninitialize();
}
