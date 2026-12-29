// Confere os perfis em uma pasta só do teste: nada do que a pessoa guardou é lido nem escrito.
#include "conferir.h"
#include "nucleo/idioma.h"
#include "tela/cola.h"
#include "tela/paginas.h"
#include <chrono>
#include <cstdio>
#include <random>
#include <set>

// Perfis de mentira, para as fotos e para a conferência de textos.
void porExemplos(Paginas& p, int quantos) {
    struct Exemplo { const wchar_t *pt, *en, *es; int cor, simbolo, modo, paleta, prontas, macros; };
    constexpr Exemplo E[] = { { L"Principal", L"Main", L"Principal", 0, 0, ONDA, 0, 1, 0 }, { L"Jogos", L"Gaming", L"Juegos", 6, 1, FOGO, 5, 0, 2 }, { L"Trabalho", L"Work", L"Trabajo", 1, 2, AURORA, 2, 3, 1 }, { L"Cinema", L"Movies", L"Cine", 4, 5, AMBIENTE, 1, 0, 0 },
                              { L"Noite", L"Night", L"Noche", 2, 4, RESPIRAR, 3, 0, 0 }, { L"Música", L"Music", L"Música", 7, 6, MUSICA, 1, 2, 0 }, { L"Programar", L"Coding", L"Programar", 3, 7, CHUVA, 4, 2, 5 }, { L"Nome bem comprido mesmo!", L"Nome bem comprido mesmo!", L"Nome bem comprido mesmo!", 5, 9, LAVA, 8, 1, 1 } };
    auto& l = p.conjuntos_.lista;
    l.clear();
    for (int i = 0; i < quantos; i++) {
        const Exemplo& e = E[i];
        Conjunto c;
        c.id = i + 1; c.nome = idioma() == INGLES ? e.en : idioma() == ESPANHOL ? e.es : e.pt; c.cor = e.cor; c.simbolo = e.simbolo;
        lerLuzes([](const std::wstring&) { return std::wstring{}; }, c.luzes);
        c.luzes.paletaDoModo[e.modo] = e.paleta;
        escolherModo(c.luzes, e.modo);
        if (i == 1) { c.luzes.visual.wasd = 1; for (int k : { 0, 28, 42, 55 }) c.luzes.teclas[k].efeito = FIXA; }
        c.teclas.ligado = i != 5;
        for (int k = 0; k < e.prontas; k++) aplicarPronta(prontas()[k], c.teclas.perfis[0]);
        for (int k = 0; k < e.macros; k++) c.teclas.macros.push_back({ k + 1, L"Macro " + std::to_wstring(k + 1), {} });
        c.luzes.perfil = c.teclas.dono = c.id;
        l.push_back(c);
    }
    p.conjuntos_.atual = 0;
    p.conjuntos_.proximo = quantos + 1;
    Ajustes a = p.motor_.ajustes();
    passarLuzes(l[0].luzes, a);
    passarTeclas(l[0].teclas, p.mapa_);
    p.motor_.mudar(a);
    lembrarNomes(p.conjuntos_);
}

int conferirPerfis(const wchar_t* relatorio) {
    FILE* arq = nullptr;
    if (_wfopen_s(&arq, relatorio, L"w") || !arq) return 1;
    usarIdioma(PORTUGUES);
    int falhas = 0, feitos = 0;
    const auto certo = [&](const char* nome, bool ok) { feitos++; if (!ok) { falhas++; std::fprintf(arq, "FALHA %s\n", nome); } };

    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    pastaDeTeste = std::wstring(temp) + L"teclume-conferencia-" + std::to_wstring(GetCurrentProcessId());
    CreateDirectoryW(pastaDeTeste.c_str(), nullptr);
    const auto limpar = [] { for (const wchar_t* f : { L"luzes.ini", L"teclas.txt", L"perfis.txt", L"luzes.ini.novo", L"teclas.txt.novo", L"perfis.txt.novo" }) DeleteFileW(arquivoAoLado(f).c_str()); };

    struct Aberto {  // o programa inteiro, sem janela, sem teclado e sem gancho
        Motor motor{ lerAjustes(), false };
        Gancho gancho{ false, nullptr, nullptr };
        Paginas p{ motor, gancho, true };
        Aberto() { p.iniciar(); }
    };
    const auto luzesIguais = [](const Ajustes& a, const Ajustes& b) { return escreverLuzes(a) == escreverLuzes(b) && a.regras == b.regras; };
    const auto teclasIguais = [](const Mapeamento& a, const Mapeamento& b) { return a.ligado == b.ligado && a.perfis == b.perfis && a.macros == b.macros; };

    std::mt19937 dado(5);
    const auto sorte = [&](int de, int ate) { return std::uniform_int_distribution<int>(de, ate)(dado); };
    const auto qualquerLuz = [&](Ajustes& a) {
        a.ligado = sorte(0, 4) != 0; a.brilho = sorte(5, 100); a.caps = sorte(0, 1); a.barraVolume = sorte(0, 1);
        a.visual = { sorte(0, N_MODOS - 1), sorte(0, coresDoAlbum()), sorte(0, 100), sorte(0, 3), sorte(0, 2), sorte(0, 2), sorte(0, 1), sorte(0, 4), sorte(0, 2), sorte(0, 1), { sorte(0, 0xFFFFFF), sorte(0, 0xFFFFFF), 7 } };
        a.silencio = { sorte(0, 1) != 0, sorte(0, 2), sorte(1, 60), a.visual };
        a.silencio.visual.modo = sorte(0, N_MODOS - 1); a.silencio.visual.paleta = sorte(0, coresDoAlbum()); a.silencio.visual.minhas[1] = sorte(0, 0xFFFFFF);
        for (uint32_t& c : a.desenho) c = static_cast<uint32_t>(sorte(0, 0xFFFFFF));
        for (int& q : a.paletaDoModo) q = sorte(0, coresDoAlbum());
        for (PorTecla& t : a.teclas) t = sorte(0, 2) ? PorTecla{} : PorTecla{ sorte(0, DE_MODO + N_MODOS - 1), sorte(0, 0xFFFFFF), sorte(-1, 4), sorte(0, 3), sorte(0, 0xFFFFFF) };
        a.regras.clear();
        for (int i = sorte(0, 6); i-- > 0;) { a.regras.push_back({ L"ação " + std::to_wstring(i) + L".exe", a.visual }); a.regras.back().visual.modo = i; }
    };
    const auto quaisquerTeclas = [&](Mapeamento& m) {
        m.ligado = sorte(0, 1); m.perfis.assign(1, {}); m.macros.clear();
        for (int i = sorte(0, 3); i-- > 0;) { m.perfis.emplace_back(); m.perfis.back().programa = L"jogo" + std::to_wstring(i) + L".exe"; m.perfis.back().pausado = sorte(0, 1); }
        for (Perfil& p : m.perfis) for (int i = 0; i < 30; i++) {
            Acao& a = p.camadas[sorte(0, 3)][sorte(0, 60)][sorte(0, 2)];
            switch (sorte(0, 4)) {
            case 0: a = { acao::TECLA, 0x1E, sorte(0, 15), sorte(0, 1) != 0 }; break;
            case 1: a = { acao::TEXTO, 0, 0, false, L"linha|um\\dois\nçã 😀" }; break;
            case 2: a = { acao::PERFIL, sorte(0, 9) }; break;
            case 3: a = { acao::MACRO, sorte(1, 3) }; break;
            default: a = { acao::NADA };
            }
        }
        for (int i = sorte(0, 4); i-- > 0;) m.macros.push_back({ i + 1, L"Macro | " + std::to_wstring(i), { { acao::DESCE, 30 }, { acao::ESPERA, sorte(1, 900) }, { acao::SOBE, 30 } }, sorte(0, 3), sorte(1, 20), sorte(0, 1) != 0 });
    };
    const auto mexer = [&](Aberto& x) {
        Ajustes a = x.motor.ajustes();
        qualquerLuz(a);
        x.motor.mudar(a);
        quaisquerTeclas(x.p.mapa_);
        x.p.semMudar_ = x.p.semMudarMapa_ = 0;
    };

    {   // o que se escreve é o que se lê, e arquivo de antes disto começa desligado
        Ajustes a, b;
        for (int i = 0; i < 200; i++) {
            qualquerLuz(a);
            const auto escrito = escreverLuzes(a);
            lerLuzes([&](const std::wstring& k) { for (const auto& [c, v] : escrito) if (c == k) return v; return std::wstring{}; }, b);
            if (!(a.silencio == b.silencio)) { certo("efeito sem som: ida e volta", false); break; }
        }
        lerLuzes([](const std::wstring&) { return std::wstring{}; }, b);
        certo("arquivo antigo: sem som desligado", b.silencio == Silencio{} && !b.silencio.ligado);
        a.visual.reacao = ANEL; a.visual.wasd = 1; a.silencio.visual.reacao = SEM_REACAO;
        certo("sem som: reacoes e WASD de sempre", visualSemSom(a).reacao == ANEL && visualSemSom(a).wasd == 1 && visualSemSom(a).modo == a.silencio.visual.modo);
    }

    // Primeira vez, sem arquivo nenhum
    limpar();
    { Aberto x; certo("do zero: um perfil", x.p.conjuntos().lista.size() == 1 && x.p.perfilEmUso().nome == L"Principal"); certo("do zero: nenhum arquivo criado so por abrir", GetFileAttributesW(arquivoAoLado(L"perfis.txt").c_str()) == INVALID_FILE_ATTRIBUTES); }

    // Quem vem da versão 1.1: os dois arquivos existem, sem a marca de perfil
    Ajustes antigoA;
    Mapeamento antigoM;
    qualquerLuz(antigoA); quaisquerTeclas(antigoM);
    antigoA.idioma = ESPANHOL; antigoA.saidaSom = L"{caixa}"; antigoA.microfone = L"{mic}"; antigoA.modelo = E_K500; antigoA.dormir = 30; antigoA.fluidez = 60; antigoA.viuAvisoJogos = true;
    antigoM.prazo = 333; antigoM.cola = false; antigoM.colaTamanho = 2;
    salvarAjustes(antigoA);
    guardarMapa(antigoM);
    WritePrivateProfileStringW(L"luzes", L"perfil", nullptr, arquivoAoLado(L"luzes.ini").c_str());
    { std::string t = lerArquivo(arquivoAoLado(L"teclas.txt")); const size_t d = t.find("dono|"); t.erase(d, t.find('\n', d) - d + 1); trocarArquivo(arquivoAoLado(L"teclas.txt"), t); }
    {
        Aberto x;
        certo("da 1.1: luzes mantidas", luzesIguais(x.motor.ajustes(), antigoA));
        certo("da 1.1: teclas mantidas", teclasIguais(x.p.mapa(), antigoM));
        certo("da 1.1: um perfil", x.p.conjuntos().lista.size() == 1);
        x.p.criarPerfil(true);
        certo("copia: igual ao que estava em uso", x.p.conjuntos().lista.size() == 2 && x.p.conjuntos().atual == 1 && luzesIguais(x.motor.ajustes(), antigoA) && teclasIguais(x.p.mapa(), antigoM));
        mexer(x);
        const Ajustes b = x.motor.ajustes(); const Mapeamento bm = x.p.mapa();
        x.p.usarPerfil(1);
        certo("voltar: o primeiro nao mudou", luzesIguais(x.motor.ajustes(), antigoA) && teclasIguais(x.p.mapa(), antigoM));
        x.p.usarPerfil(2);
        certo("e o segundo guardou o que mudou", luzesIguais(x.motor.ajustes(), b) && teclasIguais(x.p.mapa(), bm));
        const Ajustes g = x.motor.ajustes(); const Mapeamento& gm = x.p.mapa();
        certo("os ajustes gerais valem para todos", g.idioma == ESPANHOL && g.saidaSom == L"{caixa}" && g.microfone == L"{mic}" && g.modelo == E_K500 && g.dormir == 30 && g.fluidez == 60 && g.viuAvisoJogos && gm.prazo == 333 && !gm.cola && gm.colaTamanho == 2);
        x.p.criarPerfil(false);
        const Ajustes z = x.motor.ajustes();
        certo("do zero: luzes de fabrica e teclas normais", z.visual == Visual{} && z.ligado && z.regras.empty() && !x.p.temTrocas() && x.p.mapa().macros.empty() && z.saidaSom == L"{caixa}");
    }

    // Centenas de trocas e mudanças ao acaso, fechando e abrindo de vez em quando: cada perfil tem de ser sempre o que foi deixado nele
    limpar();
    {
        std::map<int, std::pair<Ajustes, Mapeamento>> certos;
        auto x = std::make_unique<Aberto>();
        const auto anotar = [&] { certos[x->p.perfilEmUso().id] = { x->motor.ajustes(), x->p.mapa() }; };
        const auto confere = [&] { const auto& c = certos[x->p.perfilEmUso().id]; return luzesIguais(x->motor.ajustes(), c.first) && teclasIguais(x->p.mapa(), c.second); };
        anotar();
        int erradas = 0, criados = 0, apagados = 0;
        std::set<int> usados{ 1 };
        bool repetiu = false;
        for (int i = 0; i < 600; i++) {
            const auto& l = x->p.conjuntos().lista;
            const int o = sorte(0, 19);
            if (o < 6) { mexer(*x); anotar(); }
            else if (o < 13) { x->p.usarPerfil(sorte(0, 3) ? l[sorte(0, static_cast<int>(l.size()) - 1)].id : 0); erradas += !confere(); }
            else if (o < 15 && l.size() < MAX_CONJUNTOS) { x->p.criarPerfil(sorte(0, 1)); anotar(); criados++; repetiu |= !usados.insert(x->p.perfilEmUso().id).second; }
            else if (o == 15 && l.size() > 1) { const int id = l[sorte(0, static_cast<int>(l.size()) - 1)].id; x->p.apagarPerfil(id); certos.erase(id); apagados++; erradas += !confere(); }
            else if (o == 16) { x->p.conjuntos_.lista[x->p.conjuntos_.atual].nome = L"a|b\\" + std::to_wstring(i) + L" 😀"; x->p.semMudarPerfis_ = 0; }
            else if (o == 17) { x->p.guardarJa(); const int id = x->p.perfilEmUso().id; const std::wstring n = x->p.perfilEmUso().nome; const size_t q = l.size(); x.reset(); x = std::make_unique<Aberto>(); erradas += x->p.perfilEmUso().id != id || x->p.perfilEmUso().nome != n || x->p.conjuntos().lista.size() != q || !confere(); }
        }
        x->p.guardarJa();
        x = std::make_unique<Aberto>();
        for (const Conjunto& c : std::vector<Conjunto>(x->p.conjuntos().lista)) { x->p.usarPerfil(c.id); erradas += !confere(); }
        certo("sorteio: cada perfil igual ao que foi deixado nele", erradas == 0);
        certo("sorteio: criou e apagou bastante", criados > 25 && apagados > 12);
        certo("sorteio: nenhum numero repetido", !repetiu);
        for (int i = 0; i < 12; i++) x->p.apagarPerfil(x->p.perfilEmUso().id);
        certo("o ultimo perfil nao se apaga", x->p.conjuntos().lista.size() == 1);
        for (int i = 0; i < 12; i++) x->p.criarPerfil(true);
        certo("para no limite", x->p.conjuntos().lista.size() == MAX_CONJUNTOS);
        double pior = 0, soma = 0;  // a troca acontece na mesma linha que desenha a janela: tem de ser curta
        for (int i = 0; i < 40; i++) {
            const auto t = std::chrono::steady_clock::now();
            x->p.usarPerfil(0);
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
            pior = std::max(pior, ms); soma += ms;
        }
        std::fprintf(arq, "trocar de perfil, com %d guardados: %.1f ms em media, %.1f ms na pior\n", MAX_CONJUNTOS, soma / 40, pior);
    }

    // Queda de luz no meio da troca de A para B, em cada ponto possível
    limpar();
    {
        std::string arquivos[2][3];
        Ajustes a, b;
        Mapeamento am, bm;
        const wchar_t* NOMES[] = { L"perfis.txt", L"teclas.txt", L"luzes.ini" };
        const auto fotografar = [&](int q) { for (int i = 0; i < 3; i++) arquivos[q][i] = lerArquivo(arquivoAoLado(NOMES[i])); };
        {
            Aberto x;
            mexer(x); x.p.guardarJa(); x.p.criarPerfil(false); mexer(x); x.p.guardarJa();
            b = x.motor.ajustes(); bm = x.p.mapa();
            x.p.usarPerfil(1); a = x.motor.ajustes(); am = x.p.mapa(); fotografar(0);
            x.p.usarPerfil(2); fotografar(1);
        }
        for (int ate = 0; ate <= 3; ate++) for (int qual = 0; qual < 2; qual++) {  // a ordem entre luzes e teclas não pode importar
            const int ordem[2][3] = { { 0, 1, 2 }, { 0, 2, 1 } };
            for (int i = 0; i < 3; i++) trocarArquivo(arquivoAoLado(NOMES[ordem[qual][i]]), arquivos[i < ate][ordem[qual][i]]);
            Aberto x;
            const bool noB = ate > 0;
            certo("queda de luz: abre inteiro no perfil certo", x.p.perfilEmUso().id == (noB ? 2 : 1) && luzesIguais(x.motor.ajustes(), noB ? b : a) && teclasIguais(x.p.mapa(), noB ? bm : am));
            x.p.usarPerfil(noB ? 1 : 2);
            certo("queda de luz: o outro tambem esta inteiro", luzesIguais(x.motor.ajustes(), noB ? a : b) && teclasIguais(x.p.mapa(), noB ? am : bm));
        }
    }

    // Pasta em que não dá para gravar: a troca não acontece e nada se perde
    limpar();
    {
        Aberto x;
        mexer(x); x.p.criarPerfil(true); mexer(x); x.p.guardarJa();
        const Ajustes antes = x.motor.ajustes();
        const std::wstring f = arquivoAoLado(L"perfis.txt.novo");
        CreateDirectoryW(f.c_str(), nullptr);
        certo("sem poder gravar: nao troca", !x.p.usarPerfil(1) && x.p.perfilEmUso().id == 2 && x.p.naoGravou_ && luzesIguais(x.motor.ajustes(), antes));
        const size_t n = x.p.conjuntos().lista.size();
        x.p.criarPerfil(false);
        certo("sem poder gravar: nao cria", x.p.conjuntos().lista.size() == n);
        RemoveDirectoryW(f.c_str());
        certo("voltou a gravar: troca", x.p.usarPerfil(1) && !x.p.naoGravou_);
    }

    // Arquivo estragado
    for (const char* ruim : { "", "lixo", "perfis|9|1\n", "conjunto|", "perfis|2|3\nconjunto|1|a|99|-4\nluz|visual|x,,9999999\nluz|teclas|1\nregra|semvisual\ntecla|9|999|9|1\nconjunto|2|b" }) {
        limpar();
        antigoA.perfil = 0; antigoM.dono = 0;
        salvarAjustes(antigoA); guardarMapa(antigoM);
        trocarArquivo(arquivoAoLado(L"perfis.txt"), ruim);
        Aberto x;
        certo("arquivo estragado: abre com o que estava em uso", !x.p.conjuntos().lista.empty() && luzesIguais(x.motor.ajustes(), antigoA) && teclasIguais(x.p.mapa(), antigoM));
        x.p.usarPerfil(0);
        x.p.guardarJa();
    }
    limpar();
    RemoveDirectoryW(pastaDeTeste.c_str());
    certo("a pasta do teste foi apagada", GetFileAttributesW(pastaDeTeste.c_str()) == INVALID_FILE_ATTRIBUTES);
    pastaDeTeste.clear();

    // O aviso na tela e a onda de cor no teclado
    {
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        Cola cola;
        certo("aviso: janela criada", cola.criar(GetModuleHandleW(nullptr)));
        const auto andar = [](int ms) { MSG w; for (const ULONGLONG fim = GetTickCount64() + ms; GetTickCount64() < fim; Sleep(2)) while (PeekMessageW(&w, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&w); };
        Conjunto c;
        c.nome = L"Teste";
        cola.perfil(c, 0);
        andar(300); certo("aviso: apareceu", cola.visivel());
        RECT r{};
        GetWindowRect(cola.janela(), &r);
        c.nome = L"Um nome bem mais comprido";
        cola.perfil(c, 0);
        andar(300);
        RECT q{};
        GetWindowRect(cola.janela(), &q);
        certo("aviso: muda com o novo perfil", q.right - q.left > r.right - r.left);
        certo("aviso: nao vai para a frente", GetForegroundWindow() != cola.janela());
        andar(1700); certo("aviso: sumiu", !cola.visivel());
        Mapeamento m;
        aplicarPronta(prontas()[0], m.perfis[0]);
        m.cola = true;
        cola.perfil(c, 0); cola.camada(m, 0, 1, false);
        andar(1900); GetWindowRect(cola.janela(), &q);
        certo("aviso: depois dele vem a cola da combinacao", cola.visivel() && q.bottom - q.top > 2 * (r.bottom - r.top));
        cola.camada(m, 0, 0, false); andar(250); certo("aviso: tudo sumiu", !cola.visivel());

        Ajustes a;
        a.visual.modo = DESENHO;  // tudo apagado, para a onda aparecer sozinha
        a.caps = a.barraVolume = false;
        Motor motor(a, false);
        motor.comecar();
        Sleep(900);
        const auto claro = [&] { float v = 0; for (const Luz& l : motor.retrato().luzes) v = std::max(v, l.maior()); return v; };
        const float antes = claro();
        motor.onda(0xFF0000);
        float maior = 0;
        for (int i = 0; i < 40; i++) { Sleep(15); maior = std::max(maior, claro()); }
        Sleep(600);
        certo("onda: passa pelo teclado e some", antes < .02f && maior > .4f && claro() < .02f);
        motor.parar();
    }
    std::fprintf(arq, "total: %d conferencias, %d falhas\n", feitos, falhas);
    std::fclose(arq);
    return falhas;
}
