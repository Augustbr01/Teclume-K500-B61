// Confere o volume por programa com um som próprio (silêncio, que não se ouve) e o microfone em um que ninguém está usando.
#include "conferir.h"
#include "mapeador/executor.h"
#include "motor.h"
#include "saida/sons.h"
#include <audioclient.h>
#include <audiopolicy.h>
#include <algorithm>
#include <chrono>
#include <cstdio>

int conferirSom(const wchar_t* relatorio) {
    using Microsoft::WRL::ComPtr;
    FILE* arq = nullptr;
    if (_wfopen_s(&arq, relatorio, L"w") || !arq) return 1;
    int falhas = 0, feitos = 0;
    const auto certo = [&](const char* nome, bool ok) { feitos++; if (!ok) { falhas++; std::fprintf(arq, "FALHA %s\n", nome); } };
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    wchar_t c[MAX_PATH];
    std::wstring eu(c, GetModuleFileNameW(nullptr, c, MAX_PATH));
    eu = eu.substr(eu.find_last_of(L'\\') + 1);

    ComPtr<IMMDeviceEnumerator> lista;
    ComPtr<IMMDevice> saida;
    ComPtr<IAudioClient> cliente;
    ComPtr<IAudioRenderClient> envio;
    ComPtr<ISimpleAudioVolume> meu;
    WAVEFORMATEX* f = nullptr;
    UINT32 quadros = 0;
    BYTE* dados = nullptr;
    const bool abriu = SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&lista))) && SUCCEEDED(lista->GetDefaultAudioEndpoint(eRender, eConsole, &saida))
        && SUCCEEDED(saida->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &cliente)) && SUCCEEDED(cliente->GetMixFormat(&f)) && SUCCEEDED(cliente->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 10000000, 0, f, nullptr))
        && SUCCEEDED(cliente->GetService(IID_PPV_ARGS(&envio))) && SUCCEEDED(cliente->GetService(IID_PPV_ARGS(&meu))) && SUCCEEDED(cliente->GetBufferSize(&quadros))
        && SUCCEEDED(envio->GetBuffer(quadros, &dados)) && SUCCEEDED(envio->ReleaseBuffer(quadros, AUDCLNT_BUFFERFLAGS_SILENT)) && SUCCEEDED(cliente->Start());
    certo("abrir um som proprio", abriu);
    if (abriu) {
        const auto antes = programasComSom();
        const auto volume = [&] { float v = -1; meu->GetMasterVolume(&v); return v; };
        const auto mudo = [&] { BOOL m = FALSE; meu->GetMute(&m); return m != FALSE; };
        const auto perto = [](float a, float b) { return std::abs(a - b) < .011f; };
        certo("o programa aparece na lista", std::any_of(antes.begin(), antes.end(), [&](const ProgramaComSom& p) { return p.programa == eu; }));
        meu->SetMasterVolume(1, nullptr); meu->SetMute(FALSE, nullptr);
        const auto t = std::chrono::steady_clock::now();
        certo("abaixar", perto(mudarVolume(eu, -.05f), .95f) && perto(volume(), .95f));
        std::fprintf(arq, "cada mudanca leva %.1f ms\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
        certo("nao passa de 100%", perto(mudarVolume(eu, .05f), 1) && perto(mudarVolume(eu, .05f), 1));
        certo("mudo e de volta", perto(alternarMudo(eu), 0) && mudo() && perto(alternarMudo(eu), 1) && !mudo());
        alternarMudo(eu);
        certo("aumentar tira do mudo", mudarVolume(eu, .05f) > .9f && !mudo());
        certo("programa que nao existe", mudarVolume(L"nao-existe.exe", .05f) < 0 && alternarMudo(L"nao-existe.exe") < 0);

        // Pelo mesmo caminho das teclas: um toque é um passo; segurar continua descendo.
        meu->SetMasterVolume(1, nullptr);
        std::atomic<int> avisos{ 0 };
        {
            Executor e(nullptr);
            e.aoMudarVolume([&](float) { avisos++; });
            const Acao menos{ acao::SOM, acao::PROG_MENOS, 0, false, eu };
            e.pedir(menos, true); Sleep(60); e.pedir(menos, false); Sleep(500);
            certo("um toque, um passo", perto(volume(), .95f) && avisos == 1);
            e.pedir(menos, true); Sleep(1000); e.pedir(menos, false); Sleep(150);
            const float v = volume();
            certo("segurar continua", v < .86f && v > .3f);
            Sleep(300);
            certo("soltou, parou", perto(volume(), v));
        }
        meu->SetMasterVolume(1, nullptr); meu->SetMute(FALSE, nullptr);
        for (const ProgramaComSom& a : antes) for (const ProgramaComSom& d : programasComSom())
            if (a.programa == d.programa && a.programa != eu) certo("os outros programas ficaram iguais", perto(a.volume, d.volume) && a.mudo == d.mudo);
        cliente->Stop();
    }
    CoTaskMemFree(f);

    // Nunca no microfone padrão nem em um que alguém esteja usando agora.
    const auto mics = microfones();
    certo("lista de microfones", mics.size() > 1);
    const auto livre = std::find_if(mics.begin() + 1, mics.end(), [&](const MicrofoneLigado& m) { return !m.emUso && mics[0].nome != L"Padrão: " + m.nome; });
    if (livre == mics.end()) std::fprintf(arq, "microfone: todos em uso, nao testado\n");
    else {
        OlhoNoMicrofone olho;
        const int era = olho.mudo(livre->id), padrao = OlhoNoMicrofone().mudo(L"");
        certo("ler o microfone", era >= 0);
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 100; i++) olho.mudo(livre->id);
        const auto t1 = std::chrono::steady_clock::now();
        for (int i = 0; i < 10; i++) OlhoNoMicrofone().mudo(livre->id);
        std::fprintf(arq, "olhar o microfone: %.3f ms; abrir: %.2f ms\n", std::chrono::duration<double, std::milli>(t1 - t0).count() / 100, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t1).count() / 10);
        {
            Executor e(nullptr);
            e.microfone(livre->id);
            e.pedir({ acao::SOM, acao::MIC_ALTERNA }, true); e.pedir({ acao::SOM, acao::MIC_ALTERNA }, false); Sleep(120);
            certo("cortar", olho.mudo(livre->id) == !era);
            e.pedir({ acao::SOM, acao::MIC_ALTERNA }, true); Sleep(120);
            certo("voltar", olho.mudo(livre->id) == era);
            e.pedir({ acao::SOM, acao::MIC_FALAR }, true); Sleep(120);
            certo("segurando: aberto", olho.mudo(livre->id) == 0);
            e.pedir({ acao::SOM, acao::MIC_FALAR }, false); Sleep(120);
            certo("soltou: mudo", olho.mudo(livre->id) == 1);
            e.pedir({ acao::SOM, acao::MIC_FALAR }, true); Sleep(60);
            e.pedir({ acao::SOM, acao::MIC_FALAR }, false);
        }
        certo("fechar o programa no meio nao deixa aberto", olho.mudo(livre->id) == 1);
        {   // Nas luzes: a tecla do microfone fica vermelha só enquanto ele está mudo, e o volume do programa enche a fileira em verde.
            Ajustes a;
            a.dormir = 0;
            a.apagarBloqueado = false;
            a.visual.modo = DEGRADE; a.visual.paleta = 4;  // azul, para o vermelho não vir do efeito
            a.microfone = livre->id;
            Motor m(a, false);
            std::array<bool, N_TECLAS> t{};
            t[48] = true;
            m.teclasDoMicrofone(t);
            m.comecar();
            const auto vermelha = [](Luz l) { return l.r > .5f && l.r > 6 * l.g && l.r > 6 * l.b; };
            Sleep(1600);
            Luzes l = m.retrato().luzes;
            certo("luz: tecla do microfone vermelha", vermelha(l[48]) && !vermelha(l[47]) && m.retrato().microfoneMudo == 1);
            mudarMicrofone(livre->id, 0);
            Sleep(400);
            certo("luz: voltou, a tecla volta ao efeito", !vermelha(m.retrato().luzes[48]) && m.retrato().microfoneMudo == 0);
            m.nivel(.5f);
            Sleep(250);
            l = m.retrato().luzes;
            certo("luz: metade da fileira em verde", l[2].g > .3f && l[2].g > 2 * l[2].r && l[10].maior() < .1f);
            Sleep(1900);
            certo("luz: a barra some sozinha", m.retrato().luzes[10].maior() > .1f);
            m.parar();
        }
        mudarMicrofone(livre->id, era);
        certo("ficou como estava", olho.mudo(livre->id) == era);
        certo("o microfone padrao nao mudou", OlhoNoMicrofone().mudo(L"") == padrao);
        certo("microfone desligado: nao mexe em outro", !mudarMicrofone(L"{0.0.1.00000000}.{nao-existe}", 1) && OlhoNoMicrofone().mudo(L"") == padrao);
    }
    std::fprintf(arq, "total: %d conferencias, %d falhas\n", feitos, falhas);
    std::fclose(arq);
    CoUninitialize();
    return falhas;
}
