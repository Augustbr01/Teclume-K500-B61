// Confere as trocas de tecla: primeiro só as contas, depois de ponta a ponta pelo Windows.
// Nada do que é testado chega aos outros programas: as teclas de teste são marcadas e engolidas.
#include "conferir.h"
#include "entrada/digitacao.h"
#include "mapeador/gancho.h"
#include "tela/cola.h"
#include <cstdio>
#include <random>

namespace {
constexpr int CAPS_T = 28, I_ = 22, J_ = 35, W_ = 16, A_ = 29, B_ = 46, ESPACO = 56;

struct Simula {
    Mapa mapa;
    double t = 0;
    std::string saiu;
    explicit Simula(const Mapeamento& m, size_t perfil = 0) { mapa.usar(std::make_shared<Mapeamento>(m), perfil); }
    void anotar() {
        char b[32];
        for (const Saida& s : mapa.saidas) {
            if (s.tipo == Saida::DESCE || s.tipo == Saida::SOBE) sprintf_s(b, "%c%X ", s.tipo == Saida::DESCE ? '+' : '-', s.codigo);
            else sprintf_s(b, "%s ", s.tipo == Saida::COMECA ? "comeca" : s.tipo == Saida::TERMINA ? "termina" : "panico");
            saiu += b;
        }
        mapa.saidas.clear();
    }
    void tecla(int k, bool desce) {
        t += 5;
        const bool engole = mapa.evento(k, desce, t);
        anotar();
        if (!engole) { char b[32]; sprintf_s(b, "%c(%s) ", desce ? '+' : '-', TECLAS[k].nome); saiu += b; }
    }
    void toque(int k) { tecla(k, true); tecla(k, false); }
    void espera(double ms) { for (const double fim = t + ms; t < fim; t += 1) { mapa.passar(t); anotar(); } }
    std::string tudo() { std::string s; s.swap(saiu); if (!s.empty()) s.pop_back(); return s; }
};
}

int conferirTeclas(const wchar_t* relatorio) {
    FILE* arq = nullptr;
    if (_wfopen_s(&arq, relatorio, L"w") || !arq) return 1;
    int falhas = 0, feitos = 0;
    const auto igual = [&](const char* nome, const std::string& veio, const std::string& devia) {
        feitos++;
        if (veio != devia) { falhas++; std::fprintf(arq, "FALHA %s\n   devia: %s\n   veio:  %s\n", nome, devia.c_str(), veio.c_str()); }
    };
    const auto certo = [&](const char* nome, bool ok) { feitos++; if (!ok) { falhas++; std::fprintf(arq, "FALHA %s\n", nome); } };
    Mapeamento base;
    base.ligado = true;
    const auto com = [&](std::initializer_list<int> quais) { Mapeamento m = base; for (int q : quais) aplicarPronta(prontas()[q], m.perfis[0]); return m; };

    { Mapeamento m = com({ 0 }); m.ligado = false; Simula s(m); s.toque(I_); s.toque(CAPS_T); igual("desligado: tudo passa", s.tudo(), "+(I) -(I) +(CapsLock) -(CapsLock)"); }
    { Simula s(com({ 0 }));
      s.tecla(CAPS_T, true); s.tecla(I_, true); s.tecla(I_, false); s.tecla(CAPS_T, false);
      igual("Caps + I vira seta", s.tudo(), "+148 -148");
      s.toque(I_); igual("I sozinho continua I", s.tudo(), "+(I) -(I)");
      s.toque(CAPS_T); s.espera(40); igual("um toque em Caps continua Caps Lock", s.tudo(), "+3A -3A");
      s.tecla(CAPS_T, true); s.espera(400); s.tecla(CAPS_T, false); s.espera(40); igual("segurar Caps nao liga Caps Lock", s.tudo(), "");
      s.tecla(CAPS_T, true); s.tecla(W_, true); s.tecla(J_, true); s.tecla(W_, false); s.tecla(J_, false); s.tecla(CAPS_T, false);
      igual("W A S D livre junto com as setas", s.tudo(), "+(W) +14B -(W) -14B");
      s.tecla(CAPS_T, true); s.tecla(I_, true); s.tecla(CAPS_T, false); s.tecla(I_, false); s.toque(I_);
      igual("soltar Caps antes da seta nao prende nada", s.tudo(), "+148 -148 +(I) -(I)");
      s.tecla(CAPS_T, true); s.tecla(I_, true); s.tecla(I_, true); s.tecla(I_, true); s.tecla(I_, false); s.tecla(CAPS_T, false);
      igual("segurar a seta repete", s.tudo(), "+148 +148 +148 -148"); }
    { Simula s(com({ 1 })); s.toque(52); s.tecla(57, true); s.tecla(59, true); s.tecla(57, false); s.tecla(59, false); s.toque(60); s.toque(W_);
      igual("setas no canto direito", s.tudo(), "+148 -148 +14B +150 -14B -150 +14D -14D +(W) -(W)"); }
    { Simula s(com({ 0, 2 }));
      s.tecla(CAPS_T, true); s.toque(ESPACO); s.tecla(CAPS_T, false); certo("Caps + Espaco trava a camada 2", s.mapa.camada() == 2);
      s.toque(I_); s.toque(W_); igual("setas travadas", s.tudo(), "+148 -148 +(W) -(W)");
      s.tecla(CAPS_T, true); s.toque(ESPACO); s.tecla(CAPS_T, false); s.toque(I_); igual("destravou", s.tudo(), "+(I) -(I)"); }
    { Mapeamento m = base; m.perfis[0].camadas[0][A_][acao::SEGURAR] = { acao::TECLA, 0x1D }; Simula s(m);
      s.tecla(A_, true); s.tecla(B_, true); s.tecla(B_, false); s.tecla(A_, false); igual("segurar A como Ctrl: Ctrl sai antes do B", s.tudo(), "+1D +30 -30 -1D");
      s.toque(A_); s.espera(40); igual("tocar A continua A", s.tudo(), "+1E -1E"); }
    { Mapeamento m = base; auto& g = m.perfis[0].camadas[0][A_]; g[acao::DUPLO] = { acao::TECLA, 0x2E, acao::CTRL }; Simula s(m);
      s.toque(A_); s.toque(A_); s.espera(300); igual("toque duplo", s.tudo(), "+1D +2E -2E -1D");
      s.toque(A_); s.espera(300); igual("toque simples espera e sai", s.tudo(), "+1E -1E");
      s.toque(A_); s.toque(B_); s.espera(300); igual("outra tecla apressa o toque simples", s.tudo(), "+1E +30 -30 -1E"); }
    { Mapeamento m = base; m.perfis[0].camadas[0][A_][0] = { acao::TECLA, 0x1E, 0, true }; Simula s(m); s.tecla(A_, true); s.espera(500); s.tecla(A_, false);
      const std::string x = s.tudo(); const auto n = std::count(x.begin(), x.end(), '+'); certo("repetir rapido", n >= 8 && n <= 11 && n == std::count(x.begin(), x.end(), '-')); }
    { Mapeamento m = base; m.perfis[0].camadas[0][A_][0] = { acao::NADA }; m.perfis[0].camadas[0][B_][0] = { acao::TEXTO, 0, 0, false, L"oi" }; Simula s(m);
      s.toque(A_); s.toque(B_); igual("desligada e texto", s.tudo(), "comeca termina"); }
    { Mapeamento m = com({ 0 }); m.perfis.push_back(m.perfis[0]); m.perfis[1].pausado = true; Simula s(m, 1); s.tecla(CAPS_T, true); s.toque(I_); s.tecla(CAPS_T, false); igual("perfil pausado", s.tudo(), "+(CapsLock) +(I) -(I) -(CapsLock)"); }
    { Simula s(com({ 0 })); s.tecla(CAPS_T, true); s.tecla(I_, true); s.tudo(); for (int i = 0; i < 5; i++) s.toque(0); const std::string x = s.tudo(); certo("Esc cinco vezes desliga e solta tudo", x.find("panico") != std::string::npos && x.find("-148") != std::string::npos); }
    for (const Pronta& p : prontas()) {
        Perfil f;
        aplicarPronta(p, f);
        const bool usou = emUso(p, f);
        tirarPronta(p, f);
        certo("cada opcao pronta entra e sai por completo", usou && f == Perfil{});
    }
    { Mapeamento m = com({ 0, 1, 4, 6 }); m.prazo = 260; m.perfis[0].camadas[3][5][acao::DUPLO] = { acao::TEXTO, 0, 0, true, L"ação | \\p \\ 100% ✓\nfim\n" };
      m.perfis.push_back(m.perfis[0]); m.perfis[1].programa = L"Programação|1.exe"; m.perfis[1].pausado = true;
      m.macros = { { 7, L"Olá | mundo", { { acao::DESCE, 0x1E }, { acao::ESPERA, 35 }, { acao::SOBE, 0x1E }, { acao::CLIQUE, 1 } }, acao::VEZES, 12, true }, { 9, L"", {} } };
      m.cola = false; m.colaLugar = 2; m.colaTamanho = 0; m.perfis[0].camadas[1][42][0] = { acao::SOM, acao::PROG_MENOS, 0, false, L"Spotify.exe" }; m.perfis[0].camadas[0][3][1] = { acao::SOM, acao::MIC_FALAR };
      certo("o arquivo volta igual", lerMapa(escreverMapa(m)) == m); }
    { Mapeamento m = base; m.perfis[0].camadas[2][59][0] = { acao::CAMADA, 2 }; m.perfis[0].camadas[2][A_][0] = { acao::ABRIR, 0, 0, false, L"google.com" };
      const Mapeamento n = lerMapa(escreverMapa(m)); Simula s(n); s.tecla(59, true); s.toque(A_); s.tecla(59, false); s.toque(A_);
      igual("camada chamada de dentro dela mesma se conserta", s.tudo(), "comeca termina +(A) -(A)");
      s.toque(59); s.espera(40); igual("e o toque da tecla App continua", s.tudo(), "+15D -15D");
      certo("sabe quem chama cada camada", chamadas(n.perfis[0], 2).size() == 1 && chamadas(n.perfis[0], 2)[0].tecla == 59 && chamadas(n.perfis[0], 3).empty()); }
    { Perfil p; escolherChamada(p, 2, 59); escolherChamada(p, 2, 60); certo("trocar quem chama tira a anterior", chamadas(p, 2).size() == 1 && chamadas(p, 2)[0].tecla == 60); }
    for (const auto& [de, para] : { std::pair<const wchar_t*, const wchar_t*>{ L"google.com", L"https://google.com" }, { L" www.uol.com.br/esporte ", L"https://www.uol.com.br/esporte" }, { L"youtube.com/watch?v=1", L"https://youtube.com/watch?v=1" },
             { L"https://google.com", L"https://google.com" }, { L"notepad", L"notepad" }, { L"notepad.exe", L"notepad.exe" }, { L"C:\\Jogos\\a.exe", L"C:\\Jogos\\a.exe" }, { L"\"C:\\Meus Jogos\\a.exe\"", L"C:\\Meus Jogos\\a.exe" }, { L"spotify:", L"spotify:" }, { L"foto.png", L"foto.png" }, { L"", L"" } })
        certo("endereco de abrir", paraAbrir(de) == para);
    certo("arquivo vazio ou estragado nao derruba", lerMapa("") == Mapeamento{} && lerMapa("tecla|9|999|7|x\nperfil\nmacro|\ngeral\ntecla|0|3|0|8|9|0|0|\n").perfis.size() == 1);

    certo("arquivo da versao anterior: a cola comeca ligada", lerMapa("geral|1|1|200\nperfil||0\n").cola && lerMapa("geral|1|1|200\n").prazo == 200);
    certo("som com numero impossivel fica de fora", !configurada(lerMapa("geral|1|1|200\nperfil||0\ntecla|0|3|0|10|77|0|0|\n").perfis[0].camadas[0][3]));
    { Mapeamento m = base; m.perfis[0].camadas[0][A_][0] = { acao::SOM, acao::MIC_FALAR }; Simula s(m); s.tecla(A_, true); s.espera(300); s.tecla(A_, false); igual("segurar para falar comeca e termina", s.tudo(), "comeca termina");
      s.tecla(A_, true); s.mapa.soltarTudo(); s.anotar(); igual("desligar no meio da fala tambem termina", s.tudo(), "comeca termina"); }
    { Vez v; v.camada(1, false, 0);
      certo("cola: espera antes de aparecer", v.agora(100) == Vez::NADA && v.proximo(100) == Vez::ESPERA && v.agora(Vez::ESPERA) == Vez::TECLADO && v.qual(400) == 1);
      v.camada(0, false, 500); certo("cola: soltou, some", v.agora(500) == Vez::NADA && v.proximo(500) > 1e300);
      v.camada(1, false, 1000); v.camada(0, false, 1200); certo("cola: uso rapido nao pisca", v.agora(1400) == Vez::NADA);
      v.camada(1, false, 2000); v.camada(2, true, 2100); certo("cola: ao ligar, mostra o teclado na hora", v.agora(2100) == Vez::TECLADO && v.qual(2100) == 2);
      certo("cola: depois vira aviso e fica", v.agora(4200) == Vez::AVISO && v.agora(90000) == Vez::AVISO && v.proximo(90000) > 1e300);
      v.camada(1, false, 91000); certo("cola: outra por cima mantem o aviso ate a hora", v.agora(91100) == Vez::AVISO && v.qual(91100) == 2 && v.agora(91400) == Vez::TECLADO && v.qual(91400) == 1);
      v.camada(2, true, 92000); certo("cola: de volta, so o aviso", v.agora(92000) == Vez::AVISO);
      v.camada(0, false, 93000); v.camada(2, true, 94000); certo("cola: ligada de novo, mostra outra vez", v.agora(94000) == Vez::TECLADO); }

    { Toques q; q.tecla(I_, true, 1000);
      certo("ao vivo: aparece no primeiro quadro", q.mudou(1000) && q.forca(I_) > .4f && q.forca(J_) == 0);
      certo("ao vivo: desce ate o fim e para", q.mudou(1100) && q.forca(I_) == 1 && !q.mexendo() && !q.mudou(5000));
      q.tecla(I_, false, 6000); certo("ao vivo: volta aos poucos", q.mexendo() && q.mudou(6085) && q.forca(I_) > .3f && q.forca(I_) < .7f && q.mudou(6300) && q.forca(I_) == 0 && !q.mexendo());
      q.tecla(I_, true, 7000); q.tecla(I_, false, 7003); q.mudou(7050); certo("ao vivo: um toque rapido tambem aparece inteiro", q.forca(I_) == 1);
      q.tecla(I_, true, 8000); q.mudou(8100); q.tecla(I_, false, 8101); q.tecla(I_, true, 8110); certo("ao vivo: dois toques seguidos sao dois", q.forca(I_) < .5f);
      std::array<bool, N_TECLAS> a{}; a[CAPS_T] = true; q.comecar(a, true, 9000); certo("ao vivo: a combinacao comeca so com quem esta apertado", q.forca(CAPS_T) == 1 && q.forca(I_) == 0); }

    // Trocar de perfil com teclas apertadas: nada fica preso, e a tecla que pediu a troca não pede de novo por continuar apertada.
    { Mapeamento um = com({ 0 }), dois = base;
      um.dono = 1; dois.dono = 2;
      um.perfis[0].camadas[0][A_][0] = dois.perfis[0].camadas[0][A_][0] = { acao::PERFIL, 0 };
      Simula s(um);
      s.tecla(W_, true); s.tecla(CAPS_T, true); s.tecla(I_, true); s.tecla(A_, true); s.tudo();
      s.mapa.usar(std::make_shared<Mapeamento>(dois), 0); s.anotar();
      igual("troca de perfil: solta a seta que estava apertada", s.tudo(), "-148 termina");
      s.tecla(A_, true); s.tecla(A_, true); s.tecla(I_, true); igual("troca de perfil: segurar nao repete a troca", s.tudo(), "");
      s.tecla(W_, true); s.tecla(W_, false); igual("troca de perfil: a tecla comum segue comum", s.tudo(), "+(W) -(W)");
      s.tecla(A_, false); s.tecla(I_, false); s.tecla(CAPS_T, false); s.tudo();
      s.toque(I_); igual("troca de perfil: solta e aperta, ja vale o novo", s.tudo(), "+(I) -(I)");
      s.toque(A_); igual("troca de perfil: a tecla volta a pedir", s.tudo(), "comeca termina"); }

    // Sorteio: 60 mil apertos ao acaso, com trocas ao acaso. No fim, nenhuma tecla pode ficar presa.
    std::mt19937 dado(11);
    const auto sorte = [&](int n) { return static_cast<int>(dado() % n); };
    int presas = 0;
    for (int rodada = 0; rodada < 60; rodada++) {
        Mapeamento m = base;
        for (int n = 0; n < 120; n++) {
            Acao a{ sorte(acao::N_TIPOS), 0x10 + sorte(40), sorte(16), sorte(4) == 0 };
            if (a.tipo == acao::CAMADA || a.tipo == acao::TRAVA) a.codigo = 1 + sorte(3);
            m.perfis[0].camadas[sorte(4)][sorte(61)][sorte(3)] = a;
        }
        Simula s(m);
        std::map<int, int> abertas;
        int comecos = 0;
        std::array<bool, N_TECLAS> dedo{};
        const auto contar = [&] {
            for (const Saida& x : s.mapa.saidas) {
                if (x.tipo == Saida::DESCE) abertas[x.codigo] = 1;
                else if (x.tipo == Saida::SOBE) abertas[x.codigo] = 0;
                else if (x.tipo == Saida::COMECA) comecos++;
                else if (x.tipo == Saida::TERMINA) comecos--;
            }
            s.mapa.saidas.clear();
        };
        for (int n = 0; n < 1000; n++) {
            const int k = 1 + sorte(60);
            s.t += sorte(5) ? sorte(60) : sorte(500);
            const bool desce = !dedo[k] || sorte(4) == 0;
            s.mapa.evento(k, desce, s.t);
            dedo[k] = desce;
            contar();
            if (sorte(120) == 0) { m.dono++; std::swap(m.perfis[0].camadas[0], m.perfis[0].camadas[1 + sorte(3)]); s.mapa.usar(std::make_shared<Mapeamento>(m), 0); contar(); }  // outro perfil no meio
        }
        for (int k = 0; k < 61; k++) if (dedo[k]) { s.mapa.evento(k, false, s.t += 3); contar(); }
        for (int n = 0; n < 700; n++) { s.mapa.passar(s.t += 1); contar(); }
        for (const auto& [codigo, sim] : abertas) presas += sim;
        presas += std::abs(comecos);
    }
    certo("sorteio: nenhuma tecla presa", presas == 0);
    std::fprintf(arq, "contas: %d conferencias, %d falhas\n", feitos, falhas);
    std::fflush(arq);

    // Pelo Windows de verdade, com teclas marcadas que ninguém mais recebe.
    std::atomic<int> camadas{ 0 };
    std::atomic<int> avisos{ 0 };
    std::mutex travaVivo;
    std::string vivo;
    Gancho g(true, nullptr, [&](const CamadaAtiva& a) { if (a.camada == 1 && a.acender && !a.travada && a.usadas[I_] && !a.usadas[W_]) camadas++; }, [&](int k, bool desce) { if (k == I_ && desce) avisos++; },
             [&](int k, bool desce) { std::scoped_lock t(travaVivo); vivo += (desce ? "+" : "-") + std::to_string(k) + " "; });
    g.emTeste = true;
    Mapeamento m = com({ 0 });
    m.macros = { { 1, L"ab", { { acao::DESCE, 0x1E }, { acao::ESPERA, 30 }, { acao::SOBE, 0x1E } }, acao::VEZES, 3 } };
    m.perfis[0].camadas[0][A_][0] = { acao::TEXTO, 0, 0, false, L"Oi" };
    m.perfis[0].camadas[0][B_][0] = { acao::MACRO, 1 };
    g.mudar(m);
    Sleep(200);
    certo("o Windows aceitou o gancho", g.instalado());
    if (!g.instalado()) { std::fclose(arq); return falhas; }  // sem ele, as teclas de teste iriam para o programa aberto
    int mandadas = 0, recusadas = 0, perdidas = 0;
    std::map<std::string, int> onde;  // com quem na frente as teclas de teste não chegaram
    const auto mandar = [&](int k, bool desce) {
        const int antes = g.vistas;
        INPUT i = entradaDe(VARREDURAS[k], desce);
        i.ki.dwExtraInfo = Gancho::TESTE;
        mandadas++;
        const bool foi = SendInput(1, &i, sizeof i) == 1;
        Sleep(15);
        if (foi && g.vistas > antes) return;
        (foi ? perdidas : recusadas)++;
        DWORD dono = 0;
        wchar_t nome[MAX_PATH] = L"?";
        DWORD n = MAX_PATH;
        GetWindowThreadProcessId(GetForegroundWindow(), &dono);
        if (const HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, dono)) { QueryFullProcessImageNameW(p, 0, nome, &n); CloseHandle(p); }
        const std::wstring curto = std::wstring(nome).substr(std::wstring(nome).find_last_of(L'\\') + 1);
        std::string quem;
        for (wchar_t c : curto) quem += c < 128 ? static_cast<char>(c) : '?';
        onde[quem]++;
    };
    const auto recebido = [&](int espera) { Sleep(espera); std::string s; for (int c : g.chegaram) { char b[16]; sprintf_s(b, "%c%X ", c < 0 ? '-' : '+', std::abs(c)); s += b; } g.chegaram.clear(); if (!s.empty()) s.pop_back(); return s; };
    mandar(CAPS_T, true); mandar(I_, true); mandar(I_, false); mandar(CAPS_T, false);
    igual("Windows: Caps + I vira seta", recebido(60), "+148 -148");
    certo("Windows: a camada avisa as luzes", camadas == 1);
    certo("Windows: a tecla trocada ainda acende a reacao", avisos == 1);
    const auto aoVivo = [&] { std::scoped_lock t(travaVivo); return std::exchange(vivo, {}); };
    igual("Windows: ao vivo, a tecla da combinacao", aoVivo(), "+22 -22 ");
    mandar(W_, true); mandar(W_, false); recebido(30);
    certo("Windows: ao vivo, nada fora de uma combinacao", aoVivo().empty());
    mandar(CAPS_T, true); Sleep(260); mandar(W_, true); mandar(W_, true);
    { const auto a = g.apertadas(); certo("Windows: ao vivo, quem esta apertado agora", a[CAPS_T] && a[W_] && std::count(a.begin(), a.end(), true) == 2); }
    mandar(W_, false); mandar(CAPS_T, false); recebido(60);
    igual("Windows: ao vivo, tambem as que nao mudam, uma vez so", aoVivo(), "+16 -16 ");
    { const auto a = g.apertadas(); certo("Windows: ao vivo, tudo solto no fim", std::none_of(a.begin(), a.end(), [](bool x) { return x; })); }
    mandar(CAPS_T, true); mandar(CAPS_T, false);
    igual("Windows: toque em Caps", recebido(80), "+3A -3A");
    mandar(A_, true); mandar(A_, false);
    igual("Windows: texto", recebido(120), "+4F -4F +69 -69");
    mandar(B_, true); mandar(B_, false);
    igual("Windows: macro tres vezes", recebido(500), "+1E -1E +1E -1E +1E -1E");
    m.macros[0].modo = acao::LIGA_DESLIGA;
    g.mudar(m);
    Sleep(30);
    mandar(B_, true); mandar(B_, false); Sleep(150); mandar(B_, true); mandar(B_, false); Sleep(80);
    { const std::string x = recebido(0); certo("Windows: macro que liga e desliga para e solta a tecla", !g.executor.tocando() && std::count(x.begin(), x.end(), '+') >= 2 && std::count(x.begin(), x.end(), '+') == std::count(x.begin(), x.end(), '-')); }
    certo("Windows: parada mesmo", recebido(150).empty());
    m.dono = 7;
    mandar(B_, true); mandar(B_, false); Sleep(60);
    { const bool tocava = g.executor.tocando(); g.mudar(m); Sleep(120); const std::string x = recebido(0); certo("Windows: trocar de perfil para a macro que repete", tocava && !g.executor.tocando() && std::count(x.begin(), x.end(), '+') == std::count(x.begin(), x.end(), '-')); }
    g.gravar(true); Sleep(50);
    mandar(CAPS_T, true); mandar(A_, true); mandar(A_, false); mandar(CAPS_T, false);
    g.gravar(false); Sleep(50);
    { std::string x; for (const Passo& p : g.gravados()) if (p.tipo != acao::ESPERA) { char b[16]; sprintf_s(b, "%c%X ", p.tipo == acao::DESCE ? '+' : '-', p.valor); x += b; } igual("Windows: gravar uma macro", x, "+3A +1E -1E -3A "); }
    recebido(50);
    // Como dentro de um jogo: o gancho some, ou outro passa na frente e segura as teclas.
    const auto capsI = [&] { recebido(0); mandar(CAPS_T, true); mandar(I_, true); mandar(I_, false); mandar(CAPS_T, false); return recebido(60); };
    const auto renovar = [] { Sleep(static_cast<DWORD>(Gancho::RENOVA) + 300); };
    igual("Windows: antes de perder o gancho", capsI(), "+148 -148");
    {
        static std::atomic<int> seguradas;
        seguradas = 0;
        const auto segura = [](int n, WPARAM w, LPARAM l) -> LRESULT {
            if (n == HC_ACTION && reinterpret_cast<const KBDLLHOOKSTRUCT*>(l)->dwExtraInfo == Gancho::TESTE) { seguradas++; return 1; }
            return CallNextHookEx(nullptr, n, w, l);
        };
        std::atomic<DWORD> id{ 0 };
        std::thread jogo([&] {
            const HHOOK h = SetWindowsHookExW(WH_KEYBOARD_LL, segura, GetModuleHandleW(nullptr), 0);
            MSG w;
            PeekMessageW(&w, nullptr, 0, 0, PM_NOREMOVE);
            id = GetCurrentThreadId();
            while (GetMessageW(&w, nullptr, 0, 0) > 0) {}
            UnhookWindowsHookEx(h);
        });
        while (!id) Sleep(1);
        certo("Windows: outro gancho na frente segura as teclas", capsI().empty() && seguradas == 4);
        renovar();
        igual("Windows: refeito, volta a valer com o outro ainda la", capsI(), "+148 -148");
        PostThreadMessageW(id, WM_QUIT, 0, 0);
        jogo.join();
    }
    // Com uma tecla apertada quando o gancho some, o aviso de soltar nunca chega: precisa voltar mesmo assim.
    mandar(CAPS_T, true);
    g.perder();
    Sleep(50);
    renovar(); renovar(); renovar();
    mandar(CAPS_T, false);
    igual("Windows: gancho perdido volta sozinho", capsI(), "+148 -148");
    mandar(CAPS_T, true);
    Sleep(static_cast<DWORD>(Gancho::RENOVA) + 500);  // segurando por muito tempo, a combinação continua
    recebido(0); mandar(I_, true); mandar(I_, false);
    igual("Windows: segurar por muito tempo continua valendo", recebido(60), "+148 -148");
    mandar(CAPS_T, false);
    recebido(50);
    for (int i = 0; i < 5; i++) { mandar(0, true); mandar(0, false); }
    Sleep(80);
    certo("Windows: Esc cinco vezes desliga", g.panico() && !g.instalado());
    if (g.instalado()) { m.ligado = false; g.mudar(m); Sleep(100); }
    certo("Windows: desligar solta o gancho", !g.instalado());
    std::fprintf(arq, "teclas de teste: %d mandadas, %d recusadas pelo Windows, %d nao vistas (5 sao de proposito)\n", mandadas, recusadas, perdidas);
    for (const auto& [quem, n] : onde) std::fprintf(arq, "   %d com %s na frente\n", n, quem.c_str());
    // A cola de verdade: aparece, não tira ninguém da frente, deixa o clique passar e some.
    {
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        Cola cola;
        certo("cola: janela criada", cola.criar(GetModuleHandleW(nullptr)));
        const auto andar = [](int ms) { MSG w; for (const ULONGLONG fim = GetTickCount64() + ms; GetTickCount64() < fim; Sleep(2)) while (PeekMessageW(&w, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&w); };
        // Quem está na frente pode mudar por fora durante o teste; o que não pode é a frente vir para este programa.
        const HWND frente = GetForegroundWindow();
        const auto daFrente = [] { DWORD dono = 0; GetWindowThreadProcessId(GetForegroundWindow(), &dono); return dono; };
        const Mapeamento c = com({ 0, 2 });
        cola.camada(c, 0, 1, false);
        andar(150); certo("cola: ainda escondida", !cola.visivel());
        andar(450); certo("cola: apareceu", cola.visivel());
        RECT r{};
        GetWindowRect(cola.janela(), &r);
        MONITORINFO i{ sizeof i };
        GetMonitorInfoW(MonitorFromWindow(cola.janela(), MONITOR_DEFAULTTONEAREST), &i);
        certo("cola: cabe na tela", r.right - r.left > 300 && r.left >= i.rcWork.left && r.right <= i.rcWork.right && r.top >= i.rcWork.top && r.bottom <= i.rcWork.bottom);
        certo("cola: o clique passa direto", WindowFromPoint({ (r.left + r.right) / 2, (r.top + r.bottom) / 2 }) != cola.janela());
        certo("cola: nao tira a janela da frente", GetForegroundWindow() != cola.janela() && daFrente() != GetCurrentProcessId());
        certo("cola: marcada para nunca ir para a frente", (GetWindowLongPtrW(cola.janela(), GWL_EXSTYLE) & (WS_EX_NOACTIVATE | WS_EX_TRANSPARENT)) == (WS_EX_NOACTIVATE | WS_EX_TRANSPARENT));
        if (GetForegroundWindow() != frente) std::fprintf(arq, "aviso: a janela da frente mudou por fora (processo %lu, este e %lu)\n", daFrente(), GetCurrentProcessId());
        {   // Uma tecla apertada: a imagem muda na hora, no mesmo lugar, e o quadro sai rápido.
            const auto pontos = [&] { HDC de = GetDC(cola.janela()); const HDC para = CreateCompatibleDC(de); const HBITMAP b = CreateCompatibleBitmap(de, r.right - r.left, r.bottom - r.top); const HGDIOBJ era = SelectObject(para, b); PrintWindow(cola.janela(), para, 2);
                uint64_t soma = 0; for (int y = 60; y < r.bottom - r.top; y += 5) for (int x = 10; x < r.right - r.left; x += 5) { const COLORREF q = GetPixel(para, x, y); soma += GetRValue(q) + GetGValue(q) + GetBValue(q); }
                SelectObject(para, era); DeleteObject(b); DeleteDC(para); ReleaseDC(cola.janela(), de); return soma; };
            const uint64_t solta = pontos();
            cola.tecla(I_, true); andar(120);
            const uint64_t apertada = pontos();
            cola.tecla(I_, false); andar(400);
            const uint64_t voltou = pontos();
            std::fprintf(arq, "cola ao vivo: claridade solta %llu, apertada %llu, de volta %llu\n", solta, apertada, voltou);
            certo("cola: a tecla apertada acende e volta", apertada > solta && voltou == solta);
            LARGE_INTEGER f, x, y;
            QueryPerformanceFrequency(&f);
            for (int quantas : { 1, 2, 8 }) {
                double pior = 0, total = 0;
                for (int n = 0; n < 60; n++) { QueryPerformanceCounter(&x); cola.tecla(16 + n % quantas, n / quantas % 2 == 0); QueryPerformanceCounter(&y); const double ms = 1000. * (y.QuadPart - x.QuadPart) / f.QuadPart; total += ms; pior = std::max(pior, ms); Sleep(4); }
                std::fprintf(arq, "cola ao vivo, %d teclas se mexendo: %.2f ms por quadro, %.2f no pior\n", quantas, total / 60, pior);
                andar(300);
            }
            RECT q{};
            GetWindowRect(cola.janela(), &q);
            certo("cola: nao sai do lugar com as teclas", EqualRect(&q, &r));
        }
        cola.camada(c, 0, 0, false); andar(250); certo("cola: sumiu", !cola.visivel());
        cola.camada(c, 0, 2, true); andar(2400);
        RECT q{};
        GetWindowRect(cola.janela(), &q);
        certo("cola: vira aviso pequeno", cola.visivel() && q.bottom - q.top < (r.bottom - r.top) / 3);
        cola.camada(c, 0, 0, false); andar(250); certo("cola: aviso sumiu", !cola.visivel());
        Mapeamento sem = c; sem.cola = false;
        cola.camada(sem, 0, 1, false); andar(600); certo("cola: desligada nos ajustes nao aparece", !cola.visivel());
    }
    std::fprintf(arq, "total: %d conferencias, %d falhas\n", feitos, falhas);
    std::fclose(arq);
    return falhas;
}
