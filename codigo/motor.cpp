#include "motor.h"
#include "nucleo/nome.h"
#include "entrada/captura.h"
#include "entrada/computador.h"
#include "entrada/digitacao.h"
#include "saida/sons.h"
#include <chrono>

namespace {
using Relogio = std::chrono::steady_clock;
double ms(Relogio::time_point de) { return std::chrono::duration<double, std::milli>(Relogio::now() - de).count(); }
struct Cada {  // "a cada tantos ms"
    double intervalo;
    Relogio::time_point ultima = Relogio::now() - std::chrono::hours(1);
    bool hora() { if (ms(ultima) < intervalo) return false; ultima = Relogio::now(); return true; }
};
constexpr double REENVIO = 100;    // ms: sem envios, o teclado volta ao efeito salvo nele
constexpr int ERROS_SEGUIDOS = 3;
constexpr int NUMEROS = 1, N_NUMEROS = 12;   // teclas 1 a =, onde ficam as barras
bool eWasd(size_t i) { return i == 16 || (i >= 29 && i <= 31); }

void barra(Luzes& l, float valor, Luz cheia, Luz vazia, float forca) {
    for (int i = 0; i < N_NUMEROS; i++) {
        const float b = prender(valor * N_NUMEROS - i);
        l[NUMEROS + i] = misturar(l[NUMEROS + i], misturar(vazia, cheia, b), forca);
    }
}
}

void Motor::comecar() {
    if (thread_.joinable()) return;
    sair_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    thread_ = std::thread([this] { laco(); });
}

void Motor::parar() {
    if (!thread_.joinable()) return;
    SetEvent(sair_);
    thread_.join();
    CloseHandle(sair_);
}

void Motor::laco() {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    {
        Teclado teclado;
        Captura captura;
        Imagem imagem;
        Espelho espelho;
        Ouvido ouvido;
        Album album;
        Tons capa;
        Computador pc;
        OlhoNoMicrofone microfone;
        VigiaDoSom vigia;
        std::vector<Efeitos> efeitos(N_MODOS);  // um por modo: teclas diferentes podem seguir modos diferentes
        std::vector<Luzes> porModo(N_MODOS);
        Reacoes reacoes;
        Maquina maquina, maquinaSuave;
        Luzes luzes{}, tela{}, antigas{};
        Quadro quadro, enviado;
        Cada oficialCada{ 2000 }, telaCada{ 500 }, usoCada{ 500 }, volumeCada{ 80 }, programaCada{ 400 }, tecladoCada{ 2000 }, microfoneCada{ 200 }, microfoneDevagar{ 1500 };
        std::vector<std::wstring> recentes;
        std::wstring programa;
        bool oficial = false, parecido = false;
        int modoAntes = -1, errosSeguidos = 0, envios = 0, erros = 0;
        double msEnvios = 0;
        int microfoneMudo = -1;
        float mistura = 1, forca = 0, volume = -1, volumeMostra = 0, nivel = 0, nivelMostra = 0, foco = -1, focoTotal = 0, faseTecla = 0, realceForca = 0, onda = -1, silencioHa = 0;
        uint32_t realceCor = 0, ondaCor = 0;
        auto antes = Relogio::now(), ultimoEnvio = antes - std::chrono::hours(1);

        HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        if (!timer) timer = CreateWaitableTimerW(nullptr, FALSE, nullptr);
        const auto esperar = [&](double milis) {  // falso quando é hora de sair
            LARGE_INTEGER t;
            t.QuadPart = -static_cast<LONGLONG>(std::max(1.0, milis) * 10000);
            SetWaitableTimer(timer, &t, 0, nullptr, nullptr, FALSE);
            HANDLE h[] = { sair_, timer };
            return WaitForMultipleObjects(2, h, FALSE, INFINITE) != WAIT_OBJECT_0;
        };

        do {
            const auto inicio = Relogio::now();
            const float dt = static_cast<float>(std::min(.1, ms(antes) / 1000));
            antes = inicio;

            Ajustes aj;
            std::vector<int> toques;
            int camada;
            std::array<bool, N_TECLAS> daCamada, doMicrofone;
            {
                std::scoped_lock t(trava_);
                aj = ajustes_;
                toques.swap(toques_);
                camada = realceCamada_;
                daCamada = realceTeclas_;
                doMicrofone = doMicrofone_;
                if (nivelPedido_ >= 0) { nivel = nivelPedido_; nivelMostra = 1.6f; nivelPedido_ = -1; }
                if (ondaPedida_ >= 0) { ondaCor = static_cast<uint32_t>(ondaPedida_); onda = 0; ondaPedida_ = -1; }
                if (focoPedido_ >= 0) { focoTotal = focoPedido_ * 60.f; foco = focoPedido_ ? 0.f : -1.f; focoPedido_ = -1; }
            }
            if (oficialCada.hora()) oficial = Computador::programaOficialAberto();
            if (programaCada.hora()) {
                programa = Computador::programaEmUso();
                const bool serve = !programa.empty() && _wcsicmp(programa.c_str(), L"explorer.exe") && !estePrograma(programa);
                if (serve && (recentes.empty() || recentes[0] != programa)) {
                    std::erase(recentes, programa);
                    recentes.insert(recentes.begin(), programa);
                    if (recentes.size() > 6) recentes.pop_back();
                }
            }
            const auto regra = std::find_if(aj.regras.begin(), aj.regras.end(), [&](const Regra& r) { return !_wcsicmp(r.programa.c_str(), programa.c_str()); });
            const bool ativo = aj.ligado && !oficial;

            // Sem som há algum tempo, entra o outro efeito; o som voltou, volta na hora. Um programa com luz própria fica com a dele.
            const bool vigiar = ativo && aj.silencio.ligado, livre = regra == aj.regras.end();
            vigia.olhar(aj.silencio.onde, aj.saidaSom);
            vigia.ligar(vigiar);
            const bool temSom = vigiar && vigia.tem(), previa = vigiar && livre && GetTickCount64() < previaAte_;
            silencioHa = !vigiar || temSom ? 0 : std::min(1000.f, silencioHa + dt);
            const bool semSom = vigiar && livre && (previa ? previa_.load() : silencioHa >= aj.silencio.espera);
            const Visual v = !livre ? regra->visual : semSom ? visualSemSom(aj) : aj.visual;

            // Só fica ligado o que o modo atual usa.
            std::array<bool, N_MODOS> usa{};
            usa[v.modo] = true;
            for (const PorTecla& t : aj.teclas) if (t.efeito >= DE_MODO) usa[t.efeito - DE_MODO] = true;
            ouvido.saida(aj.saidaSom);
            const int volta = semSom ? aj.visual.modo : v.modo;  // o de quando há som já fica pronto, para voltar sem atraso
            ouvido.ligar(ativo && (usa[MUSICA] || usa[ALBUM] || volta == MUSICA || volta == ALBUM));
            bool usaCapa = usa[ALBUM] || volta == ALBUM || (semSom && aj.visual.paleta == coresDoAlbum());
            for (int m = 0; m < N_MODOS; m++) usaCapa |= usa[m] && (m == v.modo ? v.paleta : aj.paletaDoModo[m]) == coresDoAlbum();
            album.ligar((ativo && usaCapa) || GetTickCount64() - capaVista_ < 1500);
            const bool remirar = remirar_.exchange(false);
            if (ativo && (usa[TELA] || usa[AMBIENTE])) {
                if (!captura.pronta() && telaCada.hora()) captura.iniciar();
                const bool nova = captura.pronta() && captura.ler(imagem) == Captura::Resultado::Nova;
                if (nova || (remirar && !imagem.bgra.empty())) espelho.mirar(imagem, v);
                espelho.avancar(v, dt, tela);
            } else if (captura.pronta()) captura.parar();
            if (usa[SISTEMA] && ativo && usoCada.hora()) maquina = pc.uso();
            const auto chegar = [&](float& a, float b) { a += (b - a) * (1 - std::exp(-dt / .25f)); };
            chegar(maquinaSuave.cpu, maquina.cpu); chegar(maquinaSuave.gpu, maquina.gpu);
            chegar(maquinaSuave.memoria, maquina.memoria); chegar(maquinaSuave.calor, maquina.calor);

            Faixa faixaAtual = album.agora();
            seguirCapa(capa, faixaAtual.cores, dt);
            faixaAtual.cores = capaOuPadrao(faixaAtual.cores);
            const Tons paleta = tonsDe(v, capa);
            const Som som = ouvido.agora();

            if (const int este = v.modo + (semSom ? N_MODOS : 0); este != modoAntes) { antigas = luzes; mistura = 0; modoAntes = este; }
            for (int t : toques) if (t >= 0) { efeitos[CALOR].apertou(t); reacoes.apertou(t); }
            for (int m = 0; m < N_MODOS; m++) {
                if (!usa[m]) continue;
                Visual vm = v;
                vm.modo = m;
                if (m != v.modo) vm.paleta = aj.paletaDoModo[m];
                const Tons cores = tonsDe(vm, capa);
                efeitos[m].desenhar({ dt, vm, cores, capa, tela, som, maquinaSuave, aj.desenho }, porModo[m]);
            }
            const Luzes& novas = porModo[v.modo];
            mistura = std::min(1.f, mistura + dt / .45f);
            for (size_t i = 0; i < N_TECLAS; i++) luzes[i] = misturar(antigas[i], novas[i], suave(mistura));

            faseTecla = std::fmod(faseTecla + dt * std::exp2((v.velocidade - 50) / 25.f), 10000.f);
            Luzes saida;
            for (size_t i = 0; i < N_TECLAS; i++)
                saida[i] = luzDaTecla(aj.teclas[i], i, faseTecla, v.wasd && eWasd(i) ? Luz{ 1, 1, 1 } : luzes[i], porModo);
            reacoes.aplicar(v, aj.teclas, paleta, dt, saida);
            if (aj.barraVolume && ativo && volumeCada.hora()) {
                const float agora = pc.volume();
                if (agora >= 0 && volume >= 0 && std::abs(agora - volume) > .004f) volumeMostra = 1.6f;
                volume = agora;
            }
            volumeMostra = std::max(0.f, volumeMostra - dt);
            if (volumeMostra > 0) barra(saida, volume, { 1, 1, 1 }, { .01f, .01f, .02f }, prender(volumeMostra / .4f));
            nivelMostra = std::max(0.f, nivelMostra - dt);
            if (nivelMostra > 0 && aj.barraVolume) barra(saida, nivel, deHex(0x3DDC97), { .01f, .01f, .02f }, prender(nivelMostra / .4f));  // verde: é só de um programa
            if (foco >= 0) {
                foco += dt;
                if (foco < focoTotal) barra(saida, foco / focoTotal, deHex(0x30FF80), { .02f, .02f, .03f }, .9f);
                else if (foco < focoTotal + 6) { const float b = .5f + .5f * std::sin(foco * 9); for (Luz& l : saida) l = misturar(l, deHex(0x30FF80), b); }
                else foco = -1;
            }
            if (onda >= 0) {
                onda = onda > 1.6f ? -1 : onda + dt / .45f;
                for (size_t i = 0; i < N_TECLAS && onda >= 0; i++) {
                    const float passou = onda - (TECLAS[i].x0 - ESQUERDA) / (DIREITA - ESQUERDA);
                    if (passou > 0) saida[i] = misturar(saida[i], deHex(ondaCor), prender(1 - passou / .6f));
                }
            }
            // Com uma camada de teclas ativa, acendem só as teclas que ela usa.
            if (camada) realceCor = CORES_CAMADA[camada];
            realceForca += ((camada ? 1.f : 0.f) - realceForca) * (1 - std::exp(-dt / .05f));
            if (realceForca > .01f) for (size_t i = 0; i < N_TECLAS; i++) saida[i] = misturar(saida[i], daCamada[i] ? deHex(realceCor) : saida[i] * .06f, realceForca);
            if (aj.caps && caps_) saida[CAPS] = { 1, 1, 1 };
            const bool usaMicrofone = std::find(doMicrofone.begin(), doMicrofone.end(), true) != doMicrofone.end();
            if ((usaMicrofone ? microfoneCada : microfoneDevagar).hora()) microfoneMudo = microfone.mudo(aj.microfone);
            if (microfoneMudo == 1) for (size_t i = 0; i < N_TECLAS; i++) if (doMicrofone[i]) saida[i] = deHex(0xFF1020);

            // Brilho geral: menu, noite, PC parado e tela bloqueada, sempre com transição.
            float alvo = aj.brilho / 100.f;
            SYSTEMTIME h;
            GetLocalTime(&h);
            if (aj.noite && (h.wHour >= 23 || h.wHour < 7)) alvo = std::min(alvo, aj.brilhoNoite / 100.f);
            if (aj.dormir && Computador::minutosParado() >= aj.dormir && foco < 0) alvo = 0;
            if (aj.apagarBloqueado && bloqueado_) alvo = 0;
            forca += (alvo - forca) * (1 - std::exp(-dt / .3f));
            quadro.fill({});
            for (size_t i = 0; i < N_TECLAS; i++) {
                const float k = 255 * forca / std::max(1.f, saida[i].maior());  // forte demais: baixa tudo junto, sem mudar o tom
                const auto byte = [&](float c) { return static_cast<BYTE>(std::clamp(std::lround(c * k), 0L, 255L)); };
                quadro[TECLAS[i].luz] = { byte(saida[i].r), byte(saida[i].g), byte(saida[i].b) };
            }

            Estado estado = !aj.ligado ? Estado::Desligado : oficial ? Estado::ProgramaOficialAberto : Estado::Funcionando;
            const bool confirmado = aj.modelo == E_K500;
            if (!ativo || !confirmado) teclado.fechar();
            if (ativo && enviar_ && !confirmado) {  // só olha se há um teclado parecido, para a janela poder perguntar
                if (tecladoCada.hora()) parecido = Teclado::parecido();
                estado = parecido ? Estado::SemConfirmar : Estado::SemTeclado;
            } else if (ativo && enviar_) {
                if (!teclado.aberto() && tecladoCada.hora()) teclado.abrir(confirmado);
                if (!teclado.aberto()) estado = Estado::SemTeclado;
                else if (!(quadro == enviado) || ms(ultimoEnvio) > REENVIO) {
                    const auto t = Relogio::now();
                    if (teclado.enviar(quadro)) { envios++; msEnvios += ms(t); enviado = quadro; ultimoEnvio = Relogio::now(); errosSeguidos = 0; }
                    else if (erros++; ++errosSeguidos >= ERROS_SEGUIDOS) { teclado.fechar(); errosSeguidos = 0; }
                }
            }
            {
                std::scoped_lock t(trava_);
                for (size_t i = 0; i < N_TECLAS; i++) retrato_.luzes[i] = ativo ? saida[i] * (.25f + .75f * forca) : Luz{};
                retrato_.estado = estado;
                retrato_.faixa = faixaAtual;
                retrato_.ouvindo = ouvido.ouvindo();
                retrato_.microfoneMudo = microfoneMudo;
                retrato_.temSom = temSom; retrato_.semSom = semSom; retrato_.previa = previa;
                retrato_.trocaEm = std::max(0.f, aj.silencio.espera - silencioHa);
                retrato_.quemToca = temSom ? vigia.quem() : L"";
                retrato_.foco = foco >= 0 && focoTotal > 0 ? std::min(1.f, foco / focoTotal) : -1;
                retrato_.focoMinutos = std::max(0.f, (focoTotal - foco) / 60);
                retrato_.regraAtiva = regra != aj.regras.end() ? regra->programa : L"";
                retrato_.programa = programa;
                retrato_.recentes = recentes;
                retrato_.envios = envios; retrato_.erros = erros;
                retrato_.msEnvio = envios ? msEnvios / envios : 0;
            }
            if (!esperar(ativo ? 1000.0 / aj.fluidez - ms(inicio) : 150)) break;
        } while (true);
        CloseHandle(timer);
    }
    CoUninitialize();
}
