// Perfis: cada um guarda as luzes, as trocas de tecla e as macros. O que está em uso é o que todas as páginas mudam.
#include "tela/paginas.h"
#include "nucleo/idioma.h"
using namespace tema;

namespace {
int trocasDe(const Mapeamento& m) {  // teclas diferentes do normal em "todos os programas"
    int n = 0;
    for (size_t k = 0; k < N_TECLAS; k++) n += std::any_of(m.perfis[0].camadas.begin(), m.perfis[0].camadas.end(), [&](const auto& c) { return configurada(c[k]); });
    return n;
}
std::wstring contar(int n, const wchar_t* um, const wchar_t* varios) { return trf(n == 1 ? um : varios, std::to_wstring(n)); }
std::wstring atalhoDe(int i) { return L"Ctrl + Alt + Shift + " + std::to_wstring(i + 1); }
constexpr float ALTURA_MINI = (BASE - TOPO) / (DIREITA - ESQUERDA);
}

int Paginas::acharPerfil(int id) const {
    for (size_t i = 0; i < conjuntos_.lista.size(); i++) if (conjuntos_.lista[i].id == id) return static_cast<int>(i);
    return -1;
}
// O que está em uso muda o tempo todo em luzes.ini e teclas.txt; aqui a cópia dele na lista é posta em dia.
void Paginas::recolherPerfil() {
    Conjunto& x = conjuntos_.lista[conjuntos_.atual];
    passarLuzes(motor_.ajustes(), x.luzes);
    passarTeclas(mapa_, x.teclas);
    x.luzes.perfil = x.teclas.dono = x.id;
}
bool Paginas::gravarPerfis() {
    semMudarPerfis_ = -1;
    lembrarNomes(conjuntos_);
    return !guardar_ || guardarConjuntos(conjuntos_);
}

bool Paginas::usarPerfil(int id) {
    const int i = id ? acharPerfil(id) : (conjuntos_.atual + 1) % static_cast<int>(conjuntos_.lista.size());
    if (i < 0 || i == conjuntos_.atual) return false;
    pararGravacao();
    recolherPerfil();
    const int era = std::exchange(conjuntos_.atual, i);
    // Primeiro o arquivo com todos, já dizendo qual vale. Se não der para gravar, nada muda: o perfil de antes não se perde.
    if (!gravarPerfis()) { conjuntos_.atual = era; naoGravou_ = true; return false; }
    naoGravou_ = false;
    const Conjunto& x = conjuntos_.lista[i];
    Ajustes a = motor_.ajustes();
    passarLuzes(x.luzes, a);
    passarTeclas(x.teclas, mapa_);
    a.perfil = mapa_.dono = x.id;
    motor_.mudar(a);
    motor_.onda(corDe(x));
    gancho_.mudar(mapa_);
    semMudar_ = semMudarMapa_ = 0;
    guardarJa();
    // O que estava escolhido na janela era do outro perfil.
    desfazer_.clear();
    desenhoAntes_.reset();
    escolhidas_ = {};
    aviso_.clear();
    perfil_ = camadaVista_ = gesto_ = macro_ = escolhendo_ = colocando_ = 0;
    teclaVista_ = funcao_ = passo_ = -1;
    if (janelinha_ == ONDE) janelinha_ = 0;
    return true;
}

void Paginas::criarPerfil(bool copia) {
    auto& l = conjuntos_.lista;
    if (static_cast<int>(l.size()) >= MAX_CONJUNTOS) return;
    Conjunto n;
    n.id = conjuntos_.proximo++;
    const auto livre = [&](auto serve) { int k = 0; while (std::any_of(l.begin(), l.end(), [&](const Conjunto& x) { return !serve(x, k); })) k++; return k; };
    n.nome = trf(L"Perfil {}", std::to_wstring(2 + livre([](const Conjunto& x, int k) { return x.nome != trf(L"Perfil {}", std::to_wstring(2 + k)); })));
    n.cor = livre([](const Conjunto& x, int k) { return x.cor != k; }) % static_cast<int>(std::size(CORES_CONJUNTO));
    n.simbolo = livre([](const Conjunto& x, int k) { return x.simbolo != k; }) % static_cast<int>(std::size(SIMBOLOS_CONJUNTO));
    if (copia) { passarLuzes(motor_.ajustes(), n.luzes); passarTeclas(mapa_, n.teclas); }
    else lerLuzes([](const std::wstring&) { return std::wstring{}; }, n.luzes);
    n.luzes.perfil = n.teclas.dono = n.id;
    const int id = n.id;
    l.push_back(std::move(n));
    if (!usarPerfil(id)) { l.pop_back(); return; }
    pagina = PERFIS;
    ui_.escreverEm(nome(L"nomePerfil", id));  // já pronto para receber o nome
}

void Paginas::apagarPerfil(int id) {
    auto& l = conjuntos_.lista;
    int i = acharPerfil(id);
    if (i < 0 || l.size() < 2) return;
    if (i == conjuntos_.atual && !usarPerfil(l[i ? i - 1 : 1].id)) return;
    l.erase(l.begin() + i);
    if (conjuntos_.atual > i) conjuntos_.atual--;
    minisPerfil_.erase(id);
    recolherPerfil();
    gravarPerfis();
}

// O perfil em uso, sempre à vista no alto do menu. Um clique abre a lista.
void Paginas::seletorDePerfil(Caixa c) {
    const Conjunto& x = perfilEmUso();
    const uint32_t id = nome(L"seletorPerfil");
    if (ui_.clique(id, c)) janelinha_ = LISTA;
    p_.caixa(c, RELEVO, 11, .65f + .35f * ui_.anima(id, ui_.sobre(id, c) ? 1.f : 0.f));
    simbolo({ c.x + 7, c.y + 7, 32, 32 }, x);
    p_.texto(L"Perfil", { c.x + 48, c.y + 6, c.w - 76, 15 }, 11.5f, FRACO);
    p_.texto(nomeConjunto(x), { c.x + 48, c.y + 20, c.w - 74, 20 }, 14, TEXTO, 600);
    p_.icone(0xE70D, { c.x + c.w - 27, c.y, 18, c.h }, 11, FRACO);
}
void Paginas::simbolo(Caixa c, const Conjunto& x) {
    p_.caixa(c, corDe(x), c.h * .3f, .2f);
    p_.icone(simboloDe(x), c, c.h * .5f, corDe(x));
}

std::wstring Paginas::resumoTeclas(const Mapeamento& m) const {
    const int n = trocasDe(m);
    return !n ? tr(L"Teclas normais") : !m.ligado ? tr(L"Trocas desligadas") : contar(n, L"{} tecla mudada", L"{} teclas mudadas");
}

void Paginas::listaDePerfis(Caixa c) {
    float y = c.y + 8;
    const auto linha = [&](uint32_t id, bool esta) {
        const Caixa b{ c.x + 8, y, c.w - 16, 44 };
        p_.caixa(b, esta ? 0x2C2747 : RELEVO, 9, esta ? 1.f : ui_.anima(id, ui_.sobre(id, b) ? 1.f : 0.f));
        return std::pair{ b, ui_.clique(id, b) };
    };
    for (int i = 0; i < static_cast<int>(conjuntos_.lista.size()); i++) {
        const Conjunto& x = conjuntos_.lista[i];
        const bool esta = i == conjuntos_.atual;
        const auto [b, foi] = linha(nome(L"listaPerfil", x.id), esta);
        simbolo({ b.x + 6, b.y + 6, 32, 32 }, x);
        p_.texto(nomeConjunto(x), { b.x + 48, b.y + 4, b.w - 80, 20 }, 14, TEXTO, esta ? 600 : 500);
        p_.texto(luzesDe(esta ? a_ : x.luzes), { b.x + 48, b.y + 23, b.w - 80, 16 }, 12, FRACO);
        if (esta) p_.icone(0xE73E, { b.x + b.w - 28, b.y, 18, b.h }, 13, DESTAQUE);
        else p_.texto(std::to_wstring(i + 1), { b.x + b.w - 28, b.y, 18, b.h }, 12, 0x6B7080, 600, Lado::Meio);
        if (foi) { janelinha_ = 0; depois_ = [this, id = x.id] { usarPerfil(id); }; }
        y += 46;
    }
    y += 6;
    p_.caixa({ c.x + 16, y - 4, c.w - 32, 1 }, BORDA);
    const auto botao = [&](const wchar_t* chave, const wchar_t* texto, wchar_t icone) {
        const uint32_t id = nome(chave);
        const Caixa b{ c.x + 8, y, c.w - 16, 36 };
        p_.caixa(b, RELEVO, 9, ui_.anima(id, ui_.sobre(id, b) ? 1.f : 0.f));
        p_.icone(icone, { b.x + 12, b.y, 20, b.h }, 14, FRACO);
        p_.texto(texto, { b.x + 48, b.y, b.w - 56, b.h }, 13.5f, TEXTO);
        y += 38;
        return ui_.clique(id, b);
    };
    if (static_cast<int>(conjuntos_.lista.size()) < MAX_CONJUNTOS && botao(L"listaNovo", L"Novo perfil", 0xE710)) janelinha_ = NOVO;
    if (botao(L"listaGerenciar", L"Ver e mudar os perfis", 0xE70F)) { pagina = PERFIS; janelinha_ = 0; }
}
float Paginas::alturaDaLista() const { return 16 + conjuntos_.lista.size() * 46.f + (static_cast<int>(conjuntos_.lista.size()) < MAX_CONJUNTOS ? 80.f : 42.f); }

void Paginas::novoPerfil(Caixa c) {
    p_.texto(L"Novo perfil", { c.x + 20, c.y + 16, c.w - 80, 26 }, 17, TEXTO, 700);
    p_.texto(L"O de agora fica guardado do jeito que está.", { c.x + 20, c.y + 42, c.w - 40, 20 }, 13, FRACO);
    const float w = c.w - 40;
    if (cartaoFuncao(nome(L"perfilCopia"), { c.x + 20, c.y + 76, w, 62 }, 0xE8C8, trf(L"Copiar “{}”", nomeConjunto(perfilEmUso())), L"Começa igual, e você muda só o que quiser")) { janelinha_ = 0; depois_ = [this] { criarPerfil(true); }; }
    if (cartaoFuncao(nome(L"perfilZero"), { c.x + 20, c.y + 148, w, 62 }, 0xE710, L"Começar do zero", L"Luzes de fábrica e teclas normais")) { janelinha_ = 0; depois_ = [this] { criarPerfil(false); }; }
}

void Paginas::confirmarApagar(Caixa c) {
    const float x = c.x + 20, w = c.w - 40, bw = (w - 10) / 2;
    p_.texto(trf(L"Apagar “{}”?", nomeConjunto(perfilEmUso())), { x, c.y + 16, w - 40, 26 }, 17, TEXTO, 700);
    p_.texto(L"As luzes, as trocas de tecla e as macros dele somem de vez. Os outros perfis não mudam.", { x, c.y + 48, w, 40 }, 13.5f, 0xBFC4D0, 400, Lado::Esquerda, true);
    if (ui_.botao(nome(L"naoApagar"), { x, c.y + 102, bw, 40 }, L"Cancelar")) janelinha_ = 0;
    if (ui_.botao(nome(L"simApagar"), { x + bw + 10, c.y + 102, bw, 40 }, L"Apagar de vez", true, 0xE74D)) { janelinha_ = 0; depois_ = [this, id = perfilEmUso().id] { apagarPerfil(id); }; }
}

std::wstring Paginas::luzesDe(const Ajustes& a) const { return a.ligado ? resumo(a.visual) : tr(L"Luzes desligadas"); }

void Paginas::cartaoPerfil(Caixa b, int i) {
    const Conjunto& x = conjuntos_.lista[i];
    const bool este = i == conjuntos_.atual;
    const uint32_t id = nome(L"perfil", x.id);
    if (ui_.clique(id, b) && !este) depois_ = [this, qual = x.id] { usarPerfil(qual); };
    p_.caixa(b, este ? 0x232036 : PAINEL, 12);
    p_.caixa(b, 0xFFFFFF, 12, .05f * ui_.anima(id, ui_.sobre(id, b) && !este ? 1.f : 0.f));
    if (este) p_.borda(b, DESTAQUE, 12, 2);
    miniTeclado({ b.x + 12, b.y + 13, b.w - 24, 0 }, minisPerfil_[x.id].luzes);
    const float y = b.y + 13 + (b.w - 24) * ALTURA_MINI + 12;
    simbolo({ b.x + 12, y, 36, 36 }, x);
    p_.texto(nomeConjunto(x), { b.x + 58, y - 3, b.w - 66, 20 }, 14.5f, TEXTO, 600);
    p_.texto(luzesDe(este ? a_ : x.luzes), { b.x + 58, y + 17, b.w - 66, 16 }, 12, FRACO);
    p_.texto(resumoTeclas(este ? mapa_ : x.teclas), { b.x + 58, y + 33, b.w - 66, 16 }, 12, FRACO);
    if (este) {
        const float w = p_.largura(L"Em uso", 11, 700) + 18;
        p_.caixa({ b.x + b.w - w - 12, b.y - 8, w, 18 }, DESTAQUE, 9);
        p_.texto(L"Em uso", { b.x + b.w - w - 12, b.y - 8, w, 18 }, 11, 0x0D0A20, 700, Lado::Meio);
    }
}

// Em cima, um cartão por perfil: clicar já passa a usar. Embaixo, o que dá para mudar no que está em uso.
void Paginas::perfis(Caixa c) {
    andarMinis();
    auto& l = conjuntos_.lista;
    const int quantos = static_cast<int>(l.size()), cartoes = std::min(MAX_CONJUNTOS, quantos + 1);
    const float w = (c.w - 36) / 4, h = (w - 24) * ALTURA_MINI + 84;
    const auto lugar = [&](int i) { return Caixa{ c.x + (i % 4) * (w + 12), c.y + 4 + (i / 4) * (h + 14), w, h }; };
    for (int i = 0; i < quantos; i++) cartaoPerfil(lugar(i), i);
    if (quantos < MAX_CONJUNTOS) {
        const Caixa b = lugar(quantos);
        const uint32_t id = nome(L"novoPerfil");
        if (ui_.clique(id, b)) janelinha_ = NOVO;
        const float s = ui_.anima(id, ui_.sobre(id, b) ? 1.f : 0.f);
        p_.caixa(b, PAINEL, 12, .45f + .55f * s);
        p_.borda(b, BORDA, 12, 1.5f);
        p_.icone(0xE710, { b.x, b.y + b.h / 2 - 34, b.w, 34 }, 22, DESTAQUE);
        p_.texto(L"Novo perfil", { b.x, b.y + b.h / 2 + 6, b.w, 22 }, 14, TEXTO, 600, Lado::Meio);
    }

    const float topo = c.y + 4 + (cartoes + 3) / 4 * (h + 14), alto = std::min(c.y + c.h - topo, 316.f), wum = std::floor((c.w - 12) * .52f);
    const Caixa um{ c.x, topo, wum, alto }, dois{ c.x + wum + 12, topo, c.w - wum - 12, alto };
    painel(um); painel(dois);
    Conjunto& x = l[conjuntos_.atual];
    const auto mudou = [&] { semMudarPerfis_ = 0; lembrarNomes(conjuntos_); };

    const float ex = um.x + 20, cx = um.x + 104, cw = um.w - 124;
    float y = um.y + 14;
    p_.texto(L"Perfil em uso", { ex, y, um.w - 40, 22 }, 17, TEXTO, 700);
    y += 36;
    const auto rotulo = [&](const wchar_t* t, float altura) { p_.texto(t, { ex, y, 80, altura }, 13, FRACO); };
    rotulo(L"Nome", 38);
    if (ui_.campo(nome(L"nomePerfil", x.id), { cx, y, cw, 38 }, x.nome, L"Escreva um nome")) {
        if (x.nome.size() > MAX_NOME) x.nome.resize(IS_HIGH_SURROGATE(x.nome[MAX_NOME - 1]) ? MAX_NOME - 1 : MAX_NOME);
        mudou();
    }
    y += 50;
    rotulo(L"Cor", 30);
    constexpr int CORES = static_cast<int>(std::size(CORES_CONJUNTO)), SIMBOLOS = static_cast<int>(std::size(SIMBOLOS_CONJUNTO));
    const float pc = std::min(42.f, cw / CORES);
    for (int i = 0; i < CORES; i++) {
        const float px = cx + 15 + i * pc, py = y + 15;
        const uint32_t id = nome(L"corPerfil", i);
        if (ui_.clique(id, { px - 16, py - 16, 32, 32 })) { x.cor = i; mudou(); }
        p_.circulo(px, py, 11 + 1.5f * ui_.anima(id, ui_.sobre(id, { px - 16, py - 16, 32, 32 }) ? 1.f : 0.f), CORES_CONJUNTO[i]);
        if (i == x.cor) p_.anel(px, py, 15, 0xFFFFFF, 2);
    }
    y += 42;
    rotulo(L"Símbolo", 34);
    const float ps = std::min(40.f, (cw + 6) / SIMBOLOS);
    for (int i = 0; i < SIMBOLOS; i++) {
        const Caixa b{ cx + i * ps, y, ps - 6, 34 };
        const uint32_t id = nome(L"simboloPerfil", i);
        if (ui_.clique(id, b)) { x.simbolo = i; mudou(); }
        const bool esta = i == x.simbolo;
        p_.caixa(b, esta ? corDe(x) : RELEVO, 8, esta ? .22f : .6f + .4f * ui_.anima(id, ui_.sobre(id, b) ? 1.f : 0.f));
        if (esta) p_.borda(b, corDe(x), 8, 1.5f);
        p_.icone(SIMBOLOS_CONJUNTO[i], b, 15, esta ? corDe(x) : 0xBFC4D0);
    }
    y += 46;
    rotulo(L"Atalho", 32);
    p_.caixa({ cx, y + 3, 156, 26 }, RELEVO, 7);
    p_.texto(atalhoDe(conjuntos_.atual), { cx, y + 3, 156, 26 }, 12.5f, 0xBFC4D0, 600, Lado::Meio);
    if (quantos > 1) {  // o atalho segue a ordem dos cartões
        const float bx = um.x + um.w - 20 - 76;
        p_.texto(L"Ordem", { cx + 160, y, bx - cx - 167, 32 }, 13, FRACO, 400, Lado::Direita);
        const auto mover = [&](const wchar_t* chave, float onde, wchar_t icone, int passo) {
            const int para = conjuntos_.atual + passo;
            const bool da = para >= 0 && para < quantos;
            const Caixa b{ onde, y, 34, 32 };
            const uint32_t id = nome(chave);
            if (da && ui_.clique(id, b)) depois_ = [this, para] { std::swap(conjuntos_.lista[conjuntos_.atual], conjuntos_.lista[para]); conjuntos_.atual = para; semMudarPerfis_ = 0; };
            p_.caixa(b, RELEVO, 8, da ? .7f + .3f * ui_.anima(id, ui_.sobre(id, b) ? 1.f : 0.f) : .3f);
            p_.icone(icone, b, 12, da ? TEXTO : 0x4A4F5C);
        };
        mover(L"moverAntes", bx, 0xE76B, -1);
        mover(L"moverDepois", bx + 42, 0xE76C, 1);
    }
    const float bw = (um.w - 50) / 2, by = um.y + um.h - 54;
    const bool cabeMais = quantos < MAX_CONJUNTOS;
    if (cabeMais && ui_.botao(nome(L"duplicarPerfil"), { ex, by, bw, 36 }, L"Duplicar", false, 0xE8C8)) depois_ = [this] { criarPerfil(true); };
    if (quantos > 1 && ui_.botao(nome(L"apagarPerfil"), { cabeMais ? ex + bw + 10 : ex, by, bw, 36 }, L"Apagar", false, 0xE74D)) janelinha_ = APAGAR;

    // O que tem dentro, com um clique até a página que muda cada coisa.
    p_.texto(L"O que ele guarda", { dois.x + 20, dois.y + 14, dois.w - 40, 22 }, 17, TEXTO, 700);
    const int proprias = static_cast<int>(std::count_if(a_.teclas.begin(), a_.teclas.end(), [](const PorTecla& t) { return t.mudada(); }));
    const int macros = static_cast<int>(mapa_.macros.size());
    int programas = static_cast<int>(mapa_.perfis.size()) - 1;
    for (const Regra& r : a_.regras) programas += std::none_of(mapa_.perfis.begin(), mapa_.perfis.end(), [&](const Perfil& p) { return !_wcsicmp(p.programa.c_str(), r.programa.c_str()); });
    struct Linha { wchar_t icone; const wchar_t* nome; std::wstring valor; int pagina; };
    const Linha LINHAS[] = {
        { 0xE790, L"Efeito", luzesDe(a_), EFEITOS },
        { 0xE7C9, L"Luz de cada tecla", proprias ? contar(proprias, L"{} tecla própria", L"{} teclas próprias") : tr(L"Todas iguais ao efeito"), POR_TECLA },
        { 0xE765, L"Mudar teclas", resumoTeclas(mapa_), MUDAR },
        { 0xE7C8, L"Macros", macros ? contar(macros, L"{} macro", L"{} macros") : tr(L"Nenhuma macro"), MACROS },
        { 0xECAA, L"Por programa", programas ? contar(programas, L"{} programa", L"{} programas") : tr(L"Nenhum programa"), PROGRAMAS },
    };
    const float passo = std::min(41.f, (dois.h - 44 - 52) / 5);
    for (int i = 0; i < 5; i++) {
        const Caixa b{ dois.x + 10, dois.y + 44 + i * passo, dois.w - 20, passo - 3 };
        const uint32_t id = nome(L"dentroDoPerfil", i);
        if (ui_.clique(id, b)) pagina = LINHAS[i].pagina;
        p_.caixa(b, RELEVO, 9, ui_.anima(id, ui_.sobre(id, b) ? 1.f : 0.f));
        p_.icone(LINHAS[i].icone, { b.x + 10, b.y, 22, b.h }, 15, DESTAQUE);
        p_.texto(LINHAS[i].nome, { b.x + 42, b.y, 140, b.h }, 13.5f, TEXTO, 500);
        p_.texto(LINHAS[i].valor, { b.x + 176, b.y, b.w - 206, b.h }, 13, FRACO, 400, Lado::Direita);
        p_.icone(0xE76C, { b.x + b.w - 24, b.y, 16, b.h }, 10, FRACO);
    }
    p_.texto(L"O brilho também é de cada perfil. Os Ajustes valem para todos.", { dois.x + 20, dois.y + dois.h - 46, dois.w - 40, 36 }, 12.5f, FRACO, 400, Lado::Esquerda, true);
}
