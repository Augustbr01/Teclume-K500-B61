#include "nucleo/espelho.h"
#include <utility>

namespace {
const std::array<float, 256> LINEAR = [] { std::array<float, 256> t{}; for (int i = 0; i < 256; i++) t[i] = telaParaLuz(i / 255.f); return t; }();
constexpr float SATURACAO[] = { 1.f, 1.5f, 2.2f }, DEMORA[] = { .04f, .15f, .45f };
constexpr float GANHO_MAX = 8, QUASE_PRETO = .0015f;

std::pair<int, int> trecho(float a, float b, float ini, float fim, int n) {
    const int de = std::clamp(static_cast<int>((a - ini) / (fim - ini) * n), 0, n - 1);
    return { de, std::clamp(static_cast<int>(std::ceil((b - ini) / (fim - ini) * n)), de + 1, n) };
}
}

void Espelho::mirar(const Imagem& img, const Visual& v) {
    float maior = 0;
    for (size_t i = 0; i < N_TECLAS; i++) {
        const Tecla& t = TECLAS[i];
        const auto [x0, x1] = trecho(t.x0, t.x1, ESQUERDA, DIREITA, img.largura);
        const auto [y0, y1] = trecho(t.y0, t.y1, TOPO, BASE, img.altura);
        Luz s;
        for (int y = y0; y < y1; y++)
            for (int x = x0; x < x1; x++) {
                const unsigned char* p = &img.bgra[(static_cast<size_t>(y) * img.largura + x) * 4];
                s += { LINEAR[p[2]], LINEAR[p[1]], LINEAR[p[0]] };
            }
        s = s * (1.f / ((x1 - x0) * (y1 - y0)));
        const float cinza = .2126f * s.r + .7152f * s.g + .0722f * s.b, k = SATURACAO[v.vivacidade];
        const auto forte = [&](float c) { return std::max(0.f, cinza + (c - cinza) * k); };
        alvo_[i] = { forte(s.r), forte(s.g), forte(s.b) };
        maior = std::max(maior, alvo_[i].maior());
    }
    ganhoAlvo_ = v.realcar && maior > QUASE_PRETO ? std::clamp(.85f / maior, 1.f, GANHO_MAX) : 1.f;
}

void Espelho::avancar(const Visual& v, float dt, Luzes& saida) {
    const float passo = 1 - std::exp(-dt / DEMORA[v.transicao]);
    ganho_ += (ganhoAlvo_ - ganho_) * (1 - std::exp(-dt / .6f));
    for (size_t i = 0; i < N_TECLAS; i++) {
        atual_[i] = misturar(atual_[i], alvo_[i], passo);
        saida[i] = atual_[i] * ganho_;
    }
}
