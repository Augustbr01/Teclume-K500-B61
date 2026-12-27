// Tudo o que dá para escolher no programa. "Visual" é o que pode mudar de um programa para outro.
#pragma once
#include "nucleo/teclas.h"
#include <array>
#include <cstdint>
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
struct Regra { std::wstring programa; Visual visual; bool operator==(const Regra&) const = default; };

constexpr int NAO_PERGUNTADO = 0, E_K500 = 1, OUTRO_TECLADO = 2;

struct Ajustes {
    bool ligado = true;
    int modelo = NAO_PERGUNTADO;        // o que a pessoa respondeu; só E_K500 libera o envio das cores
    int brilho = 100, fluidez = 30;
    Visual visual;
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
    int idioma = 0;                     // 0 = o do Windows; os outros em idioma.h
    bool operator==(const Ajustes&) const = default;
};

Ajustes lerAjustes();
void salvarAjustes(const Ajustes&);
