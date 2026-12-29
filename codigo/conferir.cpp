#include "conferir.h"
#include "nucleo/idioma.h"
#include "tela/cola.h"
#include "tela/paginas.h"
#include <wincodec.h>
#include <chrono>
#include <cstdio>

namespace {
double processador() {
    FILETIME c, f, k, u;
    GetProcessTimes(GetCurrentProcess(), &c, &f, &k, &u);
    const auto s = [](FILETIME t) { return ((static_cast<ULONGLONG>(t.dwHighDateTime) << 32) | t.dwLowDateTime) / 1e7; };
    return s(k) + s(u);
}
std::string estreito(const std::wstring& w) {
    std::string s(WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr), 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, s.data(), static_cast<int>(s.size()), nullptr, nullptr);
    s.pop_back();
    return s;
}
bool salvarPng(IWICImagingFactory* wic, IWICBitmap* mapa, const wchar_t* png) {
    Microsoft::WRL::ComPtr<IWICStream> s;
    Microsoft::WRL::ComPtr<IWICBitmapEncoder> cod;
    Microsoft::WRL::ComPtr<IWICBitmapFrameEncode> q;
    wic->CreateStream(&s);
    if (FAILED(s->InitializeFromFilename(png, GENERIC_WRITE)) || FAILED(wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &cod))) return false;
    cod->Initialize(s.Get(), WICBitmapEncoderNoCache);
    cod->CreateNewFrame(&q, nullptr);
    q->Initialize(nullptr);
    q->WriteSource(mapa, nullptr);
    q->Commit();
    return SUCCEEDED(cod->Commit());
}
}

// Roda cada modo, paleta e estilo por 20 segundos simulados e procura valores impossíveis, teclado apagado ou parado.
int conferir(const wchar_t* relatorio) {
    FILE* arq = nullptr;
    if (_wfopen_s(&arq, relatorio, L"w") || !arq) return 1;
    int falhas = 0;
    const auto erro = [&](const std::string& s) { falhas++; std::fprintf(arq, "FALHA %s\n", s.c_str()); };
    const Ajustes padrao;
    for (int m = 0; m < N_MODOS; m++) {
        double pior = 0, soma = 0;
        float maximo = 0, minimoMedio = 9, muda = 0;
        for (int variante = 0; variante < static_cast<int>(paletas().size()); variante++) {
            for (int vel : { 0, 50, 100 }) {
                Efeitos ef;
                Reacoes re;
                Visual v;
                v.modo = m; v.velocidade = vel; v.estiloMusica = variante % N_ESTILOS; v.reacao = variante % N_REACOES; v.corReacao = variante % 3;
                v.paleta = variante;
                const Tons p = tonsDe(v, { deHex(0xFF4D6D), deHex(0x6A4DFF) });
                Luzes l{}, antes{}, tela{};
                Som som;
                float mediaTotal = 0;
                for (int q = 0; q < 600; q++) {
                    const float t = q / 30.f;
                    for (int b = 0; b < 14; b++) som.barras[b] = prender(.5f + .5f * std::sin(t * 4 + b));
                    som.grave = std::exp(-std::fmod(t, .5f) * 5); som.batidas = static_cast<int>(t * 2);
                    for (size_t i = 0; i < N_TECLAS; i++) tela[i] = { prender(.5f + .5f * std::sin(t + i)), .2f, prender(.5f + .5f * std::cos(t + i)) };
                    if (q % 9 == 0) { ef.apertou(q % N_TECLAS); re.apertou(q % N_TECLAS); }
                    const auto a = std::chrono::steady_clock::now();
                    ef.desenhar({ 1 / 30.f, v, p, p, tela, som, { .5f, .5f, .5f, .5f }, padrao.desenho }, l);
                    re.aplicar(v, padrao.teclas, p, 1 / 30.f, l);
                    const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - a).count();
                    pior = std::max(pior, us); soma += us;
                    for (size_t i = 0; i < N_TECLAS; i++) {
                        for (float c : { l[i].r, l[i].g, l[i].b }) if (!std::isfinite(c) || c < -1e-4f || c > 12) { erro(estreito(MODOS[m].nome) + ": valor " + std::to_string(c)); std::fclose(arq); return 1; }
                        maximo = std::max(maximo, l[i].maior());
                        mediaTotal += l[i].maior() / N_TECLAS / 600;
                        if (q) muda += std::abs(l[i].maior() - antes[i].maior());
                    }
                    antes = l;
                }
                minimoMedio = std::min(minimoMedio, mediaTotal);
            }
        }
        std::fprintf(arq, "%-10s maior luz %.2f | media mais baixa %.3f | movimento %.0f | %.1f us por quadro\n", estreito(MODOS[m].nome).c_str(), maximo, minimoMedio, muda, soma / (14 * 3 * 600));
        if (m != DESENHO && minimoMedio < .01f) erro(estreito(MODOS[m].nome) + ": quase apagado");
        if (m != DESENHO && muda < 1) erro(estreito(MODOS[m].nome) + ": parado");
    }
    // Guardar e ler de volta tem que dar exatamente o mesmo.
    Ajustes a = lerAjustes();
    a.visual.modo = LAVA; a.visual.minhas = { 0x123456, 0xFFFFFF, 0 }; a.brilho = 37; a.noite = true; a.dormir = 30; a.fluidez = 60; a.paletaDoModo[FOGO] = 12;
    a.desenho[60] = 0xABCDEF; a.saidaSom = L"{0.0.0.00000000}.{exemplo}"; a.microfone = L"{0.0.1.00000000}.{exemplo}"; a.modelo = OUTRO_TECLADO; a.viuAvisoJogos = true; a.teclas[16] = { DE_MODO + FOGO, 0x00FF00, CRUZ, 3, 0x0000FF }; a.teclas[60] = { PISCA, 0xFFFFFF, SEM_REACAO, 2, 0 }; a.regras = { { L"Programação é ótimo.exe", a.visual }, { L"jogo.exe", Visual{} } };
    salvarAjustes(a);
    if (!(lerAjustes() == a)) erro("os ajustes voltaram diferentes do arquivo");
    a.regras.pop_back();
    salvarAjustes(a);
    if (!(lerAjustes() == a)) erro("a regra apagada voltou");
    // Cada tecla com a própria luz e a própria reação, sem mexer nas vizinhas.
    {
        std::vector<Luzes> porModo(N_MODOS);
        for (int m = 0; m < N_MODOS; m++) porModo[m].fill({ m / 16.f, 0, 1 });
        const Luz comum{ .2f, .3f, .4f };
        const auto igual = [](Luz x, Luz y) { return std::abs(x.r - y.r) + std::abs(x.g - y.g) + std::abs(x.b - y.b) < 1e-4f; };
        PorTecla t;
        if (!igual(luzDaTecla(t, 3, 1, comum, porModo), comum)) erro("tecla padrao nao segue o teclado");
        t.efeito = FIXA; t.cor = 0xFF0000;
        if (!igual(luzDaTecla(t, 3, 1, comum, porModo), { 1, 0, 0 })) erro("cor fixa");
        t.efeito = APAGADA;
        if (luzDaTecla(t, 3, 1, comum, porModo).maior() > 0) erro("tecla apagada acesa");
        for (int e : { PULSA, PISCA }) {
            t.efeito = e;
            float de = 9, ate = 0;
            for (int q = 0; q < 300; q++) { const float x = luzDaTecla(t, 3, q / 30.f, comum, porModo).r; de = std::min(de, x); ate = std::max(ate, x); }
            if (de > .05f || ate < .95f) erro("pulsar ou piscar nao vai do apagado ao aceso");
        }
        for (int m = 0; m < DESENHO; m++) { t.efeito = DE_MODO + m; if (!igual(luzDaTecla(t, 3, 1, comum, porModo), porModo[m][3])) erro("tecla nao segue o modo escolhido"); }
        const auto aperta = [&](int tecla, int geral, const std::array<PorTecla, N_TECLAS>& teclas) {
            Reacoes re;
            Visual v;
            v.reacao = geral;
            re.apertou(tecla);
            Luzes l{};
            re.aplicar(v, teclas, { { 1, 1, 1 } }, .05f, l);
            return l;
        };
        std::array<PorTecla, N_TECLAS> teclas{};
        teclas[5] = { PADRAO, 0, BRILHO, 3, 0x0000FF };
        teclas[6].reacao = SEM_REACAO;
        const Luzes cinco = aperta(5, SEM_REACAO, teclas), seis = aperta(6, BRILHO, teclas), sete = aperta(7, BRILHO, teclas), oito = aperta(8, SEM_REACAO, teclas);
        if (cinco[5].b < .5f || cinco[5].r > .01f || cinco[6].maior() > 0) erro("reacao propria da tecla");
        if (seis[6].maior() > 0) erro("tecla marcada como Nada reagiu");
        if (sete[7].maior() < .5f) erro("reacao geral parou");
        if (oito[8].maior() > 0) erro("tecla sem reacao reagiu");
    }
    // Uma capa vermelha com detalhe azul precisa dar vermelho e azul.
    std::vector<unsigned char> capa;
    for (int i = 0; i < 2304; i++) for (int c : i % 4 ? std::array<int, 4>{ 20, 20, 220, 255 } : std::array<int, 4>{ 230, 60, 20, 255 }) capa.push_back(static_cast<unsigned char>(c));
    const Tons t = coresDaCapa(capa);
    if (t.size() != 2 || t[0].r < .9f || t[1].b < .9f) erro("cores da capa trocadas");
    if (coresDaCapa(std::vector<unsigned char>(9216, 128)).size() != 2) erro("capa cinza sem cor de reserva");
    // Sem a confirmação do modelo, nada pode sair para o teclado. Aqui o envio está ligado de verdade: quem segura é a trava.
    if (Ajustes{}.modelo != NAO_PERGUNTADO) erro("instalacao nova ja nasce confirmada");
    if (Teclado canal; canal.abrir(false) || canal.aberto() || canal.enviar({})) erro("canal abriu sem confirmacao");
    const bool ha = Teclado::parecido();
    for (int resposta : { NAO_PERGUNTADO, OUTRO_TECLADO }) {
        Ajustes b;
        b.modelo = resposta; b.dormir = 0; b.apagarBloqueado = false;
        escolherModo(b, AURORA);
        Motor m(b, true);
        m.comecar();
        Sleep(2600);
        const Retrato r = m.retrato();
        m.parar();
        if (r.envios || r.erros) erro("enviou cores sem confirmacao");
        if (r.estado != (ha ? Estado::SemConfirmar : Estado::SemTeclado) && r.estado != Estado::ProgramaOficialAberto) erro("a janela nao fica sabendo que falta confirmar");
    }
    std::fprintf(arq, "sem confirmar o modelo: teclado parecido %s, nenhum envio\n", ha ? "ligado" : "ausente");
    // De uma capa para outra: sem pulo, qualquer que seja o número de cores, e chegando mesmo na nova
    {
        const std::vector<Tons> capas = { {}, { deHex(0xFF0000), deHex(0x0000FF) }, { deHex(0x00FF00), deHex(0xFFFF00), deHex(0xFF00FF) }, { deHex(0xFFFFFF), deHex(0x9CB8FF) }, {}, { deHex(0x102030) } };
        const auto distancia = [](Luz p, Luz q) { return std::max({ std::abs(p.r - q.r), std::abs(p.g - q.g), std::abs(p.b - q.b) }); };
        Tons agora;
        seguirCapa(agora, capas[1], 1 / 60.f);
        float pulo = 0, longe = 0;
        for (const Tons& nova : capas) {
            for (int q = 0; q < 300; q++) {
                const Tons antes = agora;
                seguirCapa(agora, nova, 1 / 60.f);
                for (float onde = 0; onde < 1; onde += .05f) pulo = std::max(pulo, distancia(tom(antes, onde), tom(agora, onde)));
            }
            const Tons certa = capaOuPadrao(nova);
            longe = std::max({ longe, distancia(agora.front(), certa.front()), distancia(agora.back(), certa.back()) });
        }
        std::fprintf(arq, "troca de capa: maior passo %.3f por quadro, chega a %.4f da cor certa\n", pulo, longe);
        if (pulo > .04f || longe > .002f || agora.size() != 3) erro("troca de capa");
        Visual v;
        if (paletas()[minhasCores()].nome != std::wstring(L"Minhas cores") || minhasCores() != 13) erro("Minhas cores mudou de numero: arquivos antigos trocariam de cor");
        v.paleta = coresDoAlbum();
        if (tonsDe(v, capas[2]).size() != 3 || tonsDe(v, {}).size() != 2) erro("cores do album");
    }
    std::fprintf(arq, "falhas: %d\n", falhas);
    std::fclose(arq);
    return falhas;
}

int ouvir(const wchar_t* relatorio) {
    FILE* arq = nullptr;
    if (_wfopen_s(&arq, relatorio, L"w") || !arq) return 1;
    Saidas lista;
    lista.ligar(true);
    Sleep(400);
    Ouvido o;
    o.ligar(true);
    for (const SaidaDeSom& s : lista.agora()) {
        o.saida(s.id);
        Sleep(500);
        float nivel = 0, barra = 0;
        for (int i = 0; i < 40; i++) {
            Sleep(25);
            for (const SaidaDeSom& x : lista.agora()) if (x.id == s.id) nivel = std::max(nivel, x.nivel);
            const Som som = o.agora();
            barra = std::max(barra, *std::max_element(som.barras.begin(), som.barras.end()));
        }
        std::fprintf(arq, "%-42s medidor %.2f | programa ouve %.2f | aberto %d\n", estreito(s.nome).c_str(), nivel, barra, static_cast<int>(o.ouvindo()));
    }
    std::fclose(arq);
    return 0;
}

int testar(const wchar_t* relatorio, int enviar, const std::vector<std::wstring>& partes) {
    FILE* arq = nullptr;
    if (_wfopen_s(&arq, relatorio, L"w") || !arq) return 1;
    Ajustes a;
    a.dormir = 0;
    a.modelo = lerAjustes().modelo;  // só envia se o programa ao lado já tiver a confirmação
    Motor m(a, enviar != 0);
    m.comecar();
    for (const std::wstring& p : partes) {
        int modo = 0, segundos = 4, fluidez = 30;
        swscanf_s(p.c_str(), L"%d:%d:%d", &modo, &segundos, &fluidez);
        escolherModo(a, std::clamp(modo, 0, N_MODOS - 1));
        a.fluidez = std::clamp(fluidez, 30, 60);
        m.mudar(a);
        Sleep(600);
        const Retrato antes = m.retrato();
        const double cpu = processador();
        Luzes menor, maior;
        menor.fill({ 9, 9, 9 }); maior.fill({});
        const int n = std::clamp(segundos, 1, 60) * 20;
        for (int i = 0; i < n; i++) {
            Sleep(50);
            const Retrato r = m.retrato();
            for (size_t k = 0; k < N_TECLAS; k++) { menor[k].r = std::min(menor[k].r, r.luzes[k].maior()); maior[k].r = std::max(maior[k].r, r.luzes[k].maior()); }
        }
        const Retrato r = m.retrato();
        float claro = 0, varia = 0;
        for (size_t k = 0; k < N_TECLAS; k++) { claro = std::max(claro, maior[k].r); varia = std::max(varia, maior[k].r - menor[k].r); }
        std::fprintf(arq, "%-10s estado %d | %.1f envios/s, %d erros, %.2f ms cada | processador %.1f%% | mais clara %.2f, variacao %.2f | som %s | musica %s, %zu cores\n",
            estreito(MODOS[a.visual.modo].nome).c_str(), static_cast<int>(r.estado), (r.envios - antes.envios) / (n * .05), r.erros - antes.erros, r.msEnvio,
            (processador() - cpu) / (n * .05) * 100, claro, varia, r.ouvindo ? "sim" : "nao", r.faixa.titulo.empty() ? "nao" : "sim", r.faixa.cores.size());
        std::fflush(arq);
    }
    m.parar();
    std::fclose(arq);
    return 0;
}

int fotografar(const wchar_t* png, int pagina, int modo, const std::vector<std::wstring>& cliques) {
    using Microsoft::WRL::ComPtr;
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    UINT L = 1184, A = 821;  // o tamanho de abertura; "menor" como primeiro clique usa o mínimo
    const auto pediu = [&](const wchar_t* p) { return std::find(cliques.begin(), cliques.end(), p) != cliques.end(); };
    const bool menor = pediu(L"menor"), pergunta = pediu(L"pergunta");  // "pergunta": como na primeira vez, com o teclado de verdade
    if (menor) { L = 1084; A = 781; }
    usarIdioma(pediu(L"en") ? INGLES : pediu(L"es") ? ESPANHOL : PORTUGUES);
    Ajustes a;
    a.regras = { { L"jogo.exe", a.visual } };
    a.viuAvisoJogos = !pediu(L"aviso");
    for (size_t i = 0; i < N_TECLAS; i++) a.desenho[i] = hsv(TECLAS[i].x0 / 640, .85f, 1);
    escolherModo(a, std::clamp(modo, 0, N_MODOS - 1));
    Motor m(a, pergunta);
    Gancho g(false, nullptr, nullptr);
    Paginas p(m, g, false);
    if (!p.iniciar()) return 1;
    p.pagina = pagina;
    for (const std::wstring& c : cliques) if (!c.rfind(L"perfis", 0)) porExemplos(p, std::clamp(_wtoi(c.c_str() + 6), 1, MAX_CONJUNTOS));
    m.comecar();
    ComPtr<IWICImagingFactory> wic;
    ComPtr<IWICBitmap> mapa;
    ComPtr<ID2D1RenderTarget> rt;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));
    if (!wic || FAILED(wic->CreateBitmap(L, A, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnDemand, &mapa))) return 1;
    if (FAILED(p.fabrica()->CreateWicBitmapRenderTarget(mapa.Get(), D2D1::RenderTargetProperties(), &rt))) return 1;
    Entrada e;
    const auto quadros = [&](int n) { for (int i = 0; i < n; i++) { rt->BeginDraw(); p.desenhar(rt.Get(), static_cast<float>(L), static_cast<float>(A), e, .033f); rt->EndDraw(); e.apertou = e.soltou = false; Sleep(15); } };
    quadros(pergunta ? 120 : 50);
    for (const std::wstring& c : cliques) {
        if (swscanf_s(c.c_str(), L"%f,%f", &e.x, &e.y) != 2) continue;
        e.baixo = e.apertou = true; quadros(2);
        e.baixo = false; e.soltou = true; quadros(&c == &cliques.back() ? 2 : 12);  // a última foto sai logo depois do clique
    }
    const bool ok = salvarPng(wic.Get(), mapa.Get(), png);
    p.soltar();
    m.parar();
    return ok ? 0 : 1;
}

// A cola em três situações, sobre um fundo claro e um escuro para ver a transparência.
int fotografarCola(const wchar_t* png, int qual) {
    usarIdioma(qual);
    using Microsoft::WRL::ComPtr;
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    constexpr UINT L = 1300, A = 1080;
    ComPtr<IWICImagingFactory> wic;
    ComPtr<IWICBitmap> mapa;
    ComPtr<ID2D1RenderTarget> rt;
    Pincel p;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));
    if (!wic || !p.iniciar() || FAILED(wic->CreateBitmap(L, A, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnDemand, &mapa))) return 1;
    if (FAILED(p.fabrica()->CreateWicBitmapRenderTarget(mapa.Get(), D2D1::RenderTargetProperties(), &rt))) return 1;
    Mapeamento m;
    m.perfis.resize(2);
    aplicarPronta(prontas()[0], m.perfis[0]);
    escolherChamada(m.perfis[0], 2, 59);
    m.macros = { { 1, L"Combo", {} } };
    auto& c = m.perfis[0].camadas[2];
    c[16][0] = { acao::ABRIR, 0, 0, false, L"https://google.com" };
    c[29][0] = { acao::TECLA, 0x2E, acao::CTRL };
    c[42][0] = { acao::SOM, acao::PROG_MENOS, 0, false, L"Spotify.exe" };
    c[43][0] = { acao::SOM, acao::PROG_MAIS, 0, false, L"Spotify.exe" };
    c[48][0] = { acao::SOM, acao::MIC_ALTERNA };
    c[17][0] = { acao::MACRO, 1 };
    c[17][1] = { acao::TEXTO, 0, 0, false, L"Bom dia, tudo bem com você? Segue o arquivo." };
    for (int i : { 2, 4, 6 }) aplicarPronta(prontas()[i], m.perfis[1]);
    p.usar(rt.Get());
    rt->BeginDraw();
    rt->Clear(D2D1::ColorF(0xDDE3EA));
    p.caixa({ 0, 400, L, A }, 0x243B55);
    float y = 20;
    Toques dedos;
    { std::array<bool, N_TECLAS> a{}; for (int k : { 28, 22, 31 }) a[k] = true; dedos.comecar(a, true, 0); }
    const auto por = [&](float x, int tamanho, int perfil, int camada, Vez::Mostra como, const Toques& toques = {}) {
        m.colaTamanho = tamanho;
        const D2D1_SIZE_F t = Cola::tamanho(p, m, perfil, camada, como);
        rt->SetTransform(D2D1::Matrix3x2F::Translation(x, y));
        Cola::desenhar(p, t, m, perfil, camada, como, toques);
        rt->SetTransform(D2D1::Matrix3x2F::Identity());
        return t.height;
    };
    por(20, 0, 0, 1, Vez::TECLADO, dedos);
    por(580, 1, 0, 2, Vez::TECLADO);
    y += 260;
    por(20, 0, 1, 2, Vez::AVISO);
    y = 440;
    por(20, 2, 1, 1, Vez::TECLADO, dedos);
    y += 360;
    por(20, 1, 1, 2, Vez::TECLADO);
    if (FAILED(rt->EndDraw())) return 1;
    p.soltar();
    return salvarPng(wic.Get(), mapa.Get(), png) ? 0 : 1;
}
