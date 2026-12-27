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

class Cola {
public:
    ~Cola();
    bool criar(HINSTANCE inst);
    void camada(const Mapeamento& m, int perfil, int camada, bool travada);
    void demonstrar(const Mapeamento& m, int perfil);  // o botão "Ver como fica"
    void perfil(const Conjunto& c, int lugar);          // um aviso curto com o perfil que passou a valer
    HWND janela() const { return j_; }
    bool visivel() const { return j_ && IsWindowVisible(j_); }
    static D2D1_SIZE_F tamanho(Pincel& p, const Mapeamento& m, int perfil, int camada, Vez::Mostra mostra);
    static void desenhar(Pincel& p, D2D1_SIZE_F t, const Mapeamento& m, int perfil, int camada, Vez::Mostra mostra);
    static D2D1_SIZE_F tamanho(Pincel& p, const Conjunto& c);
    static void desenhar(Pincel& p, D2D1_SIZE_F t, const Conjunto& c);

private:
    static LRESULT CALLBACK mensagens(HWND j, UINT m, WPARAM w, LPARAM l);
    void andar();
    void pintar(int camada, Vez::Mostra mostra);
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
    Mapeamento m_;
    int perfil_ = 0, pintada_ = 0;
    Vez::Mostra mostra_ = Vez::NADA;
    float alfa_ = 0;
    double antes_ = 0, demoAte_ = 0, trocouAte_ = 0;
    Conjunto trocou_;  // só o nome, a cor e o símbolo
};
