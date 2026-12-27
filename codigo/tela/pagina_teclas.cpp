// As páginas de teclas: mudar teclas, modelos prontos e macros.
// Por dentro existem "camadas"; na tela elas têm o nome de quem as chama: "Segurando Caps Lock".
#include "tela/paginas.h"
#include "nucleo/idioma.h"
using namespace tema;

namespace {
constexpr int FN = 58;
enum Funcao { F_TECLA, F_ATALHO, F_MIDIA, F_ABRIR, F_TEXTO, F_MACRO, F_MOUSE, F_LUZES, F_NADA, N_FUNCOES };
constexpr int TODAS = N_FUNCOES;  // mostrando os cartões para escolher
struct NomeFuncao { const wchar_t* nome; const wchar_t* exemplo; const wchar_t* explica; wchar_t icone; int tipo; };
constexpr NomeFuncao FUNCOES[N_FUNCOES] = {
    { L"Outra tecla", L"Setas, Delete, F5…", L"Escolha a tecla que ela vai virar.", 0xE765, acao::TECLA },
    { L"Atalho", L"Ctrl + C, Alt + Tab…", L"Escolha um pronto ou monte o seu.", 0xE8C8, acao::TECLA },
    { L"Música e volume", L"Spotify, microfone…", L"Músicas, volume de um programa só e microfone.", 0xE767, acao::TECLA },
    { L"Abrir", L"Site, programa, pasta", L"Abre com um toque.", 0xE8A7, acao::ABRIR },
    { L"Escrever texto", L"E-mail, endereço…", L"Escreve onde estiver o cursor.", 0xE8D2, acao::TEXTO },
    { L"Macro", L"Sequência gravada", L"Toca uma sequência que você gravou.", 0xE7C8, acao::MACRO },
    { L"Mouse", L"Cliques e rolagem", L"Funciona como um botão ou a roda do mouse.", 0xE962, acao::MOUSE },
    { L"Luzes e perfis", L"Efeito, brilho, perfil…", L"Muda as luzes ou o perfil sem abrir o programa.", 0xE790, acao::LUZES },
    { L"Desligar a tecla", L"Ela não faz nada", L"A tecla para de funcionar. Bom para o Win em jogos.", 0xE711, acao::NADA },
};
constexpr const wchar_t* BOTOES_MOUSE[] = { L"Clique esquerdo", L"Clique direito", L"Clique do meio", L"Voltar", L"Avançar", L"Rolar para cima", L"Rolar para baixo" };
constexpr const wchar_t* COMANDOS_LUZ[] = { L"Ligar e desligar", L"Próximo efeito", L"Próximas cores", L"Mais brilho", L"Menos brilho", L"Me surpreenda", L"Foco de 25 min" };

int funcaoDe(const Acao& a) {
    if (a.tipo == acao::SOM) return F_MIDIA;
    if (a.tipo == acao::PERFIL) return F_LUZES;
    if (a.tipo == acao::TECLA) {
        for (const Alvo& t : alvos()) if (t.codigo == a.codigo && t.grupo == 2) return F_MIDIA;
        return a.mods ? F_ATALHO : F_TECLA;
    }
    for (int i = F_ABRIR; i < N_FUNCOES; i++) if (FUNCOES[i].tipo == a.tipo) return i;
    return -1;
}
int abaDe(const Acao& a) { return a.tipo == acao::PERFIL ? 1 : a.tipo != acao::SOM ? 0 : doMicrofone(a) ? 2 : 1; }
bool completa(const Acao& a, int f) {
    if (a.tipo == acao::SOM) return a.codigo >= 0 && (doMicrofone(a) || !a.texto.empty());
    switch (f) {
    case F_TECLA: case F_MIDIA: return a.codigo != 0;
    case F_ATALHO: return a.codigo && a.mods;
    case F_ABRIR: case F_TEXTO: return !a.texto.empty() && a.texto != L"\n";
    case F_MACRO: return a.codigo > 0;
    case F_MOUSE: case F_LUZES: return a.codigo >= 0;
    }
    return f == F_NADA;
}
std::wstring curto(std::wstring s, size_t n) { return s.size() > n ? s.substr(0, n - 1) + L"…" : s; }
}

std::wstring nomeCombinacao(const Perfil& p, int camada) {
    if (!camada) return tr(L"Normal");
    const auto quem = chamadas(p, camada);
    if (quem.empty()) return tr(L"Sem tecla");
    std::wstring k = nomeTecla(quem[0].tecla, true);
    if (quem[0].camada) if (const auto pai = chamadas(p, quem[0].camada); !pai.empty()) k = nomeTecla(pai[0].tecla, true) + L" + " + k;
    return trf(quem[0].trava ? L"{} ligado" : L"Segurando {}", k);
}

std::wstring porExtenso(const Acao& a, const Mapeamento& m) {
    const auto programa = [&] { return a.texto == PROGRAMA_NA_FRENTE ? tr(L"o programa na frente") : nomePrograma(a.texto); };
    switch (a.tipo) {
    case acao::NADA: return L"Desligada";
    case acao::TEXTO: return trf(L"Escreve “{}”", curto(a.texto, 18));
    case acao::ABRIR: {
        std::wstring t = a.texto;
        for (const wchar_t* p : { L"https://", L"http://", L"www." }) if (!_wcsnicmp(t.c_str(), p, wcslen(p))) t.erase(0, wcslen(p));
        return trf(L"Abre {}", curto(t, 24));
    }
    case acao::MACRO: return trf(L"Macro: {}", rotulo(a, m));
    case acao::SOM:
        switch (a.codigo) {
        case acao::PROG_MAIS: return trf(L"Aumenta {}", programa());
        case acao::PROG_MENOS: return trf(L"Abaixa {}", programa());
        case acao::PROG_MUDO: return trf(L"Deixa mudo {}", programa());
        case acao::MIC_ALTERNA: return L"Corta e volta o microfone";
        default: return L"Segurar para falar";
        }
    case acao::MOUSE: return BOTOES_MOUSE[std::clamp(a.codigo, 0, acao::N_BOTOES - 1)];
    case acao::LUZES: return COMANDOS_LUZ[std::clamp(a.codigo, 0, acao::N_LUZES - 1)];
    case acao::PERFIL: return a.codigo ? trf(L"Usa o perfil {}", nomeConjunto(a.codigo)) : L"Próximo perfil";
    case acao::CAMADA: case acao::TRAVA: return L"Chama uma combinação";
    }
    return rotulo(a, m);
}

std::array<bool, N_TECLAS> Paginas::teclasDoMicrofone(const std::wstring& programa) const {
    const Perfil* p = &mapa_.perfis[0];
    for (size_t i = 1; i < mapa_.perfis.size(); i++) if (!_wcsicmp(mapa_.perfis[i].programa.c_str(), programa.c_str())) p = &mapa_.perfis[i];
    std::array<bool, N_TECLAS> t{};
    for (const auto& camada : p->camadas) for (size_t k = 0; k < N_TECLAS; k++) if (std::any_of(camada[k].begin(), camada[k].end(), doMicrofone)) t[k] = true;
    return t;
}

void Paginas::ligarTeclas(bool sim) {
    if (mapa_.ligado == sim) return;
    mapa_.ligado = sim;
    gancho_.mudar(mapa_);
    semMudarMapa_ = 0;
    guardarJa();
}
// Gravar só vale com a página de macros à vista: ao sair dela, esconder a janela ou bloquear o PC, para e guarda.
void Paginas::pararGravacao() {
    if (!gancho_.gravando()) return;
    gancho_.gravar(false);
    if (macro_ < static_cast<int>(mapa_.macros.size())) mapa_.macros[macro_].passos = gancho_.gravados();
    gancho_.mudar(mapa_);
    semMudarMapa_ = 0;
}
void Paginas::arquivo(const std::wstring& caminho) {
    if (pagina != MUDAR || teclaVista_ < 0 || caminho.empty()) return;
    const Mapeamento antes = mapa_;
    rascunho_ = { acao::ABRIR, 0, 0, false, caminho };
    mapa_.perfis[perfil_].camadas[camadaVista_][teclaVista_][gesto_] = rascunho_;
    alterado(antes, true);
}
void Paginas::alterado(const Mapeamento& antes, bool guardaDesfazer) {
    if (mapa_ == antes) return;
    if (guardaDesfazer && mapa_.ligado == antes.ligado && (semMudarMapa_ < 0 || semMudarMapa_ > .5f)) {  // digitar um texto conta como uma mudança só
        desfazer_.push_back(antes);
        if (desfazer_.size() > 30) desfazer_.erase(desfazer_.begin());
    }
    gancho_.mudar(mapa_);
    semMudarMapa_ = 0;
}
void Paginas::desfazer() {
    const bool ligado = mapa_.ligado;
    mapa_ = desfazer_.back();
    mapa_.ligado = ligado;
    desfazer_.pop_back();
    perfil_ = std::min(perfil_, static_cast<int>(mapa_.perfis.size()) - 1);
    macro_ = std::clamp(macro_, 0, std::max(0, static_cast<int>(mapa_.macros.size()) - 1));
    passo_ = funcao_ = -1;
    desfez_ = true;
}

bool Paginas::temTrocas() const {
    for (const Perfil& p : mapa_.perfis) for (const auto& camada : p.camadas) if (std::any_of(camada.begin(), camada.end(), configurada)) return true;
    return false;
}
int Paginas::combinacaoLivre() const {
    const Perfil& p = mapa_.perfis[perfil_];
    for (int c = 1; c < N_CAMADAS; c++) if (chamadas(p, c).empty() && std::none_of(p.camadas[c].begin(), p.camadas[c].end(), configurada)) return c;
    return 0;
}

// Acima do desenho: quando valem as teclas que estão à vista.
void Paginas::combinacoes(Caixa c) {
    const Perfil& p = mapa_.perfis[perfil_];
    if (escolhendo_ || colocando_) {
        p_.caixa(c, 0x2C2747, 11);
        p_.borda(c, DESTAQUE, 11, 1.5f);
        std::wstring t = L"Clique, no desenho, na tecla que você vai segurar.";
        if (colocando_) for (const Macro& m : mapa_.macros) if (m.id == colocando_) t = trf(L"Clique, no desenho, na tecla que vai tocar “{}”.", m.nome);
        p_.texto(aviso_.empty() ? t : aviso_, { c.x + 16, c.y, c.w - 130, c.h }, 14, aviso_.empty() ? 0xFFFFFF : 0xFFB13D, 600);
        if (ui_.botao(nome(L"cancelarEscolha"), { c.x + c.w - 100, c.y + 4, 94, 32 }, L"Cancelar")) { escolhendo_ = colocando_ = 0; aviso_.clear(); }
        return;
    }
    p_.texto(L"Quando:", { c.x + 2, c.y, 62, c.h }, 13, FRACO);
    float x = c.x + 64;
    const auto aba = [&](uint32_t id, const std::wstring& t, uint32_t cor, bool esta, wchar_t icone) {
        const float w = p_.largura(t, 13.5f, 600) + 44;
        const Caixa b{ x, c.y + 1, w, 38 };
        const bool foi = ui_.clique(id, b);
        p_.caixa(b, esta ? 0x2A2E3A : PAINEL, 10);
        p_.caixa(b, 0xFFFFFF, 10, .05f * ui_.anima(id, ui_.sobre(id, b) ? 1.f : 0.f));
        if (esta) p_.borda(b, cor, 10, 1.5f);
        if (icone) p_.icone(icone, { x + 11, c.y + 1, 16, 38 }, 12, cor);
        else p_.circulo(x + 19, c.y + 20, 4, cor);
        p_.texto(t, { x + 33, c.y + 1, w - 38, 38 }, 13.5f, esta ? TEXTO : 0xBFC4D0, 600);
        x += w + 8;
        return foi;
    };
    for (int i = 0; i < N_CAMADAS; i++) {
        const bool semTecla = i && chamadas(p, i).empty();
        if (semTecla && std::none_of(p.camadas[i].begin(), p.camadas[i].end(), configurada)) { if (i == camadaVista_) camadaVista_ = 0; continue; }
        if (aba(nome(L"combinacao", i), nomeCombinacao(p, i), semTecla ? 0xFFB13D : i ? CORES_CAMADA[i] : DESTAQUE, i == camadaVista_, 0)) { camadaVista_ = i; teclaVista_ = -1; funcao_ = -1; }
    }
    if (const int livre = combinacaoLivre()) if (aba(nome(L"novaCombinacao"), L"Nova combinação", DESTAQUE, false, 0xE710)) { escolhendo_ = livre; aviso_.clear(); }
}

// O teclado mostrando o que cada tecla faz. Quem chama a combinação aparece cheio, com "segure".
void Paginas::tecladoMapa(Caixa c, const Perfil& p, int camada) {
    float s;
    const auto k = lugaresDoTeclado(c, s);
    const bool edita = pagina == MUDAR;
    const uint32_t cor = camada ? CORES_CAMADA[camada] : DESTAQUE;
    std::array<const wchar_t*, N_TECLAS> chama{};
    for (const Chamada& q : chamadas(p, camada)) {
        chama[q.tecla] = q.trava ? L"ligue" : L"segure";
        if (q.camada) for (const Chamada& pai : chamadas(p, q.camada)) if (!pai.camada) chama[pai.tecla] = L"segure";
    }
    int clicada = -1;
    for (int i = 0; i < static_cast<int>(N_TECLAS); i++) {
        const Gestos& g = p.camadas[camada][i];
        const uint32_t id = nome(L"mapa", i);
        const bool usa = configurada(g), dedo = edita && ui_.sobre(id, k[i]);
        if (edita && ui_.clique(id, k[i])) clicada = i;
        p_.caixa(k[i], 0x1B1D24, 6 * s);
        if (chama[i]) p_.caixa(k[i], cor, 6 * s, .85f);
        else if (usa) p_.caixa(k[i], cor, 6 * s, .22f);
        p_.borda(k[i], usa ? cor : 0xFFFFFF, 6 * s, usa ? 1.5f : 1, usa ? 1 : dedo ? .5f : .1f);
        if ((escolhendo_ || colocando_) && edita && i != FN) p_.borda(k[i], DESTAQUE, 6 * s, 1.5f, .45f + .35f * std::sin(tempo_ * 5));
        else if (edita && i == teclaVista_) p_.borda({ k[i].x - 2, k[i].y - 2, k[i].w + 4, k[i].h + 4 }, 0xFFFFFF, 7 * s, 3);
        const std::wstring n = nomeTecla(i);
        if (!usa && !chama[i]) { p_.texto(n, k[i], (n.size() > 2 ? 7.5f : 10) * s, i == FN ? 0x4A4F5C : FRACO, 500, Lado::Meio); continue; }
        const uint32_t tinta = chama[i] ? 0x0D0E12 : 0xFFFFFF;
        p_.texto(n, { k[i].x, k[i].y + 2 * s, k[i].w, 11 * s }, 6.5f * s, chama[i] ? 0x0D0E12 : 0xB4BAC8, 500, Lado::Meio);
        const Acao& a = g[0].tipo ? g[0] : g[1].tipo ? g[1] : g[2];
        const bool chamaOutra = a.tipo == acao::CAMADA || a.tipo == acao::TRAVA;
        const std::wstring r = chama[i] ? tr(chama[i]) : chamaOutra ? tr(L"segurar") : rotulo(a, mapa_);
        p_.texto(r, { k[i].x + 1, k[i].y + 12 * s, k[i].w - 2, k[i].h - 13 * s }, (r.size() > 4 ? 6.8f : 11) * s, tinta, 700, Lado::Meio);
        if ((g[0].tipo != 0) + (g[1].tipo != 0) + (g[2].tipo != 0) > 1) p_.circulo(k[i].x + k[i].w - 5 * s, k[i].y + 5 * s, 1.8f * s, tinta);
    }
    if (clicada < 0) return;
    Perfil& e = mapa_.perfis[perfil_];
    if (escolhendo_) {
        if (clicada == FN) aviso_ = L"A tecla Fn não chega ao Windows. Escolha outra.";
        else if (const Acao& ja = e.camadas[0][clicada][acao::SEGURAR]; ja.tipo && ja.codigo != escolhendo_) aviso_ = trf(L"{} já faz algo quando você segura. Escolha outra.", nomeTecla(clicada, true));
        else {
            escolherChamada(e, escolhendo_, clicada);
            camadaVista_ = std::exchange(escolhendo_, 0);
            teclaVista_ = -1;
            aviso_.clear();
        }
    } else if (colocando_) {
        if (clicada == FN) { aviso_ = L"A tecla Fn não chega ao Windows. Escolha outra."; return; }
        e.camadas[camadaVista_][clicada][acao::TOCAR] = { acao::MACRO, std::exchange(colocando_, 0) };
        teclaVista_ = clicada; gesto_ = 0; funcao_ = -1;
        aviso_.clear();
    } else {
        const Gestos& g = e.camadas[camadaVista_][clicada];
        teclaVista_ = clicada == teclaVista_ || (chama[clicada] && !configurada(g)) ? -1 : clicada;
        gesto_ = g[0].tipo ? 0 : g[1].tipo ? 1 : g[2].tipo ? 2 : 0;
        funcao_ = -1;
    }
}

bool Paginas::cartaoFuncao(uint32_t id, Caixa c, wchar_t icone, const std::wstring& titulo, const std::wstring& exemplo) {
    const bool foi = ui_.clique(id, c);
    p_.caixa(c, RELEVO, 11);
    p_.caixa(c, 0xFFFFFF, 11, .06f * ui_.anima(id, ui_.sobre(id, c) ? 1.f : 0.f));
    const float l = c.w < 180 ? 40.f : 48.f;
    p_.icone(icone, { c.x + l - 36, c.y, 26, c.h }, 18, DESTAQUE);
    p_.texto(titulo, { c.x + l, c.y + c.h / 2 - 20, c.w - l - 4, 20 }, 14, TEXTO, 600);
    p_.texto(exemplo, { c.x + l, c.y + c.h / 2, c.w - l - 4, 18 }, 12, FRACO);
    return foi;
}

// Embaixo do desenho: sem tecla escolhida, por onde começar; com uma, o que ela faz.
void Paginas::mudarTeclas(Caixa c) {
    Perfil& p = mapa_.perfis[perfil_];
    if (escolhendo_ || colocando_) {
        const Caixa um{ c.x, c.y, c.w, std::min(c.h, 190.f) };
        painel(um);
        const float x = um.x + 24, w = um.w - 48;
        p_.texto(colocando_ ? L"A macro toca quando você apertar essa tecla" : L"Como funciona uma combinação", { x, um.y + 18, w, 26 }, 18, TEXTO, 700);
        p_.texto(colocando_ ? L"Um toque nela passa a tocar a macro em vez de escrever. Se quiser manter a tecla normal, troque depois para “Segurar” ou “Dois toques”."
                            : L"É como o Shift: enquanto você segura a tecla escolhida, as outras fazem outra coisa. Soltou, tudo volta ao normal.", { x, um.y + 50, w, 44 }, 14, 0xBFC4D0, 400, Lado::Esquerda, true);
        p_.texto(colocando_ ? L"Boas escolhas: teclas que você quase não usa, como Menu ou Alt direito." : L"Boas escolhas: Caps Lock, Menu e Alt direito. Um toque rápido nelas continua fazendo o de sempre.", { x, um.y + 110, w, 44 }, 14, FRACO, 400, Lado::Esquerda, true);
        return;
    }
    if (teclaVista_ < 0) {
        if (camadaVista_) { ajustarCombinacao(c); return; }
        const Caixa um{ c.x, c.y, c.w, std::min(c.h, 230.f) };
        painel(um);
        p_.texto(L"Clique em uma tecla do desenho para mudar o que ela faz", { um.x, um.y + 26, um.w, 28 }, 18, TEXTO, 600, Lado::Meio);
        p_.texto(L"Ou comece por um destes:", { um.x, um.y + 56, um.w, 20 }, 13, FRACO, 400, Lado::Meio);
        const float w = (um.w - 40 - 24) / 3, y = um.y + 94;
        if (cartaoFuncao(nome(L"comecarPronto"), { um.x + 20, y, w, 68 }, 0xE734, L"Usar um modelo pronto", L"Setas, F1 a F12, música…")) pagina = PRONTOS;
        if (const int livre = combinacaoLivre(); cartaoFuncao(nome(L"comecarCombinacao"), { um.x + 32 + w, y, w, 68 }, 0xE710, L"Criar uma combinação", L"Segurar uma tecla muda as outras") && livre) escolhendo_ = livre;
        if (cartaoFuncao(nome(L"comecarMacro"), { um.x + 44 + 2 * w, y, w, 68 }, 0xE7C8, L"Gravar uma macro", L"Várias teclas de uma vez")) pagina = MACROS;
        p_.texto(L"Algo deu errado? Aperte Esc cinco vezes seguidas e todas as trocas desligam.", { um.x, um.y + 180, um.w, 24 }, 13, FRACO, 400, Lado::Meio);
        return;
    }
    const float esq = c.w < 870 ? 264.f : 292.f;  // na janela pequena, o espaço vai para os cartões
    const Caixa um{ c.x, c.y, esq, c.h }, dois{ c.x + esq + 12, c.y, c.w - esq - 12, c.h };
    painel(um); painel(dois);
    const float x = um.x + 16, w = um.w - 32;
    p_.texto(trf(L"Tecla {}", nomeTecla(teclaVista_, true)), { x, um.y + 12, w, 24 }, 18, TEXTO, 700);
    if (teclaVista_ == FN) {
        p_.texto(L"O Fn é tratado dentro do teclado e não chega ao Windows, então não dá para mudar.", { x, um.y + 44, w, 80 }, 13, FRACO, 400, Lado::Esquerda, true);
        p_.texto(L"Quer uma tecla que faça o papel do Fn?", { dois.x + 22, dois.y + 16, dois.w - 44, 24 }, 16, TEXTO, 700);
        p_.texto(L"Crie uma combinação: enquanto você segura a tecla escolhida, as outras mudam de função.", { dois.x + 22, dois.y + 44, dois.w - 44, 40 }, 13, FRACO, 400, Lado::Esquerda, true);
        if (const int livre = combinacaoLivre(); livre && ui_.botao(nome(L"fnCombinacao"), { dois.x + 22, dois.y + 90, 200, 38 }, L"Nova combinação", true, 0xE710)) { teclaVista_ = -1; escolhendo_ = livre; }
        return;
    }
    p_.texto(nomeCombinacao(p, camadaVista_), { x, um.y + 36, w, 18 }, 12.5f, camadaVista_ ? CORES_CAMADA[camadaVista_] : FRACO, 500);
    Gestos& g = p.camadas[camadaVista_][teclaVista_];
    constexpr const wchar_t* GESTOS[] = { L"Um toque", L"Segurar", L"Dois toques" };
    float y = um.y + 64;
    for (int i = 0; i < acao::N_GESTOS; i++, y += 52) {
        const Caixa b{ x, y, w, 46 };
        const uint32_t id = nome(L"gesto", i);
        if (ui_.clique(id, b)) { gesto_ = i; funcao_ = -1; }
        const bool este = i == gesto_;
        p_.caixa(b, este ? 0x2C2747 : RELEVO, 9, este ? 1.f : .55f + .45f * ui_.anima(id, ui_.sobre(id, b) ? 1.f : 0.f));
        if (este) p_.borda(b, DESTAQUE, 9, 1.5f);
        p_.texto(GESTOS[i], { b.x + 12, b.y + 4, w - 24, 18 }, 12, FRACO);
        p_.texto(g[i].tipo ? porExtenso(g[i], mapa_) : i ? L"Nada diferente" : camadaVista_ ? L"Igual à Normal" : L"Funciona como sempre", { b.x + 12, b.y + 21, w - 24, 20 }, 13.5f, g[i].tipo ? TEXTO : 0x858B9A, g[i].tipo ? 600 : 400);
    }
    if (gesto_ && um.h > 330) ui_.barra(nome(L"prazo"), { x, y + 4, w, 40 }, L"Conta como segurar após", mapa_.prazo, 100, 500, std::to_wstring(mapa_.prazo) + L" ms");
    const float by = um.y + um.h - 46, bw = (w - 8) / 2;
    const bool mudou = configurada(g);
    if (mudou && ui_.botao(nome(L"limparTecla"), { x + bw + 8, by, bw, 34 }, L"Voltar ao normal")) { g = {}; funcao_ = -1; }
    if (ui_.botao(nome(L"irLuz"), { x, by, mudou ? bw : w, 34 }, L"Luz desta tecla")) { escolhidas_ = {}; escolhidas_[teclaVista_] = true; pagina = POR_TECLA; }
    escolherFuncao(dois, g[gesto_]);
}

void Paginas::ajustarCombinacao(Caixa c) {
    Perfil& p = mapa_.perfis[perfil_];
    const auto quem = chamadas(p, camadaVista_);
    const Caixa um{ c.x, c.y, 400, std::min(c.h, 240.f) }, dois{ c.x + 412, c.y, c.w - 412, um.h };
    painel(um); painel(dois);
    const float x = um.x + 20, w = um.w - 40;
    p_.texto(nomeCombinacao(p, camadaVista_), { x, um.y + 14, w, 24 }, 17, quem.empty() ? 0xFFB13D : CORES_CAMADA[camadaVista_], 700);
    if (quem.empty()) p_.texto(L"Falta escolher a tecla que chama esta combinação.", { x, um.y + 44, w, 40 }, 13, FRACO, 400, Lado::Esquerda, true);
    else if (quem[0].camada) p_.texto(L"Aperte a combinação para ligar. Aperte de novo para desligar.", { x, um.y + 44, w, 40 }, 13, FRACO, 400, Lado::Esquerda, true);
    else {
        int modo = quem[0].trava;
        if (ui_.opcoes(nome(L"modoCombinacao"), { x, um.y + 50, w, 36 }, { L"Só enquanto eu seguro", L"Um toque liga e desliga" }, modo)) escolherChamada(p, camadaVista_, quem[0].tecla, modo != 0);
        p_.texto(modo ? trf(L"Um toque muda as outras teclas; outro toque volta. {} perde a função dela.", nomeTecla(quem[0].tecla, true))
                      : trf(L"Soltou, tudo volta ao normal. Um toque rápido em {} continua fazendo o de sempre.", nomeTecla(quem[0].tecla, true)), { x, um.y + 96, w, 40 }, 13, FRACO, 400, Lado::Esquerda, true);
    }
    const float by = um.y + um.h - 54, bw = (w - 10) / 2;
    if (ui_.botao(nome(L"trocarChamada"), { x, by, bw, 38 }, quem.empty() ? L"Escolher a tecla" : L"Usar outra tecla", quem.empty(), 0xE765)) { escolhendo_ = camadaVista_; aviso_.clear(); }
    const bool apagar = ui_.botao(nome(L"apagarCombinacao"), { x + bw + 10, by, bw, 38 }, L"Apagar tudo", false, 0xE74D);

    const int n = static_cast<int>(std::count_if(p.camadas[camadaVista_].begin(), p.camadas[camadaVista_].end(), configurada));
    const float meio = dois.y + dois.h / 2;
    p_.icone(0xE7C9, { dois.x, meio - 76, dois.w, 40 }, 30, CORES_CAMADA[camadaVista_]);
    p_.texto(n ? L"Clique em qualquer tecla do desenho para mudar" : L"Agora clique em uma tecla do desenho", { dois.x, meio - 28, dois.w, 26 }, 16.5f, TEXTO, 600, Lado::Meio);
    p_.texto(n ? trf(n == 1 ? L"{} tecla muda aqui. As outras continuam iguais." : L"{} teclas mudam aqui. As outras continuam iguais.", std::to_wstring(n)) : L"e escolha o que ela faz nesta combinação.", { dois.x, meio - 2, dois.w, 22 }, 13, FRACO, 400, Lado::Meio);
    if (apagar) { apagarCombinacao(p, camadaVista_); camadaVista_ = 0; }
}

// Primeiro os cartões com tudo o que dá para fazer; depois de escolher um, só as opções dele.
void Paginas::escolherFuncao(Caixa c, Acao& a) {
    const float x = c.x + 20, w = c.w - 40;
    if (a.tipo == acao::CAMADA || a.tipo == acao::TRAVA) {
        const int qual = a.codigo;
        p_.texto(L"Esta tecla chama uma combinação", { x, c.y + 14, w, 24 }, 17, TEXTO, 700);
        p_.texto(trf(L"Veja e mude as teclas dela em “{}”.", nomeCombinacao(mapa_.perfis[perfil_], qual)), { x, c.y + 42, w, 40 }, 13, FRACO, 400, Lado::Esquerda, true);
        if (ui_.botao(nome(L"abrirCombinacao"), { x, c.y + 84, 200, 38 }, L"Abrir a combinação", true)) { camadaVista_ = qual; teclaVista_ = -1; }
        return;
    }
    const int atual = funcaoDe(a), aberta = funcao_ >= 0 ? funcao_ : atual < 0 ? TODAS : atual;
    if (aberta == TODAS) {
        constexpr const wchar_t* PERGUNTA[] = { L"O que ela faz com um toque?", L"O que ela faz quando você segura?", L"O que ela faz com dois toques rápidos?" };
        p_.texto(PERGUNTA[gesto_], { x, c.y + 12, w, 24 }, 17, TEXTO, 700);
        const float cw = (w - 20) / 3, ch = std::min(86.f, (c.h - 46 - 16 - 20) / 3);
        for (int i = 0; i < N_FUNCOES; i++)
            if (cartaoFuncao(nome(L"funcao", i), { x + (i % 3) * (cw + 10), c.y + 46 + (i / 3) * (ch + 10), cw, ch }, FUNCOES[i].icone, FUNCOES[i].nome, FUNCOES[i].exemplo)) {
                funcao_ = i;
                rascunho_ = atual == i ? a : Acao{ FUNCOES[i].tipo, i == F_MOUSE || i == F_LUZES ? -1 : 0 };
                grupo_ = i == F_ATALHO ? 3 : 0;
                aba_ = abaDe(rascunho_);
            }
        return;
    }
    if (funcao_ < 0) { rascunho_ = a; aba_ = abaDe(a); for (const Alvo& t : alvos()) if (t.codigo == a.codigo) grupo_ = t.grupo; funcao_ = aberta; }
    p_.icone(FUNCOES[aberta].icone, { x - 2, c.y + 12, 26, 24 }, 17, DESTAQUE);
    p_.texto(FUNCOES[aberta].nome, { x + 32, c.y + 12, w - 180, 24 }, 17, TEXTO, 700);
    p_.texto(FUNCOES[aberta].explica, { x, c.y + 38, w, 18 }, 13, FRACO);
    if (ui_.botao(nome(L"outraFuncao"), { x + w - 132, c.y + 12, 132, 32 }, L"Outra função", false, 0xE72B)) { funcao_ = TODAS; return; }
    opcoesDaFuncao({ x, c.y + 66, w, c.h - 80 }, aberta);
    if (completa(rascunho_, aberta)) a = rascunho_;
    else if (atual == aberta && aberta != F_MIDIA && aberta != F_LUZES) a = {};  // onde há abas, olhar outra não apaga o que já estava
}

void Paginas::opcoesDaFuncao(Caixa c, int funcao) {
    Acao& a = rascunho_;
    const float x = c.x, w = c.w;
    float y = c.y;
    const auto fichas = [&](const wchar_t* id, const std::vector<std::wstring>& nomes, int colunas, float topo, float altura, int escolhida) {
        const float fw = (w - (colunas - 1) * 8) / colunas;
        for (int i = 0; i < static_cast<int>(nomes.size()); i++)
            if (ui_.ficha(nome(id, i), { x + (i % colunas) * (fw + 8), topo + (i / colunas) * (altura + 8), fw, altura }, nomes[i], i == escolhida)) return i;
        return -1;
    };
    const auto teclas = [&](float topo) {
        const float fw = (w - 8 * 5) / 9, passo = std::min(33.f, (c.y + c.h - topo) / 4);
        int n = 0;
        for (const Alvo& t : alvos()) {
            if (t.grupo != grupo_) continue;
            if (ui_.ficha(nome(L"alvo", t.codigo), { x + (n % 9) * (fw + 5), topo + (n / 9) * passo, fw, passo - 5 }, t.nome, a.codigo == t.codigo)) a.codigo = t.codigo;
            n++;
        }
    };
    constexpr int GRUPOS[] = { 0, 1, 3, 4 };
    int g = grupo_ == 1 ? 1 : grupo_ == 3 ? 2 : grupo_ == 4 ? 3 : 0;
    switch (funcao) {
    case F_TECLA:
        ui_.opcoes(nome(L"grupoAlvo"), { x, y, w - 150, 34 }, { L"Navegação", L"F1 a F24", L"Letras", L"Outras" }, g);
        grupo_ = GRUPOS[g];
        if (ui_.ficha(nome(L"turbo"), { x + w - 140, y, 140, 34 }, L"Repetir rápido", a.turbo)) a.turbo = !a.turbo;
        a.mods = 0;
        teclas(y + 46);
        break;
    case F_ATALHO: {
        struct Pronto { const wchar_t* nome; int mods, codigo; };
        constexpr Pronto P[] = { { L"Copiar", 1, 0x2E }, { L"Colar", 1, 0x2F }, { L"Desfazer", 1, 0x2C }, { L"Trocar de janela", 4, 0x0F },
                                 { L"Print parcial", 10, 0x1F }, { L"Área de trabalho", 8, 0x20 }, { L"Fechar janela", 4, 0x3E }, { L"Gerenciador", 3, 0x01 } };
        std::vector<std::wstring> nomes;
        int este = -1;
        for (int i = 0; i < 8; i++) { nomes.push_back(P[i].nome); if (a.mods == P[i].mods && a.codigo == P[i].codigo) este = i; }
        if (const int i = fichas(L"atalhoPronto", nomes, 4, y, 30, este); i >= 0) { a.mods = P[i].mods; a.codigo = P[i].codigo; }
        y += 78;
        p_.texto(L"Ou monte:", { x, y, 70, 32 }, 13, FRACO);
        constexpr std::pair<int, const wchar_t*> MODS[] = { { acao::CTRL, L"Ctrl" }, { acao::SHIFT, L"Shift" }, { acao::ALT, L"Alt" }, { acao::WIN, L"Win" } };
        for (int i = 0; i < 4; i++) if (ui_.ficha(nome(L"mod", i), { x + 70 + i * 52.f, y, 48, 32 }, MODS[i].second, a.mods & MODS[i].first)) a.mods ^= MODS[i].first;
        ui_.opcoes(nome(L"grupoAtalho"), { x + 286, y, w - 286, 32 }, { L"Setas", L"F1–F24", L"Letras", L"Outras" }, g);
        grupo_ = GRUPOS[g];
        teclas(y + 42);
        break;
    }
    case F_MIDIA: opcoesDeSom(c); break;
    case F_TEXTO: {
        const bool enter = !a.texto.empty() && a.texto.back() == L'\n';
        std::wstring t = enter ? a.texto.substr(0, a.texto.size() - 1) : a.texto;
        ui_.campo(nome(L"campoTexto"), { x, y, w, 40 }, t, L"Clique aqui e escreva ou cole o texto");
        bool fim = enter;
        if (ui_.ficha(nome(L"enterFim"), { x, y + 52, 190, 34 }, L"Apertar Enter no fim", enter)) fim = !fim;
        a.texto = t + (fim ? L"\n" : L"");
        p_.texto(L"{data} e {hora} viram a data e a hora do momento. O texto fica salvo sem proteção neste PC: não ponha senhas.", { x, y + 100, w, 44 }, 13, FRACO, 400, Lado::Esquerda, true);
        break;
    }
    case F_ABRIR:
        ui_.campo(nome(L"campoAbrir"), { x, y, w - 140, 40 }, a.texto, L"Escreva o site ou cole o caminho");
        if (ui_.botao(nome(L"procurar"), { x + w - 130, y, 130, 40 }, L"Procurar…", false, 0xE8B7)) procurar_ = true;
        p_.texto(L"Exemplos: youtube.com, C:\\Jogos, notepad, spotify:", { x, y + 52, w, 22 }, 13, FRACO);
        break;
    case F_MACRO: {
        std::vector<std::wstring> nomes;
        int este = -1;
        for (size_t i = 0; i < mapa_.macros.size(); i++) { nomes.push_back(cru(mapa_.macros[i].nome)); if (mapa_.macros[i].id == a.codigo) este = static_cast<int>(i); }
        if (const int i = fichas(L"qualMacro", nomes, 3, y, 36, este); i >= 0) a.codigo = mapa_.macros[i].id;
        y += (nomes.size() + 2) / 3 * 44.f + (nomes.empty() ? 0 : 8);
        if (nomes.empty()) { p_.texto(L"Você ainda não gravou nenhuma.", { x, y, w, 22 }, 13, FRACO); y += 32; }
        if (ui_.botao(nome(L"criarMacro"), { x, y, 190, 38 }, nomes.empty() ? L"Gravar uma macro" : L"Abrir as macros", nomes.empty(), 0xE7C8)) pagina = MACROS;
        break;
    }
    case F_MOUSE: if (const int i = fichas(L"botaoMouse", { std::begin(BOTOES_MOUSE), std::end(BOTOES_MOUSE) }, 3, y, 42, a.codigo); i >= 0) a.codigo = i; break;
    case F_LUZES: {
        const int era = aba_;
        ui_.opcoes(nome(L"abaLuzes"), { x, y, w, 36 }, { L"Luzes", L"Perfis" }, aba_);
        if (aba_ != era) {
            const Acao& da = mapa_.perfis[perfil_].camadas[camadaVista_][teclaVista_][gesto_];
            a = funcaoDe(da) == F_LUZES && abaDe(da) == aba_ ? da : Acao{ aba_ ? acao::PERFIL : acao::LUZES, -1 };
        }
        y += 48;
        if (!aba_) { if (const int i = fichas(L"comandoLuz", { std::begin(COMANDOS_LUZ), std::end(COMANDOS_LUZ) }, 3, y, 38, a.codigo); i >= 0) a.codigo = i; break; }
        std::vector<std::wstring> nomes{ tr(L"Próximo perfil") };
        int este = a.codigo ? -1 : 0;
        for (const Conjunto& k : conjuntos_.lista) { if (k.id == a.codigo) este = static_cast<int>(nomes.size()); nomes.push_back(nomeConjunto(k)); }
        if (const int i = fichas(L"qualPerfil", nomes, 3, y, 34, este); i >= 0) a.codigo = i ? conjuntos_.lista[i - 1].id : 0;
        y += (nomes.size() + 2) / 3 * 42.f + 4;
        p_.texto(L"Para ir e voltar com a tecla, ponha a função nos dois perfis. Os atalhos Ctrl + Alt + Shift + número valem em todos.", { x, y, w, 40 }, 13, FRACO, 400, Lado::Esquerda, true);
        break;
    }
    }
}

// Três abas: as teclas de música do PC, o volume de um programa só e o microfone.
void Paginas::opcoesDeSom(Caixa c) {
    Acao& a = rascunho_;
    const int era = aba_;
    ui_.opcoes(nome(L"abaSom"), { c.x, c.y, c.w, 36 }, { L"Música e PC", L"Só um programa", L"Microfone" }, aba_);
    if (aba_ != era) {
        const Acao& da = mapa_.perfis[perfil_].camadas[camadaVista_][teclaVista_][gesto_];
        a = funcaoDe(da) == F_MIDIA && abaDe(da) == aba_ ? da : aba_ == 0 ? Acao{ acao::TECLA } : Acao{ acao::SOM, -1, 0, false, aba_ == 1 ? PROGRAMA_NA_FRENTE : L"" };
    }
    float y = c.y + 48;
    const auto grade = [&](int i, int colunas, float altura) { const float w = (c.w - (colunas - 1) * 8) / colunas; return Caixa{ c.x + (i % colunas) * (w + 8), y + (i / colunas) * (altura + 8), w, altura }; };
    if (aba_ == 0) {
        int i = 0;
        for (const Alvo& t : alvos()) if (t.grupo == 2 && ui_.ficha(nome(L"midia", t.codigo), grade(i++, 4, 40), t.nome, a.codigo == t.codigo)) a.codigo = t.codigo;
        a.mods = 0;
        return;
    }
    querSons_ = true;
    if (aba_ == 1) {
        constexpr const wchar_t* FAZ[] = { L"Aumentar", L"Abaixar", L"Deixar mudo" };
        for (int i = 0; i < 3; i++) if (ui_.ficha(nome(L"fazSom", i), grade(i, 3, 36), FAZ[i], a.codigo == i)) a.codigo = i;
        y += 46;
        p_.texto(L"Em qual programa?", { c.x, y, c.w, 20 }, 13, FRACO);
        y += 26;
        auto lista = sons_.programas();
        if (a.texto != PROGRAMA_NA_FRENTE && std::none_of(lista.begin(), lista.end(), [&](const ProgramaComSom& p) { return !_wcsicmp(p.programa.c_str(), a.texto.c_str()); })) lista.insert(lista.begin(), { a.texto, -1 });
        const size_t cabem = static_cast<size_t>(std::max(1.f, (c.y + c.h - y + 8) / 42)) * 3 - 1;
        for (size_t n = lista.size(); n-- && lista.size() > cabem;) if (!lista[n].tocando && _wcsicmp(lista[n].programa.c_str(), a.texto.c_str())) lista.erase(lista.begin() + n);  // sem lugar para todos: ficam os que estão tocando
        int i = 0;
        if (ui_.ficha(nome(L"naFrente"), grade(i++, 3, 34), L"O que estiver na frente", a.texto == PROGRAMA_NA_FRENTE)) a.texto = PROGRAMA_NA_FRENTE;
        for (const ProgramaComSom& p : lista) {
            const Caixa b = grade(i, 3, 34);
            if (b.y + b.h > c.y + c.h) break;
            i++;
            const std::wstring nivel = p.volume < 0 ? L"" : p.mudo ? tr(L" · mudo") : L" · " + std::to_wstring(std::lround(p.volume * 100)) + L"%";
            if (ui_.ficha(nome(p.programa.c_str(), 7), b, nomePrograma(p.programa) + nivel, !_wcsicmp(a.texto.c_str(), p.programa.c_str()))) a.texto = p.programa;
        }
        if (lista.empty() && sons_.pronto()) p_.texto(L"Abra um programa e toque algo nele: ele aparece aqui.", { c.x, y + 44, c.w, 22 }, 13, FRACO);
        return;
    }
    if (ui_.ficha(nome(L"micAlterna"), grade(0, 2, 40), L"Um toque corta, outro volta", a.codigo == acao::MIC_ALTERNA)) a.codigo = acao::MIC_ALTERNA;
    if (ui_.ficha(nome(L"micFalar"), grade(1, 2, 40), L"Segurar para falar", a.codigo == acao::MIC_FALAR)) a.codigo = acao::MIC_FALAR;
    y += 50;
    p_.texto(a.codigo == acao::MIC_FALAR ? L"Depois do primeiro uso, ele fica mudo e só abre enquanto você segura a tecla." : L"Corta no Windows, para todos os programas de uma vez.", { c.x, y, c.w, 20 }, 13, FRACO);
    p_.texto(L"A tecla fica vermelha enquanto o microfone estiver mudo.", { c.x, y + 22, c.w, 20 }, 13, FRACO);
    y += 56;
    p_.caixa({ c.x, y, c.w, 52 }, RELEVO, 10, .6f);
    p_.circulo(c.x + 18, y + 26, 4.5f, r_.microfoneMudo == 1 ? 0xFF5470 : r_.microfoneMudo == 0 ? 0x3DDC97 : 0x6B7080);
    p_.texto(nomeMicrofone(), { c.x + 34, y + 6, c.w - 140, 20 }, 13.5f, TEXTO, 600);
    p_.texto(r_.microfoneMudo == 1 ? L"Mudo agora" : r_.microfoneMudo == 0 ? L"Aberto agora" : L"Não encontrado", { c.x + 34, y + 26, c.w - 140, 18 }, 12.5f, FRACO);
    if (ui_.botao(nome(L"trocarMic"), { c.x + c.w - 98, y + 9, 88, 34 }, L"Trocar")) janelinha_ = MICROFONE;
}

void Paginas::verProntas(Caixa c) {
    const float w = (c.w - 36) / 4, h = std::min((c.h - 12) / 2, 182.f);
    Perfil& f = mapa_.perfis[perfil_];
    int i = 0;
    for (const Pronta& p : prontas()) {
        const Caixa b{ c.x + (i % 4) * (w + 12), c.y + (i / 4) * (h + 12), w, h };
        const bool usa = emUso(p, f);
        if (b.tem(ui_.mouse().x, ui_.mouse().y)) modelo_ = i;
        painel(b);
        if (usa || modelo_ == i) p_.borda(b, usa ? 0x3DDC97 : BORDA, 14, 1.5f);
        p_.texto(p.nome, { b.x + 16, b.y + 12, w - 50, 22 }, 15, TEXTO, 700);
        if (usa) p_.icone(0xE73E, { b.x + w - 38, b.y + 12, 24, 22 }, 14, 0x3DDC97);
        p_.texto(p.explica, { b.x + 16, b.y + 38, w - 32, h - 88 }, 12.5f, FRACO, 400, Lado::Esquerda, true);
        if (ui_.botao(nome(L"pronta", i), { b.x + 14, b.y + h - 48, w - 28, 36 }, usa ? L"Parar de usar" : L"Usar", !usa)) {
            if (usa) tirarPronta(p, f);
            else { aplicarPronta(p, f); if (!mapa_.ligado) ligarTeclas(true); }
        }
        i++;
    }
}

std::wstring Paginas::ondeToca(int id) const {
    for (const Perfil& p : mapa_.perfis)
        for (int c = 0; c < N_CAMADAS; c++)
            for (int k = 0; k < static_cast<int>(N_TECLAS); k++)
                for (const Acao& a : p.camadas[c][k])
                    if (a.tipo == acao::MACRO && a.codigo == id) return (c ? trf(L"{} e apertando ", nomeCombinacao(p, c)) : std::wstring{}) + nomeTecla(k, true);
    return {};
}

void Paginas::verMacros(Caixa c) {
    const bool gravando = gancho_.gravando();
    const auto nova = [&] {
        int id = 1;
        for (const Macro& m : mapa_.macros) id = std::max(id, m.id + 1);
        mapa_.macros.push_back({ id, L"Macro " + std::to_wstring(id) });
        macro_ = static_cast<int>(mapa_.macros.size()) - 1;
        passo_ = -1; rolagem_ = 0;
    };
    if (mapa_.macros.empty()) {
        const Caixa um{ c.x, c.y, c.w, std::min(c.h, 340.f) };
        painel(um);
        p_.icone(0xE7C8, { um.x, um.y + 40, um.w, 40 }, 34, DESTAQUE);
        p_.texto(L"Grave uma vez, use quantas vezes quiser", { um.x, um.y + 92, um.w, 28 }, 19, TEXTO, 600, Lado::Meio);
        p_.texto(L"1. Crie a macro     2. Aperte Gravar e digite     3. Escolha a tecla que vai tocar tudo", { um.x, um.y + 124, um.w, 24 }, 14, FRACO, 400, Lado::Meio);
        if (ui_.botao(nome(L"primeiraMacro"), { um.x + um.w / 2 - 110, um.y + 168, 220, 44 }, L"Criar minha primeira macro", true)) nova();
        p_.texto(L"Em jogos online, macros podem ser proibidas. Confira as regras antes.", { um.x, um.y + 240, um.w, 24 }, 13, FRACO, 400, Lado::Meio);
        return;
    }
    const Caixa um{ c.x, c.y, 220, c.h }, dois{ c.x + 232, c.y, c.w - 232, c.h };
    painel(um); painel(dois);
    for (int i = 0; i < static_cast<int>(mapa_.macros.size()); i++)
        if (ui_.ficha(nome(L"macro", mapa_.macros[i].id), { um.x + 14, um.y + 14 + i * 38.f, um.w - 28, 32 }, cru(mapa_.macros[i].nome), i == macro_) && !gravando) { macro_ = i; passo_ = -1; rolagem_ = 0; }
    if (mapa_.macros.size() < 14 && !gravando && ui_.botao(nome(L"novaMacro"), { um.x + 14, um.y + um.h - 50, um.w - 28, 36 }, L"Nova macro", false, 0xE710)) nova();

    macro_ = std::clamp(macro_, 0, static_cast<int>(mapa_.macros.size()) - 1);
    Macro& m = mapa_.macros[macro_];
    const float x = dois.x + 20, w = dois.w - 40;
    float y = dois.y + 16;
    ui_.campo(nome(L"nomeMacro", m.id), { x, y, w - 252, 38 }, m.nome, L"Nome da macro");
    const bool tocando = gancho_.executor.tocando();
    if (ui_.botao(nome(L"testarMacro"), { x + w - 242, y, 140, 38 }, tocando ? L"Parar teste" : L"Testar em 3 s", false, tocando ? 0xE71A : 0xE768) && !gravando) { if (tocando) gancho_.executor.parar(); else gancho_.executor.tocar(m, 3000); }
    if (ui_.botao(nome(L"apagarMacro"), { x + w - 94, y, 94, 38 }, L"Apagar", false, 0xE74D) && !gravando) {
        const int id = m.id;
        for (Perfil& p : mapa_.perfis) for (auto& camada : p.camadas) for (Gestos& g : camada) for (Acao& a : g) if (a.tipo == acao::MACRO && a.codigo == id) a = {};
        mapa_.macros.erase(mapa_.macros.begin() + macro_);
        macro_ = std::max(0, macro_ - 1);
        passo_ = -1;
        return;
    }
    const auto passoTitulo = [&](const wchar_t* n, const std::wstring& t) {
        p_.circulo(x + 11, y + 11, 11, 0x2C2747);
        p_.texto(n, { x, y, 22, 22 }, 12.5f, DESTAQUE, 700, Lado::Meio);
        p_.texto(t, { x + 32, y, w - 32, 22 }, 14.5f, TEXTO, 600);
    };
    // 1. Gravar
    y += 56;
    passoTitulo(L"1", L"Grave as teclas");
    if (ui_.botao(nome(L"gravar"), { x + w - 130, y - 7, 130, 36 }, gravando ? L"Parar" : m.passos.empty() ? L"Gravar" : L"Gravar de novo", true, gravando ? 0xE71A : 0xE7C8)) {
        if (gravando) pararGravacao(); else gancho_.gravar(true);
        passo_ = -1; rolagem_ = 0;
    }
    y += 38;
    const std::vector<Passo> vivos = gravando ? gancho_.gravados() : std::vector<Passo>{};
    const std::vector<Passo>& passos = gravando ? vivos : m.passos;
    const Caixa area{ x, y, w, std::max(90.f, dois.y + dois.h - y - 252) };
    p_.caixa(area, FUNDO, 10);
    const bool dentro = area.tem(ui_.mouse().x, ui_.mouse().y);
    const int colunas = std::max(1, static_cast<int>((w - 12) / 74)), total = static_cast<int>(passos.size());
    const float altura = static_cast<float>((total + colunas - 1) / colunas) * 32, sobra = std::max(0.f, altura - area.h + 12);
    if (dentro) rolagem_ -= ui_.mouse().roda * 48;
    rolagem_ = gravando ? sobra : std::clamp(rolagem_, 0.f, sobra);
    p_.recortar(area);
    for (int i = 0; i < total; i++) {
        const Caixa b{ x + 8 + (i % colunas) * 74.f, area.y + 8 + (i / colunas) * 32.f - rolagem_, 69, 27 };
        if (b.y > area.y + area.h || b.y + b.h < area.y) continue;
        const Passo& p = passos[i];
        constexpr const wchar_t* CLIQUES[] = { L"Clique", L"Cl. dir.", L"Cl. meio" };
        const std::wstring t = p.tipo == acao::ESPERA ? std::to_wstring(p.valor) + L" ms" : p.tipo == acao::CLIQUE ? CLIQUES[std::clamp(p.valor, 0, 2)]
                             : nomeAlvo(p.valor) + (p.tipo == acao::DESCE ? L" ▼" : L" ▲");
        if (dentro) { if (ui_.ficha(nome(L"passo", i), b, t, i == passo_)) passo_ = i; }
        else { p_.caixa(b, i == passo_ ? 0x2C2747 : p.tipo == acao::ESPERA ? 0x181A21 : RELEVO, 8); p_.texto(t, { b.x + 4, b.y, b.w - 8, b.h }, 12.5f, p.tipo == acao::ESPERA ? FRACO : 0xBFC4D0, 400, Lado::Meio); }
    }
    p_.fimRecorte();
    if (!total) p_.texto(gravando ? L"Gravando: aperte as teclas." : L"Os passos aparecem aqui. Se quiser, grave com outro programa na frente.", area, 14, gravando ? 0xFF8FA0 : FRACO, 500, Lado::Meio);
    y = area.y + area.h + 10;
    if (gravando) p_.texto(L"Tudo o que você apertar entra na macro. Não grave senhas.", { x, y, w, 32 }, 13, 0xFF8FA0, 500);
    else {
        const auto inserir = [&](Passo p) { const int onde = passo_ >= 0 && passo_ < total ? passo_ + 1 : total; m.passos.insert(m.passos.begin() + onde, p); passo_ = onde; };
        if (ui_.botao(nome(L"maisEspera"), { x, y, 92, 32 }, L"+ Espera")) inserir({ acao::ESPERA, 100 });
        if (ui_.botao(nome(L"maisClique"), { x + 98, y, 92, 32 }, L"+ Clique")) inserir({ acao::CLIQUE, 0 });
        if (passo_ < 0 || passo_ >= static_cast<int>(m.passos.size())) p_.texto(total ? L"Clique em um passo para mudar ou apagar." : L"", { x + 204, y, w - 204, 32 }, 13, FRACO);
        else {
            Passo& p = m.passos[passo_];
            if (p.tipo == acao::ESPERA) ui_.barra(nome(L"tempoPasso"), { x + 206, y - 6, w - 206 - 134, 40 }, L"Espera", p.valor, 1, std::max(1000, p.valor), std::to_wstring(p.valor) + L" ms");
            else if (p.tipo == acao::CLIQUE) ui_.opcoes(nome(L"qualClique"), { x + 206, y, 250, 32 }, { L"Esquerdo", L"Direito", L"Meio" }, p.valor);
            if (ui_.botao(nome(L"apagarPasso"), { x + w - 122, y, 122, 32 }, L"Apagar passo")) { m.passos.erase(m.passos.begin() + passo_); passo_ = std::min(passo_, static_cast<int>(m.passos.size()) - 1); }
        }
    }
    // 2. Repetir
    y += 54;
    passoTitulo(L"2", L"Quantas vezes toca");
    if (ui_.ficha(nome(L"semPausas"), { x + w - 130, y - 6, 130, 32 }, L"Sem pausas", m.rapida)) m.rapida = !m.rapida;
    y += 32;
    ui_.opcoes(nome(L"modoMacro"), { x, y, 420, 34 }, { L"Uma vez", L"Várias vezes", L"Enquanto seguro", L"Liga e desliga" }, m.modo);
    if (m.modo == acao::VEZES) {
        if (ui_.botao(nome(L"menosVezes"), { x + 430, y, 28, 34 }, L"−")) m.vezes = std::max(1, m.vezes - 1);
        p_.texto(std::to_wstring(m.vezes), { x + 458, y, 32, 34 }, 14, TEXTO, 600, Lado::Meio);
        if (ui_.botao(nome(L"maisVezes"), { x + 490, y, 28, 34 }, L"+")) m.vezes = std::min(999, m.vezes + 1);
    }
    // 3. Tecla
    y += 52;
    const std::wstring onde = ondeToca(m.id);
    passoTitulo(L"3", onde.empty() ? L"Escolha a tecla que toca esta macro" : trf(L"Toca com: {}", onde));
    if (ui_.botao(nome(L"colocarMacro"), { x + w - 170, y - 7, 170, 36 }, onde.empty() ? L"Escolher a tecla" : L"Pôr em outra também", onde.empty() && !m.passos.empty(), 0xE765) && !gravando) {
        pagina = MUDAR; colocando_ = m.id; camadaVista_ = 0; teclaVista_ = -1; aviso_.clear();
    }
}

// Lista para escolher em que programa as teclas valem.
void Paginas::ondeVale(Caixa c) {
    const float x = c.x + 20, w = c.w - 40;
    p_.texto(L"Mudar as teclas em qual programa?", { x, c.y + 16, w - 40, 26 }, 17, TEXTO, 700);
    p_.texto(L"Um programa novo começa igual a “Todos os programas”.", { x, c.y + 42, w, 20 }, 13, FRACO);
    float y = c.y + 78;
    const auto linha = [&](int id, const std::wstring& t, const std::wstring& nota, bool esta) {
        const Caixa b{ x - 4, y, w + 8, 34 };
        y += 38;
        if (y > c.y + c.h - 8) return false;
        const uint32_t i = nome(L"onde", id);
        const bool foi = ui_.clique(i, b);
        p_.caixa(b, esta ? 0x2C2747 : RELEVO, 9, esta ? 1.f : .5f + .5f * ui_.anima(i, ui_.sobre(i, b) ? 1.f : 0.f));
        if (esta) p_.borda(b, DESTAQUE, 9, 1.5f);
        p_.texto(t, { b.x + 14, b.y, b.w - 160, b.h }, 14, TEXTO, esta ? 600 : 400);
        p_.texto(nota, { b.x + 14, b.y, b.w - 28, b.h }, 12.5f, FRACO, 400, Lado::Direita);
        return foi;
    };
    const auto ir = [&](int i) { perfil_ = i; camadaVista_ = 0; teclaVista_ = funcao_ = -1; janelinha_ = 0; };
    const int quantos = static_cast<int>(mapa_.perfis.size());
    for (int i = 0; i < quantos; i++) if (linha(i, i ? nomePrograma(mapa_.perfis[i].programa) : L"Todos os programas", !i ? L"" : mapa_.perfis[i].pausado ? L"desligadas" : L"teclas próprias", i == perfil_)) { ir(i); return; }
    if (quantos >= 8) return;
    std::vector<std::wstring> outros;  // os que já têm luzes guardadas e os usados há pouco
    const auto por = [&](const std::wstring& prog) {
        const auto igual = [&](const std::wstring& x) { return !_wcsicmp(x.c_str(), prog.c_str()); };
        if (std::none_of(outros.begin(), outros.end(), igual) && std::none_of(mapa_.perfis.begin(), mapa_.perfis.end(), [&](const Perfil& p) { return igual(p.programa); })) outros.push_back(prog);
    };
    for (const Regra& r : a_.regras) por(r.programa);
    for (const std::wstring& r : r_.recentes) por(r);
    if (outros.empty()) p_.texto(L"Para dar teclas próprias a um programa, abra ele e volte aqui.", { x, y + 6, w, 40 }, 13, FRACO, 400, Lado::Esquerda, true);
    for (size_t n = 0; n < outros.size(); n++) {
        const std::wstring& prog = outros[n];
        if (!linha(100 + static_cast<int>(n), nomePrograma(prog), L"criar", false)) continue;
        Perfil novo = mapa_.perfis[0];
        novo.programa = prog;
        mapa_.perfis.push_back(novo);
        ir(quantos);
        return;
    }
}
