// A ligação com o Windows: recebe cada tecla, pergunta ao Mapa o que fazer e envia o resultado.
// PRIVACIDADE: só fica ligado com as trocas ligadas ou durante uma gravação de macro.
// Nada do que passa por aqui é guardado, fora a macro que a pessoa mandou gravar.
#pragma once
#include "mapeador/executor.h"
#include "mapeador/mapa.h"

struct CamadaAtiva { int camada = 0, perfil = 0; bool travada = false, acender = false; std::array<bool, N_TECLAS> usadas{}; };

class Gancho {
public:
    using AoMudarCamada = std::function<void(const CamadaAtiva&)>;
    Gancho(bool instalar, std::function<void(int)> luzes, AoMudarCamada camada, std::function<void(int, bool)> trocada = nullptr, std::function<void(int, bool)> aoVivo = nullptr);
    ~Gancho();

    void mudar(const Mapeamento& m);
    void programa(const std::wstring& nome);
    void soltar() { PostThreadMessageW(id_, SOLTAR, 0, 0); }
    void gravar(bool sim);
    bool gravando() const { return gravando_; }
    std::vector<Passo> gravados() const { std::scoped_lock t(trava_); return gravados_; }
    bool panico() { return panico_.exchange(false); }
    int camada() const { return camada_; }
    std::array<bool, N_TECLAS> apertadas() const { std::array<bool, N_TECLAS> a; for (size_t i = 0; i < N_TECLAS; i++) a[i] = apertadas_[i]; return a; }
    bool instalado() const { return instalado_; }
    Executor executor;

    // Teste de ponta a ponta: só trata teclas marcadas com TESTE, e nada do que sai chega a outro programa.
    static constexpr ULONG_PTR TESTE = 0x4C555A33;
    std::atomic<bool> emTeste{ false };
    std::vector<int> chegaram;  // código, negativo quando sobe
    std::atomic<int> vistas{ 0 };  // quantas teclas de teste passaram por aqui
    void perder() { PostThreadMessageW(id_, PERDER, 0, 0); }  // como quando o Windows solta o gancho sem avisar
    static constexpr double RENOVA = 2000;                    // ms

private:
    static constexpr UINT ATUALIZAR = WM_APP, SOLTAR = WM_APP + 1, PERDER = WM_APP + 2;
    static LRESULT CALLBACK aoTeclar(int n, WPARAM w, LPARAM l);
    bool tratar(const KBDLLHOOKSTRUCT& e, bool desce);
    void laco();
    void atualizar();
    void instalar();
    void renovar(double t);
    void despachar();

    const bool instalar_;
    AoMudarCamada aoMudarCamada_;
    std::function<void(int, bool)> trocada_;  // o Windows não mostra as teclas trocadas às reações de luz: avisa por aqui
    std::function<void(int, bool)> aoVivo_;   // cada tecla que desce ou sobe com uma combinação ativa, para a cola na tela
    std::array<std::atomic<bool>, N_TECLAS> apertadas_{};  // só o que está apertado agora
    mutable std::mutex trava_;
    std::shared_ptr<const Mapeamento> m_;
    std::wstring programa_;
    std::vector<Passo> gravados_;
    std::vector<int> gravadasEmbaixo_;
    double ultimaGravada_ = 0;
    std::atomic<bool> gravando_{ false }, panico_{ false }, instalado_{ false };
    std::atomic<int> camada_{ 0 };
    bool travada_ = false;
    Mapa mapa_;
    HHOOK gancho_ = nullptr;
    bool quer_ = false;
    double refeito_ = 0, renova_ = 0;
    DWORD id_ = 0;
    HANDLE pronto_ = nullptr;
    std::thread thread_;
    static Gancho* eu_;
};
