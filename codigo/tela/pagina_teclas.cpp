// A página "Teclas e macros": o que cada tecla faz, opções prontas, macros e programas.
#include "tela/paginas.h"
using namespace tema;

namespace {
constexpr int FN = 58;
struct NomeTipo { int tipo; const wchar_t* nome; const wchar_t* explica; };
constexpr NomeTipo TIPOS[] = {
    { acao::NORMAL, L"Normal", L"" },
    { acao::TECLA, L"Tecla", L"Vira outra tecla ou uma combinação." },
    { acao::CAMADA, L"Camada", L"Uma camada é um segundo conjunto de funções para as mesmas teclas." },
    { acao::TEXTO, L"Texto", L"Escreve um texto pronto onde estiver o cursor." },
    { acao::ABRIR, L"Abrir", L"Abre um programa, uma pasta ou um site." },
    { acao::MACRO, L"Macro", L"Toca uma sequência gravada." },
    { acao::MOUSE, L"Mouse", L"Funciona como um botão ou a roda do mouse." },
    { acao::LUZES, L"Luzes", L"Controla as luzes do teclado." },
    { acao::NADA, L"Desligada", L"A tecla não faz nada." },
};
std::wstring nomeTecla(int k) {
    const std::string n = TECLAS[k].nome;
    return std::wstring(n.begin(), n.end());
}
}

void Paginas::ligarTeclas(bool sim) {
    if (mapa_.ligado == sim) return;
    mapa_.ligado = sim;
    gancho_.mudar(mapa_);
    semMudarMapa_ = 0;
    guardarJa();
}
// Gravar só vale com esta página à vista: ao sair dela, esconder a janela ou bloquear o PC, para e guarda.
void Paginas::pararGravacao() {
    if (!gancho_.gravando()) return;
    gancho_.gravar(false);
    if (macro_ < static_cast<int>(mapa_.macros.size())) mapa_.macros[macro_].passos = gancho_.gravados();
    gancho_.mudar(mapa_);
    semMudarMapa_ = 0;
}
void Paginas::arquivo(const std::wstring& caminho) {
    if (teclaVista_ < 0 || caminho.empty()) return;
    Acao& a = mapa_.perfis[perfil_].camadas[camadaVista_][teclaVista_][gesto_];
    if (a.tipo != acao::ABRIR) return;
    a.texto = caminho;
    gancho_.mudar(mapa_);
    semMudarMapa_ = 0;
}

void Paginas::teclasMacros(Caixa c) {
    const Mapeamento antes = mapa_;
    const bool desfez = [&] {
        const Caixa um{ c.x, c.y, c.w, 50 };
        painel(um);
        ui_.opcoes(nome(L"vista"), { um.x + 8, um.y + 8, 392, 34 }, { L"Teclas", L"Prontos", L"Macros", L"Programas" }, vista_);
        p_.texto(L"Editando: " + (perfil_ ? mapa_.perfis[perfil_].programa : std::wstring(L"todos os programas")), { um.x + 416, um.y, um.w - 416 - 312, 50 }, 12.5f, FRACO);
        ui_.chave(nome(L"trocas"), { um.x + um.w - 166, um.y + 5, 150, 40 }, L"Trocas ligadas", L"", mapa_.ligado);
        if (desfazer_.empty()) return false;
        return ui_.botao(nome(L"desfazer"), { um.x + um.w - 290, um.y + 8, 104, 34 }, L"Desfazer", false, 0xE7A7);
    }();
    if (desfez) {
        const bool ligado = mapa_.ligado;
        mapa_ = desfazer_.back();
        mapa_.ligado = ligado;
        desfazer_.pop_back();
        perfil_ = std::min(perfil_, static_cast<int>(mapa_.perfis.size()) - 1);
        macro_ = std::clamp(macro_, 0, std::max(0, static_cast<int>(mapa_.macros.size()) - 1));
        passo_ = -1;
    }
    const Caixa resto{ c.x, c.y + 60, c.w, std::min(c.h - 60, 360.f) };
    if (vista_ != 2) pararGravacao();
    if (vista_ == 0) editarTecla(resto);
    else if (vista_ == 1) verProntas(resto);
    else if (vista_ == 2) verMacros(resto);
    else verPerfis(resto);

    alterado(antes, !desfez);
}

void Paginas::alterado(const Mapeamento& antes, bool guardaDesfazer) {
    if (mapa_ == antes) return;
    if (guardaDesfazer && (semMudarMapa_ < 0 || semMudarMapa_ > .5f)) {  // digitar um texto conta como uma mudança só
        desfazer_.push_back(antes);
        if (desfazer_.size() > 30) desfazer_.erase(desfazer_.begin());
    }
    gancho_.mudar(mapa_);
    semMudarMapa_ = 0;
}

void Paginas::tecladoMapa(Caixa c) {
    float s;
    const auto k = lugares(c, s);
    const uint32_t cor = camadaVista_ ? CORES_CAMADA[camadaVista_] : DESTAQUE;
    for (int i = 0; i < static_cast<int>(N_TECLAS); i++) {
        const Gestos& g = mapa_.perfis[perfil_].camadas[camadaVista_][i];
        const uint32_t id = nome(L"mapa", i);
        if (ui_.clique(id, k[i])) {
            if (escolhendo_ && i != FN) {
                const Mapeamento antes = mapa_;
                escolherChamada(mapa_.perfis[perfil_], escolhendo_, i);
                escolhendo_ = 0;
                alterado(antes, true);
                continue;
            }
            teclaVista_ = i; vista_ = 0; gesto_ = g[0].tipo ? 0 : g[1].tipo ? 1 : g[2].tipo ? 2 : 0; }
        const bool usa = configurada(g);
        p_.caixa(k[i], 0x1B1D24, 6 * s);
        if (usa) p_.caixa(k[i], cor, 6 * s, .22f);
        p_.borda(k[i], usa ? cor : 0xFFFFFF, 6 * s, usa ? 1.5f : 1, usa ? 1 : ui_.sobre(id, k[i]) ? .5f : .1f);
        if (escolhendo_ && i != FN) p_.borda(k[i], cor, 6 * s, 1.5f, .45f + .35f * std::sin(tempo_ * 5));
        else if (i == teclaVista_ && vista_ == 0) p_.borda({ k[i].x - 2, k[i].y - 2, k[i].w + 4, k[i].h + 4 }, 0xFFFFFF, 7 * s, 3);
        const std::wstring n = i == 56 ? L"Espaço" : nomeTecla(i);
        if (!usa) { p_.texto(n, k[i], (n.size() > 2 ? 7.5f : 10) * s, i == FN ? 0x4A4F5C : FRACO, 500, Lado::Meio); continue; }
        p_.texto(n, { k[i].x, k[i].y + 2 * s, k[i].w, 11 * s }, 6.5f * s, 0xB4BAC8, 400, Lado::Meio);
        const Acao& a = g[0].tipo ? g[0] : g[1].tipo ? g[1] : g[2];
        const std::wstring r = rotulo(a, mapa_);
        p_.texto(r, { k[i].x + 1, k[i].y + 12 * s, k[i].w - 2, k[i].h - 13 * s }, (r.size() > 4 ? 6.8f : 11) * s, 0xFFFFFF, 700, Lado::Meio);
        if ((g[0].tipo != 0) + (g[1].tipo != 0) + (g[2].tipo != 0) > 1) p_.circulo(k[i].x + k[i].w - 5 * s, k[i].y + 5 * s, 1.8f * s, 0xFFFFFF);
    }
}

// Embaixo, em cada camada: que tecla a chama, e um botão para escolher sem sair daqui.
void Paginas::quemChama(Caixa c) {
    const std::wstring n = std::to_wstring(camadaVista_);
    if (escolhendo_) {
        p_.texto(L"Clique no desenho, na tecla que vai chamar a camada " + n + L".", { c.x, c.y, c.w - 100, c.h }, 13, 0xFFFFFF, 600, Lado::Esquerda, true);
        if (ui_.botao(nome(L"cancelarChamada"), { c.x + c.w - 92, c.y + 2, 92, 32 }, L"Cancelar")) escolhendo_ = 0;
        return;
    }
    const auto quem = chamadas(mapa_.perfis[perfil_], camadaVista_);
    std::wstring t;
    for (size_t i = 0; i < quem.size() && i < 2; i++) {
        if (i) t += L" ou ";
        const std::wstring k = quem[i].tecla == 56 ? L"Espaço" : nomeTecla(quem[i].tecla);
        t += quem[i].camada ? k + L" na camada " + std::to_wstring(quem[i].camada) : quem[i].trava ? L"um toque em " + k : L"segurar " + k;
    }
    p_.texto(quem.empty() ? L"Nenhuma tecla chama esta camada ainda." : L"Para usar: " + t + L".", { c.x, c.y, c.w - 100, c.h }, 13, quem.empty() ? 0xFFB13D : 0xBFC4D0, 500, Lado::Esquerda, true);
    if (ui_.botao(nome(L"escolherChamada"), { c.x + c.w - 92, c.y + 2, 92, 32 }, quem.empty() ? L"Escolher" : L"Trocar", quem.empty())) escolhendo_ = camadaVista_;
}

void Paginas::editarTecla(Caixa c) {
    const Caixa um{ c.x, c.y, 318, c.h }, dois{ c.x + 330, c.y, c.w - 330, c.h };
    painel(um); painel(dois);
    const float x = um.x + 16, w = um.w - 32;
    float y = um.y + 12;
    ui_.opcoes(nome(L"camadaVista"), { x, y, w, 32 }, { L"Normal", L"Cam. 1", L"Cam. 2", L"Cam. 3" }, camadaVista_);
    if (escolhendo_ != camadaVista_) escolhendo_ = 0;
    if (camadaVista_) quemChama({ x, um.y + um.h - 52, w, 40 });
    y += 44;
    if (teclaVista_ < 0 || teclaVista_ == FN) {
        const bool fn = teclaVista_ == FN;
        p_.texto(fn ? L"A tecla Fn" : L"Clique em uma tecla", { x, y + 6, w, 24 }, 17, TEXTO, 700);
        p_.texto(fn ? L"Ela é tratada dentro do próprio teclado e não chega ao Windows, então não dá para trocá-la daqui. O Caps Lock faz bem esse papel."
                    : L"O desenho acima mostra o que cada tecla faz. Clique em uma para mudar.", { x, y + 34, w, 90 }, 13, FRACO, 400, Lado::Esquerda, true);
        p_.texto(L"Como funcionam as camadas", { dois.x + 22, dois.y + 16, dois.w - 44, 24 }, 16, TEXTO, 700);
        const wchar_t* LINHAS[] = {
            L"Normal é o que vale sempre.",
            L"As camadas 1, 2 e 3 valem enquanto você segura a tecla que chama cada uma, ou ficam travadas até você destravar.",
            L"Exemplo: ao segurar Caps Lock entra a camada 1, e nela o I vira ↑. O que não foi mudado na camada continua igual.",
            L"Quer começar sem montar nada? Abra “Prontos”.",
            L"Se algo der errado, aperte Esc cinco vezes seguidas: todas as trocas são desligadas.",
        };
        float ly = dois.y + 50;
        for (const wchar_t* l : LINHAS) {
            p_.circulo(dois.x + 27, ly + 9, 2.5f, DESTAQUE);
            p_.texto(l, { dois.x + 40, ly, dois.w - 62, 40 }, 13.5f, 0xBFC4D0, 400, Lado::Esquerda, true);
            ly += std::wcslen(l) > 76 ? 48.f : 30.f;
        }
        return;
    }
    Gestos& g = mapa_.perfis[perfil_].camadas[camadaVista_][teclaVista_];
    p_.texto(L"Tecla " + (teclaVista_ == 56 ? std::wstring(L"Espaço") : nomeTecla(teclaVista_)), { x, y, w - 90, 28 }, 17, TEXTO, 700);
    if (configurada(g) && ui_.botao(nome(L"limparTecla"), { x + w - 84, y, 84, 28 }, L"Limpar")) g = {};
    y += 36;
    ui_.opcoes(nome(L"gesto"), { x, y, w, 32 }, { L"Ao tocar", L"Ao segurar", L"Toque duplo" }, gesto_);
    y += 42;
    Acao& a = g[gesto_];
    const float fw = (w - 12) / 3;
    for (int i = 0; i < 9; i++) {
        const NomeTipo& t = TIPOS[i];
        const bool este = a.tipo == t.tipo || (t.tipo == acao::CAMADA && a.tipo == acao::TRAVA);
        if (!ui_.ficha(nome(L"tipo", i), { x + (i % 3) * (fw + 6), y + (i / 3) * 36.f, fw, 30 }, i == 0 && gesto_ ? L"Nada" : t.nome, este) || este) continue;
        a = { t.tipo };
        if (t.tipo == acao::TECLA) { a.codigo = 0x148; grupo_ = 0; }
        else if (t.tipo == acao::CAMADA) a.codigo = camadaVista_ ? 0 : 1;
        else if (t.tipo == acao::MACRO) a.codigo = mapa_.macros.empty() ? 0 : mapa_.macros[0].id;
    }
    y += 114;
    ui_.barra(nome(L"prazo"), { x, y, w, 40 }, L"Vira “segurar” depois de", mapa_.prazo, 100, 500, std::to_wstring(mapa_.prazo) + L" ms");
    parametros(dois, a);
    if (camadaVista_ && a.codigo == camadaVista_ && (a.tipo == acao::CAMADA || (a.tipo == acao::TRAVA && chamadas(mapa_.perfis[perfil_], camadaVista_).empty()))) {
        const Acao chama = a;
        a = {};
        gesto_ = chama.tipo == acao::CAMADA ? acao::SEGURAR : gesto_;
        mapa_.perfis[perfil_].camadas[0][teclaVista_][gesto_] = chama;
        camadaVista_ = 0;  // mostra onde ficou
    }
}

void Paginas::parametros(Caixa c, Acao& a) {
    const float x = c.x + 20, w = c.w - 40;
    const auto tipo = std::find_if(std::begin(TIPOS), std::end(TIPOS), [&](const NomeTipo& t) { return t.tipo == (a.tipo == acao::TRAVA ? acao::CAMADA : a.tipo); });
    float y = c.y + 14;
    if (a.tipo == acao::NORMAL) {
        p_.texto(gesto_ ? L"Nada de diferente" : L"Funciona como sempre", { x, y, w, 24 }, 16, TEXTO, 700);
        p_.texto(gesto_ == acao::SEGURAR ? L"Escolha ao lado o que acontece quando você segura a tecla. O toque rápido continua com a função dele."
               : gesto_ == acao::DUPLO ? L"Escolha ao lado o que acontece com dois toques rápidos. O toque simples passa a esperar um instante para ter certeza."
               : camadaVista_ ? L"Nesta camada, a tecla faz o mesmo que na Normal. Escolha ao lado para mudar." : L"Escolha ao lado o que ela deve fazer.",
                 { x, y + 28, w, 60 }, 13, FRACO, 400, Lado::Esquerda, true);
        return;
    }
    p_.texto(tipo->nome, { x, y, 200, 22 }, 16, TEXTO, 700);
    p_.texto(tipo->explica, { x, y + 21, w, 18 }, 12.5f, FRACO);
    y += 50;
    const auto fichas = [&](const wchar_t* id, const std::vector<std::wstring>& nomes, int colunas, float topo, int escolhida) {
        const float fw = (w - (colunas - 1) * 6) / colunas;
        for (int i = 0; i < static_cast<int>(nomes.size()); i++)
            if (ui_.ficha(nome(id, i), { x + (i % colunas) * (fw + 6), topo + (i / colunas) * 38.f, fw, 32 }, nomes[i], i == escolhida)) return i;
        return -1;
    };
    switch (a.tipo) {
    case acao::TECLA: {
        constexpr std::pair<int, const wchar_t*> MODS[] = { { acao::CTRL, L"Ctrl" }, { acao::SHIFT, L"Shift" }, { acao::ALT, L"Alt" }, { acao::WIN, L"Win" } };
        for (int i = 0; i < 4; i++) if (ui_.ficha(nome(L"mod", i), { x + i * 66.f, y, 60, 30 }, MODS[i].second, a.mods & MODS[i].first)) a.mods ^= MODS[i].first;
        if (ui_.ficha(nome(L"turbo"), { x + 4 * 66 + 10, y, 130, 30 }, L"Repetir rápido", a.turbo)) a.turbo = !a.turbo;
        p_.texto(rotulo(a, mapa_), { x + 410, y, w - 410, 30 }, 15, TEXTO, 700, Lado::Direita);
        ui_.opcoes(nome(L"grupoAlvo"), { x, y + 40, w, 32 }, std::vector<std::wstring>(GRUPOS_ALVO.begin(), GRUPOS_ALVO.end()), grupo_);
        const float fw = (w - 8 * 5) / 9;
        int n = 0;
        for (const Alvo& t : alvos()) {
            if (t.grupo != grupo_) continue;
            if (ui_.ficha(nome(L"alvo", t.codigo), { x + (n % 9) * (fw + 5), y + 82 + (n / 9) * 33.f, fw, 28 }, t.nome, a.codigo == t.codigo)) a.codigo = t.codigo;
            n++;
        }
        break;
    }
    case acao::CAMADA: case acao::TRAVA: {
        p_.texto(L"Só enquanto estiver apertada", { x, y, w, 20 }, 13, FRACO);
        const int seg = fichas(L"camadaSegura", { L"Camada 1", L"Camada 2", L"Camada 3" }, 3, y + 24, a.tipo == acao::CAMADA ? a.codigo - 1 : -1);
        if (seg >= 0) a = { acao::CAMADA, seg + 1 };
        p_.texto(L"Travar: um toque liga, outro desliga", { x, y + 76, w, 20 }, 13, FRACO);
        const int tra = fichas(L"camadaTrava", { L"Camada 1", L"Camada 2", L"Camada 3" }, 3, y + 100, a.tipo == acao::TRAVA ? a.codigo - 1 : -1);
        if (tra >= 0) a = { acao::TRAVA, tra + 1 };
        p_.texto(a.codigo && a.codigo != camadaVista_ ? L"Agora clique em “Cam. " + std::to_wstring(a.codigo) + L"”, à esquerda, e diga o que as outras teclas fazem nela." : std::wstring(L"Quem chama uma camada fica na Normal. Ao escolher, eu mudo para lá."), { x, y + 152, w, 40 }, 13, FRACO, 400, Lado::Esquerda, true);
        break;
    }
    case acao::TEXTO: {
        const bool enter = !a.texto.empty() && a.texto.back() == L'\n';
        std::wstring t = enter ? a.texto.substr(0, a.texto.size() - 1) : a.texto;
        ui_.campo(nome(L"campoTexto"), { x, y, w, 38 }, t, L"Escreva ou cole o texto aqui");
        bool fim = enter;
        if (ui_.ficha(nome(L"enterFim"), { x, y + 48, 170, 30 }, L"Apertar Enter no fim", enter)) fim = !fim;
        a.texto = t + (fim ? L"\n" : L"");
        p_.texto(L"{data} e {hora} viram a data e a hora do momento. O texto fica salvo sem proteção neste PC: não ponha senhas.", { x, y + 92, w, 44 }, 13, FRACO, 400, Lado::Esquerda, true);
        break;
    }
    case acao::ABRIR:
        ui_.campo(nome(L"campoAbrir"), { x, y, w - 126, 38 }, a.texto, L"Cole um site ou o caminho de um programa");
        if (ui_.botao(nome(L"procurar"), { x + w - 116, y, 116, 38 }, L"Procurar…")) procurar_ = true;
        p_.texto(L"Exemplos: youtube.com, C:\\Jogos, notepad, spotify:", { x, y + 48, w, 22 }, 13, FRACO);
        break;
    case acao::MACRO: {
        if (mapa_.macros.empty()) {
            p_.texto(L"Você ainda não tem macros.", { x, y, w, 22 }, 13, FRACO);
            if (ui_.botao(nome(L"criarMacro"), { x, y + 32, 180, 38 }, L"Criar uma macro", true)) vista_ = 2;
            break;
        }
        std::vector<std::wstring> nomes;
        int esta = -1;
        for (size_t i = 0; i < mapa_.macros.size(); i++) { nomes.push_back(mapa_.macros[i].nome); if (mapa_.macros[i].id == a.codigo) esta = static_cast<int>(i); }
        if (const int i = fichas(L"qualMacro", nomes, 4, y, esta); i >= 0) a.codigo = mapa_.macros[i].id;
        break;
    }
    case acao::MOUSE:
        if (const int i = fichas(L"botaoMouse", { L"Clique esquerdo", L"Clique direito", L"Clique do meio", L"Voltar", L"Avançar", L"Rolar para cima", L"Rolar para baixo" }, 4, y, a.codigo); i >= 0) a.codigo = i;
        break;
    case acao::LUZES:
        if (const int i = fichas(L"comandoLuz", { L"Ligar e desligar", L"Próximo modo", L"Próxima paleta", L"Mais brilho", L"Menos brilho", L"Me surpreenda", L"Foco de 25 min" }, 4, y, a.codigo); i >= 0) a.codigo = i;
        break;
    }
}

void Paginas::verProntas(Caixa c) {
    const float w = (c.w - 36) / 4, h = std::min((c.h - 12) / 2, 172.f);
    Perfil& f = mapa_.perfis[perfil_];
    int i = 0;
    for (const Pronta& p : prontas()) {
        const Caixa b{ c.x + (i % 4) * (w + 12), c.y + (i / 4) * (h + 12), w, h };
        const bool usa = emUso(p, f);
        painel(b);
        if (usa) p_.borda(b, 0x3DDC97, 14, 1.5f);
        p_.texto(p.nome, { b.x + 16, b.y + 12, w - 32, 22 }, 15, TEXTO, 700);
        p_.texto(p.explica, { b.x + 16, b.y + 38, w - 32, h - 92 }, 12.5f, FRACO, 400, Lado::Esquerda, true);
        if (ui_.botao(nome(L"pronta", i), { b.x + 14, b.y + h - 46, w - 28, 34 }, usa ? L"Tirar" : L"Usar", !usa)) {
            if (usa) tirarPronta(p, f);
            else { aplicarPronta(p, f); mapa_.ligado = true; }
            camadaVista_ = p.itens.back().camada;
        }
        i++;
    }
}

void Paginas::verMacros(Caixa c) {
    const Caixa um{ c.x, c.y, 236, c.h }, dois{ c.x + 248, c.y, c.w - 248, c.h };
    painel(um); painel(dois);
    p_.texto(L"Macros", { um.x + 16, um.y + 12, 120, 24 }, 16, TEXTO, 700);
    const bool gravando = gancho_.gravando();
    if (mapa_.macros.size() < 16 && !gravando && ui_.botao(nome(L"novaMacro"), { um.x + um.w - 92, um.y + 10, 78, 28 }, L"Nova")) {
        int id = 1;
        for (const Macro& m : mapa_.macros) id = std::max(id, m.id + 1);
        mapa_.macros.push_back({ id, L"Macro " + std::to_wstring(id) });
        macro_ = static_cast<int>(mapa_.macros.size()) - 1;
        passo_ = -1; rolagem_ = 0;
    }
    const float fw = (um.w - 38) / 2;
    for (int i = 0; i < static_cast<int>(mapa_.macros.size()); i++)
        if (ui_.ficha(nome(L"macro", mapa_.macros[i].id), { um.x + 16 + (i % 2) * (fw + 6), um.y + 50 + (i / 2) * 36.f, fw, 30 }, mapa_.macros[i].nome, i == macro_) && !gravando) { macro_ = i; passo_ = -1; rolagem_ = 0; }

    const float x = dois.x + 18, w = dois.w - 36;
    if (mapa_.macros.empty()) {
        p_.texto(L"Grave uma sequência de teclas", { x, dois.y + 16, w, 24 }, 16, TEXTO, 700);
        p_.texto(L"Clique em “Nova”, depois em “Gravar”, aperte as teclas e pare. Para usar, volte em “Teclas”, escolha uma tecla e marque “Macro”. Em jogos online, macros podem ser proibidas.",
                 { x, dois.y + 44, w, 70 }, 13, FRACO, 400, Lado::Esquerda, true);
        return;
    }
    macro_ = std::clamp(macro_, 0, static_cast<int>(mapa_.macros.size()) - 1);
    Macro& m = mapa_.macros[macro_];
    float y = dois.y + 12;
    ui_.campo(nome(L"nomeMacro", m.id), { x, y, w - 366, 34 }, m.nome, L"Nome");
    if (ui_.botao(nome(L"gravar"), { x + w - 356, y, 116, 34 }, gravando ? L"Parar" : L"Gravar", true, gravando ? 0xE71A : 0xE7C8)) {
        if (gravando) pararGravacao(); else gancho_.gravar(true);
        passo_ = -1; rolagem_ = 0;
    }
    if (ui_.botao(nome(L"testarMacro"), { x + w - 232, y, 128, 34 }, gancho_.executor.tocando() ? L"Parar teste" : L"Testar em 3 s") && !gravando) { if (gancho_.executor.tocando()) gancho_.executor.parar(); else gancho_.executor.tocar(m, 3000); }
    if (ui_.botao(nome(L"apagarMacro"), { x + w - 96, y, 96, 34 }, L"Apagar") && !gravando) {
        const int id = m.id;
        for (Perfil& p : mapa_.perfis) for (auto& camada : p.camadas) for (Gestos& g : camada) for (Acao& a : g) if (a.tipo == acao::MACRO && a.codigo == id) a = {};
        mapa_.macros.erase(mapa_.macros.begin() + macro_);
        macro_ = std::max(0, macro_ - 1);
        passo_ = -1;
        return;
    }
    y += 44;
    ui_.opcoes(nome(L"modoMacro"), { x, y, 416, 32 }, { L"Uma vez", L"Várias vezes", L"Enquanto segura", L"Liga e desliga" }, m.modo);
    if (m.modo == acao::VEZES) {
        if (ui_.botao(nome(L"menosVezes"), { x + 424, y, 26, 32 }, L"−")) m.vezes = std::max(1, m.vezes - 1);
        p_.texto(std::to_wstring(m.vezes), { x + 450, y, 30, 32 }, 14, TEXTO, 600, Lado::Meio);
        if (ui_.botao(nome(L"maisVezes"), { x + 480, y, 26, 32 }, L"+")) m.vezes = std::min(999, m.vezes + 1);
    }
    if (ui_.ficha(nome(L"semPausas"), { x + w - 104, y, 104, 32 }, L"Sem pausas", m.rapida)) m.rapida = !m.rapida;
    y += 42;

    const std::vector<Passo> vivos = gravando ? gancho_.gravados() : std::vector<Passo>{};
    const std::vector<Passo>& passos = gravando ? vivos : m.passos;
    const Caixa area{ x, y, w, dois.y + dois.h - y - 54 };
    p_.caixa(area, FUNDO, 10);
    const int colunas = std::max(1, static_cast<int>((w - 12) / 74)), total = static_cast<int>(passos.size());
    const float altura = static_cast<float>((total + colunas - 1) / colunas) * 32, sobra = std::max(0.f, altura - area.h + 12);
    if (area.tem(ui_.mouse().x, ui_.mouse().y)) rolagem_ -= ui_.mouse().roda * 48;
    rolagem_ = gravando ? sobra : std::clamp(rolagem_, 0.f, sobra);
    p_.recortar(area);
    for (int i = 0; i < total; i++) {
        const Caixa b{ x + 8 + (i % colunas) * 74.f, area.y + 8 + (i / colunas) * 32.f - rolagem_, 69, 27 };
        if (b.y > area.y + area.h || b.y + b.h < area.y) continue;
        const Passo& p = passos[i];
        constexpr const wchar_t* CLIQUES[] = { L"Clique", L"Cl. dir.", L"Cl. meio" };
        const std::wstring t = p.tipo == acao::ESPERA ? std::to_wstring(p.valor) + L" ms" : p.tipo == acao::CLIQUE ? CLIQUES[std::clamp(p.valor, 0, 2)]
                             : nomeAlvo(p.valor) + (p.tipo == acao::DESCE ? L" ▼" : L" ▲");
        const bool dentro = area.tem(ui_.mouse().x, ui_.mouse().y);
        if (dentro ? ui_.ficha(nome(L"passo", i), b, t, i == passo_) : false) passo_ = i;
        if (!dentro) { p_.caixa(b, i == passo_ ? 0x2C2747 : p.tipo == acao::ESPERA ? 0x181A21 : RELEVO, 8); p_.texto(t, { b.x + 4, b.y, b.w - 8, b.h }, 12.5f, p.tipo == acao::ESPERA ? FRACO : 0xBFC4D0, 400, Lado::Meio); }
    }
    p_.fimRecorte();
    if (!total) p_.texto(gravando ? L"Gravando: aperte as teclas. Não grave senhas." : L"Clique em “Gravar” e aperte as teclas.", area, 14, gravando ? 0xFF8FA0 : FRACO, 500, Lado::Meio);
    if (gravando) { p_.texto(L"Gravando. Tudo o que você apertar entra na macro; não grave senhas.", { x, area.y + area.h + 10, w, 34 }, 13, 0xFF8FA0, 500); return; }

    y = area.y + area.h + 10;
    const auto inserir = [&](Passo p) { const int onde = passo_ >= 0 && passo_ < total ? passo_ + 1 : total; m.passos.insert(m.passos.begin() + onde, p); passo_ = onde; };
    if (ui_.botao(nome(L"maisEspera"), { x, y, 92, 32 }, L"+ Espera")) inserir({ acao::ESPERA, 100 });
    if (ui_.botao(nome(L"maisClique"), { x + 98, y, 92, 32 }, L"+ Clique")) inserir({ acao::CLIQUE, 0 });
    if (passo_ < 0 || passo_ >= static_cast<int>(m.passos.size())) { p_.texto(L"Clique em um passo para mudar ou apagar.", { x + 204, y, w - 204, 32 }, 13, FRACO); return; }
    Passo& p = m.passos[passo_];
    if (p.tipo == acao::ESPERA) ui_.barra(nome(L"tempoPasso"), { x + 206, y - 6, w - 206 - 124, 40 }, L"Espera", p.valor, 1, std::max(1000, p.valor), std::to_wstring(p.valor) + L" ms");
    else if (p.tipo == acao::CLIQUE) ui_.opcoes(nome(L"qualClique"), { x + 206, y, 250, 32 }, { L"Esquerdo", L"Direito", L"Meio" }, p.valor);
    if (ui_.botao(nome(L"apagarPasso"), { x + w - 112, y, 112, 32 }, L"Apagar passo")) { m.passos.erase(m.passos.begin() + passo_); passo_ = std::min(passo_, static_cast<int>(m.passos.size()) - 1); }
}

void Paginas::verPerfis(Caixa c) {
    const float w = (c.w - 12) / 2;
    const Caixa um{ c.x, c.y, w, c.h }, dois{ c.x + w + 12, c.y, w, c.h };
    painel(um); painel(dois);
    p_.texto(L"Usados há pouco", { um.x + 18, um.y + 12, w - 36, 24 }, 16, TEXTO, 700);
    p_.texto(L"Crie teclas só para um programa. Elas começam iguais às de todos e entram sozinhas quando ele estiver na frente.", { um.x + 18, um.y + 38, w - 36, 38 }, 12.5f, FRACO, 400, Lado::Esquerda, true);
    float y = um.y + 86;
    int n = 0;
    for (const std::wstring& prog : r_.recentes) {
        const auto i = std::find_if(mapa_.perfis.begin() + 1, mapa_.perfis.end(), [&](const Perfil& p) { return !_wcsicmp(p.programa.c_str(), prog.c_str()); });
        const bool tem = i != mapa_.perfis.end();
        p_.texto(prog, { um.x + 18, y, w - 150, 34 }, 14, TEXTO);
        if ((tem || mapa_.perfis.size() < 8) && ui_.botao(nome(L"criarPerfil", n++), { um.x + w - 118, y, 100, 32 }, tem ? L"Editar" : L"Criar")) {
            if (tem) perfil_ = static_cast<int>(i - mapa_.perfis.begin());
            else { Perfil novo = mapa_.perfis[0]; novo.programa = prog; mapa_.perfis.push_back(novo); perfil_ = static_cast<int>(mapa_.perfis.size()) - 1; }
            if (tem) vista_ = 0;
            break;
        }
        y += 40;
    }
    p_.texto(L"Teclas por programa", { dois.x + 18, dois.y + 12, w - 36, 24 }, 16, TEXTO, 700);
    p_.texto(L"“Pausar” deixa as teclas originais naquele programa. Use em jogos com anti-cheat.", { dois.x + 18, dois.y + 38, w - 36, 38 }, 12.5f, FRACO, 400, Lado::Esquerda, true);
    y = dois.y + 86;
    int apagar = 0;
    for (int i = 0; i < static_cast<int>(mapa_.perfis.size()); i++, y += 35) {
        Perfil& p = mapa_.perfis[i];
        if (ui_.ficha(nome(L"perfil", i), { dois.x + 16, y, w - (i ? 172 : 32), 30 }, i ? p.programa : L"Todos os programas", i == perfil_)) { perfil_ = i; teclaVista_ = -1; }
        if (!i) continue;
        if (ui_.ficha(nome(L"pausar", i), { dois.x + w - 150, y, 88, 30 }, p.pausado ? L"Pausado" : L"Pausar", p.pausado)) p.pausado = !p.pausado;
        const Caixa b{ dois.x + w - 54, y, 34, 30 };
        const uint32_t id = nome(L"tirarPerfil", i);
        if (ui_.clique(id, b)) apagar = i;
        p_.caixa(b, RELEVO, 8, ui_.anima(id, ui_.sobre(id, b) ? 1.f : 0.f));
        p_.icone(0xE74D, b, 14, FRACO);
    }
    if (apagar) { mapa_.perfis.erase(mapa_.perfis.begin() + apagar); perfil_ = 0; }
}
