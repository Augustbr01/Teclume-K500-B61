// Tudo o que dá para escolher no programa. "Visual" é o que pode mudar de um programa para outro.
#pragma once
#include "nucleo/cor.h"
#include "nucleo/teclas.h"
#include <array>
#include <cstdint>
#include <functional>
#include <iterator>
#include <string>
#include <vector>

constexpr size_t N_TECLAS = std::size(TECLAS);

enum Modo { TELA, AMBIENTE, MUSICA, ALBUM, ONDA, AURORA, RESPIRAR, DEGRADE, FOGO, CHUVA, ESTRELAS, LAVA, VARREDURA, SISTEMA, CALOR, DESENHO, N_MODOS };
enum Reacao { SEM_REACAO, BRILHO, ANEL, EXPLOSAO, CRUZ, N_REACOES };
enum EstiloMusica { BARRAS, ESPELHO, PULSO, BATIDAS, N_ESTILOS };

struct Visual {
    int modo = TELA, paleta = 1;
    int velocidade = 50;                                       // 0 a 100
    int estiloMusica = BARRAS;
    int vivacidade = 1, transicao = 1, realcar = 1;            // modo Tela
    int reacao = SEM_REACAO, corReacao = 0;                    // branca, paleta, arco-íris
    int wasd = 0;
    std::array<int, 3> minhas{ 0xFF1E7A, 0x8A2CFF, 0x10D8FF };
    bool operator==(const Visual&) const = default;
};
// O que uma tecla faz por conta própria, por cima do modo do teclado.
constexpr int PADRAO = 0, FIXA = 1, PULSA = 2, PISCA = 3, APAGADA = 4, DE_MODO = 5;  // DE_MODO + m: segue o modo m
struct PorTecla {
    int efeito = PADRAO, cor = 0xFF3D7F;
    int reacao = -1, corReacao = 0, corToque = 0xFFFFFF;  // -1: igual às outras; cor 3: a escolhida
    bool mudada() const { return efeito != PADRAO || reacao >= 0; }
    bool operator==(const PorTecla&) const = default;
};
constexpr uint32_t CORES_CAMADA[] = { 0xFFFFFF, 0x3DDC97, 0xFFA020, 0xFF5AA0 };  // das camadas de teclas
Tons tonsDe(const Visual& v, const Tons& capa);  // as cores escolhidas para o efeito

// O efeito de quando nada toca. As reações e o W A S D continuam os de sempre.
enum { SOM_DA_SAIDA, SOM_DO_SPOTIFY, SOM_DO_PC };
struct Silencio {
    bool ligado = false;
    int onde = SOM_DA_SAIDA;            // que som conta: o da saída que o modo Música ouve, só o do Spotify ou o de qualquer programa
    int espera = 5;                     // segundos sem som até trocar
    Visual visual{ RESPIRAR, 1 };
    bool operator==(const Silencio&) const = default;
};

struct Regra { std::wstring programa; Visual visual; bool operator==(const Regra&) const = default; };

constexpr int NAO_PERGUNTADO = 0, E_K500 = 1, OUTRO_TECLADO = 2;

struct Ajustes {
    bool ligado = true;
    int modelo = NAO_PERGUNTADO;        // o que a pessoa respondeu; só E_K500 libera o envio das cores
    int brilho = 100, fluidez = 30;
    Visual visual;
    Silencio silencio;
    std::array<uint32_t, N_TECLAS> desenho{};
    std::array<PorTecla, N_TECLAS> teclas{};
    std::wstring saidaSom;              // de onde o modo Música escuta; vazio = padrão do Windows
    std::wstring microfone;             // o que as teclas cortam; vazio = padrão do Windows
    std::vector<Regra> regras;
    // A paleta que cada modo lembra; as de fábrica combinam com o nome (fogo laranja, chuva azul...).
    std::array<int, N_MODOS> paletaDoModo{ 1, 1, 1, 1, 0, 2, 1, 3, 5, 4, 8, 9, 0, 1, 1, 1 };
    bool caps = true, barraVolume = true, apagarBloqueado = true;
    int dormir = 10;                    // minutos parado; 0 = nunca
    bool noite = false;                 // das 23h às 7h
    int brilhoNoite = 30;
    bool viuAvisoJogos = false;         // o aviso sobre banimentos, na primeira vez em uma página de teclas
    int idioma = 0;                     // 0 = o do Windows; os outros em idioma.h
    int perfil = 0;                     // de qual perfil são as luzes daqui; 0 = arquivo de antes dos perfis
    bool operator==(const Ajustes&) const = default;
};

Visual visualSemSom(const Ajustes& a);  // o que acende enquanto nada toca

Ajustes lerAjustes();
void salvarAjustes(const Ajustes&);

// A parte que muda de um perfil para outro. O resto dos ajustes vale para todos.
void passarLuzes(const Ajustes& de, Ajustes& para);
std::vector<std::pair<std::wstring, std::wstring>> escreverLuzes(const Ajustes& a);           // nome e valor de cada campo, sem as regras
void lerLuzes(const std::function<std::wstring(const std::wstring&)>& valor, Ajustes& a);     // campo vazio volta ao de fábrica
std::wstring escreverRegra(const Regra& r);
bool lerRegra(const std::wstring& texto, Ajustes& a);

std::wstring arquivoAoLado(const wchar_t* nome);  // na pasta do programa
std::string lerArquivo(const std::wstring& caminho);
bool trocarArquivo(const std::wstring& caminho, const std::string& texto);  // escreve ao lado e só depois troca: uma queda de luz não perde nada
inline std::wstring pastaDeTeste;                 // só nas conferências: outra pasta, para não tocar nos ajustes de verdade
