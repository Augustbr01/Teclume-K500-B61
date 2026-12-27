// Junta tudo: entradas -> modo -> camadas por cima -> teclado. Roda em uma thread própria.
#pragma once
#include "entrada/album.h"
#include "entrada/som.h"
#include "nucleo/efeitos.h"
#include "saida/teclado.h"
#include <atomic>
#include <mutex>
#include <thread>

enum class Estado { Desligado, Funcionando, SemTeclado, ProgramaOficialAberto, SemConfirmar };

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
    int microfoneMudo = -1;                // 1 sim, 0 não, -1 não dá para saber
    bool temSom = false, semSom = false, previa = false;  // há som agora; o efeito do silêncio está aceso; a janela pediu para mostrar
    float trocaEm = 0;                     // segundos que faltam para o efeito do silêncio
    std::wstring quemToca;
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
    void nivel(float v) { std::scoped_lock t(trava_); nivelPedido_ = v; }  // o volume de um programa, na fileira dos números
    void onda(uint32_t cor) { std::scoped_lock t(trava_); ondaPedida_ = static_cast<int>(cor); }  // a cor do perfil passa uma vez pelo teclado
    void olharCapa() { capaVista_ = GetTickCount64(); }  // a janela está mostrando as cores da música
    void prever(bool semSom) { previa_ = semSom; previaAte_ = GetTickCount64() + 4000; }  // mostra o efeito que está sendo escolhido, haja som ou não
    void teclasDoMicrofone(const std::array<bool, N_TECLAS>& t) { std::scoped_lock s(trava_); doMicrofone_ = t; }
    void foco(int minutos) { std::scoped_lock t(trava_); focoPedido_ = minutos; }  // 0 = parar

private:
    void laco();
    const bool enviar_;
    mutable std::mutex trava_;
    Ajustes ajustes_;
    Retrato retrato_;
    std::vector<int> toques_;
    int focoPedido_ = -1, realceCamada_ = 0, ondaPedida_ = -1;
    std::array<bool, N_TECLAS> realceTeclas_{}, doMicrofone_{};
    float nivelPedido_ = -1;
    std::atomic<bool> remirar_{ false }, caps_{ false }, bloqueado_{ false }, previa_{ false };
    std::atomic<ULONGLONG> capaVista_{ 0 }, previaAte_{ 0 };
    HANDLE sair_ = nullptr;
    std::thread thread_;
};
