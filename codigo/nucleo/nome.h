// O nome do programa, em um lugar só.
#pragma once
#include <windows.h>
#include <string>

inline constexpr const wchar_t* NOME = L"Teclume K500-B61";
inline bool estePrograma(const std::wstring& arquivo) { return !_wcsnicmp(arquivo.c_str(), L"Teclume", 7); }
