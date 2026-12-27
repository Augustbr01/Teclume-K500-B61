// Os idiomas da janela. No código tudo é escrito em português; a tabela em idioma.cpp tem o inglês e o espanhol.
// Quem desenha textos (Pincel) já traduz sozinho. tr() e trf() são só para frases montadas em pedaços e menus do Windows.
#pragma once
#include <string>
#include <vector>

enum { IDIOMA_AUTO, PORTUGUES, INGLES, ESPANHOL, N_IDIOMAS };
void usarIdioma(int escolha);  // IDIOMA_AUTO: o do Windows; se não for português nem espanhol, inglês
int idioma();                  // nunca IDIOMA_AUTO
int idiomaDoWindows();
const wchar_t* nomeIdioma(int i);  // no próprio idioma, para quem não lê os outros achar o seu

std::wstring tr(const std::wstring& portugues);                           // sem tradução, volta igual
std::wstring trf(const std::wstring& modelo, const std::wstring& valor);  // "Abre {}" + valor, na ordem do idioma
std::wstring cru(const std::wstring& deQuemUsa);                          // nome de macro, música, programa...: nunca traduzir
std::wstring naTela(const std::wstring& s);                               // o que o Pincel mostra de fato

struct Frase { const wchar_t *pt, *en, *es; };
const std::vector<Frase>& frases();
