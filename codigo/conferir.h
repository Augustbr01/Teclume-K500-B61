// Conferências sem abrir a janela: contas dos modos, medidas ao vivo e fotos das páginas.
#pragma once
#include <string>
#include <vector>

int conferir(const wchar_t* relatorio);
int conferirTeclas(const wchar_t* relatorio);
int ouvir(const wchar_t* relatorio);  // escuta cada saída de som por um instante
int testar(const wchar_t* relatorio, int enviar, const std::vector<std::wstring>& partes);  // cada parte: modo:segundos:fluidez
int fotografar(const wchar_t* png, int pagina, int modo, const std::vector<std::wstring>& cliques);  // cliques: x,y
