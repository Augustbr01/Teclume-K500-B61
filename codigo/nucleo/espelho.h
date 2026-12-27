// Da imagem reduzida da tela para a cor de cada tecla, com transição suave.
#pragma once
#include "nucleo/efeitos.h"

struct Imagem { int largura = 0, altura = 0; std::vector<unsigned char> bgra; };

class Espelho {
public:
    void mirar(const Imagem& imagem, const Visual& visual);
    void avancar(const Visual& visual, float dt, Luzes& saida);

private:
    Luzes alvo_{}, atual_{};
    float ganho_ = 1, ganhoAlvo_ = 1;
};
