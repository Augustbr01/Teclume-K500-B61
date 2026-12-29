// Passa por todas as situações da janela em cada idioma e compara com o português: texto sem tradução, cortado ou fora do lugar.
#include "conferir.h"
#include "nucleo/idioma.h"
#include "tela/cola.h"
#include "tela/paginas.h"
#include <wincodec.h>
#include <cstdio>
#include <functional>
#include <set>

namespace {
std::string estreito(const std::wstring& w) {
    std::string s(w.empty() ? 0 : WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr), 0);
    if (!s.empty()) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), s.data(), static_cast<int>(s.size()), nullptr, nullptr);
    return s;
}
size_t vezes(const std::wstring& s, const wchar_t* o) { size_t n = 0; for (size_t p = 0; (p = s.find(o, p)) != std::wstring::npos; p++) n++; return n; }
bool cortado(const Pincel::Medido& m) { return m.quebrar ? m.h > m.c.h + 1 || m.w > m.c.w + 1 : m.w > m.c.w + .5f; }
// Onde as letras ficam de verdade dentro da caixa.
Caixa letras(const Pincel::Medido& m) {
    const float w = std::min(m.w, m.c.w), h = std::min(m.h, m.c.h);
    return { m.c.x + (m.lado == Lado::Meio ? (m.c.w - w) / 2 : m.lado == Lado::Direita ? m.c.w - w : 0), m.quebrar ? m.c.y : m.c.y + (m.c.h - h) / 2, w, h };
}
// Pares de textos que ficam um em cima do outro.
std::set<std::pair<size_t, size_t>> encontros(const std::vector<Pincel::Medido>& v) {
    std::set<std::pair<size_t, size_t>> r;
    for (size_t i = 0; i < v.size(); i++)
        for (size_t k = i + 1; k < v.size(); k++) {
            const Caixa a = letras(v[i]), b = letras(v[k]);
            if (std::min(a.x + a.w, b.x + b.w) - std::max(a.x, b.x) > 1 && std::min(a.y + a.h, b.y + b.h) - std::max(a.y, b.y) > 4) r.insert({ i, k });
        }
    return r;
}
struct Situacao { std::string nome; std::function<void(Paginas&, Ajustes&)> por; };
}

int conferirIdiomas(const wchar_t* relatorio, int tamanho) {
    using Microsoft::WRL::ComPtr;
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    FILE* arq = nullptr;
    if (_wfopen_s(&arq, relatorio, L"wb") || !arq) return 1;
    int erros = 0;
    const auto erro = [&](const std::string& s) { std::fprintf(arq, "ERRO %s\n", s.c_str()); erros++; };

    // A tabela
    std::set<std::wstring> chaves;
    for (const Frase& f : frases()) {
        if (!chaves.insert(f.pt).second) erro("repetida: " + estreito(f.pt));
        for (const wchar_t* t : { f.en, f.es }) if (vezes(t, L"{}") != vezes(f.pt, L"{}")) erro("falta o {}: " + estreito(f.pt));
    }
    for (int i : { INGLES, ESPANHOL }) {
        usarIdioma(i);
        for (const Frase& f : frases()) if (const std::wstring t = i == INGLES ? f.en : f.es; tr(t) != t) erro("traduzida duas vezes: " + estreito(f.pt) + " -> " + estreito(t) + " -> " + estreito(tr(t)));
    }
    std::fprintf(arq, "%zu frases na tabela\n", frases().size());

    // As situações
    std::vector<Situacao> cenas;
    const auto mais = [&](const std::string& n, std::function<void(Paginas&, Ajustes&)> f) { cenas.push_back({ n, std::move(f) }); };
    for (int m = 0; m < N_MODOS; m++) mais("efeitos " + std::to_string(m), [m](Paginas& p, Ajustes& a) { p.pagina = Paginas::EFEITOS; escolherModo(a, m); });
    for (int i = 0; i < static_cast<int>(paletas().size()); i++) mais("cores " + std::to_string(i), [i](Paginas& p, Ajustes& a) { p.pagina = Paginas::EFEITOS; a.visual.modo = ONDA; a.visual.paleta = i; a.visual.velocidade = std::min(100, i * 12); });
    for (int m = 0; m < N_MODOS; m++) mais("sem som " + std::to_string(m), [m](Paginas& p, Ajustes& a) { p.pagina = Paginas::EFEITOS; p.semSom_ = true; escolherModo(a, m, true); a.silencio.espera = m % 2 ? 5 : 60; });
    mais("sem som, desligado", [](Paginas& p, Ajustes&) { p.pagina = Paginas::EFEITOS; p.semSom_ = true; });
    mais("sem som, desligado, nome comprido", [](Paginas& p, Ajustes& a) { p.pagina = Paginas::EFEITOS; p.semSom_ = true; a.silencio.visual.modo = VARREDURA; a.ligado = false; });
    mais("com som, ligado", [](Paginas& p, Ajustes& a) { p.pagina = Paginas::EFEITOS; escolherModo(a, RESPIRAR, true); });
    for (int o = 0; o < 3; o++) mais("janelinha 9/" + std::to_string(o), [o](Paginas& p, Ajustes& a) { p.pagina = Paginas::EFEITOS; p.semSom_ = true; escolherModo(a, RESPIRAR, true); a.silencio.onde = o; a.silencio.espera = 15; p.janelinha_ = 9; });
    mais("luzes desligadas", [](Paginas& p, Ajustes& a) { p.pagina = Paginas::EFEITOS; a.ligado = false; });
    for (int r : { 0, 1 }) mais("reacoes " + std::to_string(r), [r](Paginas& p, Ajustes& a) { p.pagina = Paginas::REACOES; a.visual.reacao = r; });
    for (int n : { 0, 1, 5 }) mais("cada tecla " + std::to_string(n), [n](Paginas& p, Ajustes& a) { p.pagina = Paginas::POR_TECLA; for (int i = 0; i < n; i++) p.escolhidas_[i + 16] = true; for (int i = 0; i < std::max(1, n); i++) a.teclas[i].efeito = FIXA; });
    mais("cada tecla, varias mudadas", [](Paginas& p, Ajustes& a) { p.pagina = Paginas::POR_TECLA; for (int i = 0; i < 4; i++) a.teclas[i].efeito = FIXA; });
    const auto tecla = [&](const std::string& n, int camada, int k, int gesto, std::function<void(Paginas&)> f = {}) {
        mais(n, [=](Paginas& p, Ajustes&) { p.pagina = Paginas::MUDAR; p.camadaVista_ = camada; p.teclaVista_ = k; p.gesto_ = gesto; if (f) f(p); });
    };
    for (int c = 0; c < 4; c++) tecla("combinacao " + std::to_string(c), c, -1, 0);
    tecla("com desfazer", 0, -1, 0, [](Paginas& p) { p.desfazer_.push_back(p.mapa_); p.mapa_.perfis[0].camadas[3] = {}; p.mapa_.perfis[0].camadas[0][57] = {}; });
    tecla("desligadas e com desfazer", 0, -1, 0, [](Paginas& p) { p.desfazer_.push_back(p.mapa_); p.mapa_.ligado = false; });
    tecla("combinacao sem tecla", 3, -1, 0, [](Paginas& p) { p.mapa_.perfis[0].camadas[3][20][0] = { acao::NADA }; p.mapa_.perfis[0].camadas[0][57] = {}; });
    mais("musica, tudo desligado", [](Paginas& p, Ajustes& a) { p.pagina = Paginas::EFEITOS; a.ligado = false; escolherModo(a, MUSICA); });
    mais("desenho com desfazer", [](Paginas& p, Ajustes& a) { p.pagina = Paginas::EFEITOS; escolherModo(a, DESENHO); p.desenhoAntes_ = a.desenho; });
    tecla("fn", 0, 58, 0);
    tecla("trocas desligadas", 0, -1, 0, [](Paginas& p) { p.mapa_.ligado = false; });
    tecla("escolhendo", 0, -1, 0, [](Paginas& p) { p.escolhendo_ = 3; });
    tecla("escolhendo, com aviso", 0, -1, 0, [](Paginas& p) { p.escolhendo_ = 3; p.aviso_ = trf(L"{} já faz algo quando você segura. Escolha outra.", nomeTecla(28, true)); });
    tecla("escolhendo fn", 0, -1, 0, [](Paginas& p) { p.escolhendo_ = 3; p.aviso_ = L"A tecla Fn não chega ao Windows. Escolha outra."; });
    tecla("colocando macro", 0, -1, 0, [](Paginas& p) { p.colocando_ = 1; });
    tecla("caps", 0, 28, 1);
    for (int g = 0; g < 3; g++) tecla("cartoes " + std::to_string(g), g ? 1 : 0, 33, g, [](Paginas& p) { p.funcao_ = 9; });
    for (int grupo : { 0, 1, 3, 4 }) for (int f : { 0, 1 }) tecla("teclas " + std::to_string(grupo) + "/" + std::to_string(f), 0, 33, 0, [=](Paginas& p) { p.funcao_ = f; p.grupo_ = grupo; p.rascunho_ = { acao::TECLA, 0x2E, f ? acao::CTRL : 0 }; });
    for (int aba = 0; aba < 3; aba++) for (int cod : { 0, 3, 4 }) tecla("som " + std::to_string(aba) + "/" + std::to_string(cod), 0, 33, 0, [=](Paginas& p) { p.funcao_ = 2; p.aba_ = aba; p.rascunho_ = { aba ? acao::SOM : acao::TECLA, cod, 0, false, aba == 1 ? L"Spotify.exe" : L"" }; });
    for (int f : { 3, 4, 5, 6, 7, 8 }) tecla("funcao " + std::to_string(f), 0, 33, 0, [=](Paginas& p) { p.funcao_ = f; });
    tecla("sem macros", 0, 33, 0, [](Paginas& p) { p.funcao_ = 5; p.mapa_.macros.clear(); });
    for (int i = 0; i < acao::N_BOTOES; i++) tecla("mouse " + std::to_string(i), 2, 40 + i % 3, 0, [=](Paginas& p) { p.mapa_.perfis[0].camadas[2][40 + i % 3][0] = { acao::MOUSE, i }; });
    for (int i = 0; i < acao::N_LUZES; i++) tecla("comando de luz " + std::to_string(i), 2, 40, 0, [=](Paginas& p) { p.mapa_.perfis[0].camadas[2][40][0] = { acao::LUZES, i }; });
    for (int i = 0; i < 5; i++) tecla("comando de som " + std::to_string(i), 2, 40, 0, [=](Paginas& p) { p.mapa_.perfis[0].camadas[2][40][0] = { acao::SOM, i, 0, false, i == 1 ? PROGRAMA_NA_FRENTE : L"Spotify.exe" }; });
    for (const Alvo& t : alvos()) if (t.grupo == 2) tecla("midia " + std::to_string(t.codigo), 2, 40, 0, [c = t.codigo](Paginas& p) { p.mapa_.perfis[0].camadas[2][40][0] = { acao::TECLA, c }; });
    for (int i = 16; i < 20; i++) tecla("tecla da combinacao " + std::to_string(i), 2, i, 0);
    for (int i = 0; i < static_cast<int>(prontas().size()); i++) mais("modelo " + std::to_string(i), [i](Paginas& p, Ajustes&) { p.pagina = Paginas::PRONTOS; p.modelo_ = i; if (i % 2) p.mapa_.perfis[0] = {}; });
    mais("sem macros", [](Paginas& p, Ajustes&) { p.pagina = Paginas::MACROS; p.mapa_.macros.clear(); });
    for (int i = -1; i < 4; i++) mais("macro " + std::to_string(i), [i](Paginas& p, Ajustes&) { p.pagina = Paginas::MACROS; p.passo_ = i; p.mapa_.macros[0].modo = (i + 1) % 4; });
    mais("macro vazia", [](Paginas& p, Ajustes&) { p.pagina = Paginas::MACROS; p.macro_ = 1; });
    mais("gravando", [](Paginas& p, Ajustes&) { p.pagina = Paginas::MACROS; p.macro_ = 1; p.gancho_.gravar(true); });
    mais("por programa", [](Paginas& p, Ajustes&) { p.pagina = Paginas::PROGRAMAS; });
    mais("por programa, muitos", [](Paginas& p, Ajustes& a) { p.pagina = Paginas::PROGRAMAS; for (int i = 0; i < 6; i++) a.regras.push_back({ L"p" + std::to_wstring(i) + L".exe", a.visual }); for (int i = 0; i < 5; i++) { p.mapa_.perfis.push_back({}); p.mapa_.perfis.back().programa = L"q" + std::to_wstring(i) + L".exe"; } });
    mais("por programa, vazia", [](Paginas& p, Ajustes& a) { p.pagina = Paginas::PROGRAMAS; a.regras.clear(); p.mapa_.perfis.resize(1); });
    mais("ajustes", [](Paginas& p, Ajustes& a) { p.pagina = Paginas::AJUSTES; a.noite = true; p.mapa_.cola = true; });
    for (int j = 1; j <= 5; j++) for (int m = 0; m < 3; m++) mais("janelinha " + std::to_string(j) + "/" + std::to_string(m), [=](Paginas& p, Ajustes& a) { p.pagina = Paginas::AJUSTES; p.janelinha_ = j; a.modelo = m; if (j == 1 && m) a.saidaSom = L"?"; if (j == 3 && m) a.microfone = L"?"; if (j == 2 && m) { p.mapa_.perfis[1].pausado = m == 2; } });
    for (int n : { 1, 3, 8 }) mais("perfis " + std::to_string(n), [n](Paginas& p, Ajustes& a) { p.pagina = Paginas::PERFIS; porExemplos(p, n); a = p.motor_.ajustes(); });
    mais("perfis, o do meio", [](Paginas& p, Ajustes& a) { p.pagina = Paginas::PERFIS; porExemplos(p, 8); p.usarPerfil(8); a = p.motor_.ajustes(); });
    mais("perfis, tudo desligado", [](Paginas& p, Ajustes& a) { p.pagina = Paginas::PERFIS; a.ligado = false; p.mapa_.ligado = false; p.mapa_.perfis[0].camadas[0][5][0] = { acao::NADA }; p.conjuntos_.lista[0].nome.clear(); });
    mais("perfis, sem gravar", [](Paginas& p, Ajustes& a) { p.pagina = Paginas::PERFIS; porExemplos(p, 2); a = p.motor_.ajustes(); p.naoGravou_ = true; });
    for (int j = 6; j <= 8; j++) for (int n : { 3, 8 }) mais("janelinha " + std::to_string(j) + "/" + std::to_string(n), [=](Paginas& p, Ajustes& a) { p.pagina = Paginas::EFEITOS; porExemplos(p, n); if (n == 8) p.usarPerfil(8); a = p.motor_.ajustes(); p.janelinha_ = j; });
    for (int q : { 0, 1, 8, 99 }) tecla("funcao de perfil " + std::to_string(q), 0, 33, 0, [=](Paginas& p) { p.conjuntos_.lista.clear(); const Mapeamento m = p.mapa_; porExemplos(p, 8); p.mapa_ = m; p.mapa_.perfis[0].camadas[0][33][0] = { acao::PERFIL, q }; });
    for (int q : { Paginas::MUDAR, Paginas::PRONTOS, Paginas::MACROS }) mais("janelinha 10/" + std::to_string(q), [q](Paginas& p, Ajustes& a) { p.pagina = q; a.viuAvisoJogos = false; p.janelinha_ = Paginas::JOGOS; });
    mais("onde vale, so um", [](Paginas& p, Ajustes& a) { p.pagina = Paginas::AJUSTES; p.janelinha_ = 2; a.regras.clear(); p.mapa_.perfis.resize(1); });

    Ajustes base;
    base.regras = { { L"jogo.exe", base.visual } };
    base.viuAvisoJogos = true;
    Mapeamento mapa;
    mapa.ligado = true;
    mapa.perfis.resize(2);
    mapa.perfis[1].programa = L"navegador.exe";
    aplicarPronta(prontas()[0], mapa.perfis[0]);
    escolherChamada(mapa.perfis[0], 2, 59);
    escolherChamada(mapa.perfis[0], 3, 57, true);
    auto& c2 = mapa.perfis[0].camadas[2];
    c2[16] = { Acao{ acao::ABRIR, 0, 0, false, L"https://google.com" }, Acao{ acao::TEXTO, 0, 0, false, L"Bom dia, tudo bem?" }, Acao{ acao::MACRO, 1 } };
    c2[17] = { Acao{ acao::SOM, acao::PROG_MAIS, 0, false, L"Spotify.exe" }, Acao{ acao::SOM, acao::MIC_ALTERNA }, Acao{ acao::NADA } };
    c2[18] = { Acao{ acao::SOM, acao::PROG_MUDO, 0, false, PROGRAMA_NA_FRENTE }, Acao{ acao::SOM, acao::MIC_FALAR }, Acao{ acao::SOM, acao::PROG_MENOS, 0, false, L"Spotify.exe" } };
    c2[19] = { Acao{ acao::LUZES, 0 }, Acao{ acao::CAMADA, 3 }, Acao{ acao::MOUSE, 2 } };
    mapa.macros = { { 1, L"Fogo", { { acao::ESPERA, 100 }, { acao::CLIQUE, 1 }, { acao::CLIQUE, 2 }, { acao::DESCE, 0x39 }, { acao::CLIQUE, 0 } } }, { 2, L"Macro 2", {} } };

    // Tudo o que cada situação escreve, na ordem em que escreve: a mesma nos três idiomas.
    ComPtr<IWICImagingFactory> wic;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));
    if (!wic) return 1;
    std::set<std::wstring> vistas;
    std::set<std::string> iguais, cortes[N_IDIOMAS];
    const auto escritos = [&](const Situacao& c, int qual, UINT L, UINT A) {
        usarIdioma(qual);
        Ajustes a = base;
        Motor m(a, false);
        Gancho g(false, nullptr, nullptr);
        Paginas p(m, g, false);
        std::vector<Pincel::Medido> v;
        ComPtr<IWICBitmap> b;
        ComPtr<ID2D1RenderTarget> rt;
        if (!p.iniciar()) return v;
        p.mapa_ = mapa;
        c.por(p, a);
        m.mudar(a);
        const int f = p.funcao_, quer = p.janelinha_;
        wic->CreateBitmap(L, A, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnDemand, &b);
        if (!b || FAILED(p.fabrica()->CreateWicBitmapRenderTarget(b.Get(), D2D1::RenderTargetProperties(), &rt))) return v;
        Entrada e;
        e.x = e.y = -100;
        for (int i = 0; i < 2; i++) {
            p.perguntou_ = true; p.janelinha_ = quer;
            if (f >= 0) p.funcao_ = f;
            if (i) Pincel::olho = &v;
            if (i) for (int n = 0; n < 150 && ((p.pagina == Paginas::AJUSTES && p.saidas_.agora().empty()) || (p.querSons_ && !p.sons_.pronto())); n++) Sleep(10);  // as listas de som chegam depois
            rt->BeginDraw();
            p.desenhar(rt.Get(), static_cast<float>(L), static_cast<float>(A), e, .033f);
            rt->EndDraw();
            Pincel::olho = nullptr;
        }
        p.soltar();
        return v;
    };
    for (const auto& [L, A] : { std::pair<UINT, UINT>{ 1184, 821 }, { 1084, 781 } }) {
        if (tamanho && tamanho != static_cast<int>(L)) continue;
        for (const Situacao& c : cenas) {
            const auto pt = escritos(c, PORTUGUES, L, A);
            if (pt.size() < 20) erro("nao desenhou: " + c.nome);
            const std::string onde = " [" + c.nome + ", " + std::to_string(L) + "]";
            const auto normais = encontros(pt);
            for (const auto& t : pt) { vistas.insert(t.pediu); if (cortado(t)) cortes[PORTUGUES].insert(estreito(t.mostrou)); }
            if (c.nome.find("janelinha") && c.nome.find("onde vale")) for (const auto& [x, y] : normais) cortes[PORTUGUES].insert("um sobre o outro: “" + estreito(pt[x].mostrou) + "” e “" + estreito(pt[y].mostrou) + "”" + onde);
            for (int i : { INGLES, ESPANHOL }) {
                const auto v = escritos(c, i, L, A);
                if (v.size() != pt.size()) { erro("quantidade diferente de textos" + onde + " " + std::to_string(pt.size()) + " e " + std::to_string(v.size())); continue; }
                if (c.nome.find("janelinha") && c.nome.find("onde vale")) for (const auto& [x, y] : encontros(v)) if (!normais.count({ x, y })) cortes[i].insert("um sobre o outro: “" + estreito(v[x].mostrou) + "” e “" + estreito(v[y].mostrou) + "”" + onde);
                for (size_t k = 0; k < v.size(); k++) {
                    if (const Caixa t = letras(v[k]); t.x < 0 || t.x + t.w > L || t.y < 0 || t.y + t.h > A) cortes[i].insert("fora da janela: “" + estreito(v[k].mostrou) + "”" + onde);
                    if (v[k].mostrou == pt[k].mostrou && !chaves.count(pt[k].pediu)) iguais.insert(estreito(v[k].mostrou));
                    if (cortado(v[k]) && !cortado(pt[k])) {
                        char n[80];
                        std::snprintf(n, sizeof n, " precisa %.0fx%.0f, tem %.0fx%.0f", v[k].w, v[k].h, v[k].c.w, v[k].c.h);
                        cortes[i].insert("“" + estreito(v[k].mostrou) + "”" + n + "  (" + estreito(pt[k].mostrou) + ")");
                    }
                }
            }
        }
    }

    // O que depende do teclado, da música ou do relógio e não aparece sozinho aqui.
    Pincel p;
    ComPtr<IWICBitmap> b;
    ComPtr<ID2D1RenderTarget> rt;
    wic->CreateBitmap(100, 100, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnDemand, &b);
    if (!p.iniciar() || FAILED(p.fabrica()->CreateWicBitmapRenderTarget(b.Get(), D2D1::RenderTargetProperties(), &rt))) return 1;
    p.usar(rt.Get());
    for (int i : { PORTUGUES, INGLES, ESPANHOL }) {
        usarIdioma(i);
        std::vector<Pincel::Medido> v;
        Pincel::olho = &v;
        rt->BeginDraw();
        for (const wchar_t* t : { L"Teclado conectado", L"Teclado não encontrado", L"Em pausa: feche o programa oficial do teclado", L"Falta confirmar o modelo do teclado", L"Luzes desligadas" })
            p.texto(t, { 0, 0, 165, 36 }, 12, 0, 400, Lado::Esquerda, true);
        for (const wchar_t* t : { L"O teclado ainda não acende: falta confirmar o modelo. Aqui você só vê a prévia." }) p.texto(t, { 0, 0, 816, 20 }, 13.5f, 0, 500);
        for (const wchar_t* t : { L"Mudo agora", L"Aberto agora", L"Não encontrado" }) p.texto(t, { 0, 0, 250, 18 }, 12.5f, 0);
        p.texto(trf(L"Faltam {} min", L"25"), { 0, 0, 340, 20 }, 13, 0);
        p.texto(L"Abra um programa e toque algo nele: ele aparece aqui.", { 0, 0, 460, 22 }, 13, 0);
        p.texto(L"em uso", { 0, 0, 90, 30 }, 12.5f, 0);
        for (const wchar_t* t : { L"Mostrando este", L"Agora: com som", L"Agora: sem som" }) p.texto(t, { 0, 0, 150, 40 }, 13, 0);
        p.texto(trf(L"Troca em {} s", L"60"), { 0, 0, 150, 40 }, 13, 0);
        p.texto(trf(L"Tocando agora: {}", L"Spotify"), { 0, 0, 400, 20 }, 13, 0);
        rt->EndDraw();
        Pincel::olho = nullptr;
        for (const auto& t : v) if (cortado(t)) cortes[i].insert("“" + estreito(t.mostrou) + "” fora das paginas");
    }
    Mapeamento m = mapa;
    for (int i : { PORTUGUES, INGLES, ESPANHOL }) {
        usarIdioma(i);
        std::vector<Pincel::Medido> v;
        Pincel::olho = &v;
        rt->BeginDraw();
        for (const wchar_t* n : { L"Oi", L"Nome bem comprido mesmo!" }) { Conjunto k; k.nome = n; Cola::desenhar(p, Cola::tamanho(p, k), k); }
        for (int t = 0; t < 3; t++) for (int c = 1; c < 4; c++) for (auto como : { Vez::TECLADO, Vez::AVISO }) { m.colaTamanho = t; Cola::desenhar(p, Cola::tamanho(p, m, 0, c, como), m, 0, c, como); }
        rt->EndDraw();
        Pincel::olho = nullptr;
        for (const auto& t : v) { vistas.insert(t.pediu); if (cortado(t)) cortes[i].insert("“" + estreito(t.mostrou) + "” na cola, precisa " + std::to_string(std::lround(t.w)) + ", tem " + std::to_string(std::lround(t.c.w))); }
    }
    p.soltar();

    std::fprintf(arq, "%zu situacoes, em 2 tamanhos e 3 idiomas\n\n--- iguais nos tres idiomas e fora da tabela (so nomes, numeros e teclas podem estar aqui)\n", cenas.size());
    for (const auto& s : iguais) std::fprintf(arq, "%s | ", s.c_str());
    for (int i : { PORTUGUES, INGLES, ESPANHOL }) {
        std::fprintf(arq, "\n\n--- cortados em %s: %zu\n", estreito(nomeIdioma(i)).c_str(), cortes[i].size());
        for (const auto& s : cortes[i]) std::fprintf(arq, "%s\n", s.c_str());
    }
    std::fprintf(arq, "\n--- da tabela, nao escritos direto por nenhuma situacao (vao dentro de outras frases ou dependem do momento)\n");
    for (const Frase& f : frases()) if (!vistas.count(f.pt)) std::fprintf(arq, "%s | ", estreito(f.pt).c_str());
    std::fprintf(arq, "\n\n%d erros\n", erros);
    std::fclose(arq);
    return erros + static_cast<int>(cortes[INGLES].size() + cortes[ESPANHOL].size());
}
