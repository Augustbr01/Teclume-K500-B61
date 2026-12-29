#include "tela/paginas.h"
#include "entrada/digitacao.h"
#include "nucleo/idioma.h"
#include "saida/inicio.h"
using namespace tema;

const std::array<NomeModo, N_MODOS> MODOS = { {
    { L"Tela", L"Cada tecla copia o pedaço da tela que fica na posição dela.", false, false },
    { L"Ambiente", L"O teclado inteiro na cor que mais aparece na tela.", false, false },
    { L"Música", L"Dança com o som que o PC estiver tocando.", true, true },
    { L"Álbum", L"As cores da capa da música, pulsando com o grave.", false, true },
    { L"Onda", L"As cores correm de um lado para o outro.", true, true },
    { L"Aurora", L"Véus de luz que se movem devagar.", true, true },
    { L"Respirar", L"Acende e apaga, trocando de cor a cada respiração.", true, true },
    { L"Degradê", L"As cores paradas, da esquerda para a direita.", true, false },
    { L"Fogo", L"Chamas que sobem da fileira do espaço.", true, true },
    { L"Chuva", L"Gotas que caem com rastro.", true, true },
    { L"Estrelas", L"Teclas que piscam ao acaso.", true, true },
    { L"Lava", L"Manchas de cor que se misturam.", true, true },
    { L"Varredura", L"Um feixe que vai e volta.", true, true },
    { L"Sistema", L"De cima para baixo: processador, placa de vídeo, memória e temperatura da placa.", false, false },
    { L"Calor", L"As teclas que você mais usa esquentam e depois esfriam.", false, false },
    { L"Desenho", L"As cores que você pintou, tecla por tecla.", false, false },
} };

void escolherModo(Ajustes& a, int m, bool semSom) {
    Visual& v = semSom ? a.silencio.visual : a.visual;
    if (semSom) {
        a.silencio.ligado = true;
        if (v.minhas == Visual{}.minhas) v.minhas = a.visual.minhas;  // ainda as de fábrica: começa das que a pessoa montou
    }
    v.modo = m; v.paleta = a.paletaDoModo[m];
}

void surpreender(Ajustes& a, bool semSom) {
    static std::mt19937 dado{ std::random_device{}() };
    const auto sorte = [](int de, int ate) { return std::uniform_int_distribution<int>(de, ate)(dado); };
    int m;
    do m = sorte(ONDA, VARREDURA); while (m == a.visual.modo || (semSom && m == a.silencio.visual.modo));
    a.paletaDoModo[m] = sorte(0, minhasCores() - 1);
    escolherModo(a, m, semSom);
    (semSom ? a.silencio.visual : a.visual).velocidade = sorte(30, 70);
    if (semSom) return;
    a.visual.reacao = sorte(BRILHO, CRUZ);
    a.visual.corReacao = sorte(0, 2);
}

std::wstring nomeTecla(int k, bool longo) {
    const std::string n = TECLAS[k].nome;
    if (n == "Space") return tr(L"Espaço");
    if (n == "App") return tr(L"Menu");
    if (n == "CapsLock") return longo ? L"Caps Lock" : L"CapsLock";
    if (n == "Backspace") return longo ? L"Backspace" : L"Back";
    std::wstring w(n.begin(), n.end());
    if (n.size() < 3 || (n[0] != 'L' && n[0] != 'R') || n[1] < 'A' || n[1] > 'Z') return w;
    w.erase(0, 1);
    return longo && w != L"Win" ? trf(n[0] == 'L' ? L"{} esquerdo" : L"{} direito", w) : w;
}

bool Paginas::iniciar() {
    for (int i : { 16, 17, 29, 29, 29, 30, 31, 32, 35, 36, 45, 47, 56, 56, 56, 56 }) for (int n = 0; n < 2; n++) (*minis_)[CALOR].efeitos.apertou(i);
    Ajustes a = motor_.ajustes();
    if (guardar_) { mapa_ = abrirMapa(); conjuntos_ = abrirConjuntos(a, mapa_); }
    else { conjuntos_.lista.emplace_back(); conjuntos_.lista[0].nome = tr(L"Principal"); a.perfil = mapa_.dono = 1; }
    motor_.mudar(a);
    lembrarNomes(conjuntos_);
    gancho_.mudar(mapa_);
    return p_.iniciar();
}

void Paginas::guardarJa() {
    if (semMudar_ >= 0 && guardar_) salvarAjustes(motor_.ajustes());
    semMudar_ = -1;
    if (semMudarMapa_ >= 0 && guardar_) guardarMapa(mapa_);
    semMudarMapa_ = -1;
    if (semMudarPerfis_ >= 0) { recolherPerfil(); gravarPerfis(); }
}

std::wstring Paginas::resumo(const Visual& v) const {
    const std::wstring efeito = tr(MODOS[v.modo].nome), cores = tr(paletas()[v.paleta].nome);
    return !MODOS[v.modo].paleta || cores == efeito ? efeito : efeito + L" · " + cores;
}

void Paginas::desenhar(ID2D1RenderTarget* rt, float L, float A, const Entrada& e, float dt) {
    const int janelinha = janelinha_;  // com uma janelinha aberta, o que está atrás não responde ao mouse
    p_.usar(rt);
    ui_.comecar(janelinha ? Entrada{} : e, dt);
    dt_ = dt;
    tempo_ += dt;
    a_ = motor_.ajustes();
    r_ = motor_.retrato();
    const Ajustes antes = a_;
    if (!perguntou_ && !janelinha_ && r_.estado == Estado::SemConfirmar && a_.modelo == NAO_PERGUNTADO) { perguntou_ = true; janelinha_ = MODELO; }
    if (!janelinha_ && deTeclas() && !a_.viuAvisoJogos) janelinha_ = JOGOS;
    rt->Clear(D2D1::ColorF(FUNDO));

    const int era = pagina;
    lateral(A);
    if (pagina != era) { escolhendo_ = colocando_ = 0; funcao_ = -1; }
    if (pagina != MACROS) pararGravacao();
    const Mapeamento mapaAntes = mapa_;
    desfez_ = querSons_ = false;
    const float x = 244, w = L - x - 24;
    cabecalho({ x, 20, w, 52 });
    float y = 84;
    if (pagina == MUDAR) { combinacoes({ x, y, w, 40 }); y += 50; }
    if (pagina == EFEITOS) { comOuSemSom({ x, y - 4, w, 40 }); y += 44; }
    if (pagina <= PRONTOS) {
        const float h = std::min((w - 28) * (BASE - TOPO + 8) / (DIREITA - ESQUERDA + 8), A * (pagina == MUDAR ? .3f : pagina == EFEITOS ? .285f : .325f)) + 24;
        const Caixa topo{ x, y, w, h };
        painel(topo);
        if (pagina == MUDAR) tecladoMapa(topo.menor(12), mapa_.perfis[perfil_], camadaVista_);
        else if (pagina == PRONTOS) {  // o modelo sob o mouse, já nas teclas
            Perfil p;
            aplicarPronta(prontas()[modelo_], p);
            tecladoMapa(topo.menor(12), p, prontas()[modelo_].itens.back().camada);
        } else {
            Luzes mostra = r_.luzes;
            if (pintando()) for (size_t i = 0; i < N_TECLAS; i++) mostra[i] = deHex(a_.desenho[i]);
            teclado(topo.menor(12), mostra);
        }
        y += h + 12;
    }
    const Caixa resto{ x, y, w, A - y - 24 };
    saidas_.ligar(pagina == AJUSTES || janelinha_ == SOM || janelinha_ == SILENCIO);
    if (pagina == EFEITOS) efeitos(resto);
    else if (pagina == REACOES) reacoes(resto);
    else if (pagina == POR_TECLA) porTecla(resto);
    else if (pagina == MUDAR) mudarTeclas(resto);
    else if (pagina == PRONTOS) verProntas(resto);
    else if (pagina == MACROS) verMacros(resto);
    else if (pagina == PROGRAMAS) programas(resto);
    else if (pagina == PERFIS) perfis(resto);
    else ajustes(resto);
    if (janelinha) { ui_.trocar(e); abrirJanelinha(L, A); }
    sons_.ligar(querSons_);

    if (pagina == EFEITOS && a_.silencio.ligado && (a_.visual != antes.visual || a_.silencio.visual != antes.silencio.visual || a_.desenho != antes.desenho || !antes.silencio.ligado)) motor_.prever(semSom_);
    alterado(mapaAntes, !desfez_);
    if (!(a_ == antes)) { motor_.mudar(a_); semMudar_ = 0; }
    else if (semMudar_ >= 0 && (semMudar_ += dt) > .6f) guardarJa();
    if (semMudarMapa_ >= 0 && (semMudarMapa_ += dt) > .8f) guardarJa();
    if (semMudarPerfis_ >= 0 && (semMudarPerfis_ += dt) > .8f) guardarJa();
    if (depois_) std::exchange(depois_, {})();
}

// O menu: três grupos, cada função a um clique. A chave de cada grupo liga e desliga tudo o que está nele.
void Paginas::lateral(float A) {
    p_.caixa({ 0, 0, 220, A }, 0x111318);
    constexpr uint32_t MARCA[] = { 0xFF5470, 0xFFB13D, 0x3DDC97, 0x4F9DFF };
    for (int i = 0; i < 4; i++) p_.caixa({ 22.f + (i % 2) * 13, 24.f + (i / 2) * 13, 11, 11 }, MARCA[i], 3.5f);
    p_.texto(L"Teclume", { 58, 19, 150, 22 }, 17, TEXTO, 700);
    p_.texto(L"K500-B61", { 58, 38, 140, 16 }, 11.5f, FRACO);

    seletorDePerfil({ 12, 66, 196, 46 });
    float y = 122;
    const auto grupo = [&](const wchar_t* n) { p_.texto(n, { 22, y, 130, 30 }, 12, 0xBFC4D0, 700); y += 32; };
    const auto item = [&](int i, const wchar_t* n, wchar_t icone, bool vale) {
        const Caixa b{ 12, y, 196, 36 };
        const uint32_t id = nome(L"pagina", i);
        if (ui_.clique(id, b)) pagina = i;
        const bool este = i == pagina;
        p_.caixa(b, RELEVO, 9, ui_.anima(id, este ? 1.f : ui_.sobre(id, b) ? .5f : 0.f));
        if (este) p_.caixa({ 12, y + 9, 3, 18 }, DESTAQUE, 1.5f);
        p_.icone(icone, { 24, y, 24, 36 }, 16, este ? DESTAQUE : vale ? FRACO : 0x5A6070);
        p_.texto(n, { 56, y, 148, 36 }, 14, este ? TEXTO : vale ? 0xBFC4D0 : 0x737989, este ? 600 : 400);
        y += 38;
    };
    ui_.chave(nome(L"ligado"), { 160, y, 42, 30 }, L"", L"", a_.ligado);
    grupo(L"LUZES");
    item(EFEITOS, L"Efeitos", 0xE790, a_.ligado);
    item(REACOES, L"Reações e avisos", 0xE945, a_.ligado);
    item(POR_TECLA, L"Luz de cada tecla", 0xE7C9, a_.ligado);
    y += 14;
    bool teclas = mapa_.ligado;
    if (ui_.chave(nome(L"trocas"), { 160, y, 42, 30 }, L"", L"", teclas)) ligarTeclas(teclas);
    grupo(L"TECLAS");
    item(MUDAR, L"Mudar teclas", 0xE765, mapa_.ligado);
    item(PRONTOS, L"Modelos prontos", 0xE734, mapa_.ligado);
    item(MACROS, L"Macros", 0xE7C8, mapa_.ligado);
    y += 14;
    grupo(L"GERAL");
    item(PERFIS, L"Perfis", 0xE81E, true);
    item(PROGRAMAS, L"Por programa", 0xECAA, true);
    item(AJUSTES, L"Ajustes", 0xE713, true);

    ui_.barra(nome(L"brilho"), { 22, A - 114, 176, 44 }, L"Brilho das luzes", a_.brilho, 5, 100, std::to_wstring(a_.brilho) + L"%");
    struct Situacao { uint32_t cor; const wchar_t* texto; };
    const Situacao s = r_.estado == Estado::Funcionando ? Situacao{ 0x3DDC97, L"Teclado conectado" }
        : r_.estado == Estado::SemTeclado ? Situacao{ 0xFF5470, L"Teclado não encontrado" }
        : r_.estado == Estado::ProgramaOficialAberto ? Situacao{ 0xFFB13D, L"Em pausa: feche o programa oficial do teclado" }
        : r_.estado == Estado::SemConfirmar ? Situacao{ 0xFFB13D, L"Falta confirmar o modelo do teclado" }
        : Situacao{ 0x6B7080, L"Luzes desligadas" };
    const Caixa situacao{ 12, A - 51, 196, 40 };
    const uint32_t idSituacao = nome(L"situacao");
    if (ui_.clique(idSituacao, situacao)) janelinha_ = MODELO;
    p_.caixa(situacao, RELEVO, 9, .5f * ui_.anima(idSituacao, ui_.sobre(idSituacao, situacao) ? 1.f : 0.f));
    p_.circulo(27, A - 41, 4, s.cor);
    p_.texto(s.texto, { 39, A - 49, 165, 36 }, 12, FRACO, 400, Lado::Esquerda, true);
}

// Em cima de toda página: o nome, uma frase dizendo o que fazer e, à direita, as ações dela.
void Paginas::cabecalho(Caixa c) {
    struct Titulo { const wchar_t* nome; const wchar_t* frase; };
    constexpr Titulo T[N_PAGINAS] = {
        { L"Efeitos", L"Escolha como o teclado acende." },
        { L"Reações e avisos", L"O que as luzes fazem quando você digita ou algo muda no PC. Clique em uma tecla do desenho para experimentar." },
        { L"Luz de cada tecla", L"Clique ou arraste pelas teclas do desenho e dê uma luz só para elas." },
        { L"Mudar teclas", L"Escolha quando vale, clique em uma tecla do desenho e diga o que ela faz." },
        { L"Modelos prontos", L"Um clique e já funciona. Passe o mouse em um modelo para ver as teclas dele no desenho." },
        { L"Macros", L"Grave uma sequência de teclas e toque tudo com uma só." },
        { L"Por programa", L"Luzes e teclas que mudam sozinhas quando um programa está na frente." },
        { L"Ajustes", L"Luzes, teclas, som, atalhos, idioma e início com o Windows." },
        { L"Perfis", L"Cada um guarda as luzes, as teclas e as macros. Clique em um para usar; o que você mudar fica nele." },
    };
    const bool deLuz = pagina <= POR_TECLA, deTecla = deTeclas(), parado = deTecla && !mapa_.ligado && temTrocas();
    p_.texto(T[pagina].nome, { c.x, c.y, 400, 30 }, 22, TEXTO, 700);
    const bool semModelo = deLuz && r_.estado == Estado::SemConfirmar;
    if (semModelo) p_.texto(L"O teclado ainda não acende: falta confirmar o modelo. Aqui você só vê a prévia.", { c.x, c.y + 32, c.w, 20 }, 13.5f, 0xFFB13D, 500);
    else if (deLuz && !a_.ligado) p_.texto(L"As luzes estão desligadas.", { c.x, c.y + 32, c.w, 20 }, 13.5f, 0xFFB13D, 500);
    else if (parado) p_.texto(L"As trocas de tecla estão desligadas: nada disto vale até você ligar.", { c.x, c.y + 32, c.w, 20 }, 13.5f, 0xFFB13D, 500);
    else if (pagina == PERFIS && naoGravou_) p_.texto(L"Não deu para gravar na pasta do programa, então o perfil não foi trocado.", { c.x, c.y + 32, c.w, 20 }, 13.5f, 0xFFB13D, 500);
    else p_.texto(T[pagina].frase, { c.x, c.y + 32, c.w, 20 }, 13.5f, FRACO);

    float dir = c.x + c.w;
    const auto acao = [&](uint32_t id, const std::wstring& texto, wchar_t icone, bool forte = false) {
        const float w = std::min(300.f, p_.largura(texto, 13, 600) + 60);
        dir -= w;
        const bool foi = ui_.botao(id, { dir, c.y, w, 34 }, texto, forte, icone);
        dir -= 8;
        return foi;
    };
    if (deLuz && !a_.ligado && acao(nome(L"ligarLuz"), L"Ligar as luzes", 0xE7E8, true)) a_.ligado = true;
    if (semModelo && acao(nome(L"confirmar"), L"Confirmar o teclado", 0xE765, true)) janelinha_ = MODELO;
    if (parado && acao(nome(L"ligarTroca"), L"Ligar as trocas", 0xE7E8, true)) mapa_.ligado = true;
    if (pagina == EFEITOS) {
        if (acao(nome(L"surpresa"), L"Me surpreenda", 0xE8B1)) surpreender(a_, semSom_);
        if (visto().modo == MUSICA || visto().modo == ALBUM) { if (acao(nome(L"irSaida"), L"De onde vem o som", 0xE767)) janelinha_ = SOM; }
        if (visto().modo == DESENHO) {
            if (desenhoAntes_ && acao(nome(L"voltarDesenho"), L"Desfazer", 0xE7A7)) { std::swap(a_.desenho, *desenhoAntes_); desenhoAntes_.reset(); }
        } else if (acao(nome(L"foto"), L"Transformar em desenho", 0xE771)) {
            pintar([&](size_t i) { return paraHex(r_.luzes[i] * (1 / std::max(1.f, r_.luzes[i].maior()))); });
            escolherModo(a_, DESENHO, semSom_);
        }
    }
    if (pagina == MUDAR || pagina == PRONTOS)
        if (acao(nome(L"onde"), trf(L"Vale em: {}", perfil_ ? nomePrograma(mapa_.perfis[perfil_].programa) : tr(L"todos os programas")), 0xECAA)) janelinha_ = ONDE;
    if (pagina == AJUSTES && acao(nome(L"idioma"), nomeIdioma(idioma()), 0xE774)) janelinha_ = IDIOMA;
    if (deTecla && !parado && acao(nome(L"avisoJogos"), L"Jogos online", 0xE7BA)) janelinha_ = JOGOS;
    if ((deTecla || pagina == PROGRAMAS) && !desfazer_.empty() && acao(nome(L"desfazer"), L"Desfazer", 0xE7A7)) desfazer();
}

// Uma lista por cima da página. Clicar fora ou apertar Esc fecha.
void Paginas::abrirJanelinha(float L, float A) {
    const bool lista = janelinha_ == LISTA;  // esta abre embaixo do seletor, como um menu
    const float w = 440, h = std::min(A - 80, janelinha_ == ONDE ? 420.f : janelinha_ == MODELO ? 322.f : janelinha_ == IDIOMA ? 236.f : janelinha_ == NOVO ? 230.f : janelinha_ == APAGAR ? 160.f : janelinha_ == SILENCIO ? 330.f : janelinha_ == JOGOS ? 356.f : 460.f);
    const Caixa c = lista ? Caixa{ 12, 116, 290, alturaDaLista() } : Caixa{ (L - w) / 2, (A - h) / 2, w, h };
    p_.caixa({ 0, 0, L, A }, 0x000000, 0, lista ? .4f : .62f);
    p_.caixa(c, PAINEL, 16);
    p_.borda(c, BORDA, 16);
    const Caixa x{ c.x + w - 48, c.y + 12, 34, 34 };
    const uint32_t id = nome(L"fecharJanelinha");
    const bool fecha = (!lista && ui_.clique(id, x)) || (ui_.mouse().apertou && !c.tem(ui_.mouse().x, ui_.mouse().y)) || ui_.mouse().texto.find(L'\x1b') != std::wstring::npos;
    if (janelinha_ == SOM) somDeOnde(c);
    else if (janelinha_ == MICROFONE) qualMicrofone(c);
    else if (janelinha_ == MODELO) qualTeclado(c);
    else if (janelinha_ == IDIOMA) qualIdioma(c);
    else if (janelinha_ == NOVO) novoPerfil(c);
    else if (janelinha_ == APAGAR) confirmarApagar(c);
    else if (janelinha_ == SILENCIO) quandoTrocar(c);
    else if (janelinha_ == JOGOS) { a_.viuAvisoJogos = true; avisoJogos(c); }
    else if (lista) listaDePerfis(c);
    else ondeVale(c);
    if (!lista) {
        p_.caixa(x, RELEVO, 8, ui_.anima(id, ui_.sobre(id, x) ? 1.f : 0.f));
        p_.icone(0xE711, x, 13, FRACO);
    }
    if (fecha) janelinha_ = 0;
}

std::array<Caixa, N_TECLAS> lugaresDoTeclado(Caixa c, float& s) {
    s = std::min(c.w / (DIREITA - ESQUERDA + 8), c.h / (BASE - TOPO + 8));
    const float ox = c.x + (c.w - (DIREITA - ESQUERDA + 8) * s) / 2, oy = c.y + (c.h - (BASE - TOPO + 8) * s) / 2;
    std::array<Caixa, N_TECLAS> k;
    for (size_t i = 0; i < N_TECLAS; i++) {
        const Tecla& t = TECLAS[i];
        k[i] = { ox + (t.x0 - ESQUERDA) * s, oy + (t.y0 - TOPO) * s, (t.x1 - t.x0 + 8) * s, (t.y1 - t.y0 + 4) * s };
    }
    return k;
}

void Paginas::teclado(Caixa c, const Luzes& l) {
    float s;
    const auto k = lugaresDoTeclado(c, s);
    std::array<Luz, N_TECLAS> cor;
    for (size_t i = 0; i < N_TECLAS; i++) {
        cor[i] = l[i] * (1 / std::max(1.f, l[i].maior()));
        const float m = 26 * s;
        if (cor[i].maior() > .004f) p_.brilho({ k[i].x - m, k[i].y - m, k[i].w + 2 * m, k[i].h + 2 * m }, paraHex(cor[i] * (1 / cor[i].maior())), .5f * luzParaTela(cor[i].maior()));
    }
    if (ui_.mouse().apertou) marcando_ = true;
    for (size_t i = 0; i < N_TECLAS; i++) {
        const uint32_t id = nome(L"tecla", static_cast<int>(i));
        const bool em = ui_.sobre(id, k[i]);
        if (pintando()) {  // pinta arrastando; o botão direito pega a cor
            if (em && ui_.mouse().direito) tinta_ = a_.desenho[i];
            else if (k[i].tem(ui_.mouse().x, ui_.mouse().y) && ui_.arrastar(nome(L"pintar"), c)) a_.desenho[i] = tinta_;
        } else if (pagina == POR_TECLA) {  // escolhe arrastando; começar em uma já escolhida tira
            if (k[i].tem(ui_.mouse().x, ui_.mouse().y) && ui_.arrastar(nome(L"escolher"), c)) {
                if (ui_.mouse().apertou) marcando_ = !escolhidas_[i];
                escolhidas_[i] = marcando_;
            }
        } else if (em && ui_.mouse().apertou) motor_.apertou(static_cast<int>(i));
        const uint32_t base = paraHex(misturar(deHex(0x1B1D24), cor[i], .9f));
        const float claro = .2126f * cor[i].r + .7152f * cor[i].g + .0722f * cor[i].b;
        p_.caixa(k[i], base, 6 * s);
        p_.caixa({ k[i].x + 2 * s, k[i].y + 1.5f * s, k[i].w - 4 * s, k[i].h * .45f }, 0xFFFFFF, 5 * s, .07f);
        p_.borda(k[i], 0xFFFFFF, 6 * s, 1, em ? .8f : .1f);
        if (pagina == POR_TECLA) {
            if (escolhidas_[i]) p_.borda({ k[i].x - 2, k[i].y - 2, k[i].w + 4, k[i].h + 4 }, 0xFFFFFF, 7 * s, 3);
            if (a_.teclas[i].mudada()) { p_.circulo(k[i].x + k[i].w - 6 * s, k[i].y + 6 * s, 3 * s, 0x0D0E12); p_.circulo(k[i].x + k[i].w - 6 * s, k[i].y + 6 * s, 2 * s, 0xFFFFFF); }
        }
        const std::wstring n = nomeTecla(static_cast<int>(i));
        if (i != 56) p_.texto(n, k[i], (n.size() > 2 ? 7.5f : 10) * s, claro > .32f ? 0x101218 : 0xF4F5F8, 600, Lado::Meio);
    }
}

// Cada cartão mostra o próprio modo funcionando, com som e tela de mentira.
void Paginas::andarMinis() {
    tempoMini_ += dt_;
    if (tempoMini_ < 1 / 30.f) return;
    const float passo = std::min(tempoMini_, .1f), t = tempo_;
    tempoMini_ = 0;
    Som som;
    for (int b = 0; b < 14; b++) som.barras[b] = prender(.5f + .28f * std::sin(t * 3.1f + b * .8f) + .24f * std::sin(t * 5.3f + b * 1.9f));
    som.grave = std::exp(-std::fmod(t, .6f) * 5);
    som.batidas = static_cast<int>(t / .6f);
    Luzes tela;
    for (size_t i = 0; i < N_TECLAS; i++) {
        const Ponto k = PONTOS[i];
        tela[i] = deHex(hsv(.55f + .02f * k.x + .06f * std::sin(t * .5f + k.y), .75f, .35f + .6f * suave(.5f + .5f * std::sin(k.x * .45f - k.y * .6f + t * .8f))));
    }
    const Maquina pc{ .45f + .25f * std::sin(t * .9f), .6f + .2f * std::sin(t * .6f + 2), .55f, .4f + .05f * std::sin(t * .3f) };
    if (pagina == EFEITOS || pagina == PERFIS) motor_.olharCapa();
    const Tons capa = r_.faixa.titulo.empty() ? Tons{ deHex(0xFF4D6D), deHex(0xFFC24D), deHex(0x6A4DFF) } : r_.faixa.cores;
    const auto andar = [&](Mini& mini, const Visual& v, const Ajustes& a) {
        const Tons p = tonsDe(v, r_.faixa.cores);
        if (v.modo == CALOR) for (int i : { 29, 56, 17, 31 }) if (std::fmod(t, 1.5f) < passo) mini.efeitos.apertou(i);
        mini.efeitos.desenhar({ passo, v, p, capa, tela, som, pc, a.desenho }, mini.luzes);
    };
    for (int m = 0; m < N_MODOS; m++) {
        Visual v = a_.visual;
        v.modo = m; v.paleta = a_.paletaDoModo[m]; v.velocidade = 50;
        andar((*minis_)[m], v, a_);
    }
    if (pagina != PERFIS) return;
    std::vector<Luzes> porModo;  // para as teclas que seguem outro efeito
    for (const Mini& m : *minis_) porModo.push_back(m.luzes);
    for (size_t i = 0; i < conjuntos_.lista.size(); i++) {
        const Ajustes& a = static_cast<int>(i) == conjuntos_.atual ? a_ : conjuntos_.lista[i].luzes;
        Mini& mini = minisPerfil_[conjuntos_.lista[i].id];
        andar(mini, a.visual, a);
        for (size_t k = 0; k < N_TECLAS; k++) {
            const bool branca = a.visual.wasd && (k == 16 || (k >= 29 && k <= 31));
            mini.luzes[k] = a.ligado ? luzDaTecla(a.teclas[k], k, t, branca ? Luz{ 1, 1, 1 } : mini.luzes[k], porModo) : Luz{};
        }
    }
}

void Paginas::miniTeclado(Caixa c, const Luzes& l) {
    const float s = c.w / (DIREITA - ESQUERDA);
    for (size_t i = 0; i < N_TECLAS; i++) {
        const Tecla& t = TECLAS[i];
        p_.caixa({ c.x + (t.x0 - ESQUERDA) * s, c.y + (t.y0 - TOPO) * s, (t.x1 - t.x0 + 5) * s, (t.y1 - t.y0 + 3) * s },
                 paraHex(misturar(deHex(0x23262F), l[i] * (1 / std::max(1.f, l[i].maior())), .92f)));
    }
}

void Paginas::cartao(Caixa c, int m) {
    const uint32_t id = nome(L"modo", m);
    const bool serve = !semSom_ || m != MUSICA;  // sem som, o efeito Música fica apagado
    if (serve && ui_.clique(id, c)) escolherModo(a_, m, semSom_);
    const bool este = visto().modo == m && (!semSom_ || a_.silencio.ligado);
    p_.caixa(c, este ? 0x232036 : PAINEL, 12);
    p_.caixa(c, 0xFFFFFF, 12, .05f * ui_.anima(id, serve && ui_.sobre(id, c) ? 1.f : 0.f));
    if (este) p_.borda(c, DESTAQUE, 12, 2);
    const float s = (c.w - 20) / (DIREITA - ESQUERDA), h = (BASE - TOPO) * s, y = c.y + (c.h - h - 20) / 2;
    miniTeclado({ c.x + 10, y, c.w - 20, h }, serve ? (*minis_)[m].luzes : Luzes{});
    p_.texto(MODOS[m].nome, { c.x + 4, c.y + c.h - 24, c.w - 8, 20 }, 12.5f, este ? TEXTO : serve ? 0xBFC4D0 : 0x5A6070, este ? 600 : 400, Lado::Meio);
}

// Em cima da página Efeitos: qual dos dois efeitos está sendo escolhido e, no de sem som, quando ele entra.
void Paginas::comOuSemSom(Caixa c) {
    Silencio& s = a_.silencio;
    p_.texto(L"Quando:", { c.x + 2, c.y, 62, c.h }, 13, FRACO);
    float x = c.x + 64;
    const bool antes = semSom_;
    if (aba(x, c.y, nome(L"comSom"), tr(s.ligado ? L"Com som" : L"Sempre"), DESTAQUE, !antes, 0xE767)) semSom_ = false;
    if (aba(x, c.y, nome(L"semSom"), tr(L"Sem som"), s.ligado ? DESTAQUE : 0x8A90A0, antes, 0xE74F)) semSom_ = true;
    if (semSom_ != antes && s.ligado) motor_.prever(semSom_);
    x += 8;
    if (!s.ligado) {
        if (!antes) p_.texto(L"Outro efeito quando nada toca? Escolha em “Sem som”.", { x, c.y, c.x + c.w - x, c.h }, 13, FRACO);
        return;
    }
    if (a_.ligado) {  // o que o programa está percebendo agora
        p_.circulo(x + 4, c.y + 20, 4, r_.previa ? DESTAQUE : r_.temSom ? 0x3DDC97 : 0x6B7080);
        p_.texto(r_.previa ? tr(L"Mostrando este") : r_.temSom ? tr(L"Agora: com som") : r_.semSom ? tr(L"Agora: sem som") : trf(L"Troca em {} s", std::to_wstring(static_cast<int>(std::ceil(r_.trocaEm)))),
                 { x + 16, c.y, 150, c.h }, 13, FRACO);
    }
    if (!antes) return;
    float dir = c.x + c.w - 156;
    ui_.chave(nome(L"trocarSozinho"), { dir, c.y, 156, c.h }, L"Trocar sozinho", L"", s.ligado);
    const std::wstring quanto = trf(L"Depois de {}", s.espera % 60 ? std::to_wstring(s.espera) + L" s" : std::to_wstring(s.espera / 60) + L" min");
    const float w = p_.largura(quanto, 13, 600) + 52;
    dir -= w + 14;
    if (ui_.botao(nome(L"quandoTrocar"), { dir, c.y + 3, w, 34 }, quanto, false, 0xE916)) janelinha_ = SILENCIO;
}

std::wstring Paginas::nomeSaida() const {
    for (const SaidaDeSom& s : saidas_.agora()) if (s.id == a_.saidaSom) return s.nome;
    return a_.saidaSom.empty() ? L"Padrão do Windows" : L"Escolhida, mas desligada";
}

// Que som conta e quanto tempo de silêncio até trocar.
void Paginas::quandoTrocar(Caixa c) {
    Silencio& s = a_.silencio;
    const float x = c.x + 20, w = c.w - 40;
    p_.texto(L"Quando trocar de efeito", { x, c.y + 16, w - 40, 26 }, 17, TEXTO, 700);
    p_.texto(L"Que som conta", { x, c.y + 54, w, 20 }, 13, FRACO);
    ui_.opcoes(nome(L"queSom"), { x, c.y + 78, w, 38 }, { L"Uma saída", L"Só o Spotify", L"Qualquer som" }, s.onde);
    if (s.onde == SOM_DA_SAIDA) {
        p_.texto(nomeSaida(), { x, c.y + 124, w - 100, 20 }, 13.5f, TEXTO, 600);
        p_.texto(L"A mesma que o efeito Música ouve.", { x, c.y + 144, w - 100, 20 }, 13, FRACO);
        if (ui_.botao(nome(L"mudarSaida"), { x + w - 88, c.y + 126, 88, 34 }, L"Trocar")) janelinha_ = SOM;
    } else {
        p_.texto(s.onde == SOM_DO_SPOTIFY ? L"O aplicativo do Spotify neste PC. Discord, jogos e vídeos não contam." : L"Música, vídeo, jogo ou conversa: qualquer programa conta. Os avisos do Windows, não.",
                 { x, c.y + 124, w, 40 }, 13, FRACO, 400, Lado::Esquerda, true);
    }
    p_.texto(L"Quanto tempo sem som até trocar", { x, c.y + 180, w, 20 }, 13, FRACO);
    constexpr int TEMPOS[] = { 2, 5, 15, 60 };
    int t = static_cast<int>(std::find(std::begin(TEMPOS), std::end(TEMPOS), s.espera) - std::begin(TEMPOS));
    if (t > 3) t = -1;
    if (ui_.opcoes(nome(L"espera"), { x, c.y + 204, w, 38 }, { L"2 s", L"5 s", L"15 s", L"1 min" }, t)) s.espera = TEMPOS[t];
    p_.texto(L"Quando o som volta, o efeito com som volta na hora. Programas com luz própria ficam sempre com a deles.", { x, c.y + 256, w, 40 }, 13, FRACO, 400, Lado::Esquerda, true);
    if (!r_.quemToca.empty()) p_.texto(trf(L"Tocando agora: {}", nomePrograma(r_.quemToca)), { x, c.y + 298, w, 20 }, 13, 0x3DDC97, 500);
}

void Paginas::efeitos(Caixa c) {
    andarMinis();
    constexpr int ORDEM[] = { TELA, AMBIENTE, MUSICA, ALBUM, SISTEMA, CALOR, DEGRADE, DESENHO, ONDA, AURORA, RESPIRAR, FOGO, CHUVA, ESTRELAS, LAVA, VARREDURA };
    const float w = (c.w - 7 * 8) / 8, h = std::clamp((c.h - 264) / 2, 52.f, 92.f), linha = h + 28;
    p_.texto(L"Seguem o seu PC", { c.x + 2, c.y - 2, 300, 18 }, 12, FRACO, 600);
    p_.texto(L"Cores paradas", { c.x + 6 * (w + 8) + 2, c.y - 2, 200, 18 }, 12, FRACO, 600);
    p_.texto(L"Animados", { c.x + 2, c.y - 2 + linha, 300, 18 }, 12, FRACO, 600);
    for (int i = 0; i < N_MODOS; i++) cartao({ c.x + (i % 8) * (w + 8), c.y + 19 + (i / 8) * linha, w, h }, ORDEM[i]);
    escolhas({ c.x, c.y + 2 * linha, c.w, std::min(c.h - 2 * linha, 230.f) });
}

void Paginas::pintar(const std::function<uint32_t(size_t)>& cor) {
    desenhoAntes_ = a_.desenho;
    for (size_t i = 0; i < N_TECLAS; i++) a_.desenho[i] = cor(i);
}

void Paginas::escolhas(Caixa c) {
    painel(c);
    if (semSom_ && !a_.silencio.ligado) {
        const std::wstring usar = trf(L"Usar {}", tr(MODOS[a_.silencio.visual.modo].nome));
        const float w = p_.largura(usar, 13, 600) + 60, m = c.y + c.h / 2;
        p_.icone(0xE74F, { c.x, m - 78, c.w, 34 }, 26, DESTAQUE);
        p_.texto(L"Escolha em cima o efeito de quando nada toca", { c.x, m - 38, c.w, 26 }, 17, TEXTO, 600, Lado::Meio);
        p_.texto(L"Ele entra sozinho no silêncio, e o de sempre volta junto com o som.", { c.x, m - 12, c.w, 22 }, 13, FRACO, 400, Lado::Meio);
        if (ui_.botao(nome(L"ligarSemSom"), { c.x + (c.w - w) / 2, m + 24, w, 36 }, usar, true, 0xE7E8)) escolherModo(a_, a_.silencio.visual.modo, true);
        return;
    }
    Visual& v = visto();
    const NomeModo& n = MODOS[v.modo];
    const float x = c.x + 20, meio = c.x + c.w * .56f, dir = c.x + c.w - meio - 20, y = c.y + 52;
    const float depois = p_.largura(n.nome, 17, 700) + 14;
    p_.texto(n.nome, { x, c.y + 12, 300, 24 }, 17, TEXTO, 700);
    p_.texto(v.modo == DESENHO ? L"Arraste o mouse pelas teclas lá em cima para pintar. O botão direito pega a cor de uma tecla." : n.explica,
             { x + depois, c.y + 13, (v.modo == MUSICA ? c.w - 400 : c.w - 40) - depois, 24 }, 13, FRACO);

    if (n.paleta) {
        const float lado = meio - x - 24, w = (lado - 7 * 7) / 8;
        int sobre = v.paleta;
        for (int i = 0; i < static_cast<int>(paletas().size()); i++) {
            const Caixa b{ x + (i % 8) * (w + 7), y + 22 + (i / 8) * 36.f, w, 28 };
            const uint32_t id = nome(L"paleta", i);
            if (ui_.clique(id, b)) { v.paleta = i; a_.paletaDoModo[v.modo] = i; }
            if (ui_.sobre(id, b)) sobre = i;
            std::vector<Pincel::Parada> cores;
            Visual desta = v;
            desta.paleta = i;
            for (const Luz& l : tonsDe(desta, r_.faixa.cores)) cores.push_back({ paraHex(l), 1 });
            p_.degrade(b, cores, 8);
            if (i == coresDoAlbum()) { p_.circulo(b.x + b.w / 2, b.y + 14, 10, 0x0D0E12, .8f); p_.icone(0xEC4F, b, 11, 0xFFFFFF); }
            if (i == v.paleta) { p_.borda({ b.x - 3, b.y - 3, b.w + 6, b.h + 6 }, 0xFFFFFF, 10, 2); }
        }
        p_.texto(trf(L"Cores: {}", tr(paletas()[sobre].nome)), { x, y - 4, lado, 20 }, 13, FRACO);
    }
    if (n.velocidade) {
        const wchar_t* ritmo = v.velocidade < 20 ? L"Bem lenta" : v.velocidade < 42 ? L"Lenta" : v.velocidade < 60 ? L"Normal" : v.velocidade < 82 ? L"Rápida" : L"Bem rápida";
        ui_.barra(nome(L"velocidade"), { x, y + (n.paleta ? 98.f : 0.f), meio - x - 24, 42 }, L"Velocidade", v.velocidade, 0, 100, ritmo);
    }
    const auto tocando = [&] {
        std::vector<Pincel::Parada> cores;
        for (const Luz& l : capaOuPadrao(r_.faixa.cores)) cores.push_back({ paraHex(l), 1 });
        p_.degrade({ meio, y, dir, 44 }, cores, 10);
        p_.texto(r_.faixa.titulo.empty() ? L"Nada tocando agora" : cru(r_.faixa.titulo), { meio, y + 54, dir, 22 }, 15, TEXTO, 600);
        p_.texto(r_.faixa.titulo.empty() ? L"Toque algo no Spotify ou no navegador" : cru(r_.faixa.artista), { meio, y + 76, dir, 20 }, 13, FRACO);
    };
    if (n.paleta && v.paleta == coresDoAlbum()) {
        tocando();
        p_.texto(L"As cores da capa mudam junto com a música.", { meio, y + 106, dir, 34 }, 13, FRACO, 400, Lado::Esquerda, true);
    } else if (n.paleta && v.paleta == minhasCores()) {
        for (int i = 0; i < 3; i++) {
            const Caixa b{ meio + dir - 40, y + i * 48.f, 40, 40 };
            if (ui_.clique(nome(L"minha", i), b)) corAberta_ = i;
            p_.caixa(b, static_cast<uint32_t>(v.minhas[i]), 10);
            if (i == corAberta_) p_.borda({ b.x - 3, b.y - 3, 46, 46 }, 0xFFFFFF, 12, 2);
        }
        uint32_t cor = static_cast<uint32_t>(v.minhas[corAberta_]);
        if (ui_.seletor(nome(L"seletorMinhas", corAberta_), { meio, y, dir - 56, 138 }, cor)) v.minhas[corAberta_] = static_cast<int>(cor);
    } else if (n.paleta) {
        p_.texto(L"Quer outras cores? Monte as suas ou use as da capa da música que está tocando.", { meio, y - 4, dir, 40 }, 13, FRACO, 400, Lado::Esquerda, true);
        const float bw = std::min(dir, 226.f);
        if (ui_.botao(nome(L"irMinhas"), { meio, y + 46, bw, 34 }, L"Montar minhas cores", false, 0xE790)) v.paleta = a_.paletaDoModo[v.modo] = minhasCores();
        if (ui_.botao(nome(L"irAlbum"), { meio, y + 88, bw, 34 }, L"Usar as cores do álbum", false, 0xEC4F)) v.paleta = a_.paletaDoModo[v.modo] = coresDoAlbum();
    }

    switch (v.modo) {
    case MUSICA:
        ui_.opcoes(nome(L"estilo"), { c.x + c.w - 360, c.y + 10, 346, 34 }, { L"Barras", L"Espelho", L"Pulso", L"Batidas" }, v.estiloMusica);
        break;
    case TELA:
        p_.texto(L"Cores", { x, y - 4, 200, 20 }, 13, FRACO);
        ui_.opcoes(nome(L"vivacidade"), { x, y + 20, meio - x - 24, 36 }, { L"Fiéis à tela", L"Vivas", L"Muito vivas" }, v.vivacidade);
        p_.texto(L"Transição", { x, y + 64, 200, 20 }, 13, FRACO);
        ui_.opcoes(nome(L"transicao"), { x, y + 88, meio - x - 24, 36 }, { L"Rápida", L"Média", L"Suave" }, v.transicao);
        [[fallthrough]];
    case AMBIENTE: {
        const float lx = v.modo == TELA ? meio : x;
        bool realcar = v.realcar;
        ui_.chave(nome(L"realcar"), { lx, y + 14, v.modo == TELA ? dir : meio - x - 24, 44 }, L"Realçar telas escuras", L"Clareia as luzes quando a tela está escura", realcar);
        v.realcar = realcar;
        break;
    }
    case ALBUM: tocando(); break;
    case CALOR:
        p_.texto(L"As teclas viram só uma luz mais quente. Nada do que você digita é guardado ou enviado.", { x, y, c.w - 40, 40 }, 13, FRACO, 400, Lado::Esquerda, true);
        break;
    case DESENHO: {
        ui_.seletor(nome(L"tinta"), { x, y, 290, 138 }, tinta_);
        constexpr uint32_t PRONTAS[] = { 0xFF2020, 0xFF8A00, 0xFFE000, 0x20E050, 0x00D0FF, 0x2850FF, 0x9A3CFF, 0xFF3DA8, 0xFFFFFF, 0x000000 };
        const float px = x + 318;
        p_.texto(L"Cor do pincel", { px, y - 4, 130, 20 }, 13, FRACO);
        p_.caixa({ px + 140, y - 6, 44, 24 }, tinta_, 7);
        p_.borda({ px + 140, y - 6, 44, 24 }, 0xFFFFFF, 7, 1, .25f);
        for (int i = 0; i < 10; i++) {
            const float cx = px + 14 + (i % 5) * 38, cy = y + 48 + (i / 5) * 40.f;
            if (ui_.clique(nome(L"pronta", i), { cx - 16, cy - 16, 32, 32 })) tinta_ = PRONTAS[i];
            p_.circulo(cx, cy, 12, PRONTAS[i]);
            p_.anel(cx, cy, tinta_ == PRONTAS[i] ? 15.f : 12.f, tinta_ == PRONTAS[i] ? 0xFFFFFF : BORDA, tinta_ == PRONTAS[i] ? 2.f : 1.f);
        }
        const float bx = px + 214, b = c.x + c.w - 20 - bx;
        if (ui_.botao(nome(L"tudo"), { bx, y, b, 38 }, L"Pintar tudo desta cor")) pintar([&](size_t) { return tinta_; });
        if (ui_.botao(nome(L"iris"), { bx, y + 48, b, 38 }, L"Começar do arco-íris")) pintar([](size_t i) { return hsv(TECLAS[i].x0 / 640, .85f, 1); });
        if (ui_.botao(nome(L"nada"), { bx, y + 96, b, 38 }, L"Apagar tudo")) pintar([](size_t) { return 0u; });
        break;
    }
    }
}

void Paginas::reacoes(Caixa c) {
    Visual& v = a_.visual;
    const float w = (c.w - 12) / 2, l = w - 40, h = std::min(c.h, 400.f);
    const Caixa um{ c.x, c.y, w, h }, dois{ c.x + w + 12, c.y, w, h };
    painel(um); painel(dois);
    float x = um.x + 20, y = um.y + 14;
    p_.texto(L"Quando você digita", { x, y, l, 24 }, 17, TEXTO, 700);
    p_.texto(L"Aparece por cima de qualquer efeito.", { x, y + 24, l, 18 }, 13, FRACO);
    constexpr const wchar_t* REACOES_[] = { L"Nada", L"Brilho", L"Anel", L"Explosão", L"Cruz" };
    const float fw = (l - 2 * 8) / 3;
    for (int i = 0; i < N_REACOES; i++) if (ui_.ficha(nome(L"reacao", i), { x + (i % 3) * (fw + 8), y + 56 + (i / 3) * 46.f, fw, 38 }, REACOES_[i], v.reacao == i)) v.reacao = i;
    if (v.reacao) {
        p_.texto(L"Cor", { x, y + 158, 120, 20 }, 13, FRACO);
        ui_.opcoes(nome(L"corReacao"), { x, y + 182, l, 36 }, { L"Branca", L"Igual ao efeito", L"Arco-íris" }, v.corReacao);
    }
    p_.texto(L"Quer uma reação diferente só em algumas teclas?", { x, um.y + h - 90, l, 20 }, 13, FRACO);
    if (ui_.botao(nome(L"irPorTecla"), { x, um.y + h - 60, 200, 36 }, L"Luz de cada tecla", false, 0xE7C9)) pagina = POR_TECLA;

    x = dois.x + 20;
    p_.texto(L"Avisos no teclado", { x, y, l, 24 }, 17, TEXTO, 700);
    ui_.chave(nome(L"caps"), { x, y + 34, l, 44 }, L"Caps Lock ligado", L"A tecla Caps fica branca", a_.caps);
    ui_.chave(nome(L"volume"), { x, y + 86, l, 44 }, L"Barra de volume", L"Aparece nas teclas de 1 a = quando o volume muda", a_.barraVolume);
    bool wasd = v.wasd;
    ui_.chave(nome(L"wasd"), { x, y + 138, l, 44 }, L"Destacar W A S D", L"Sempre brancas, para jogos", wasd);
    v.wasd = wasd;
    y += 200;
    p_.texto(L"Tempo de foco", { x, y, l, 22 }, 15, TEXTO, 600);
    p_.texto(r_.foco < 0 ? L"As teclas de 1 a = enchem até o fim do tempo."
                         : trf(L"Faltam {} min", std::to_wstring(static_cast<int>(std::ceil(r_.focoMinutos)))), { x, y + 22, l, 20 }, 13, FRACO);
    if (r_.foco >= 0) { p_.caixa({ x, y + 50, l, 6 }, 0x343946, 3); p_.caixa({ x, y + 50, std::max(6.f, l * r_.foco), 6 }, 0x3DDC97, 3); }
    const float b = (l - 20) / 3;
    int i = 0;
    for (int m : { 25, 50, 0 }) {
        if (ui_.botao(nome(L"foco", m), { x + i * (b + 10), y + 66, b, 36 }, m ? std::to_wstring(m) + L" min" : L"Parar", m == 25 && r_.foco < 0)) motor_.foco(m);
        i++;
    }
}

// Escolhe teclas no desenho e dá a elas uma luz e uma reação só delas.
void Paginas::porTecla(Caixa c) {
    const Caixa um{ c.x, c.y, c.w, 54 };
    painel(um);
    size_t primeira = N_TECLAS;
    int n = 0, mudadas = 0;
    for (size_t i = 0; i < N_TECLAS; i++) {
        if (escolhidas_[i]) { if (!n++) primeira = i; }
        mudadas += a_.teclas[i].mudada();
    }
    p_.texto(n ? trf(n == 1 ? L"{} tecla escolhida" : L"{} teclas escolhidas", std::to_wstring(n)) : L"Escolha as teclas no desenho", { um.x + 20, um.y, 270, um.h }, 15, TEXTO, 600);
    struct Grupo { const wchar_t* nome; float largura; bool (*serve)(size_t); };
    constexpr Grupo GRUPOS[] = {
        { L"W A S D", 76, [](size_t i) { return i == 16 || (i >= 29 && i <= 31); } },
        { L"Números", 80, [](size_t i) { return i >= 1 && i <= 10; } },
        { L"Letras", 68, [](size_t i) { const char* s = TECLAS[i].nome; return !s[1] && s[0] >= 'A' && s[0] <= 'Z'; } },
        { L"Todas", 68, [](size_t) { return true; } },
        { L"Nenhuma", 82, [](size_t) { return false; } },
    };
    float gx = um.x + um.w - 14 - 112;
    const auto cada = [&](auto f) { for (size_t i = 0; i < N_TECLAS; i++) if (escolhidas_[i]) f(a_.teclas[i]); };
    if (ui_.botao(nome(L"restaurar"), { gx, um.y + 10, 112, 34 }, L"Voltar ao padrão")) cada([](PorTecla& t) { t = {}; });
    for (int i = 4; i >= 0; i--) {
        gx -= GRUPOS[i].largura + 8;
        if (ui_.botao(nome(L"grupo", i), { gx, um.y + 10, GRUPOS[i].largura, 34 }, GRUPOS[i].nome)) for (size_t k = 0; k < N_TECLAS; k++) escolhidas_[k] = GRUPOS[i].serve(k);
    }

    const float y = um.y + um.h + 12, h = std::min(c.h - um.h - 12, 348.f);
    if (!n) {
        painel({ c.x, y, c.w, h });
        p_.icone(0xE7C9, { c.x, y + h / 2 - 70, c.w, 40 }, 32, DESTAQUE);
        p_.texto(L"Clique em uma tecla ou arraste por várias", { c.x, y + h / 2 - 22, c.w, 26 }, 17, TEXTO, 600, Lado::Meio);
        p_.texto(L"Depois escolha a luz delas e o que acontece quando você aperta.", { c.x, y + h / 2 + 4, c.w, 22 }, 13, FRACO, 400, Lado::Meio);
        if (mudadas) p_.texto(trf(mudadas == 1 ? L"{} tecla já tem ajuste próprio (bolinha branca)." : L"{} teclas já têm ajuste próprio (bolinha branca).", std::to_wstring(mudadas)), { c.x, y + h / 2 + 34, c.w, 22 }, 13, FRACO, 400, Lado::Meio);
        return;
    }
    const PorTecla agora = a_.teclas[primeira];
    const float w1 = std::floor(c.w * .43f), w2 = std::floor(c.w * .27f), w3 = c.w - w1 - w2 - 24;
    const Caixa a{ c.x, y, w1, h }, b{ a.x + w1 + 12, y, w2, h }, d{ b.x + w2 + 12, y, w3, h };
    painel(a); painel(b); painel(d);

    p_.texto(L"Luz", { a.x + 18, a.y + 12, 200, 22 }, 16, TEXTO, 700);
    p_.texto(L"Padrão segue o efeito do teclado", { a.x + 18, a.y + 12, w1 - 36, 22 }, 12, FRACO, 400, Lado::Direita);
    constexpr const wchar_t* LUZES_[] = { L"Padrão", L"Cor fixa", L"Pulsar", L"Piscar", L"Apagada" };
    const float passo = std::min(48.f, (h - 50) / 5), cw = (w1 - 36 - 18) / 4;
    for (int i = 0; i < DE_MODO + DESENHO; i++)
        if (ui_.ficha(nome(L"luzTecla", i), { a.x + 18 + (i % 4) * (cw + 6), a.y + 44 + (i / 4) * passo, cw, passo - 7 }, i < DE_MODO ? LUZES_[i] : MODOS[i - DE_MODO].nome, agora.efeito == i)) {
            cada([&](PorTecla& t) { t.efeito = i; });
            corDe_ = 0;
        }

    p_.texto(L"Ao apertar", { b.x + 18, b.y + 12, 200, 22 }, 16, TEXTO, 700);
    constexpr const wchar_t* REACOES[] = { L"Padrão", L"Nada", L"Brilho", L"Anel", L"Explosão", L"Cruz" };
    const float passo2 = std::min(44.f, (h - 78) / 5), rw = (w2 - 36 - 6) / 2;
    const auto comReacao = [&](PorTecla& t) { if (t.reacao <= SEM_REACAO) t.reacao = a_.visual.reacao > SEM_REACAO ? a_.visual.reacao : BRILHO; };
    for (int i = 0; i < 6; i++)
        if (ui_.ficha(nome(L"toqueTecla", i), { b.x + 18 + (i % 2) * (rw + 6), b.y + 44 + (i / 2) * passo2, rw, passo2 - 7 }, REACOES[i], agora.reacao == i - 1)) cada([&](PorTecla& t) { t.reacao = i - 1; });
    p_.texto(L"Cor do toque", { b.x + 18, b.y + 42 + 3 * passo2, 200, 20 }, 12.5f, FRACO);
    constexpr const wchar_t* CORES[] = { L"Branca", L"Do efeito", L"Arco-íris", L"Escolhida" };
    for (int i = 0; i < 4; i++)
        if (ui_.ficha(nome(L"corToque", i), { b.x + 18 + (i % 2) * (rw + 6), b.y + 66 + (3 + i / 2) * passo2, rw, passo2 - 7 }, CORES[i], agora.reacao > 0 && agora.corReacao == i)) {
            cada([&](PorTecla& t) { comReacao(t); t.corReacao = i; });
            if (i == 3) corDe_ = 1;
        }

    ui_.opcoes(nome(L"corDe"), { d.x + 16, d.y + 12, w3 - 32, 32 }, { L"Cor da luz", L"Cor do toque" }, corDe_);
    uint32_t cor = static_cast<uint32_t>(corDe_ ? agora.corToque : agora.cor);
    if (ui_.seletor(nome(L"corTecla", corDe_), { d.x + 18, d.y + 56, w3 - 36, h - 56 - 62 }, cor))
        cada([&](PorTecla& t) {
            if (corDe_) { comReacao(t); t.corReacao = 3; t.corToque = static_cast<int>(cor); }
            else { if (t.efeito < FIXA || t.efeito > PISCA) t.efeito = FIXA; t.cor = static_cast<int>(cor); }
        });
    if (ui_.botao(nome(L"experimentar"), { d.x + 16, d.y + h - 48, w3 - 32, 34 }, L"Experimentar o toque", true))
        for (size_t i = 0; i < N_TECLAS; i++) if (escolhidas_[i]) motor_.apertou(static_cast<int>(i));
}
