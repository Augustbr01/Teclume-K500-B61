// O que cada tecla pode fazer: outra tecla, texto, programa, macro, mouse, luzes ou camada.
#pragma once
#include "nucleo/ajustes.h"

namespace acao {
enum Tipo { NORMAL, NADA, TECLA, TEXTO, ABRIR, MACRO, MOUSE, LUZES, CAMADA, TRAVA, SOM, PERFIL, N_TIPOS };  // os números vão para o arquivo: novo entra no fim
enum Gesto { TOCAR, SEGURAR, DUPLO, N_GESTOS };
enum Mod { CTRL = 1, SHIFT = 2, ALT = 4, WIN = 8 };
enum Botao { ESQUERDO, DIREITO, MEIO, VOLTAR, AVANCAR, RODA_CIMA, RODA_BAIXO, N_BOTOES };
enum Luz_ { LIGA_LUZ, PROXIMO_MODO, PROXIMA_PALETA, MAIS_BRILHO, MENOS_BRILHO, SURPRESA, FOCO, N_LUZES };
enum Som_ { PROG_MAIS, PROG_MENOS, PROG_MUDO, MIC_ALTERNA, MIC_FALAR, N_SONS };  // em "texto", o programa
constexpr int PEDE_PERFIL = 1000;  // somado ao perfil quando uma tecla pede a troca à janela; perfil 0 = o próximo
enum Passo_ { DESCE, SOBE, ESPERA, CLIQUE };
enum Repete { UMA_VEZ, VEZES, SEGURANDO, LIGA_DESLIGA };
}

// Código de tecla: a posição física (com 0x100 nas estendidas) ou, com 0x1000, o código do Windows.
constexpr int SO_WINDOWS = 0x1000;
struct Alvo { int codigo; const wchar_t* nome; int grupo; };
const std::vector<Alvo>& alvos();
std::wstring nomeAlvo(int codigo);
extern const std::array<const wchar_t*, 5> GRUPOS_ALVO;

struct Acao {
    int tipo = acao::NORMAL, codigo = 0, mods = 0;
    bool turbo = false;
    std::wstring texto;
    bool operator==(const Acao&) const = default;
};
using Gestos = std::array<Acao, acao::N_GESTOS>;
constexpr int N_CAMADAS = 4;  // a normal e mais três
struct Perfil {
    std::wstring programa;    // vazio = geral
    bool pausado = false;     // neste programa as teclas ficam como vieram de fábrica
    std::array<std::array<Gestos, N_TECLAS>, N_CAMADAS> camadas{};
    bool operator==(const Perfil&) const = default;
};
struct Passo { int tipo = 0, valor = 0; bool operator==(const Passo&) const = default; };
struct Macro {
    int id = 0;
    std::wstring nome;
    std::vector<Passo> passos;
    int modo = acao::UMA_VEZ, vezes = 2;
    bool rapida = false;      // ignora as esperas gravadas
    bool operator==(const Macro&) const = default;
};
struct Mapeamento {
    bool ligado = false, acender = true;
    int prazo = 200;          // ms: a partir daí é "segurar"
    bool cola = true;         // mostra na tela as teclas da combinação
    int colaLugar = 0, colaTamanho = 1;  // embaixo, em cima, canto; pequena, média, grande
    std::vector<Perfil> perfis = std::vector<Perfil>(1);
    std::vector<Macro> macros;
    int dono = 0;             // de qual perfil da janela são as trocas daqui; 0 = arquivo de antes dos perfis
    bool operator==(const Mapeamento&) const = default;
};

inline bool configurada(const Gestos& g) { return g[0].tipo || g[1].tipo || g[2].tipo; }
std::wstring rotulo(const Acao& a, const Mapeamento& m);
inline bool doMicrofone(const Acao& a) { return a.tipo == acao::SOM && a.codigo >= acao::MIC_ALTERNA; }

std::string escreverMapa(const Mapeamento& m);
Mapeamento lerMapa(const std::string& texto);
Mapeamento abrirMapa();
void guardarMapa(const Mapeamento& m);
void passarTeclas(const Mapeamento& de, Mapeamento& para);  // só o que muda de um perfil da janela para outro

// Arquivos de texto com uma coisa por linha. Nos textos, "\" protege barra, traço vertical e quebra de linha.
std::string proteger(const std::wstring& w);
std::wstring abrirTexto(const std::string& p);
std::vector<std::string> partir(const std::string& s, char sep);

// Quem chama uma camada fica fora dela. De dentro dela mesma, nada a chamaria: passa para a Normal.
struct Chamada { int camada, tecla, gesto; bool trava; };
std::vector<Chamada> chamadas(const Perfil& p, int camada);
void escolherChamada(Perfil& p, int camada, int tecla, bool trava = false);
void apagarCombinacao(Perfil& p, int camada);
void consertarChamadas(Perfil& p);
std::wstring paraAbrir(std::wstring texto);  // "google.com" vira endereço de site; caminhos ficam como estão

// Combinações prontas, de um clique.
struct Pronta { const wchar_t* nome; const wchar_t* explica; bool usaCaps; struct Item { int camada, tecla; Acao acao; }; std::vector<Item> itens; };
const std::vector<Pronta>& prontas();
bool emUso(const Pronta& p, const Perfil& perfil);
void aplicarPronta(const Pronta& p, Perfil& perfil);
void tirarPronta(const Pronta& p, Perfil& perfil);
