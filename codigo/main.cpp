// Teclume K500-B61: janela, ícone perto do relógio, atalhos e modos de conferência.
#include "conferir.h"
#include "entrada/digitacao.h"
#include "nucleo/idioma.h"
#include "nucleo/nome.h"
#include "saida/inicio.h"
#include "tela/cola.h"
#include "tela/paginas.h"
#include <commdlg.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <windowsx.h>
#include <wtsapi32.h>
#include <chrono>

namespace {
constexpr UINT AVISO_ICONE = WM_APP + 1, MOSTRAR = WM_APP + 2, ENCERRAR = WM_APP + 3, COMANDO_LUZ = WM_APP + 4, PROCURAR = WM_APP + 5, TROCADA = WM_APP + 6, COMBINACAO = WM_APP + 7, AO_VIVO = WM_APP + 8;
constexpr UINT_PTR RELOGIO = 1, QUADRO = 2;
enum Item : UINT { ABRIR = 1, LIGAR, SURPRESA, SAIR, FOCO, TECLAS_, MICROFONE_, BRILHO_ = 100, MODO_ = 300, PERFIL_ = 500 };
enum Atalho { A_LIGAR = 1, A_MODO, A_PALETA, A_SURPRESA, A_TECLAS, A_PERFIL };  // A_PERFIL + i: o perfil dessa posição
constexpr const wchar_t* CLASSE = L"Teclume";

std::unique_ptr<Motor> motor;
std::unique_ptr<Gancho> gancho;
std::unique_ptr<Paginas> paginas;
std::unique_ptr<Cola> cola;
std::atomic<HWND> janela{ nullptr };
Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> alvo;
Entrada entrada;
NOTIFYICONDATAW icone{};
UINT barraRecriada = 0;
int estadoMostrado = -1, idiomaMostrado = 0;
bool escutando = false;
std::array<bool, N_TECLAS> embaixo{};
std::chrono::steady_clock::time_point ultimoQuadro;
ULONGLONG ultimoMouse = 0;

float escala(HWND j) { return GetDpiForWindow(j) / 96.f; }

void mostrarEstado(HWND j, bool novo = false) {
    const Estado e = motor->retrato().estado;
    if (!novo && static_cast<int>(e) == estadoMostrado && idioma() == idiomaMostrado) return;
    estadoMostrado = static_cast<int>(e); idiomaMostrado = idioma();
    icone.cbSize = sizeof icone; icone.hWnd = j; icone.uID = 1;
    icone.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; icone.uCallbackMessage = AVISO_ICONE;
    icone.hIcon = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(e == Estado::Funcionando ? 1 : 2), IMAGE_ICON,
                                                GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED));
    wcscpy_s(icone.szTip, (NOME + tr(e == Estado::Funcionando ? L""
        : e == Estado::SemTeclado ? L": teclado não encontrado"
        : e == Estado::SemConfirmar ? L": abra e confirme o modelo do teclado"
        : e == Estado::ProgramaOficialAberto ? L": em pausa, feche o programa oficial"
        : L": luzes desligadas")).c_str());
    if (novo || !Shell_NotifyIconW(NIM_MODIFY, &icone)) Shell_NotifyIconW(NIM_ADD, &icone);
}

void mostrarJanela(HWND j) {
    ShowWindow(j, IsIconic(j) ? SW_RESTORE : SW_SHOW);
    SetForegroundWindow(j);
    SetTimer(j, QUADRO, 15, nullptr);
}

template <class F> void trocar(F f) {
    Ajustes a = motor->ajustes();
    f(a);
    motor->mudar(a);
    salvarAjustes(a);
}

void irParaPerfil(int id) {  // 0 = o próximo
    paginas->usarPerfil(id);
    if (cola && paginas->mapa().cola) cola->perfil(paginas->perfilEmUso(), paginas->mapa().colaLugar);
}

void comandoLuz(int qual) {
    if (qual >= acao::PEDE_PERFIL) { irParaPerfil(qual - acao::PEDE_PERFIL); return; }
    const bool semSom = motor->retrato().semSom;  // muda o efeito que está aceso agora
    switch (qual) {
    case acao::LIGA_LUZ: trocar([](Ajustes& a) { a.ligado = !a.ligado; }); break;
    case acao::PROXIMO_MODO: trocar([&](Ajustes& a) {
        int m = ((semSom ? a.silencio.visual : a.visual).modo + 1) % N_MODOS;
        if (semSom && m == MUSICA) m++;  // no silêncio ele fica apagado
        escolherModo(a, m, semSom);
    }); break;
    case acao::PROXIMA_PALETA: trocar([&](Ajustes& a) { Visual& v = semSom ? a.silencio.visual : a.visual; a.paletaDoModo[v.modo] = v.paleta = (v.paleta + 1) % static_cast<int>(paletas().size()); }); break;
    case acao::MAIS_BRILHO: trocar([](Ajustes& a) { a.brilho = std::min(100, a.brilho + 10); }); break;
    case acao::MENOS_BRILHO: trocar([](Ajustes& a) { a.brilho = std::max(5, a.brilho - 10); }); break;
    case acao::SURPRESA: trocar([&](Ajustes& a) { surpreender(a, semSom); }); break;
    case acao::FOCO: motor->foco(motor->retrato().foco < 0 ? 25 : 0); break;
    }
}

void abrirMenu(HWND j) {
    const Ajustes a = motor->ajustes();
    const bool semSom = motor->retrato().semSom;
    const auto marca = [](bool m) -> UINT { return MF_STRING | (m ? MF_CHECKED : MF_UNCHECKED); };
    HMENU menu = CreatePopupMenu(), brilho = CreatePopupMenu(), modo = CreatePopupMenu(), perfil = CreatePopupMenu();
    const Conjuntos& perfis = paginas->conjuntos();
    for (int p = 0; p < static_cast<int>(perfis.lista.size()); p++) {
        std::wstring n = naTela(nomeConjunto(perfis.lista[p]));
        for (size_t e = 0; (e = n.find(L'&', e)) != std::wstring::npos; e += 2) n.insert(e, 1, L'&');  // sozinho, o Windows entende como atalho
        AppendMenuW(perfil, marca(p == perfis.atual), PERFIL_ + p, n.c_str());
    }
    for (int b : { 100, 75, 50, 25, 10 }) AppendMenuW(brilho, marca(a.brilho == b), BRILHO_ + b, (std::to_wstring(b) + L"%").c_str());
    for (int m = 0; m < N_MODOS; m++) AppendMenuW(modo, marca((semSom ? a.silencio.visual : a.visual).modo == m) | (semSom && m == MUSICA ? MF_GRAYED : 0), MODO_ + m, tr(MODOS[m].nome).c_str());
    AppendMenuW(menu, MF_STRING, ABRIR, tr(L"Abrir a janela").c_str());
    SetMenuDefaultItem(menu, ABRIR, FALSE);
    AppendMenuW(menu, marca(a.ligado), LIGAR, tr(L"Luzes ligadas").c_str());
    AppendMenuW(menu, marca(paginas->teclasLigadas()), TECLAS_, tr(L"Trocas de tecla ligadas").c_str());
    const int mudo = motor->retrato().microfoneMudo;
    AppendMenuW(menu, marca(mudo == 1) | (mudo < 0 ? MF_GRAYED : 0), MICROFONE_, tr(L"Microfone mudo").c_str());
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(perfil), tr(L"Perfil").c_str());
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(modo), tr(L"Efeito").c_str());
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(brilho), tr(L"Brilho das luzes").c_str());
    AppendMenuW(menu, MF_STRING, SURPRESA, tr(L"Me surpreenda").c_str());
    AppendMenuW(menu, MF_STRING, FOCO, tr(motor->retrato().foco < 0 ? L"Foco de 25 minutos" : L"Parar o foco").c_str());
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, SAIR, tr(L"Sair").c_str());
    POINT p;
    GetCursorPos(&p);
    SetForegroundWindow(j);  // sem isto, o menu não fecha ao clicar fora
    const UINT i = static_cast<UINT>(TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, j, nullptr));
    DestroyMenu(menu);
    if (i == ABRIR) mostrarJanela(j);
    else if (i == SAIR) DestroyWindow(j);
    else if (i == LIGAR) trocar([](Ajustes& x) { x.ligado = !x.ligado; });
    else if (i == TECLAS_) paginas->ligarTeclas(!paginas->teclasLigadas());
    else if (i == MICROFONE_) gancho->executor.pedir({ acao::SOM, acao::MIC_ALTERNA }, true);
    else if (i == SURPRESA) comandoLuz(acao::SURPRESA);
    else if (i == FOCO) comandoLuz(acao::FOCO);
    else if (i >= PERFIL_) { if (i - PERFIL_ < perfis.lista.size()) irParaPerfil(perfis.lista[i - PERFIL_].id); }
    else if (i >= MODO_) trocar([&](Ajustes& x) { escolherModo(x, static_cast<int>(i - MODO_), semSom); });
    else if (i > BRILHO_) trocar([&](Ajustes& x) { x.brilho = static_cast<int>(i - BRILHO_); });
}

void pintar(HWND j) {
    PAINTSTRUCT ps;
    BeginPaint(j, &ps);
    if (!alvo) {
        RECT r;
        GetClientRect(j, &r);
        auto p = D2D1::RenderTargetProperties();
        p.dpiX = p.dpiY = 96 * escala(j);
        paginas->fabrica()->CreateHwndRenderTarget(p, D2D1::HwndRenderTargetProperties(j, D2D1::SizeU(r.right, r.bottom)), &alvo);
    }
    if (alvo) {
        const auto agora = std::chrono::steady_clock::now();
        const float dt = std::min(.1f, std::chrono::duration<float>(agora - ultimoQuadro).count());
        ultimoQuadro = agora;
        const D2D1_SIZE_F t = alvo->GetSize();
        alvo->BeginDraw();
        paginas->desenhar(alvo.Get(), t.width, t.height, entrada, dt);
        entrada.apertou = entrada.soltou = entrada.direito = false;
        entrada.roda = 0;
        entrada.texto.clear();
        if (paginas->pediuArquivo()) PostMessageW(j, PROCURAR, 0, 0);
        if (paginas->pediuCola() && cola) cola->demonstrar(paginas->mapa(), paginas->perfilVisto());
        if (alvo->EndDraw() == D2DERR_RECREATE_TARGET) { paginas->soltar(); alvo.Reset(); }
    }
    EndPaint(j, &ps);
}

LRESULT CALLBACK mensagens(HWND j, UINT m, WPARAM w, LPARAM l) {
    if (barraRecriada && m == barraRecriada) { mostrarEstado(j, true); return 0; }
    const auto toque = [](int k, bool desceu) {  // segurar a tecla conta uma vez só
        if (desceu && !embaixo[k]) motor->apertou(k);
        embaixo[k] = desceu;
    };
    const auto mouse = [&] { entrada.x = GET_X_LPARAM(l) / escala(j); entrada.y = GET_Y_LPARAM(l) / escala(j); };
    switch (m) {
    case AVISO_ICONE:
        if (l == WM_LBUTTONUP) mostrarJanela(j);
        else if (l == WM_RBUTTONUP) abrirMenu(j);
        return 0;
    case MOSTRAR: mostrarJanela(j); return 0;
    case ENCERRAR: DestroyWindow(j); return 0;
    case WM_TIMER:
        if (w == QUADRO) {  // sem o mouse por perto, metade dos quadros basta
            static bool vez = false;
            vez = !vez;
            if (!IsIconic(j) && (vez || GetTickCount64() - ultimoMouse < 1500)) InvalidateRect(j, nullptr, FALSE);
            return 0;
        }
        mostrarEstado(j);
        gancho->programa(motor->retrato().programa);
        if (gancho->panico()) paginas->ligarTeclas(false);
        motor->caps(GetKeyState(VK_CAPITAL) & 1);
        motor->teclasDoMicrofone(paginas->teclasDoMicrofone(motor->retrato().programa));
        gancho->executor.microfone(motor->ajustes().microfone);
        if (const bool precisa = precisaDasTeclas(motor->ajustes()); precisa != escutando && escutarTeclas(j, precisa)) { escutando = precisa; embaixo = {}; }
        return 0;
    case WM_INPUT:
        if (const Toque t = lerToque(l); t.tecla >= 0) toque(t.tecla, t.desceu);
        break;
    case TROCADA: if (escutando) toque(static_cast<int>(w), l != 0); return 0;
    case WM_HOTKEY:
        if (w >= A_PERFIL) { if (const auto& todos = paginas->conjuntos().lista; w - A_PERFIL < todos.size()) irParaPerfil(todos[w - A_PERFIL].id); }
        else if (w == A_TECLAS) paginas->ligarTeclas(!paginas->teclasLigadas());
        else comandoLuz(w == A_LIGAR ? acao::LIGA_LUZ : w == A_MODO ? acao::PROXIMO_MODO : w == A_PALETA ? acao::PROXIMA_PALETA : acao::SURPRESA);
        return 0;
    case WM_WTSSESSION_CHANGE:
        if (w == WTS_SESSION_LOCK) { motor->bloqueado(true); paginas->pararGravacao(); gancho->soltar(); }
        else if (w == WTS_SESSION_UNLOCK) motor->bloqueado(false);
        return 0;
    case WM_MOUSEMOVE: {
        mouse();
        ultimoMouse = GetTickCount64();
        TRACKMOUSEEVENT t{ sizeof t, TME_LEAVE, j, 0 };
        TrackMouseEvent(&t);
        return 0;
    }
    case WM_MOUSELEAVE: if (!entrada.baixo) entrada.x = entrada.y = -1; return 0;
    case WM_LBUTTONDOWN: mouse(); entrada.baixo = entrada.apertou = true; SetCapture(j); return 0;
    case WM_LBUTTONUP: mouse(); entrada.baixo = false; entrada.soltou = true; ReleaseCapture(); return 0;
    case WM_CAPTURECHANGED: entrada.baixo = false; return 0;
    case WM_RBUTTONDOWN: mouse(); entrada.direito = true; return 0;
    case WM_MOUSEWHEEL: entrada.roda += GET_WHEEL_DELTA_WPARAM(w) / static_cast<float>(WHEEL_DELTA); return 0;
    case WM_CHAR:
        if (w == 22) {  // Ctrl+V
            if (OpenClipboard(j)) {
                if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) if (const auto* t = static_cast<const wchar_t*>(GlobalLock(h))) {
                    for (; *t && entrada.texto.size() < 2000; t++) entrada.texto += *t < 32 ? L' ' : *t;
                    GlobalUnlock(h);
                }
                CloseClipboard();
            }
        } else entrada.texto += static_cast<wchar_t>(w);
        return 0;
    case COMBINACAO: if (cola) cola->camada(paginas->mapa(), static_cast<int>(w >> 8), static_cast<int>(w & 255), l != 0, gancho->apertadas()); return 0;
    case AO_VIVO: if (cola && paginas->mapa().cola) cola->tecla(static_cast<int>(w), l != 0); return 0;
    case COMANDO_LUZ: comandoLuz(static_cast<int>(w)); return 0;
    case PROCURAR: {
        wchar_t caminho[1024]{};
        const std::wstring z(1, L'\0'), tipos = tr(L"Programas e atalhos") + z + L"*.exe;*.lnk;*.bat;*.url" + z + tr(L"Todos os arquivos") + z + L"*.*" + z;
        OPENFILENAMEW o{ sizeof o };
        o.hwndOwner = j; o.lpstrFile = caminho; o.nMaxFile = 1024;
        o.lpstrFilter = tipos.c_str();
        o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_NODEREFERENCELINKS | OFN_HIDEREADONLY;
        if (GetOpenFileNameW(&o)) paginas->arquivo(caminho);
        return 0;
    }
    case WM_SETCURSOR:
        if (LOWORD(l) != HTCLIENT) break;
        SetCursor(LoadCursorW(nullptr, paginas->mao() ? IDC_HAND : IDC_ARROW));
        return TRUE;
    case WM_PAINT: pintar(j); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SIZE:
        if (w == SIZE_MINIMIZED) paginas->pararGravacao();
        if (alvo && w != SIZE_MINIMIZED) alvo->Resize(D2D1::SizeU(LOWORD(l), HIWORD(l))); return 0;
    case WM_DPICHANGED: {
        const RECT* r = reinterpret_cast<RECT*>(l);
        if (alvo) alvo->SetDpi(LOWORD(w), LOWORD(w));
        SetWindowPos(j, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize = { static_cast<LONG>(1100 * escala(j)), static_cast<LONG>(820 * escala(j)) };
        return 0;
    case WM_CLOSE:  // o X só esconde; as luzes continuam
        paginas->pararGravacao();
        paginas->guardarJa();
        KillTimer(j, QUADRO);
        ShowWindow(j, SW_HIDE);
        paginas->soltar();
        alvo.Reset();
        return 0;
    case WM_ENDSESSION: if (w) paginas->guardarJa(); return 0;
    case WM_DESTROY:
        paginas->guardarJa();
        Shell_NotifyIconW(NIM_DELETE, &icone);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(j, m, w, l);
}
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
    if (__argc > 2 && !wcscmp(__wargv[1], L"--conferir")) return conferir(__wargv[2]);
    if (__argc > 2 && !wcscmp(__wargv[1], L"--teclas")) return conferirTeclas(__wargv[2]);
    if (__argc > 2 && !wcscmp(__wargv[1], L"--perfis")) return conferirPerfis(__wargv[2]);
    if (__argc > 2 && !wcscmp(__wargv[1], L"--ouvir")) return ouvir(__wargv[2]);
    if (__argc > 2 && !wcscmp(__wargv[1], L"--som")) return conferirSom(__wargv[2]);
    if (__argc > 2 && !wcscmp(__wargv[1], L"--silencio")) return conferirSilencio(__wargv[2]);
    if (__argc > 2 && !wcscmp(__wargv[1], L"--cola")) return fotografarCola(__wargv[2], __argc > 3 ? _wtoi(__wargv[3]) : 1);
    if (__argc > 2 && !wcscmp(__wargv[1], L"--idiomas")) return conferirIdiomas(__wargv[2], __argc > 3 ? _wtoi(__wargv[3]) : 0);
    if (__argc > 4 && !wcscmp(__wargv[1], L"--testar")) return testar(__wargv[2], _wtoi(__wargv[3]), std::vector<std::wstring>(__wargv + 4, __wargv + __argc));
    if (__argc > 4 && !wcscmp(__wargv[1], L"--foto")) return fotografar(__wargv[2], _wtoi(__wargv[3]), _wtoi(__wargv[4]), std::vector<std::wstring>(__wargv + 5, __wargv + __argc));
    if (__argc > 1 && !wcscmp(__wargv[1], L"--sair")) {
        if (HWND outra = FindWindowW(CLASSE, nullptr)) PostMessageW(outra, ENCERRAR, 0, 0);
        return 0;
    }
    const bool escondido = __argc > 1 && !wcscmp(__wargv[1], L"--bandeja");

    CreateMutexW(nullptr, TRUE, L"Local\\Teclume");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {  // já está aberto: só mostra a janela dele
        if (HWND outra = FindWindowW(CLASSE, nullptr)) { AllowSetForegroundWindow(ASFW_ANY); PostMessageW(outra, MOSTRAR, 0, 0); }
        return 0;
    }
    inicioDoNomeAntigo();
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const Ajustes guardados = lerAjustes();
    usarIdioma(guardados.idioma);
    motor = std::make_unique<Motor>(guardados, true);
    gancho = std::make_unique<Gancho>(true,
        [](int qual) { if (HWND j = janela) PostMessageW(j, COMANDO_LUZ, static_cast<WPARAM>(qual), 0); },
        [](const CamadaAtiva& c) {
            motor->realce(c.acender ? c.camada : 0, c.usadas);
            if (HWND j = janela) PostMessageW(j, COMBINACAO, static_cast<WPARAM>(c.camada | c.perfil << 8), c.travada);
        },
        [](int tecla, bool desceu) { if (HWND j = janela) PostMessageW(j, TROCADA, static_cast<WPARAM>(tecla), desceu); },
        [](int tecla, bool desceu) { if (HWND j = janela) PostMessageW(j, AO_VIVO, static_cast<WPARAM>(tecla), desceu); });
    gancho->executor.microfone(motor->ajustes().microfone);
    gancho->executor.aoMudarVolume([](float v) { motor->nivel(v); });
    paginas = std::make_unique<Paginas>(*motor, *gancho, true);
    if (!paginas->iniciar()) return 1;
    motor->comecar();

    WNDCLASSW c{};
    c.lpfnWndProc = mensagens; c.hInstance = inst; c.lpszClassName = CLASSE; c.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    RegisterClassW(&c);
    barraRecriada = RegisterWindowMessageW(L"TaskbarCreated");
    HWND j = CreateWindowExW(0, CLASSE, NOME, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1160, 820, nullptr, nullptr, inst, nullptr);
    if (!j) return 1;
    janela = j;
    cola = std::make_unique<Cola>();
    if (!cola->criar(inst)) cola.reset();
    RECT area;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    const int L = std::min<int>(area.right - area.left, static_cast<int>(1200 * escala(j))), A = std::min<int>(area.bottom - area.top, static_cast<int>(860 * escala(j)));
    SetWindowPos(j, nullptr, area.left + (area.right - area.left - L) / 2, area.top + (area.bottom - area.top - A) / 2, L, A, SWP_NOZORDER | SWP_NOACTIVATE);
    const BOOL escuro = TRUE;
    const COLORREF barra = RGB(0x11, 0x13, 0x18);
    DwmSetWindowAttribute(j, DWMWA_USE_IMMERSIVE_DARK_MODE, &escuro, sizeof escuro);
    DwmSetWindowAttribute(j, DWMWA_CAPTION_COLOR, &barra, sizeof barra);

    mostrarEstado(j, true);
    SetTimer(j, RELOGIO, 120, nullptr);
    WTSRegisterSessionNotification(j, NOTIFY_FOR_THIS_SESSION);
    int n = A_LIGAR;
    for (UINT t : { 'L', 'M', 'P', 'S', 'K' }) RegisterHotKey(j, n++, MOD_CONTROL | MOD_ALT | MOD_SHIFT | MOD_NOREPEAT, t);
    for (UINT i = 0; i < MAX_CONJUNTOS; i++) RegisterHotKey(j, A_PERFIL + i, MOD_CONTROL | MOD_ALT | MOD_SHIFT | MOD_NOREPEAT, '1' + i);
    if (!escondido) mostrarJanela(j);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    janela = nullptr;
    cola.reset();
    gancho.reset();   // primeiro ele: solta qualquer tecla que ainda esteja apertada
    paginas.reset();
    motor.reset();
    return 0;
}
