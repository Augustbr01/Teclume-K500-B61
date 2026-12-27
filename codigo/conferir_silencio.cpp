// Confere o efeito de quando nada toca, com um som próprio de verdade: 25 Hz a -50 dB, que não se ouve.
#include "conferir.h"
#include "entrada/computador.h"
#include "motor.h"
#include "saida/sons.h"
#include <audioclient.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cmath>

namespace {
using Microsoft::WRL::ComPtr;
struct Tom {  // toca enquanto "ligado"; desligado, manda silêncio, como uma música em pausa
    std::atomic<bool> ligado{ false }, sair{ false }, abriu{ false };
    std::wstring saida;
    std::thread thread{ [this] {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        {
            ComPtr<IMMDeviceEnumerator> lista; ComPtr<IMMDevice> d; ComPtr<IAudioClient> c; ComPtr<IAudioRenderClient> r;
            WAVEFORMATEX f{ WAVE_FORMAT_IEEE_FLOAT, 2, 48000, 384000, 8, 32, 0 };
            UINT32 total = 0;
            LPWSTR id = nullptr;
            if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&lista))) && SUCCEEDED(lista->GetDefaultAudioEndpoint(eRender, eConsole, &d)) && SUCCEEDED(d->GetId(&id))
                && SUCCEEDED(d->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &c))
                && SUCCEEDED(c->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 1000000, 0, &f, nullptr))
                && SUCCEEDED(c->GetService(IID_PPV_ARGS(&r))) && SUCCEEDED(c->GetBufferSize(&total)) && SUCCEEDED(c->Start())) {
                saida = id;
                abriu = true;
                float fase = 0, forca = 0;
                while (!sair) {
                    UINT32 cheio = 0;
                    BYTE* b = nullptr;
                    c->GetCurrentPadding(&cheio);
                    if (const UINT32 n = total - cheio; n && SUCCEEDED(r->GetBuffer(n, &b))) {
                        auto* s = reinterpret_cast<float*>(b);
                        for (UINT32 i = 0; i < n; i++) {
                            forca += ((ligado ? .00316f : 0.f) - forca) * .001f;  // entra e sai aos poucos: sem estalo
                            if (!ligado && forca < 1e-5f) forca = 0;
                            fase = std::fmod(fase + 6.2831853f * 25 / 48000, 6.2831853f);
                            s[2 * i] = s[2 * i + 1] = forca * std::sin(fase);
                        }
                        r->ReleaseBuffer(n, 0);
                    }
                    Sleep(10);
                }
                c->Stop();
            }
            CoTaskMemFree(id);
        }
        CoUninitialize();
    } };
    ~Tom() { sair = true; thread.join(); }
};
}

int conferirSilencio(const wchar_t* relatorio) {
    FILE* arq = nullptr;
    if (_wfopen_s(&arq, relatorio, L"w") || !arq) return 1;
    int falhas = 0, feitos = 0;
    const auto certo = [&](const char* nome, bool ok) { feitos++; if (!ok) falhas++; std::fprintf(arq, "%s %s\n", ok ? "ok   " : "FALHA", nome); std::fflush(arq); };
    const auto ate = [](auto f, int ms) { const auto t = std::chrono::steady_clock::now(); while (!f()) { const auto p = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t).count(); if (p > ms) return -1; Sleep(15); } return static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t).count()); };
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    Tom tom;
    if (ate([&] { return tom.abriu.load(); }, 2000) < 0) { std::fprintf(arq, "FALHA abrir o som do teste\n"); std::fclose(arq); return 1; }
    Sleep(500);
    VigiaDoSom saida, spotify, pc;
    saida.olhar(SOM_DA_SAIDA, tom.saida); spotify.olhar(SOM_DO_SPOTIFY, L""); pc.olhar(SOM_DO_PC, L"");
    for (VigiaDoSom* v : { &saida, &spotify, &pc }) v->ligar(true);
    Sleep(700);
    const bool livre = !saida.tem(), spotifyAntes = spotify.tem(), outros = pc.tem();
    std::fprintf(arq, "agora: saida padrao %s, Spotify %s, PC %s (%ls)\n", livre ? "em silencio" : "com som", spotifyAntes ? "tocando" : "quieto", outros ? "com som" : "em silencio", pc.quem().c_str());
    if (!livre) std::fprintf(arq, "a saida padrao esta em uso agora: trocas nao testadas\n");
    else {
        // Azul com som, vermelho sem som: o mesmo efeito com outras cores, para ver que não depende do modo.
        Ajustes a;
        a.dormir = 0; a.apagarBloqueado = a.caps = a.barraVolume = false; a.saidaSom = tom.saida; a.fluidez = 60;
        a.visual.modo = a.silencio.visual.modo = DEGRADE;
        a.visual.paleta = a.silencio.visual.paleta = minhasCores();
        a.visual.minhas = { 0x0000FF, 0x0000FF, 0x0000FF };
        a.silencio.visual.minhas = { 0xFF0000, 0xFF0000, 0xFF0000 };
        a.silencio.ligado = true; a.silencio.espera = 2;
        Motor m(a, false);
        const auto azul = [&] { const Luz l = m.retrato().luzes[30]; return l.b > .8f && l.r < .1f; };
        const auto vermelho = [&] { const Luz l = m.retrato().luzes[30]; return l.r > .8f && l.b < .1f; };
        const auto verde = [&] { const Luz l = m.retrato().luzes[30]; return l.g > .8f && l.r < .1f; };
        tom.ligado = true;
        certo("a saida percebe o som", ate([&] { return saida.tem(); }, 1000) >= 0);
        certo("o PC inteiro percebe o som", ate([&] { return pc.tem(); }, 3000) >= 0);
        certo("o PC inteiro diz quem toca, e nao e o papel de parede", !pc.quem().empty() && pc.quem().find(L"wallpaper") == std::wstring::npos);
        certo("o Spotify nao confunde com outro programa", spotify.tem() == spotifyAntes);
        m.comecar();
        certo("com som: o efeito de sempre", ate(azul, 2000) >= 0);
        Sleep(2600);
        certo("com som: continua nele", azul() && m.retrato().temSom && !m.retrato().semSom);
        tom.ligado = false;
        Sleep(1200);
        certo("antes do tempo: ainda nao trocou", azul() && !m.retrato().semSom && m.retrato().trocaEm > .2f && m.retrato().trocaEm < 1.8f);
        int t = ate(vermelho, 4000);
        certo("sem som: trocou", t >= 0);
        std::fprintf(arq, "      trocou %.1f s depois da pausa\n", (t + 1200) / 1000.);
        tom.ligado = true;
        t = ate([&] { return !m.retrato().semSom; }, 2000);
        certo("o som voltou: volta na hora", t >= 0 && t < 400 && ate(azul, 1500) >= 0);
        std::fprintf(arq, "      voltou em %d ms\n", t);
        for (int i = 0; i < 6; i++) { tom.ligado = false; Sleep(500); tom.ligado = true; Sleep(300); if (m.retrato().semSom) { certo("pausa curta nao troca", false); break; } }
        certo("depois das pausas curtas", azul());

        m.prever(true);
        certo("previa: mostra o de sem som com musica tocando", ate(vermelho, 1500) >= 0 && m.retrato().previa);
        certo("previa: volta sozinha", ate(azul, 5500) >= 0);
        tom.ligado = false;
        certo("de novo sem som", ate(vermelho, 4500) >= 0);
        a.regras = { { Computador::programaEmUso(), a.visual } };
        a.regras[0].visual.minhas = { 0x00FF00, 0x00FF00, 0x00FF00 };
        m.mudar(a);
        if (!a.regras[0].programa.empty()) certo("programa com luz propria fica com a dele", ate(verde, 2500) >= 0 && !m.retrato().semSom);
        a.regras.clear(); a.silencio.ligado = false;
        m.mudar(a);
        certo("desligado: sem som e o efeito de sempre", ate(azul, 2000) >= 0);
        Sleep(2500);
        certo("desligado: continua", azul());
        a.silencio.ligado = true; a.saidaSom = L"{0.0.0.00000000}.{nao-existe}";
        m.mudar(a);
        certo("saida que sumiu conta como sem som", ate(vermelho, 4500) >= 0);
        m.parar();
    }
    // Quanto custa ficar de olho
    for (const auto& [onde, nome] : { std::pair{ SOM_DA_SAIDA, "uma saida" }, { SOM_DO_SPOTIFY, "Spotify" }, { SOM_DO_PC, "PC inteiro" } }) {
        saida.ligar(false); spotify.ligar(false); pc.ligar(false);
        tom.ligado = false;
        VigiaDoSom v;
        v.olhar(onde, tom.saida);
        v.ligar(true);
        Sleep(200);
        const auto gasto = [] { FILETIME c, f, k, u; GetProcessTimes(GetCurrentProcess(), &c, &f, &k, &u); const auto s = [](FILETIME x) { return ((static_cast<ULONGLONG>(x.dwHighDateTime) << 32) | x.dwLowDateTime) / 1e7; }; return s(k) + s(u); };
        const double antes = gasto();
        Sleep(6200);
        std::fprintf(arq, "de olho em %s: %.2f%% de um nucleo\n", nome, (gasto() - antes) / 6.2 * 100);
    }
    std::fprintf(arq, "total: %d conferencias, %d falhas\n", feitos, falhas);
    std::fclose(arq);
    CoUninitialize();
    return falhas;
}
