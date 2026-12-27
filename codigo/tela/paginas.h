// O que aparece na janela: teclado ao vivo, modos, reação, desenho, programas e ajustes.
#pragma once
#include "motor.h"
#include "tela/controles.h"
#include <memory>

struct NomeModo { const wchar_t* nome; const wchar_t* explica; bool paleta, velocidade; };
extern const std::array<NomeModo, N_MODOS> MODOS;
void escolherModo(Ajustes& a, int modo);
void surpreender(Ajustes& a);

class Paginas {
public:
    enum { MODOS_, REACAO, POR_TECLA, DESENHAR, PROGRAMAS, AJUSTES, N_PAGINAS };
    Paginas(Motor& m, bool guardar) : ui_(p_), motor_(m), guardar_(guardar) {}
    bool iniciar();
    void desenhar(ID2D1RenderTarget* rt, float largura, float altura, const Entrada& e, float dt);
    void soltar() { p_.soltar(); saidas_.ligar(false); }
    void guardarJa();
    bool mao() const { return ui_.mao(); }
    ID2D1Factory* fabrica() const { return p_.fabrica(); }
    int pagina = MODOS_;

private:
    struct Mini { Efeitos efeitos; Luzes luzes{}; };
    void lateral(float altura);
    void teclado(Caixa c, const Luzes& l);
    void modos(Caixa c);
    void cartao(Caixa c, int modo);
    void escolhas(Caixa c);
    void reacao(Caixa c);
    void porTecla(Caixa c);
    void desenho(Caixa c);
    void somDeOnde(Caixa c);
    void programas(Caixa c);
    void ajustes(Caixa c);
    void painel(Caixa c) { p_.caixa(c, tema::PAINEL, 14); }
    void andarMinis();
    std::wstring resumo(const Visual& v) const;

    Pincel p_;
    Controles ui_;
    Motor& motor_;
    const bool guardar_;
    Ajustes a_;
    Retrato r_;
    Saidas saidas_;
    std::array<bool, N_TECLAS> escolhidas_{};
    bool marcando_ = true;
    int corDe_ = 0;  // 0 = cor da luz, 1 = cor do toque
    std::unique_ptr<std::array<Mini, N_MODOS>> minis_ = std::make_unique<std::array<Mini, N_MODOS>>();
    float dt_ = 0, tempo_ = 0, tempoMini_ = 1, semMudar_ = -1;
    uint32_t tinta_ = 0xFF3D7F;
    int corAberta_ = 0;
    bool inicio_ = false, inicioLido_ = false;
};
