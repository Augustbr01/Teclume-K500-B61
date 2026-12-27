#include "tela/cola.h"
#include "nucleo/efeitos.h"
#include "nucleo/idioma.h"
#include "tela/paginas.h"
#include <shellscalingapi.h>
#include <chrono>
using namespace tema;

namespace {
double agoraMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
constexpr float LARGURAS[] = { 540, 680, 840 };
constexpr size_t LINHAS = 8;  // da legenda, em duas colunas

// O que não cabe escrito na tecla vai embaixo: "A  Abre google.com".
std::vector<std::pair<std::wstring, std::wstring>> legenda(const Mapeamento& m, int perfil, int camada) {
    std::vector<std::pair<std::wstring, std::wstring>> v;
    constexpr const wchar_t* COMO[] = { L"{}", L"{} (segurar)", L"{} (2 toques)" };
    for (int k = 0; k < static_cast<int>(N_TECLAS); k++)
        for (int g = 0; g < acao::N_GESTOS; g++) {
            const Acao& a = m.perfis[perfil].camadas[camada][k][g];
            const bool precisa = a.tipo == acao::ABRIR || a.tipo == acao::TEXTO || a.tipo == acao::MACRO || a.tipo == acao::SOM || a.tipo == acao::PERFIL || (g && a.tipo);
            if (precisa && v.size() < LINHAS) v.emplace_back(trf(COMO[g], nomeTecla(k, true)), porExtenso(a, m));
        }
    return v;
}
}

void Vez::camada(int c, bool travada, double t) {
    if (c == c_ && travada == travada_) return;
    agora(t);  // guarda se a que estava ligada já tinha sido vista
    c_ = c; travada_ = travada; desde_ = t;
    if (!c) vista_ = 0;
}
Vez::Mostra Vez::agora(double t) {
    if (!c_) return NADA;
    if (travada_) {
        if (vista_ != c_ && t - desde_ < LIGOU) return TECLADO;
        vista_ = c_;
        return AVISO;
    }
    return t - desde_ >= ESPERA ? TECLADO : vista_ ? AVISO : NADA;
}
double Vez::proximo(double t) {
    if (c_ && travada_ && vista_ != c_ && t - desde_ < LIGOU) return desde_ + LIGOU;
    if (c_ && !travada_ && t - desde_ < ESPERA) return desde_ + ESPERA;
    return std::numeric_limits<double>::infinity();
}

D2D1_SIZE_F Cola::tamanho(Pincel& p, const Mapeamento& m, int perfil, int camada, Vez::Mostra mostra) {
    if (mostra == Vez::AVISO) return { p.largura(nomeCombinacao(m.perfis[perfil], camada), 13, 600) + 48, 34 };
    const float w = LARGURAS[std::clamp(m.colaTamanho, 0, 2)], k = w / LARGURAS[1];
    const size_t linhas = (legenda(m, perfil, camada).size() + 1) / 2;
    return { w, (w - 32 * k) * (BASE - TOPO + 8) / (DIREITA - ESQUERDA + 8) + (54 + (linhas ? 12 + 22.f * linhas : 0)) * k };
}

void Cola::desenhar(Pincel& p, D2D1_SIZE_F t, const Mapeamento& m, int perfil, int camada, Vez::Mostra mostra) {
    const Perfil& f = m.perfis[perfil];
    const uint32_t cor = CORES_CAMADA[camada];
    const std::wstring titulo = nomeCombinacao(f, camada);
    const Caixa tudo{ 0, 0, t.width, t.height };
    if (mostra == Vez::AVISO) {
        p.caixa(tudo, FUNDO, 17, .94f);
        p.borda(tudo, cor, 17, 1.5f, .8f);
        p.circulo(20, 17, 4.5f, cor);
        p.texto(titulo, { 33, 0, t.width - 40, 34 }, 13, TEXTO, 600);
        return;
    }
    const float e = t.width / LARGURAS[1], altura = (t.width - 32 * e) * (BASE - TOPO + 8) / (DIREITA - ESQUERDA + 8);
    p.caixa(tudo, FUNDO, 16 * e, .94f);
    p.borda(tudo, BORDA, 16 * e);
    p.circulo(24 * e, 21 * e, 4.5f * e, cor);
    p.texto(titulo, { 37 * e, 8 * e, t.width - 60 * e, 26 * e }, 14.5f * e, TEXTO, 700);
    float s;
    const auto k = lugaresDoTeclado({ 16 * e, 40 * e, t.width - 32 * e, altura }, s);
    std::array<const wchar_t*, N_TECLAS> chama{};
    for (const Chamada& q : chamadas(f, camada)) {
        chama[q.tecla] = q.trava ? L"desliga" : L"segure";
        if (q.camada) for (const Chamada& pai : chamadas(f, q.camada)) if (!pai.camada) chama[pai.tecla] = L"segure";
    }
    for (int i = 0; i < static_cast<int>(N_TECLAS); i++) {
        const Gestos& g = f.camadas[camada][i];
        const std::wstring n = nomeTecla(i);
        if (chama[i]) {
            p.caixa(k[i], cor, 6 * s, .9f);
            p.texto(chama[i], k[i], 8.5f * s, 0x0D0E12, 700, Lado::Meio);
        } else if (configurada(g)) {
            const Acao& a = g[0].tipo ? g[0] : g[1].tipo ? g[1] : g[2];
            const bool outra = a.tipo == acao::CAMADA || a.tipo == acao::TRAVA;
            const std::wstring r = outra ? tr(L"liga") : rotulo(a, m);
            p.caixa(k[i], cor, 6 * s, .3f);
            p.borda(k[i], cor, 6 * s, 1.5f);
            p.texto(n, { k[i].x, k[i].y + 2 * s, k[i].w, 9 * s }, 6.5f * s, 0xC9CEDA, 500, Lado::Meio);
            p.texto(r, { k[i].x + 1, k[i].y + 10 * s, k[i].w - 2, k[i].h - 11 * s }, (r.size() > 5 ? 6.6f : r.size() > 2 ? 9 : 14) * s, 0xFFFFFF, 700, Lado::Meio);
        } else {
            p.caixa(k[i], 0x1B1D24, 6 * s, .7f);
            p.texto(n, k[i], (n.size() > 2 ? 7.f : 9.f) * s, 0x5A6070, 400, Lado::Meio);
        }
    }
    float y = (40 + 8) * e + altura;
    const auto itens = legenda(m, perfil, camada);
    const float w = (t.width - 40 * e) / 2;
    for (size_t i = 0; i < itens.size(); i++) {
        const float x = 20 * e + (i % 2) * w, tw = p.largura(itens[i].first, 12.5f * e, 700) + 10 * e;
        p.texto(itens[i].first, { x, y, tw, 22 * e }, 12.5f * e, cor, 700);
        p.texto(itens[i].second, { x + tw, y, w - tw - 8 * e, 22 * e }, 12.5f * e, 0xD5D9E3);
        if (i % 2) y += 22 * e;
    }
}

D2D1_SIZE_F Cola::tamanho(Pincel& p, const Conjunto& c) { return { 84 + std::max(p.largura(L"Perfil", 12), p.largura(nomeConjunto(c), 17, 700)), 60 }; }
void Cola::desenhar(Pincel& p, D2D1_SIZE_F t, const Conjunto& c) {
    p.caixa({ 0, 0, t.width, t.height }, FUNDO, 16, .94f);
    p.borda({ 0, 0, t.width, t.height }, corDe(c), 16, 1.5f, .8f);
    p.caixa({ 11, 11, 38, 38 }, corDe(c), 11, .2f);
    p.icone(simboloDe(c), { 11, 11, 38, 38 }, 19, corDe(c));
    p.texto(L"Perfil", { 61, 10, t.width - 70, 16 }, 12, FRACO);
    p.texto(nomeConjunto(c), { 61, 26, t.width - 66, 24 }, 17, TEXTO, 700);
}

Cola::~Cola() {
    if (j_) DestroyWindow(j_);
    p_.soltar();
    rt_.Reset();
    if (dc_) { if (mapa_) { SelectObject(dc_, antigo_); DeleteObject(mapa_); } DeleteDC(dc_); }
}

bool Cola::criar(HINSTANCE inst) {
    WNDCLASSW c{};
    c.lpfnWndProc = mensagens; c.hInstance = inst; c.lpszClassName = L"TeclumeCola";
    RegisterClassW(&c);
    j_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, c.lpszClassName, L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, inst, nullptr);
    if (!j_ || !p_.iniciar()) return false;
    SetWindowLongPtrW(j_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    dc_ = CreateCompatibleDC(nullptr);
    return dc_ != nullptr;
}

LRESULT CALLBACK Cola::mensagens(HWND j, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_TIMER) { if (auto* eu = reinterpret_cast<Cola*>(GetWindowLongPtrW(j, GWLP_USERDATA))) eu->andar(); return 0; }
    if (m == WM_NCHITTEST) return HTTRANSPARENT;
    if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    return DefWindowProcW(j, m, w, l);
}

void Cola::camada(const Mapeamento& m, int perfil, int c, bool travada) {
    if (!j_) return;
    if (!m.cola || perfil >= static_cast<int>(m.perfis.size())) c = 0;
    if (c) { m_ = m; perfil_ = perfil; pintada_ = 0; }  // o programa da frente pode ter mudado as teclas
    demoAte_ = 0;
    vez_.camada(c, c && travada, agoraMs());
    andar();
}

void Cola::demonstrar(const Mapeamento& m, int perfil) {
    if (!j_) return;
    m_ = m;
    perfil_ = perfil;
    pintada_ = 0;
    int c = 1;
    while (c < N_CAMADAS && std::none_of(m_.perfis[perfil_].camadas[c].begin(), m_.perfis[perfil_].camadas[c].end(), configurada)) c++;
    if (c == N_CAMADAS) aplicarPronta(prontas()[0], m_.perfis[perfil_]), c = 1;  // ainda sem combinação: mostra um exemplo
    const double t = agoraMs();
    vez_ = {};
    vez_.camada(c, false, t - Vez::ESPERA);
    demoAte_ = t + 3000;
    andar();
}

void Cola::perfil(const Conjunto& c, int lugar) {
    if (!j_) return;
    trocou_.nome = c.nome; trocou_.cor = c.cor; trocou_.simbolo = c.simbolo;
    m_.colaLugar = lugar;
    trocouAte_ = agoraMs() + 1500;
    if (mostra_ != Vez::NADA) pintada_ = -1;  // já havia algo na tela: pinta de novo
    andar();
}

void Cola::andar() {
    const double t = agoraMs();
    if (trocouAte_ && t >= trocouAte_) { trocouAte_ = 0; if (vez_.agora(t) != Vez::NADA) pintada_ = -1; }
    if (demoAte_ && t >= demoAte_) { demoAte_ = 0; vez_.camada(0, false, t); }
    const Vez::Mostra quer = trocouAte_ ? Vez::TROCOU : vez_.agora(t);
    const int c = vez_.qual(t);
    const float dt = static_cast<float>(std::min(50., t - antes_));
    antes_ = t;
    if (quer != Vez::NADA && (quer != mostra_ || (quer == Vez::TROCOU ? pintada_ < 0 : c != pintada_))) {
        if (mostra_ == Vez::NADA) alfa_ = 0;
        mostra_ = quer;
        pintar(c, quer);
    }
    const float alvo = quer == Vez::NADA ? 0.f : 1.f, era = alfa_;
    alfa_ = alvo > alfa_ ? std::min(alvo, alfa_ + dt / 110) : std::max(alvo, alfa_ - dt / 90);
    if (mostra_ != Vez::NADA && (alfa_ != era || alfa_ == alvo)) por();
    if (quer == Vez::NADA && alfa_ <= 0 && mostra_ != Vez::NADA) { ShowWindow(j_, SW_HIDE); mostra_ = Vez::NADA; pintada_ = 0; }
    double p = vez_.proximo(t);
    for (const double ate : { demoAte_, trocouAte_ }) if (ate) p = std::min(p, ate);
    if (alfa_ != alvo) SetTimer(j_, 1, 10, nullptr);
    else if (p < 1e300) SetTimer(j_, 1, static_cast<UINT>(std::clamp(p - t, 10., 5000.)), nullptr);
    else KillTimer(j_, 1);
}

// Pinta em uma imagem com transparência, no tamanho certo para o monitor do programa em uso.
void Cola::pintar(int c, Vez::Mostra mostra) {
    pintada_ = c;
    const HMONITOR tela = MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO i{ sizeof i };
    GetMonitorInfoW(tela, &i);
    UINT dx = 96, dy = 96;
    GetDpiForMonitor(tela, MDT_EFFECTIVE_DPI, &dx, &dy);
    const float e = dx / 96.f;
    const D2D1_SIZE_F t = mostra == Vez::TROCOU ? tamanho(p_, trocou_) : tamanho(p_, m_, perfil_, c, mostra);
    const SIZE novo{ static_cast<LONG>(std::ceil(t.width * e)), static_cast<LONG>(std::ceil(t.height * e)) };
    if (!mapa_ || novo.cx != tam_.cx || novo.cy != tam_.cy) {
        BITMAPINFO b{};
        b.bmiHeader = { sizeof b.bmiHeader, novo.cx, -novo.cy, 1, 32, BI_RGB };
        void* dados = nullptr;
        HBITMAP nova = CreateDIBSection(dc_, &b, DIB_RGB_COLORS, &dados, nullptr, 0);
        if (!nova) return;
        const HGDIOBJ era = SelectObject(dc_, nova);
        if (mapa_) DeleteObject(mapa_); else antigo_ = era;
        mapa_ = nova;
        tam_ = novo;
    }
    for (int tentativa = 0; tentativa < 2; tentativa++) {
        if (!rt_) {
            const auto p = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
            if (FAILED(p_.fabrica()->CreateDCRenderTarget(&p, &rt_))) return;
        }
        const RECT r{ 0, 0, tam_.cx, tam_.cy };
        rt_->BindDC(dc_, &r);
        rt_->SetDpi(static_cast<float>(dx), static_cast<float>(dx));
        rt_->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);  // o outro tipo mancha sobre fundo transparente
        p_.usar(rt_.Get());
        rt_->BeginDraw();
        rt_->Clear(D2D1::ColorF(0, 0));
        if (mostra == Vez::TROCOU) desenhar(p_, t, trocou_);
        else desenhar(p_, t, m_, perfil_, c, mostra);
        if (rt_->EndDraw() != D2DERR_RECREATE_TARGET) break;
        p_.soltar();
        rt_.Reset();
    }
    const RECT& a = i.rcWork;
    const LONG m = static_cast<LONG>(24 * e);
    const bool canto = mostra == Vez::AVISO || m_.colaLugar == 2;
    lugar_.x = canto ? a.right - tam_.cx - m : a.left + (a.right - a.left - tam_.cx) / 2;
    lugar_.y = m_.colaLugar == 1 ? a.top + m : a.bottom - tam_.cy - m;
}

void Cola::por() {
    POINT zero{};
    BLENDFUNCTION b{ AC_SRC_OVER, 0, static_cast<BYTE>(std::lround(255 * alfa_)), AC_SRC_ALPHA };
    UpdateLayeredWindow(j_, nullptr, &lugar_, &tam_, dc_, &zero, 0, &b, ULW_ALPHA);
    if (!IsWindowVisible(j_)) SetWindowPos(j_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
