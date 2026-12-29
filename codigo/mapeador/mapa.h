// Decide o que sai quando uma tecla desce ou sobe. Só contas: não conversa com o Windows, por isso dá para testar.
#pragma once
#include "mapeador/acoes.h"
#include <limits>
#include <map>
#include <memory>

struct Saida {
    enum Tipo { DESCE, SOBE, COMECA, TERMINA, PANICO } tipo;
    int codigo = 0;
    Acao acao;  // em COMECA e TERMINA: texto, abrir, macro, mouse, luzes
};

class Mapa {
public:
    void usar(std::shared_ptr<const Mapeamento> m, size_t perfil);
    bool evento(int tecla, bool desce, double t);  // verdadeiro: a tecla original não segue adiante
    void passar(double t);
    double proximo() const;                        // quando chamar passar() de novo
    void soltarTudo(bool esquecerDedos = true);    // sem esquecer: quem está apertado só volta a valer no próximo toque
    int dono() const { return m_ ? m_->dono : 0; }
    int camada() const;
    bool travada() const { return seguras_.empty() && travada_; }
    int perfil() const { return static_cast<int>(perfil_); }
    bool troca(int tecla) const;
    bool parado() const;                           // nenhum dedo nas teclas e nada por decidir
    bool usada(int camada, int tecla, bool& acender) const;  // para iluminar a camada
    std::vector<Saida> saidas;

private:
    enum Estado { LIVRE, PASSA, DUVIDA, ESPERA_DUPLO, ATIVA };
    struct Fisica { bool baixo = false; Estado estado = LIVRE; double prazo = 0; Gestos gestos; Acao acao; };
    struct Agendada { double t; Acao acao; };
    struct Turbo { int codigo; double t; };
    const Gestos& gestos(int tecla) const;
    Acao propria(const Acao& a, int tecla) const;  // "normal" vira a própria tecla
    void comecar(const Acao& a, double t);
    void terminar(const Acao& a);
    void decidir(int tecla, double t);
    void tocar(int tecla, double t);
    void apertar(int codigo);
    void soltar(int codigo);

    std::shared_ptr<const Mapeamento> m_;
    size_t perfil_ = 0;
    std::array<Fisica, N_TECLAS> f_{};
    std::vector<int> seguras_;
    int travada_ = 0;
    std::vector<Agendada> agenda_;
    std::vector<Turbo> turbo_;
    std::map<int, int> embaixo_;
    std::vector<double> esc_;
};
