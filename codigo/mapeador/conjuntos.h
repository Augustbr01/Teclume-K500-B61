// O que a janela chama de "perfil": as luzes e as teclas guardadas juntas, com nome, cor e símbolo.
// No código, "Perfil" já é outra coisa (as teclas de um programa); por isso aqui o nome é "conjunto".
#pragma once
#include "mapeador/acoes.h"

struct Conjunto {
    int id = 1;
    std::wstring nome;
    int cor = 0, simbolo = 0;  // posições em CORES_CONJUNTO e SIMBOLOS_CONJUNTO
    Ajustes luzes;             // só vale a parte que muda de um perfil para outro
    Mapeamento teclas;
};
struct Conjuntos {
    std::vector<Conjunto> lista;
    int atual = 0;             // posição na lista
    int proximo = 2;           // um número nunca se repete, para uma tecla não chamar o perfil errado
};
constexpr int MAX_CONJUNTOS = 8;
constexpr size_t MAX_NOME = 24;
constexpr uint32_t CORES_CONJUNTO[] = { 0x8B7BFF, 0x4F9DFF, 0x22C7E8, 0x3DDC97, 0xFFC24D, 0xFF7A3D, 0xFF5470, 0xFF5AA0 };
constexpr wchar_t SIMBOLOS_CONJUNTO[] = { 0xE734, 0xE7FC, 0xE821, 0xE80F, 0xE708, 0xE8B2, 0xE8D6, 0xE943, 0xEB51, 0xE945 };  // estrela, jogo, trabalho, casa, lua, filme, música, código, coração, raio
inline uint32_t corDe(const Conjunto& c) { return CORES_CONJUNTO[c.cor]; }
inline wchar_t simboloDe(const Conjunto& c) { return SIMBOLOS_CONJUNTO[c.simbolo]; }

std::string escreverConjuntos(const Conjuntos& c);
Conjuntos lerConjuntos(const std::string& texto);  // lista vazia: não há nada que sirva

// O perfil em uso vive em luzes.ini e teclas.txt, como sempre foi; perfis.txt guarda uma cópia de todos.
// Se uma troca parou no meio, os dois primeiros dizem de que perfil são, e o que faltou vem de perfis.txt.
Conjuntos abrirConjuntos(Ajustes& a, Mapeamento& m);
bool guardarConjuntos(const Conjuntos& c);

// Para escrever o nome do perfil em uma tecla sem carregar a lista por toda parte. Só a janela usa.
void lembrarNomes(const Conjuntos& c);
std::wstring nomeConjunto(int id);
std::wstring nomeConjunto(const Conjunto& c);
