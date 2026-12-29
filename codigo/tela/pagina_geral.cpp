// As páginas gerais: por programa e ajustes.
#include "tela/paginas.h"
#include "nucleo/idioma.h"
#include "saida/inicio.h"
using namespace tema;

std::wstring nomePrograma(const std::wstring& arquivo) {
    std::wstring n = arquivo;
    if (n.size() > 4 && !_wcsicmp(n.c_str() + n.size() - 4, L".exe")) n.resize(n.size() - 4);
    if (!n.empty()) n[0] = static_cast<wchar_t>(towupper(n[0]));
    return cru(n);
}

// Uma linha por programa, com as luzes e as teclas dele lado a lado.
void Paginas::programas(Caixa c) {
    painel(c);
    std::vector<std::wstring> nomes;
    const auto por = [&](const std::wstring& n) { if (!n.empty() && std::none_of(nomes.begin(), nomes.end(), [&](const std::wstring& x) { return !_wcsicmp(x.c_str(), n.c_str()); })) nomes.push_back(n); };
    for (const Regra& r : a_.regras) por(r.programa);
    for (const Perfil& p : mapa_.perfis) por(p.programa);
    for (const std::wstring& r : r_.recentes) por(r);

    const float x = c.x + 20, xl = c.x + c.w * .25f, xt = c.x + c.w * .63f, wl = xt - xl - 24, wt = c.x + c.w - 20 - xt;
    p_.texto(L"Programa", { x, c.y + 16, 200, 20 }, 13, FRACO, 600);
    p_.texto(L"Luzes", { xl, c.y + 16, 200, 20 }, 13, FRACO, 600);
    p_.texto(L"Teclas", { xt, c.y + 16, 200, 20 }, 13, FRACO, 600);
    if (nomes.empty()) {
        p_.texto(L"Abra um programa e volte aqui", { c.x, c.y + 130, c.w, 26 }, 18, TEXTO, 600, Lado::Meio);
        p_.texto(L"Os que você usou há pouco aparecem nesta lista, sem precisar procurar.", { c.x, c.y + 160, c.w, 22 }, 13, FRACO, 400, Lado::Meio);
        return;
    }
    const int cabem = std::max(1, static_cast<int>((c.h - 90) / 58)), total = static_cast<int>(nomes.size());
    desce_ = std::clamp(desce_ - static_cast<int>(ui_.mouse().roda), 0, std::max(0, total - cabem));
    for (int i = desce_; i < std::min(total, desce_ + cabem); i++) {
        const std::wstring prog = nomes[i];
        const float y = c.y + 46 + (i - desce_) * 58.f;
        p_.caixa({ c.x + 12, y, c.w - 24, 1 }, BORDA);
        p_.texto(nomePrograma(prog), { x, y + 1, xl - x - 12, 57 }, 14.5f, TEXTO, 600);

        const auto regra = std::find_if(a_.regras.begin(), a_.regras.end(), [&](const Regra& r) { return !_wcsicmp(r.programa.c_str(), prog.c_str()); });
        const bool tem = regra != a_.regras.end();
        p_.texto(tem ? resumo(regra->visual) : L"As de sempre", { xl, y + 1, wl - (tem ? 186 : 180), 57 }, 13, tem ? TEXTO : FRACO);
        if (tem) {
            const bool tirar = ui_.botao(nome(L"tirarLuz", i), { xl + wl - 72, y + 12, 72, 34 }, L"Tirar");
            if (ui_.botao(nome(L"trocarLuz", i), { xl + wl - 180, y + 12, 100, 34 }, L"Usar atuais")) regra->visual = a_.visual;
            if (tirar) a_.regras.erase(regra);
        } else if (a_.regras.size() < 7 && ui_.botao(nome(L"guardarLuz", i), { xl + wl - 172, y + 12, 172, 34 }, L"Guardar as de agora")) a_.regras.push_back({ prog, a_.visual });

        const auto perfil = std::find_if(mapa_.perfis.begin() + 1, mapa_.perfis.end(), [&](const Perfil& p) { return !_wcsicmp(p.programa.c_str(), prog.c_str()); });
        const bool existe = perfil != mapa_.perfis.end();
        int modo = !existe ? 0 : perfil->pausado ? 2 : 1;
        const bool editar = modo == 1;
        if (ui_.opcoes(nome(L"teclasDe", i), { xt, y + 12, wt - 78, 34 }, { L"De sempre", L"Próprias", L"Desligadas" }, modo)) {
            if (!modo) { mapa_.perfis.erase(perfil); perfil_ = 0; }
            else if (existe) perfil->pausado = modo == 2;
            else if (mapa_.perfis.size() < 8) { Perfil novo = mapa_.perfis[0]; novo.programa = prog; novo.pausado = modo == 2; mapa_.perfis.push_back(novo); }
        } else if (editar && ui_.botao(nome(L"editarTeclas", i), { xt + wt - 68, y + 12, 68, 34 }, L"Editar", true)) {
            perfil_ = static_cast<int>(perfil - mapa_.perfis.begin());
            camadaVista_ = 0; teclaVista_ = funcao_ = -1;
            pagina = MUDAR;
        }
    }
    p_.texto(total > cabem ? L"Role para ver mais. Em jogos com anti-cheat, deixe as teclas em “Desligadas”." : L"Em jogos com anti-cheat, deixe as teclas em “Desligadas”.", { x, c.y + c.h - 36, c.w - 40, 22 }, 13, FRACO);
}

void Paginas::ajustes(Caixa c) {
    if (!inicioLido_) { inicio_ = abreComWindows(); inicioLido_ = true; }
    querSons_ = true;
    const float w = (c.w - 24) / 3, h = std::min(c.h - 232, 430.f), l = w - 36;
    const Caixa um{ c.x, c.y, w, h }, dois{ c.x + w + 12, c.y, w, h }, tres{ c.x + 2 * w + 24, c.y, w, h }, baixo{ c.x, c.y + h + 12, c.w, 220 };
    painel(um); painel(dois); painel(tres); painel(baixo);

    float x = um.x + 18, y = um.y + 14;
    p_.texto(L"Luzes", { x, y, l, 22 }, 17, TEXTO, 700);
    p_.texto(L"Apagar com o PC parado por", { x, y + 32, l, 20 }, 13, FRACO);
    constexpr int TEMPOS[] = { 0, 5, 10, 30 };
    int t = static_cast<int>(std::find(std::begin(TEMPOS), std::end(TEMPOS), a_.dormir) - std::begin(TEMPOS));
    if (t > 3) t = -1;
    if (ui_.opcoes(nome(L"dormir"), { x, y + 56, l, 36 }, { L"Nunca", L"5", L"10", L"30 min" }, t)) a_.dormir = TEMPOS[t];
    ui_.chave(nome(L"bloqueado"), { x, y + 108, l, 44 }, L"Apagar ao bloquear o PC", L"Volta quando você entrar", a_.apagarBloqueado);
    p_.texto(L"Movimento das luzes", { x, y + 166, l, 20 }, 13, FRACO);
    int f = a_.fluidez >= 60;
    if (ui_.opcoes(nome(L"fluidez"), { x, y + 190, l, 36 }, { L"Normal", L"Mais liso" }, f)) a_.fluidez = f ? 60 : 30;
    ui_.chave(nome(L"noite"), { x, y + 242, l, 44 }, L"Luz mais fraca à noite", L"Das 23h às 7h", a_.noite);
    if (a_.noite) ui_.barra(nome(L"brilhoNoite"), { x, y + 298, l, 44 }, L"Brilho à noite", a_.brilhoNoite, 0, 100, std::to_wstring(a_.brilhoNoite) + L"%");

    x = dois.x + 18;
    p_.texto(L"Teclas", { x, y, l, 22 }, 17, TEXTO, 700);
    ui_.barra(nome(L"prazoGeral"), { x, y + 32, l, 42 }, L"Conta como segurar após", mapa_.prazo, 100, 500, std::to_wstring(mapa_.prazo) + L" ms");
    ui_.chave(nome(L"acender"), { x, y + 88, l, 44 }, L"Acender combinações", L"Só as teclas que mudam", mapa_.acender);
    ui_.chave(nome(L"cola"), { x, y + 142, l, 44 }, L"Cola na tela", L"Mostra o que cada tecla faz", mapa_.cola);
    if (mapa_.cola) {
        p_.texto(L"Lugar", { x, y + 196, l, 20 }, 13, FRACO);
        ui_.opcoes(nome(L"colaLugar"), { x, y + 218, l, 34 }, { L"Embaixo", L"Em cima", L"Canto" }, mapa_.colaLugar);
        p_.texto(L"Tamanho", { x, y + 262, l, 20 }, 13, FRACO);
        ui_.opcoes(nome(L"colaTamanho"), { x, y + 284, l, 34 }, { L"Pequena", L"Média", L"Grande" }, mapa_.colaTamanho);
        if (ui_.botao(nome(L"verCola"), { x, y + 334, l, 36 }, L"Ver como fica", false, 0xE890)) verCola_ = true;
    }

    somDeOnde({ tres.x, tres.y, tres.w, tres.h - 70 });
    x = tres.x + 18;
    const float my = tres.y + tres.h - 62;
    p_.caixa({ x, my - 8, l, 1 }, BORDA);
    p_.texto(L"Microfone das teclas", { x, my + 2, l - 84, 20 }, 13.5f, TEXTO, 600);
    p_.texto(nomeMicrofone(), { x, my + 22, l - 84, 20 }, 12, FRACO);
    if (ui_.botao(nome(L"trocarMicAjustes"), { x + l - 76, my + 5, 76, 34 }, L"Trocar")) janelinha_ = MICROFONE;

    x = baixo.x + 18; y = baixo.y + 14;
    p_.texto(L"Atalhos", { x, y, 300, 22 }, 17, TEXTO, 700);
    constexpr std::pair<const wchar_t*, const wchar_t*> ATALHOS[] = {
        { L"Ctrl + Alt + Shift + L", L"Liga e desliga as luzes" }, { L"Ctrl + Alt + Shift + M", L"Próximo efeito" }, { L"Ctrl + Alt + Shift + P", L"Próximas cores" },
        { L"Ctrl + Alt + Shift + S", L"Me surpreenda" }, { L"Ctrl + Alt + Shift + K", L"Liga e desliga as trocas de tecla" }, { L"Ctrl + Alt + Shift + 1 a 8", L"Escolhe o perfil" }, { L"Esc cinco vezes", L"Emergência: desliga as trocas" } };
    for (int i = 0; i < 7; i++) {
        const float ly = y + 30 + i * 24.f;
        p_.caixa({ x, ly, 176, 21 }, RELEVO, 6);
        p_.texto(ATALHOS[i].first, { x, ly, 176, 21 }, 12, 0xBFC4D0, 600, Lado::Meio);
        p_.texto(ATALHOS[i].second, { x + 188, ly, 236, 21 }, 13, TEXTO);
    }
    x = baixo.x + baixo.w * .56f;
    const float wp = baixo.x + baixo.w - 20 - x;
    p_.texto(L"Programa", { x, y, wp, 22 }, 17, TEXTO, 700);
    if (ui_.chave(nome(L"inicio"), { x, y + 30, wp, 44 }, L"Abrir com o Windows", L"Começa perto do relógio", inicio_) && guardar_) { abrirComWindows(inicio_); inicio_ = abreComWindows(); }
    p_.texto(L"Privacidade", { x, y + 88, wp, 22 }, 17, TEXTO, 700);
    p_.texto(L"O programa só percebe as teclas com uma reação, no efeito Calor ou com as trocas ligadas. Nada é guardado nem enviado, fora as macros que você grava. O microfone nunca é ouvido.",
             { x, y + 114, wp, 80 }, 13, FRACO, 400, Lado::Esquerda, true);
}

std::wstring Paginas::nomeMicrofone() const {
    for (const MicrofoneLigado& m : sons_.microfones()) if (m.id == a_.microfone) return m.nome;
    return a_.microfone.empty() ? L"Padrão do Windows" : L"Escolhido, mas desligado";
}

// Abre sozinho na primeira vez em uma página de teclas; depois, pelo botão "Jogos online" no alto delas.
void Paginas::avisoJogos(Caixa c) {
    const float x = c.x + 24, w = c.w - 48;
    p_.icone(0xE7BA, { x, c.y + 18, 24, 28 }, 19, 0xFFB13D);
    p_.texto(L"Cuidado com banimentos em jogos", { x + 34, c.y + 18, w - 64, 28 }, 18, TEXTO, 700);
    p_.texto(L"Alguns jogos online proíbem macros, repetição rápida e até troca de teclas. O anti-cheat pode perceber o Teclume, e você pode ser expulso da partida ou perder a conta.",
             { x, c.y + 58, w, 62 }, 13.5f, 0xBFC4D0, 400, Lado::Esquerda, true);
    const Caixa risco{ x, c.y + 130, w, 66 };
    p_.caixa(risco, 0xFFB13D, 10, .1f);
    p_.texto(L"Mais risco: macros e repetição rápida.", { risco.x + 16, risco.y + 10, w - 32, 22 }, 13.5f, 0xFFD9A0, 600);
    p_.texto(L"Menos risco, mas não zero: trocar uma tecla por outra.", { risco.x + 16, risco.y + 34, w - 32, 22 }, 13.5f, 0xE6DCC8);
    p_.texto(L"Confira as regras do jogo antes. Em “Por programa” dá para desligar as trocas só nele. Para não arriscar, saia do Teclume antes de jogar.",
             { x, c.y + 210, w, 62 }, 13.5f, 0xBFC4D0, 400, Lado::Esquerda, true);
    const float bw = (w - 10) / 2, by = c.y + c.h - 66;
    if (ui_.botao(nome(L"entendi"), { x, by, bw, 42 }, L"Entendi", true)) janelinha_ = 0;
    if (ui_.botao(nome(L"irProgramas"), { x + bw + 10, by, bw, 42 }, L"Abrir “Por programa”")) { pagina = PROGRAMAS; janelinha_ = 0; }
}

// O teclado não diz o modelo ao Windows. Sem um "sim" aqui, nenhuma cor é enviada.
void Paginas::qualTeclado(Caixa c) {
    const float x = c.x + 24, w = c.w - 48;
    p_.texto(L"O seu teclado é o Machenike K500-B61?", { x, c.y + 18, w - 30, 28 }, 18, TEXTO, 700);
    p_.texto(L"O teclado não informa o modelo ao programa. Confira na caixa ou na etiqueta embaixo dele.", { x, c.y + 54, w, 40 }, 13.5f, 0xBFC4D0, 400, Lado::Esquerda, true);
    const Caixa aviso{ x, c.y + 104, w, 76 };
    p_.caixa(aviso, 0xFFB13D, 10, .1f);
    p_.icone(0xE7BA, { aviso.x + 12, aviso.y + 12, 24, 24 }, 17, 0xFFB13D);
    p_.texto(L"Só responda sim se tiver certeza. As luzes foram testadas apenas nesse modelo, e teclados parecidos já pararam de funcionar com comandos errados de outros programas.",
             { aviso.x + 46, aviso.y + 11, aviso.w - 60, 60 }, 13, 0xE6DCC8, 400, Lado::Esquerda, true);
    const float bw = (w - 10) / 2, by = c.y + 196;
    if (ui_.botao(nome(L"eK500"), { x, by, bw, 42 }, L"Sim, é o K500-B61")) { a_.modelo = E_K500; janelinha_ = 0; }
    if (ui_.botao(nome(L"outroTeclado"), { x + bw + 10, by, bw, 42 }, L"Não, ou não sei")) { a_.modelo = OUTRO_TECLADO; janelinha_ = 0; }
    p_.texto(a_.modelo == E_K500 ? L"Resposta de agora: sim. Trocou de teclado? Responda de novo." : a_.modelo == OUTRO_TECLADO ? L"Resposta de agora: não. As luzes do teclado não são tocadas." : L"Sem o sim, as luzes do teclado não são tocadas.",
             { x, by + 56, w, 20 }, 13, FRACO);
    p_.texto(L"Mudar teclas, macros e volume não dependem disso.", { x, by + 80, w, 20 }, 13, FRACO);
}

void Paginas::qualIdioma(Caixa c) {
    p_.texto(L"Idioma", { c.x + 20, c.y + 16, c.w - 80, 26 }, 17, TEXTO, 700);
    for (int i = 0; i < N_IDIOMAS; i++) {
        const Caixa b{ c.x + 16, c.y + 60 + i * 40.f, c.w - 32, 36 };
        const uint32_t id = nome(L"qualIdioma", i);
        const bool esta = i == a_.idioma;
        if (ui_.clique(id, b)) { usarIdioma(a_.idioma = i); janelinha_ = 0; }
        p_.caixa(b, esta ? 0x2C2747 : RELEVO, 9, esta ? 1.f : .5f + .5f * ui_.anima(id, ui_.sobre(id, b) ? 1.f : 0.f));
        if (esta) p_.borda(b, DESTAQUE, 9, 1.5f);
        p_.texto(i ? nomeIdioma(i) : L"O mesmo do Windows", { b.x + 14, b.y, b.w - 130, b.h }, 14, TEXTO, esta ? 600 : 400);
        if (!i) p_.texto(nomeIdioma(idiomaDoWindows()), { b.x + 14, b.y, b.w - 28, b.h }, 12.5f, FRACO, 400, Lado::Direita);
    }
}

// Qual microfone as teclas cortam. Trocar aqui não muda o microfone usado pelos programas.
void Paginas::qualMicrofone(Caixa c) {
    querSons_ = true;
    const float x = c.x + 20, w = c.w - 40;
    p_.texto(L"Qual microfone as teclas cortam?", { x, c.y + 16, w - 40, 26 }, 17, TEXTO, 700);
    p_.texto(L"Escolha o mesmo que o Discord ou o jogo usa.", { x, c.y + 42, w, 20 }, 13, FRACO);
    auto lista = sons_.microfones();
    if (std::none_of(lista.begin(), lista.end(), [&](const MicrofoneLigado& m) { return m.id == a_.microfone; })) lista.push_back({ a_.microfone, nomeMicrofone() });
    const float passo = std::min(40.f, (c.h - 90) / std::max<size_t>(1, lista.size()));
    for (size_t i = 0; i < lista.size(); i++) {
        const Caixa b{ x - 4, c.y + 76 + i * passo, w + 8, passo - 4 };
        const uint32_t id = nome(L"microfone", static_cast<int>(i));
        const bool esta = lista[i].id == a_.microfone;
        if (ui_.clique(id, b)) { a_.microfone = lista[i].id; janelinha_ = 0; }
        p_.caixa(b, esta ? 0x2C2747 : RELEVO, 9, esta ? 1.f : .5f + .5f * ui_.anima(id, ui_.sobre(id, b) ? 1.f : 0.f));
        if (esta) p_.borda(b, DESTAQUE, 9, 1.5f);
        p_.texto(lista[i].nome, { b.x + 14, b.y, b.w - 100, b.h }, 13.5f, TEXTO, esta ? 600 : 400);
        if (lista[i].emUso) p_.texto(L"em uso", { b.x + 14, b.y, b.w - 28, b.h }, 12.5f, 0x3DDC97, 400, Lado::Direita);
    }
}

// As saídas ligadas, com o volume de cada uma ao vivo para achar a certa. A escolha é sempre de quem usa.
void Paginas::somDeOnde(Caixa c) {
    const float x = c.x + 18, l = c.w - 36;
    p_.texto(L"De onde vem o som", { x, c.y + 14, l - 40, 22 }, 17, TEXTO, 700);
    p_.texto(L"Para os efeitos Música e Álbum", { x, c.y + 38, l, 18 }, 12, FRACO);
    auto lista = saidas_.agora();
    const bool achou = std::any_of(lista.begin(), lista.end(), [&](const SaidaDeSom& s) { return s.id == a_.saidaSom; });
    if (!lista.empty() && !achou) lista.push_back({ a_.saidaSom, L"Escolhida, mas desligada", 0 });
    const float passo = std::min(31.f, (c.h - 70) / std::max<size_t>(1, lista.size()));
    for (size_t i = 0; i < lista.size(); i++) {
        const Caixa b{ c.x + 8, c.y + 62 + i * passo, c.w - 16, passo - 2 };
        const uint32_t id = nome(L"saida", static_cast<int>(i));
        const bool esta = lista[i].id == a_.saidaSom;
        if (ui_.clique(id, b)) a_.saidaSom = lista[i].id;
        p_.caixa(b, esta ? 0x2C2747 : RELEVO, 8, esta ? 1.f : ui_.anima(id, ui_.sobre(id, b) ? 1.f : 0.f));
        const float m = b.y + b.h / 2;
        p_.anel(b.x + 16, m, 6, esta ? DESTAQUE : 0x5A6070, 1.5f);
        if (esta) p_.circulo(b.x + 16, m, 3.2f, DESTAQUE);
        p_.texto(lista[i].nome, { b.x + 30, b.y, b.w - 88, b.h }, 12.5f, esta ? TEXTO : 0xBFC4D0, esta ? 600 : 400);
        p_.caixa({ b.x + b.w - 50, m - 2, 40, 4 }, 0x343946, 2);
        if (lista[i].nivel > .02f) p_.caixa({ b.x + b.w - 50, m - 2, std::max(4.f, 40 * std::min(1.f, lista[i].nivel)), 4 }, 0x3DDC97, 2);
    }
}
