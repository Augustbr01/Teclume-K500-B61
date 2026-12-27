// "Abrir com o Windows": só muda quando a chave é clicada na janela.
#pragma once
#include <windows.h>
#include <string>

inline constexpr const wchar_t* CHAVE_INICIO = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
inline constexpr const wchar_t* NOME_INICIO = L"LuzesDoTeclado";
inline std::wstring comandoInicio() {
    wchar_t p[MAX_PATH];
    return L"\"" + std::wstring(p, GetModuleFileNameW(nullptr, p, MAX_PATH)) + L"\" --bandeja";
}
inline bool abreComWindows() {
    wchar_t v[MAX_PATH + 32]{};
    DWORD n = sizeof v;
    return RegGetValueW(HKEY_CURRENT_USER, CHAVE_INICIO, NOME_INICIO, RRF_RT_REG_SZ, nullptr, v, &n) == ERROR_SUCCESS && comandoInicio() == v;
}
inline void abrirComWindows(bool sim) {
    const std::wstring c = comandoInicio();
    if (sim) RegSetKeyValueW(HKEY_CURRENT_USER, CHAVE_INICIO, NOME_INICIO, REG_SZ, c.c_str(), static_cast<DWORD>((c.size() + 1) * sizeof(wchar_t)));
    else RegDeleteKeyValueW(HKEY_CURRENT_USER, CHAVE_INICIO, NOME_INICIO);
}
