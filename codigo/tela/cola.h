// A cola na tela: enquanto uma combinação está ativa, mostra por cima de tudo o que cada tecla faz.
// Não recebe cliques, não tira ninguém do programa em uso e não gasta nada quando está escondida.
#pragma once
#include "mapeador/conjuntos.h"
#include "tela/pincel.h"
#include <limits>

// Quando aparece e quando some. Só contas, para dar para testar.
class Vez {
public:
    enum Mostra { NADA, TECLADO, AVISO, TROCOU };  // TROCOU: qual perfil passou a valer
    static constexpr double ESPERA = 350, LIGOU = 2000;  // ms; quem segura já esperou o prazo de "segurar"
    void camada(int c, bool travada, double t);
    Mostra agora(double t);
    int qual(double t) { return agora(t) == AVISO ? vista_ : c_; }
    double proximo(double t);  // quando muda sozinha

private:
    int c_ = 0, vista_ = 0;    // vista_: a que ficou ligada e já foi mostrada
    bool travada_ = false;
    double desde_ = 0;
};

// As teclas apertadas enquanto a cola está na tela: descem na hora e voltam devagar. Só contas.
class Toques {
public:
    static constexpr double DESCE = 45, VOLTA = 170;  // ms
    void comecar(const std::array<bool, N_TECLAS>& apertadas, bool doZero, double t);
    void tecla(int k, bool desce, double t);
    bool mudou(double t);          // algo se mexeu desde a última pergunta
    bool mexendo() const;
    float forca(int k) const { return t_[k].v; }  // 0 solta, 1 apertada até o fim
    bool suja(int k) const { return t_[k].suja; }  // mudou desde a última pintura
    void pintadas() { for (Um& u : t_) u.suja = false; }

private:
    struct Um { bool baixo = false, descendo = false, suja = false; float v = 0; };  // descendo: um toque rápido também vai até o fim
    void passar(double t);
    std::array<Um, N_TECLAS> t_{};
    double antes_ = 0;
    bool mudou_ = false;
};

class Cola {
public:
    ~Cola();
    bool criar(HINSTANCE inst);
    void camada(const Mapeamento& m, int perfil, int camada, bool travada, const std::array<bool, N_TECLAS>& apertadas = {});
    void tecla(int k, bool desce);                      // ao vivo, com a combinação ativa
    void demonstrar(const Mapeamento& m, int perfil);  // o botão "Ver como fica"
    void perfil(const Conjunto& c, int lugar);          // um aviso curto com o perfil que passou a valer
    HWND janela() const { return j_; }
    bool visivel() const { return j_ && IsWindowVisible(j_); }
    static D2D1_SIZE_F tamanho(Pincel& p, const Mapeamento& m, int perfil, int camada, Vez::Mostra mostra);
    static void desenhar(Pincel& p, D2D1_SIZE_F t, const Mapeamento& m, int perfil, int camada, Vez::Mostra mostra, const Toques& toques = {}, const Caixa* parte = nullptr);  // parte: só o que encosta nela
    static D2D1_SIZE_F tamanho(Pincel& p, const Conjunto& c);
    static void desenhar(Pincel& p, D2D1_SIZE_F t, const Conjunto& c);

private:
    static LRESULT CALLBACK mensagens(HWND j, UINT m, WPARAM w, LPARAM l);
    void andar();
    void pintar(int camada, Vez::Mostra mostra, bool soTeclas);
    bool usarTela(const RECT& r, float x, float y);
    void por();
    HWND j_ = nullptr;
    HDC dc_ = nullptr;
    HBITMAP mapa_ = nullptr;
    HGDIOBJ antigo_ = nullptr;
    SIZE tam_{};
    POINT lugar_{};
    Pincel p_;
    Microsoft::WRL::ComPtr<ID2D1DCRenderTarget> rt_;
    Vez vez_;
    Toques toques_;
    Mapeamento m_;
    int perfil_ = 0, pintada_ = 0;
    UINT dpi_ = 96;
    D2D1_SIZE_F folha_{};  // o tamanho antes da escala do monitor
    Vez::Mostra mostra_ = Vez::NADA;
    float alfa_ = 0;
    double antes_ = 0, demoAte_ = 0, trocouAte_ = 0;
    Conjunto trocou_;  // só o nome, a cor e o símbolo
};
