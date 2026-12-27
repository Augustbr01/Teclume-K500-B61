// O que aparece na janela: teclado ao vivo, modos, reação, desenho, programas e ajustes.
#pragma once
#include "mapeador/gancho.h"
#include "motor.h"
#include "tela/controles.h"
#include <memory>

struct NomeModo { const wchar_t* nome; const wchar_t* explica; bool paleta, velocidade; };
extern const std::array<NomeModo, N_MODOS> MODOS;
void escolherModo(Ajustes& a, int modo);
void surpreender(Ajustes& a);

class Paginas {
public:
    enum { MODOS_, REACAO, POR_TECLA, TECLAS_MACROS, DESENHAR, PROGRAMAS, AJUSTES, N_PAGINAS };
    Paginas(Motor& m, Gancho& g, bool guardar) : ui_(p_), motor_(m), gancho_(g), guardar_(guardar) {}
    bool iniciar();
    void desenhar(ID2D1RenderTarget* rt, float largura, float altura, const Entrada& e, float dt);
    void soltar() { p_.soltar(); saidas_.ligar(false); }
    void guardarJa();
    bool mao() const { return ui_.mao(); }
    ID2D1Factory* fabrica() const { return p_.fabrica(); }
    void ligarTeclas(bool sim);
    bool teclasLigadas() const { return mapa_.ligado; }
    bool pediuArquivo() { return std::exchange(procurar_, false); }
    void pararGravacao();
    void arquivo(const std::wstring& caminho);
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
    std::array<Caixa, N_TECLAS> lugares(Caixa c, float& escala) const;
    void teclasMacros(Caixa c);
    void tecladoMapa(Caixa c);
    void quemChama(Caixa c);
    void alterado(const Mapeamento& antes, bool guardaDesfazer);
    void editarTecla(Caixa c);
    void parametros(Caixa c, Acao& a);
    void verProntas(Caixa c);
    void verMacros(Caixa c);
    void verPerfis(Caixa c);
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
    Gancho& gancho_;
    Mapeamento mapa_;
    std::vector<Mapeamento> desfazer_;
    int vista_ = 0, camadaVista_ = 0, teclaVista_ = -1, gesto_ = 0, perfil_ = 0, macro_ = 0, passo_ = -1, grupo_ = 0, escolhendo_ = 0;
    float rolagem_ = 0, semMudarMapa_ = -1;
    bool procurar_ = false;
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
