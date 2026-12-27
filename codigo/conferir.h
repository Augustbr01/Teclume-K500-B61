// Conferências sem abrir a janela: contas dos modos, medidas ao vivo e fotos das páginas.
#pragma once
#include <string>
#include <vector>

class Paginas;
void porExemplos(Paginas& p, int quantos);  // perfis de mentira para as fotos
int conferir(const wchar_t* relatorio);
int conferirTeclas(const wchar_t* relatorio);
int conferirPerfis(const wchar_t* relatorio);  // em uma pasta só do teste
int conferirSom(const wchar_t* relatorio);   // volume por programa, com um som mudo próprio; microfone, só em um que ninguém usa
int conferirSilencio(const wchar_t* relatorio);  // toca um som grave e baixo demais para ouvir e vê o efeito trocar; o que já estiver tocando não muda
int conferirIdiomas(const wchar_t* relatorio, int tamanho);  // tamanho: 1184, 1084 ou 0 para os dois; cada texto de cada página: tem tradução? cabe no lugar?
int fotografarCola(const wchar_t* png, int idioma);
int ouvir(const wchar_t* relatorio);  // escuta cada saída de som por um instante
int testar(const wchar_t* relatorio, int enviar, const std::vector<std::wstring>& partes);  // cada parte: modo:segundos:fluidez
int fotografar(const wchar_t* png, int pagina, int modo, const std::vector<std::wstring>& cliques);  // cliques: x,y; "perfis3" = três perfis de exemplo
