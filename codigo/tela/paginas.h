// O que aparece na janela. O menu tem três grupos: luzes, teclas e geral.
#pragma once
#include "mapeador/conjuntos.h"
#include "mapeador/gancho.h"
#include "motor.h"
#include "saida/sons.h"
#include "tela/controles.h"
#include <functional>
#include <memory>
#include <optional>

struct NomeModo { const wchar_t* nome; const wchar_t* explica; bool paleta, velocidade; };
extern const std::array<NomeModo, N_MODOS> MODOS;
void escolherModo(Ajustes& a, int modo, bool semSom = false);  // semSom: o efeito de quando nada toca
void surpreender(Ajustes& a, bool semSom = false);
std::wstring nomeTecla(int k, bool longo = false);
std::wstring nomePrograma(const std::wstring& arquivo);
std::wstring nomeCombinacao(const Perfil& p, int camada);
std::wstring porExtenso(const Acao& a, const Mapeamento& m);
std::array<Caixa, N_TECLAS> lugaresDoTeclado(Caixa c, float& escala);

class Paginas {
public:
    enum { EFEITOS, REACOES, POR_TECLA, MUDAR, PRONTOS, MACROS, PROGRAMAS, AJUSTES, PERFIS, N_PAGINAS };
    Paginas(Motor& m, Gancho& g, bool guardar) : ui_(p_), motor_(m), gancho_(g), guardar_(guardar) {}
    bool iniciar();
    void desenhar(ID2D1RenderTarget* rt, float largura, float altura, const Entrada& e, float dt);
    void soltar() { p_.soltar(); saidas_.ligar(false); sons_.ligar(false); }
    void guardarJa();
    bool mao() const { return ui_.mao(); }
    ID2D1Factory* fabrica() const { return p_.fabrica(); }
    void ligarTeclas(bool sim);
    bool teclasLigadas() const { return mapa_.ligado; }
    bool pediuArquivo() { return std::exchange(procurar_, false); }
    bool pediuCola() { return std::exchange(verCola_, false); }
    const Mapeamento& mapa() const { return mapa_; }
    int perfilVisto() const { return perfil_; }
    std::array<bool, N_TECLAS> teclasDoMicrofone(const std::wstring& programa) const;
    const Conjuntos& conjuntos() const { return conjuntos_; }
    const Conjunto& perfilEmUso() const { return conjuntos_.lista[conjuntos_.atual]; }
    bool usarPerfil(int id);  // 0 = o próximo; falso quando nada mudou
    void pararGravacao();
    void arquivo(const std::wstring& caminho);
    int pagina = EFEITOS;

private:
    struct Mini { Efeitos efeitos; Luzes luzes{}; };
    enum { SOM = 1, ONDE, MICROFONE, MODELO, IDIOMA, LISTA, NOVO, APAGAR, SILENCIO, JOGOS };  // janelinhas
    void lateral(float altura);
    void cabecalho(Caixa c);
    void abrirJanelinha(float largura, float altura);
    Visual& visto() { return semSom_ && pagina == EFEITOS ? a_.silencio.visual : a_.visual; }  // o efeito que a página está mudando
    bool pintando() { return pagina == EFEITOS && visto().modo == DESENHO && (!semSom_ || a_.silencio.ligado); }
    void teclado(Caixa c, const Luzes& l);
    void efeitos(Caixa c);
    bool aba(float& x, float y, uint32_t id, const std::wstring& t, uint32_t cor, bool esta, wchar_t icone);
    void comOuSemSom(Caixa c);
    void quandoTrocar(Caixa c);
    std::wstring nomeSaida() const;
    void cartao(Caixa c, int modo);
    void escolhas(Caixa c);
    void pintar(const std::function<uint32_t(size_t)>& cor);
    void reacoes(Caixa c);
    void porTecla(Caixa c);
    void combinacoes(Caixa c);
    int combinacaoLivre() const;
    bool temTrocas() const;
    void tecladoMapa(Caixa c, const Perfil& p, int camada);
    void mudarTeclas(Caixa c);
    void ajustarCombinacao(Caixa c);
    void escolherFuncao(Caixa c, Acao& a);
    void opcoesDaFuncao(Caixa c, int funcao);
    bool cartaoFuncao(uint32_t id, Caixa c, wchar_t icone, const std::wstring& titulo, const std::wstring& exemplo);
    void opcoesDeSom(Caixa c);
    std::wstring nomeMicrofone() const;
    void qualMicrofone(Caixa c);
    void qualTeclado(Caixa c);
    void qualIdioma(Caixa c);
    void avisoJogos(Caixa c);
    bool deTeclas() const { return pagina >= MUDAR && pagina <= MACROS; }
    int acharPerfil(int id) const;
    void recolherPerfil();
    bool gravarPerfis();
    void criarPerfil(bool copia);
    void apagarPerfil(int id);
    void perfis(Caixa c);
    void cartaoPerfil(Caixa c, int i);
    void seletorDePerfil(Caixa c);
    void simbolo(Caixa c, const Conjunto& x);
    void listaDePerfis(Caixa c);
    float alturaDaLista() const;
    void novoPerfil(Caixa c);
    void confirmarApagar(Caixa c);
    std::wstring luzesDe(const Ajustes& a) const;
    std::wstring resumoTeclas(const Mapeamento& m) const;
    void miniTeclado(Caixa c, const Luzes& l);
    friend void porExemplos(Paginas& p, int quantos);  // só nas fotos e conferências
    friend int conferirPerfis(const wchar_t* relatorio);
    friend int conferirIdiomas(const wchar_t* relatorio, int tamanho);  // passa por todas as situações, sem depender de cliques
    void alterado(const Mapeamento& antes, bool guardaDesfazer);
    void desfazer();
    void verProntas(Caixa c);
    void verMacros(Caixa c);
    std::wstring ondeToca(int macro) const;
    void ondeVale(Caixa c);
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
    Conjuntos conjuntos_;
    std::map<int, Mini> minisPerfil_;
    std::function<void()> depois_;  // trocar, criar e apagar perfis: só no fim do quadro, com tudo já desenhado
    float semMudarPerfis_ = -1;
    bool naoGravou_ = false;
    int janelinha_ = 0, camadaVista_ = 0, teclaVista_ = -1, gesto_ = 0, perfil_ = 0, macro_ = 0, passo_ = -1, grupo_ = 0;
    int funcao_ = -1, escolhendo_ = 0, colocando_ = 0, modelo_ = 0, desce_ = 0;
    Acao rascunho_;
    std::wstring aviso_;
    bool desfez_ = false;
    std::optional<std::array<uint32_t, N_TECLAS>> desenhoAntes_;
    float rolagem_ = 0, semMudarMapa_ = -1;
    bool perguntou_ = false;  // a pergunta do modelo abre sozinha uma vez por vez que o programa abre
    bool procurar_ = false, verCola_ = false, querSons_ = false;
    bool semSom_ = false;  // em Efeitos: escolhendo o de quando nada toca
    int aba_ = 0;  // som: música, só um programa, microfone
    const bool guardar_;
    Ajustes a_;
    Retrato r_;
    Saidas saidas_;
    Sons sons_;
    std::array<bool, N_TECLAS> escolhidas_{};
    bool marcando_ = true;
    int corDe_ = 0;  // 0 = cor da luz, 1 = cor do toque
    std::unique_ptr<std::array<Mini, N_MODOS>> minis_ = std::make_unique<std::array<Mini, N_MODOS>>();
    float dt_ = 0, tempo_ = 0, tempoMini_ = 1, semMudar_ = -1;
    uint32_t tinta_ = 0xFF3D7F;
    int corAberta_ = 0;
    bool inicio_ = false, inicioLido_ = false;
};
