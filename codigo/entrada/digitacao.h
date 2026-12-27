// Qual tecla do desenho foi apertada, pela posição física dela.
// PRIVACIDADE: só vira um número de 0 a 60 para acender a luz. Não é guardado, escrito nem enviado.
#pragma once
#include "nucleo/ajustes.h"
#include <windows.h>

constexpr int VARREDURAS[N_TECLAS] = {  // na ordem de TECLAS; 0x100 = tecla estendida
    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E,
    0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x2B,
    0x3A, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x1C,
    0x2A, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36,
    0x1D, 0x15B, 0x38, 0x39, 0x138, -1, 0x15D, 0x11D };
constexpr int CAPS = 28;

// Só fica ligado enquanto alguma escolha usa as teclas (reação ou mapa de calor).
inline bool precisaDasTeclas(const Ajustes& a) {
    const auto usa = [](const Visual& v) { return v.reacao != SEM_REACAO || v.modo == CALOR; };
    for (const PorTecla& t : a.teclas) if (t.reacao > SEM_REACAO || t.efeito == DE_MODO + CALOR) return a.ligado;
    for (const Regra& r : a.regras) if (usa(r.visual)) return a.ligado;
    return a.ligado && (usa(a.visual) || (a.silencio.ligado && usa(a.silencio.visual)));
}
inline bool escutarTeclas(HWND janela, bool sim) {  // também com outro programa na frente
    const RAWINPUTDEVICE d{ 1, 6, static_cast<DWORD>(sim ? RIDEV_INPUTSINK : RIDEV_REMOVE), sim ? janela : nullptr };
    return RegisterRawInputDevices(&d, 1, sizeof d) != FALSE;
}
struct Toque { int tecla = -1; bool desceu = false; };
inline Toque lerToque(LPARAM l) {
    RAWINPUT r;
    UINT n = sizeof r;
    if (GetRawInputData(reinterpret_cast<HRAWINPUT>(l), RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) == static_cast<UINT>(-1) || r.header.dwType != RIM_TYPEKEYBOARD || !r.header.hDevice) return {};  // sem aparelho: veio de um programa
    const int c = r.data.keyboard.MakeCode | (r.data.keyboard.Flags & RI_KEY_E0 ? 0x100 : 0);
    for (size_t i = 0; i < N_TECLAS; i++) if (VARREDURAS[i] == c) return { static_cast<int>(i), !(r.data.keyboard.Flags & RI_KEY_BREAK) };
    return {};
}
