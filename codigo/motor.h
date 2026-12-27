// Junta tudo: entradas -> modo -> camadas por cima -> teclado. Roda em uma thread própria.
#pragma once
#include "entrada/album.h"
#include "entrada/som.h"
#include "nucleo/efeitos.h"
#include "saida/teclado.h"
#include <atomic>
#include <mutex>
#include <thread>

enum class Estado { Desligado, Funcionando, SemTeclado, ProgramaOficialAberto };

struct Retrato {  // o que a janela mostra
    Luzes luzes{};
    Estado estado = Estado::Desligado;
    Faixa faixa;
    bool ouvindo = false;
    float foco = -1, focoMinutos = 0;      // 0 a 1; negativo = parado
    std::wstring regraAtiva, programa;     // o programa na frente
    std::vector<std::wstring> recentes;
    int envios = 0, erros = 0;
    double msEnvio = 0;
};

class Motor {
public:
    Motor(const Ajustes& a, bool enviar) : enviar_(enviar), ajustes_(a) {}
    ~Motor() { parar(); }
    void comecar();
    void parar();

    void mudar(const Ajustes& a) { std::scoped_lock t(trava_); ajustes_ = a; remirar_ = true; }
    Ajustes ajustes() const { std::scoped_lock t(trava_); return ajustes_; }
    Retrato retrato() const { std::scoped_lock t(trava_); return retrato_; }
    void apertou(int tecla) { std::scoped_lock t(trava_); if (toques_.size() < 32) toques_.push_back(tecla); }
    void caps(bool aceso) { caps_ = aceso; }
    void bloqueado(bool sim) { bloqueado_ = sim; }
    void realce(int camada, const std::array<bool, N_TECLAS>& usadas) { std::scoped_lock t(trava_); if (camada) realceTeclas_ = usadas; realceCamada_ = camada; }
    void foco(int minutos) { std::scoped_lock t(trava_); focoPedido_ = minutos; }  // 0 = parar

private:
    void laco();
    const bool enviar_;
    mutable std::mutex trava_;
    Ajustes ajustes_;
    Retrato retrato_;
    std::vector<int> toques_;
    int focoPedido_ = -1, realceCamada_ = 0;
    std::array<bool, N_TECLAS> realceTeclas_{};
    std::atomic<bool> remirar_{ false }, caps_{ false }, bloqueado_{ false };
    HANDLE sair_ = nullptr;
    std::thread thread_;
};
