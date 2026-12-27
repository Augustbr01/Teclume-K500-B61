// Botões, chaves, barras e seletor de cor. Cada controle se desenha e já responde ao mouse.
#pragma once
#include "nucleo/cor.h"
#include "tela/pincel.h"
#include <unordered_map>

struct Entrada { float x = -1, y = -1; bool baixo = false, apertou = false, soltou = false, direito = false; float roda = 0; std::wstring texto; };

constexpr uint32_t nome(const wchar_t* s, int n = 0) {
    uint32_t h = 2166136261u;
    for (; *s; s++) h = (h ^ *s) * 16777619u;
    return (h ^ static_cast<uint32_t>(n + 1)) * 16777619u;
}

class Controles {
public:
    explicit Controles(Pincel& p) : p_(p) {}
    void comecar(const Entrada& e, float dt) { if (!e_.baixo) ativo_ = 0; e_ = e; dt_ = dt; tempo_ += dt; mao_ = false; }
    void trocar(const Entrada& e) { e_ = e; mao_ = false; }  // para o que fica por cima de tudo
    const Entrada& mouse() const { return e_; }
    bool mao() const { return mao_; }
    void escreverEm(uint32_t id) { foco_ = id; tudo_ = true; }  // como se a pessoa tivesse clicado e selecionado o texto todo

    bool sobre(uint32_t id, Caixa c) { const bool s = c.tem(e_.x, e_.y) && (!ativo_ || ativo_ == id); mao_ |= s; return s; }
    bool clique(uint32_t id, Caixa c);
    bool arrastar(uint32_t id, Caixa c);
    float anima(uint32_t id, float alvo, float ritmo = 16);

    bool botao(uint32_t id, Caixa c, const std::wstring& texto, bool forte = false, wchar_t icone = 0);
    bool chave(uint32_t id, Caixa c, const std::wstring& titulo, const std::wstring& explica, bool& v);
    bool barra(uint32_t id, Caixa c, const std::wstring& titulo, int& v, int de, int ate, const std::wstring& valor);
    bool opcoes(uint32_t id, Caixa c, const std::vector<std::wstring>& itens, int& v);
    bool campo(uint32_t id, Caixa c, std::wstring& texto, const std::wstring& dica);
    bool ficha(uint32_t id, Caixa c, const std::wstring& texto, bool marcada);
    bool seletor(uint32_t id, Caixa c, uint32_t& cor);

private:
    Pincel& p_;
    Entrada e_;
    float dt_ = 0, tempo_ = 0;
    uint32_t ativo_ = 0, foco_ = 0;
    bool mao_ = false, tudo_ = false;
    std::unordered_map<uint32_t, float> anima_;
    std::unordered_map<uint32_t, Hsv> tons_;
};
