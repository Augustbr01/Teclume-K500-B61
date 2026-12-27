// Os modos de luz. Recebem o que está acontecendo (som, tela, teclas) e devolvem a cor das 61 teclas.
#pragma once
#include "nucleo/ajustes.h"
#include "nucleo/cor.h"
#include <random>

using Luzes = std::array<Luz, N_TECLAS>;
struct Som { std::array<float, 14> barras{}; float grave = 0; int batidas = 0; };
struct Maquina { float cpu = 0, gpu = 0, memoria = 0, calor = 0; };  // de 0 a 1

struct Cena {
    float dt = 0;
    const Visual& visual;
    const Tons& paleta;
    const Tons& album;
    const Luzes& tela;
    const Som& som;
    const Maquina& maquina;
    const std::array<uint32_t, N_TECLAS>& desenho;
};

struct Ponto { float x, y; int linha; };  // em larguras de tecla
extern const std::array<Ponto, N_TECLAS> PONTOS;

class Efeitos {
public:
    void desenhar(const Cena& c, Luzes& luzes);
    void apertou(size_t tecla) { calor_[tecla] = std::min(1.f, calor_[tecla] + .14f); }

private:
    struct Gota { float x, y, vel, cor; };
    struct Estrela { size_t tecla; float idade, vida, cor; };
    struct Circulo { float x, y, idade, cor; };
    float sorte(float de = 0, float ate = 1) { return std::uniform_real_distribution<float>(de, ate)(dado_); }
    void musica(const Cena&, Luzes&);
    void chuva(const Cena&, Luzes&, float passo);
    void estrelas(const Cena&, Luzes&, float passo);

    std::mt19937 dado_{ 7 };
    float fase_ = 0;
    std::vector<Gota> gotas_;
    std::vector<Estrela> estrelas_;
    std::vector<Circulo> circulos_;
    int batidasVistas_ = 0;
    std::array<float, N_TECLAS> calor_{};
};

// A luz de uma tecla com efeito próprio. "comum" é a que ela teria seguindo o teclado.
Luz luzDaTecla(const PorTecla& t, size_t i, float fase, Luz comum, const std::vector<Luzes>& porModo);

// As luzes que respondem às teclas, por cima de qualquer modo.
class Reacoes {
public:
    void apertou(size_t tecla) { if (toques_.size() > 40) toques_.erase(toques_.begin()); toques_.push_back({ tecla, 0, conta_ += .17f }); }
    void aplicar(const Visual& v, const std::array<PorTecla, N_TECLAS>& teclas, const Tons& paleta, float dt, Luzes& luzes);

private:
    struct Toque { size_t tecla; float idade, cor; };
    std::vector<Toque> toques_;
    float conta_ = 0;
};
