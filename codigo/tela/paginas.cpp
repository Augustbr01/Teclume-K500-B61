#include "tela/paginas.h"
#include "entrada/digitacao.h"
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

void escolherModo(Ajustes& a, int m) { a.visual.modo = m; a.visual.paleta = a.paletaDoModo[m]; }

void surpreender(Ajustes& a) {
    static std::mt19937 dado{ std::random_device{}() };
    const auto sorte = [](int de, int ate) { return std::uniform_int_distribution<int>(de, ate)(dado); };
    int m;
    do m = sorte(ONDA, VARREDURA); while (m == a.visual.modo);
    a.paletaDoModo[m] = sorte(0, minhasCores() - 1);
    escolherModo(a, m);
    a.visual.velocidade = sorte(30, 70);
    a.visual.reacao = sorte(BRILHO, CRUZ);
    a.visual.corReacao = sorte(0, 2);
}

bool Paginas::iniciar() {
    for (int i : { 16, 17, 29, 29, 29, 30, 31, 32, 35, 36, 45, 47, 56, 56, 56, 56 }) for (int n = 0; n < 2; n++) (*minis_)[CALOR].efeitos.apertou(i);
    if (guardar_) mapa_ = abrirMapa();
    gancho_.mudar(mapa_);
    return p_.iniciar();
}

void Paginas::guardarJa() {
    if (semMudar_ >= 0 && guardar_) salvarAjustes(motor_.ajustes());
    semMudar_ = -1;
    if (semMudarMapa_ >= 0 && guardar_) guardarMapa(mapa_);
    semMudarMapa_ = -1;
}

std::wstring Paginas::resumo(const Visual& v) const {
    return MODOS[v.modo].nome + (MODOS[v.modo].paleta ? std::wstring(L" · ") + paletas()[v.paleta].nome : L"");
}

void Paginas::desenhar(ID2D1RenderTarget* rt, float L, float A, const Entrada& e, float dt) {
    p_.usar(rt);
    ui_.comecar(e, dt);
    dt_ = dt;
    tempo_ += dt;
    a_ = motor_.ajustes();
    r_ = motor_.retrato();
    const Ajustes antes = a_;
    rt->Clear(D2D1::ColorF(FUNDO));

    lateral(A);
    if (pagina != TECLAS_MACROS) pararGravacao();
    const float x = 236, w = L - x - 24;
    const float alturaTeclas = std::min((w - 36) * (BASE - TOPO + 8) / (DIREITA - ESQUERDA + 8), A * .37f);
    const Caixa topo{ x, 24, w, alturaTeclas + 36 };
    painel(topo);
    Luzes mostra = r_.luzes;
    if (pagina == DESENHAR) for (size_t i = 0; i < N_TECLAS; i++) mostra[i] = deHex(a_.desenho[i]);
    if (pagina == TECLAS_MACROS && vista_ < 2) tecladoMapa(topo.menor(18));
    else teclado(topo.menor(18), mostra);

    const Caixa resto{ x, topo.y + topo.h + 14, w, A - topo.y - topo.h - 38 };
    saidas_.ligar(pagina == AJUSTES);
    if (pagina == MODOS_) modos(resto);
    else if (pagina == REACAO) reacao(resto);
    else if (pagina == POR_TECLA) porTecla(resto);
    else if (pagina == TECLAS_MACROS) teclasMacros(resto);
    else if (pagina == DESENHAR) desenho(resto);
    else if (pagina == PROGRAMAS) programas(resto);
    else ajustes(resto);

    if (!(a_ == antes)) { motor_.mudar(a_); semMudar_ = 0; }
    else if (semMudar_ >= 0 && (semMudar_ += dt) > .6f) guardarJa();
    if (semMudarMapa_ >= 0 && (semMudarMapa_ += dt) > .8f) guardarJa();
}

void Paginas::lateral(float A) {
    p_.caixa({ 0, 0, 212, A }, 0x111318);
    constexpr uint32_t MARCA[] = { 0xFF5470, 0xFFB13D, 0x3DDC97, 0x4F9DFF };
    for (int i = 0; i < 4; i++) p_.caixa({ 22.f + (i % 2) * 13, 27.f + (i / 2) * 13, 11, 11 }, MARCA[i], 3.5f);
    p_.texto(L"Luzes", { 58, 22, 140, 22 }, 17, TEXTO, 700);
    p_.texto(L"K500-B61", { 58, 41, 140, 16 }, 11.5f, FRACO);

    struct Item { const wchar_t* nome; wchar_t icone; };
    constexpr Item ITENS[] = { { L"Modos", 0xE790 }, { L"Reação às teclas", 0xE765 }, { L"Luz por tecla", 0xE7C9 }, { L"Teclas e macros", 0xE92E }, { L"Desenho", 0xE771 }, { L"Programas", 0xECAA }, { L"Ajustes", 0xE713 } };
    for (int i = 0; i < N_PAGINAS; i++) {
        const Caixa b{ 12, 84.f + i * 44, 188, 40 };
        const uint32_t id = nome(L"pagina", i);
        if (ui_.clique(id, b)) pagina = i;
        const float s = ui_.anima(id, i == pagina ? 1.f : ui_.sobre(id, b) ? .5f : 0.f);
        p_.caixa(b, RELEVO, 10, s);
        if (i == pagina) p_.caixa({ 12, b.y + 11, 3, 18 }, DESTAQUE, 1.5f);
        p_.icone(ITENS[i].icone, { 24, b.y, 24, 40 }, 17, i == pagina ? DESTAQUE : FRACO);
        p_.texto(ITENS[i].nome, { 58, b.y, 138, 40 }, 14, i == pagina ? TEXTO : 0xBFC4D0, i == pagina ? 600 : 400);
    }
    if (ui_.botao(nome(L"surpresa"), { 16, A - 236, 180, 38 }, L"Me surpreenda", false, 0xE8B1)) { surpreender(a_); pagina = MODOS_; }
    ui_.barra(nome(L"brilho"), { 18, A - 182, 176, 44 }, L"Brilho", a_.brilho, 5, 100, std::to_wstring(a_.brilho) + L"%");
    ui_.chave(nome(L"ligado"), { 18, A - 118, 176, 40 }, L"Luzes ligadas", L"", a_.ligado);
    struct Situacao { uint32_t cor; const wchar_t* texto; };
    const Situacao s = r_.estado == Estado::Funcionando ? Situacao{ 0x3DDC97, L"Funcionando" }
        : r_.estado == Estado::SemTeclado ? Situacao{ 0xFF5470, L"Teclado não encontrado" }
        : r_.estado == Estado::ProgramaOficialAberto ? Situacao{ 0xFFB13D, L"Em pausa: feche o programa oficial do teclado" }
        : Situacao{ 0x6B7080, L"Desligado" };
    p_.circulo(23, A - 55, 4, s.cor);
    p_.texto(s.texto, { 35, A - 63, 165, 36 }, 12, FRACO, 400, Lado::Esquerda, true);
}

std::array<Caixa, N_TECLAS> Paginas::lugares(Caixa c, float& s) const {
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
    const auto k = lugares(c, s);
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
        if (pagina == DESENHAR) {  // pinta arrastando; o botão direito pega a cor
            if (em && ui_.mouse().direito) tinta_ = a_.desenho[i];
            else if (k[i].tem(ui_.mouse().x, ui_.mouse().y) && ui_.arrastar(nome(L"pintar"), c)) { a_.desenho[i] = tinta_; a_.visual.modo = DESENHO; }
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
        std::string n = TECLAS[i].nome;
        if (n.size() > 2 && (n[0] == 'L' || n[0] == 'R') && n[1] >= 'A' && n[1] <= 'Z') n.erase(0, 1);
        if (n == "Backspace") n = "Back";
        if (n != "Space") p_.texto(std::wstring(n.begin(), n.end()), k[i], (n.size() > 2 ? 7.5f : 10) * s, claro > .32f ? 0x101218 : 0xF4F5F8, 600, Lado::Meio);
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
    const Tons capa = { deHex(0xFF4D6D), deHex(0xFFC24D), deHex(0x6A4DFF) };
    for (int m = 0; m < N_MODOS; m++) {
        Visual v = a_.visual;
        v.modo = m; v.paleta = a_.paletaDoModo[m]; v.velocidade = 50;
        Tons p;
        if (v.paleta == minhasCores()) for (int x : v.minhas) p.push_back(deHex(x));
        else for (uint32_t x : paletas()[v.paleta].cores) p.push_back(deHex(x));
        if (m == CALOR) for (int i : { 29, 56, 17, 31 }) if (std::fmod(t, 1.5f) < passo) (*minis_)[m].efeitos.apertou(i);
        (*minis_)[m].efeitos.desenhar({ passo, v, p, capa, tela, som, pc, a_.desenho }, (*minis_)[m].luzes);
    }
}

void Paginas::cartao(Caixa c, int m) {
    const uint32_t id = nome(L"modo", m);
    if (ui_.clique(id, c)) escolherModo(a_, m);
    const bool este = a_.visual.modo == m;
    p_.caixa(c, este ? 0x232036 : PAINEL, 12);
    p_.caixa(c, 0xFFFFFF, 12, .05f * ui_.anima(id, ui_.sobre(id, c) ? 1.f : 0.f));
    if (este) p_.borda(c, DESTAQUE, 12, 2);
    const float s = (c.w - 20) / (DIREITA - ESQUERDA), h = (BASE - TOPO) * s, y = c.y + (c.h - h - 20) / 2;
    for (size_t i = 0; i < N_TECLAS; i++) {
        const Tecla& t = TECLAS[i];
        const Luz l = (*minis_)[m].luzes[i];
        p_.caixa({ c.x + 10 + (t.x0 - ESQUERDA) * s, y + (t.y0 - TOPO) * s, (t.x1 - t.x0 + 5) * s, (t.y1 - t.y0 + 3) * s },
                 paraHex(misturar(deHex(0x23262F), l * (1 / std::max(1.f, l.maior())), .92f)));
    }
    p_.texto(MODOS[m].nome, { c.x + 4, c.y + c.h - 24, c.w - 8, 20 }, 12.5f, este ? TEXTO : 0xBFC4D0, este ? 600 : 400, Lado::Meio);
}

void Paginas::modos(Caixa c) {
    andarMinis();
    const float w = (c.w - 7 * 8) / 8, h = std::clamp((c.h - 242) / 2, 70.f, 96.f);
    for (int m = 0; m < N_MODOS; m++) cartao({ c.x + (m % 8) * (w + 8), c.y + (m / 8) * (h + 8), w, h }, m);
    escolhas({ c.x, c.y + 2 * h + 22, c.w, c.h - 2 * h - 22 });
}

void Paginas::escolhas(Caixa c) {
    painel(c);
    Visual& v = a_.visual;
    const NomeModo& n = MODOS[v.modo];
    const float x = c.x + 20, meio = c.x + c.w * .56f, dir = c.x + c.w - meio - 20;
    p_.texto(n.nome, { x, c.y + 14, 300, 22 }, 17, TEXTO, 700);
    p_.texto(n.explica, { x, c.y + 36, v.modo == MUSICA ? c.w - 420 : c.w - 40, 18 }, 13, FRACO);
    const float y = c.y + 68;

    if (n.paleta) {
        const float lado = meio - x - 24, w = (lado - 6 * 8) / 7;
        int sobre = v.paleta;
        for (int i = 0; i < static_cast<int>(paletas().size()); i++) {
            const Caixa b{ x + (i % 7) * (w + 8), y + 22 + (i / 7) * 36.f, w, 28 };
            const uint32_t id = nome(L"paleta", i);
            if (ui_.clique(id, b)) { v.paleta = i; a_.paletaDoModo[v.modo] = i; }
            if (ui_.sobre(id, b)) sobre = i;
            std::vector<Pincel::Parada> cores;
            if (i == minhasCores()) for (int k : v.minhas) cores.push_back({ static_cast<uint32_t>(k), 1 });
            else for (uint32_t k : paletas()[i].cores) cores.push_back({ k, 1 });
            p_.degrade(b, cores, 8);
            if (i == v.paleta) { p_.borda({ b.x - 3, b.y - 3, b.w + 6, b.h + 6 }, 0xFFFFFF, 10, 2); }
        }
        p_.texto(L"Paleta: " + std::wstring(paletas()[sobre].nome), { x, y - 4, lado, 20 }, 13, FRACO);
    }
    if (n.velocidade) {
        const wchar_t* ritmo = v.velocidade < 20 ? L"Bem lenta" : v.velocidade < 42 ? L"Lenta" : v.velocidade < 60 ? L"Normal" : v.velocidade < 82 ? L"Rápida" : L"Bem rápida";
        ui_.barra(nome(L"velocidade"), { x, y + (n.paleta ? 100.f : 0.f), meio - x - 24, 42 }, L"Velocidade", v.velocidade, 0, 100, ritmo);
    }
    if (n.paleta && v.paleta == minhasCores()) {
        for (int i = 0; i < 3; i++) {
            const Caixa b{ meio + dir - 40, y + i * 48.f, 40, 40 };
            if (ui_.clique(nome(L"minha", i), b)) corAberta_ = i;
            p_.caixa(b, static_cast<uint32_t>(v.minhas[i]), 10);
            if (i == corAberta_) p_.borda({ b.x - 3, b.y - 3, 46, 46 }, 0xFFFFFF, 12, 2);
        }
        uint32_t cor = static_cast<uint32_t>(v.minhas[corAberta_]);
        if (ui_.seletor(nome(L"seletorMinhas", corAberta_), { meio, y, dir - 56, 138 }, cor)) v.minhas[corAberta_] = static_cast<int>(cor);
    } else if (n.paleta) {
        p_.texto(L"Cada modo lembra a paleta que você escolheu para ele. Em “Minhas cores”, a última da lista, você monta a sua.",
                 { meio, y + 22, dir, 60 }, 13, FRACO, 400, Lado::Esquerda, true);
    }

    if (v.modo == MUSICA || v.modo == ALBUM) {
        const Caixa b = v.modo == ALBUM ? Caixa{ x, y + 60, 190, 36 } : Caixa{ meio, y + 84, 190, 36 };
        if ((v.modo == ALBUM || v.paleta != minhasCores()) && ui_.botao(nome(L"irSaida"), b, L"Saída de som", false, 0xE767)) pagina = AJUSTES;
    }
    switch (v.modo) {
    case MUSICA:
        ui_.opcoes(nome(L"estilo"), { c.x + c.w - 380, c.y + 16, 360, 34 }, { L"Barras", L"Espelho", L"Pulso", L"Batidas" }, v.estiloMusica);
        break;
    case TELA:
        p_.texto(L"Cores", { x, y - 4, 200, 20 }, 13, FRACO);
        ui_.opcoes(nome(L"vivacidade"), { x, y + 20, meio - x - 24, 36 }, { L"Fiéis à tela", L"Vivas", L"Muito vivas" }, v.vivacidade);
        p_.texto(L"Transição", { x, y + 66, 200, 20 }, 13, FRACO);
        ui_.opcoes(nome(L"transicao"), { x, y + 90, meio - x - 24, 36 }, { L"Rápida", L"Média", L"Suave" }, v.transicao);
        [[fallthrough]];
    case AMBIENTE: {
        const float lx = v.modo == TELA ? meio : x;
        bool realcar = v.realcar;
        ui_.chave(nome(L"realcar"), { lx, y + 14, v.modo == TELA ? dir : meio - x - 24, 44 }, L"Realçar telas escuras", L"Clareia as luzes quando a tela está escura", realcar);
        v.realcar = realcar;
        break;
    }
    case ALBUM: {
        std::vector<Pincel::Parada> cores;
        for (const Luz& l : r_.faixa.cores) cores.push_back({ paraHex(l), 1 });
        p_.degrade({ meio, y, dir, 44 }, cores, 10);
        p_.texto(r_.faixa.titulo.empty() ? L"Nada tocando agora" : r_.faixa.titulo, { meio, y + 54, dir, 22 }, 15, TEXTO, 600);
        p_.texto(r_.faixa.titulo.empty() ? L"Toque algo no Spotify ou no navegador" : r_.faixa.artista, { meio, y + 76, dir, 20 }, 13, FRACO);
        break;
    }
    case CALOR:
        p_.texto(L"As teclas viram só uma luz mais quente. Nada do que você digita é guardado ou enviado.", { x, y, c.w - 40, 40 }, 13, FRACO, 400, Lado::Esquerda, true);
        break;
    case DESENHO:
        if (ui_.botao(nome(L"irDesenho"), { x, y, 190, 38 }, L"Abrir o desenho", true, 0xE771)) pagina = DESENHAR;
        break;
    }
}

void Paginas::reacao(Caixa c) {
    Visual& v = a_.visual;
    const Caixa um{ c.x, c.y, c.w, 176 };
    painel(um);
    const float x = um.x + 20;
    p_.texto(L"Quando você aperta uma tecla", { x, um.y + 14, 400, 22 }, 17, TEXTO, 700);
    p_.texto(L"A luz da reação aparece por cima de qualquer modo. Clique em uma tecla do desenho acima para experimentar.", { x, um.y + 36, um.w - 40, 18 }, 13, FRACO);
    ui_.opcoes(nome(L"reacao"), { x, um.y + 68, um.w - 40, 40 }, { L"Nada", L"Brilho", L"Anel", L"Explosão", L"Cruz" }, v.reacao);
    p_.texto(L"Cor da reação", { x, um.y + 122, 120, 36 }, 13, FRACO);
    ui_.opcoes(nome(L"corReacao"), { x + 120, um.y + 122, 380, 36 }, { L"Branca", L"Da paleta", L"Arco-íris" }, v.corReacao);

    const Caixa dois{ c.x, um.y + um.h + 14, c.w, std::min(c.h - um.h - 14, 200.f) };
    painel(dois);
    const float w = (dois.w - 80) / 2;
    bool wasd = v.wasd;
    ui_.chave(nome(L"wasd"), { x, dois.y + 16, w, 48 }, L"Destacar W A S D", L"Sempre brancas, para jogos", wasd);
    v.wasd = wasd;
    ui_.chave(nome(L"caps"), { x + w + 40, dois.y + 16, w, 48 }, L"Avisar Caps Lock", L"A tecla Caps fica branca enquanto estiver ligado", a_.caps);
    ui_.chave(nome(L"volume"), { x, dois.y + 78, w, 48 }, L"Barra de volume", L"Aparece nas teclas de 1 a = quando o volume muda", a_.barraVolume);
    p_.texto(L"Privacidade: o programa só percebe as teclas com uma reação, no modo Calor ou com as trocas ligadas. Nada é guardado nem enviado, fora as macros que você grava.",
             { x + w + 40, dois.y + 84, w, 60 }, 12, FRACO, 400, Lado::Esquerda, true);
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
    p_.texto(n ? std::to_wstring(n) + (n == 1 ? L" tecla escolhida" : L" teclas escolhidas") : L"Escolha as teclas no desenho", { um.x + 20, um.y, 270, um.h }, 15, TEXTO, 600);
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
        if (mudadas) p_.texto(std::to_wstring(mudadas) + (mudadas == 1 ? L" tecla já tem ajuste próprio (bolinha branca)." : L" teclas já têm ajuste próprio (bolinha branca)."), { c.x, y + h / 2 + 34, c.w, 22 }, 13, FRACO, 400, Lado::Meio);
        return;
    }
    const PorTecla agora = a_.teclas[primeira];
    const float w1 = std::floor(c.w * .43f), w2 = std::floor(c.w * .27f), w3 = c.w - w1 - w2 - 24;
    const Caixa a{ c.x, y, w1, h }, b{ a.x + w1 + 12, y, w2, h }, d{ b.x + w2 + 12, y, w3, h };
    painel(a); painel(b); painel(d);

    p_.texto(L"Luz", { a.x + 18, a.y + 12, 200, 22 }, 16, TEXTO, 700);
    p_.texto(L"Padrão segue o modo do teclado", { a.x + 18, a.y + 12, w1 - 36, 22 }, 12, FRACO, 400, Lado::Direita);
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
    constexpr const wchar_t* CORES[] = { L"Branca", L"Da paleta", L"Arco-íris", L"Escolhida" };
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

void Paginas::desenho(Caixa c) {
    const Caixa um{ c.x, c.y, c.w * .46f, std::min(c.h, 330.f) }, dois{ c.x + c.w * .46f + 14, c.y, c.w * .54f - 14, um.h };
    painel(um); painel(dois);
    ui_.seletor(nome(L"tinta"), { um.x + 20, um.y + 20, um.w - 40, um.h - 84 }, tinta_);
    constexpr uint32_t PRONTAS[] = { 0xFF2020, 0xFF8A00, 0xFFE000, 0x20E050, 0x00D0FF, 0x2850FF, 0x9A3CFF, 0xFF3DA8, 0xFFFFFF, 0x000000 };
    const float passo = (um.w - 40 - 28) / 9;
    for (int i = 0; i < 10; i++) {
        const float px = um.x + 34 + i * passo, py = um.y + um.h - 34;
        if (ui_.clique(nome(L"pronta", i), { px - 14, py - 14, 28, 28 })) tinta_ = PRONTAS[i];
        p_.circulo(px, py, 11, PRONTAS[i]);
        p_.anel(px, py, tinta_ == PRONTAS[i] ? 14.f : 11.f, tinta_ == PRONTAS[i] ? 0xFFFFFF : BORDA, tinta_ == PRONTAS[i] ? 2.f : 1.f);
    }
    const float x = dois.x + 20, w = dois.w - 40, b = (w - 10) / 2;
    p_.texto(L"Pinte o teclado", { x, dois.y + 14, w - 60, 22 }, 17, TEXTO, 700);
    p_.caixa({ x + w - 44, dois.y + 16, 44, 36 }, tinta_, 9);
    p_.borda({ x + w - 44, dois.y + 16, 44, 36 }, 0xFFFFFF, 9, 1, .25f);
    p_.texto(L"Arraste o mouse pelas teclas acima. O botão direito pega a cor de uma tecla.", { x, dois.y + 38, w - 60, 36 }, 13, FRACO, 400, Lado::Esquerda, true);
    const auto pintar = [&](auto cor) { for (size_t i = 0; i < N_TECLAS; i++) a_.desenho[i] = cor(i); a_.visual.modo = DESENHO; };
    if (ui_.botao(nome(L"tudo"), { x, dois.y + 92, b, 40 }, L"Pintar tudo")) pintar([&](size_t) { return tinta_; });
    if (ui_.botao(nome(L"nada"), { x + b + 10, dois.y + 92, b, 40 }, L"Apagar tudo")) pintar([](size_t) { return 0u; });
    if (ui_.botao(nome(L"iris"), { x, dois.y + 142, b, 40 }, L"Arco-íris")) pintar([](size_t i) { return hsv(TECLAS[i].x0 / 640, .85f, 1); });
    if (ui_.botao(nome(L"foto"), { x + b + 10, dois.y + 142, b, 40 }, L"Congelar as luzes de agora"))
        pintar([&](size_t i) { return paraHex(r_.luzes[i] * (1 / std::max(1.f, r_.luzes[i].maior()))); });
    bool usar = a_.visual.modo == DESENHO;
    if (ui_.chave(nome(L"usarDesenho"), { x, dois.y + 200, w, 48 }, L"Usar este desenho no teclado", L"Liga sozinho quando você pinta", usar)) escolherModo(a_, usar ? DESENHO : TELA);
}

void Paginas::programas(Caixa c) {
    const float w = (c.w - 14) / 2;
    const Caixa um{ c.x, c.y, w, c.h }, dois{ c.x + w + 14, c.y, w, c.h };
    painel(um); painel(dois);
    p_.texto(L"Usados há pouco", { um.x + 20, um.y + 14, w - 40, 22 }, 17, TEXTO, 700);
    p_.texto(L"Guarde as luzes de agora (" + resumo(a_.visual) + L") para um programa. Elas entram sozinhas quando ele estiver na frente.",
             { um.x + 20, um.y + 38, w - 40, 38 }, 13, FRACO, 400, Lado::Esquerda, true);
    float y = um.y + 88;
    int n = 0;
    for (const std::wstring& prog : r_.recentes) {
        const auto regra = std::find_if(a_.regras.begin(), a_.regras.end(), [&](const Regra& r) { return !_wcsicmp(r.programa.c_str(), prog.c_str()); });
        p_.texto(prog, { um.x + 20, y, w - 160, 36 }, 14, TEXTO);
        if (ui_.botao(nome(L"guardar", n++), { um.x + w - 130, y, 110, 34 }, regra == a_.regras.end() ? L"Guardar" : L"Trocar")) {
            if (regra != a_.regras.end()) regra->visual = a_.visual;
            else if (a_.regras.size() < 7) a_.regras.push_back({ prog, a_.visual });
        }
        y += 42;
    }
    if (r_.recentes.empty()) p_.texto(L"Abra um programa e volte aqui: ele aparece nesta lista.", { um.x + 20, y, w - 40, 40 }, 13, FRACO, 400, Lado::Esquerda, true);

    p_.texto(L"Luzes por programa", { dois.x + 20, dois.y + 14, w - 40, 22 }, 17, TEXTO, 700);
    p_.texto(a_.regras.empty() ? L"Nenhum programa guardado ainda." : L"Nos outros programas valem as luzes de sempre.", { dois.x + 20, dois.y + 38, w - 40, 20 }, 13, FRACO);
    y = dois.y + 80;
    int apagar = -1;
    for (int i = 0; i < static_cast<int>(a_.regras.size()); i++, y += 44) {
        const Regra& r = a_.regras[i];
        p_.texto(r.programa, { dois.x + 20, y, w - 90, 20 }, 14, TEXTO, 500);
        p_.texto(resumo(r.visual), { dois.x + 20, y + 19, w - 90, 18 }, 12, FRACO);
        const Caixa b{ dois.x + w - 54, y + 2, 34, 34 };
        const uint32_t id = nome(L"tirar", i);
        if (ui_.clique(id, b)) apagar = i;
        p_.caixa(b, RELEVO, 8, ui_.anima(id, ui_.sobre(id, b) ? 1.f : 0.f));
        p_.icone(0xE74D, b, 14, FRACO);
    }
    if (apagar >= 0) a_.regras.erase(a_.regras.begin() + apagar);
}

void Paginas::ajustes(Caixa c) {
    if (!inicioLido_) { inicio_ = abreComWindows(); inicioLido_ = true; }
    const float w = (c.w - 24) / 3, h = std::min(c.h, 420.f), l = w - 36;
    const Caixa um{ c.x, c.y, w, h }, dois{ c.x + w + 12, c.y, w, h };
    somDeOnde({ c.x + 2 * w + 24, c.y, w, h });
    painel(um); painel(dois);
    float x = um.x + 18, y = um.y + 14;
    p_.texto(L"Descanso", { x, y, l, 22 }, 17, TEXTO, 700);
    p_.texto(L"Apagar quando o PC ficar parado", { x, y + 32, l, 20 }, 13, FRACO);
    constexpr int TEMPOS[] = { 0, 5, 10, 30 };
    int t = static_cast<int>(std::find(std::begin(TEMPOS), std::end(TEMPOS), a_.dormir) - std::begin(TEMPOS));
    if (t > 3) t = -1;
    if (ui_.opcoes(nome(L"dormir"), { x, y + 56, l, 36 }, { L"Nunca", L"5", L"10", L"30 min" }, t)) a_.dormir = TEMPOS[t];
    ui_.chave(nome(L"bloqueado"), { x, y + 108, l, 44 }, L"Apagar com o PC bloqueado", L"Volta quando você entrar de novo", a_.apagarBloqueado);
    ui_.chave(nome(L"noite"), { x, y + 164, l, 44 }, L"Luz mais fraca à noite", L"Das 23h às 7h", a_.noite);
    if (a_.noite) ui_.barra(nome(L"brilhoNoite"), { x, y + 218, l, 44 }, L"Brilho à noite", a_.brilhoNoite, 0, 100, std::to_wstring(a_.brilhoNoite) + L"%");

    x = dois.x + 18;
    p_.texto(L"Programa", { x, y, l, 22 }, 17, TEXTO, 700);
    if (ui_.chave(nome(L"inicio"), { x, y + 34, l, 44 }, L"Abrir com o Windows", L"Começa escondido, perto do relógio", inicio_) && guardar_) { abrirComWindows(inicio_); inicio_ = abreComWindows(); }
    p_.texto(L"Fluidez", { x, y + 90, 60, 36 }, 13, FRACO);
    int f = a_.fluidez >= 60;
    if (ui_.opcoes(nome(L"fluidez"), { x + 64, y + 90, l - 64, 36 }, { L"Normal", L"Máxima" }, f)) a_.fluidez = f ? 60 : 30;

    y += 150;
    p_.texto(L"Foco", { x, y, l, 22 }, 17, TEXTO, 700);
    p_.texto(r_.foco < 0 ? L"As teclas de 1 a = enchem com o tempo. No fim, o teclado pisca verde."
                         : L"Faltam " + std::to_wstring(static_cast<int>(std::ceil(r_.focoMinutos))) + L" min", { x, y + 24, l, 36 }, 13, FRACO, 400, Lado::Esquerda, true);
    if (r_.foco >= 0) { p_.caixa({ x, y + 64, l, 6 }, 0x343946, 3); p_.caixa({ x, y + 64, std::max(6.f, l * r_.foco), 6 }, 0x3DDC97, 3); }
    const float b = (l - 20) / 3;
    int i = 0;
    for (int m : { 25, 50, 0 }) {
        if (ui_.botao(nome(L"foco", m), { x + i * (b + 10), y + 82, b, 38 }, m ? std::to_wstring(m) + L" min" : L"Parar", m == 25 && r_.foco < 0)) motor_.foco(m);
        i++;
    }
    p_.texto(L"Atalhos: Ctrl + Alt + Shift com L liga e desliga, M troca o modo, P troca a paleta, S surpreende, K liga as teclas e macros.", { x, y + 134, l, 64 }, 12, FRACO, 400, Lado::Esquerda, true);
}

// A lista das saídas ligadas, com o volume de cada uma ao vivo para achar a certa. A escolha é sempre de quem usa.
void Paginas::somDeOnde(Caixa c) {
    painel(c);
    const float x = c.x + 18, l = c.w - 36;
    p_.texto(L"Som", { x, c.y + 14, l, 22 }, 17, TEXTO, 700);
    p_.texto(L"De onde os modos Música e Álbum escutam", { x, c.y + 38, l, 18 }, 12, FRACO);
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
