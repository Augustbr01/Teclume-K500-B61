// O som que o PC está tocando, em 14 faixas do grave ao agudo. Nada é gravado.
#pragma once
#include "nucleo/efeitos.h"
#include <atomic>
#include <mutex>
#include <string>
#include <thread>

class Ouvido {
public:
    ~Ouvido() { sair_ = true; if (thread_.joinable()) thread_.join(); }
    void ligar(bool sim);  // não espera: quem desenha as luzes nunca para
    void saida(const std::wstring& id);  // vazio = a padrão do Windows
    Som agora() const { std::scoped_lock t(trava_); return som_; }
    bool ouvindo() const { return ouvindo_; }

private:
    void laco();
    void escutar();
    void analisar(const std::vector<float>& amostras, float dt);
    std::thread thread_;
    std::atomic<bool> sair_{ false }, ativo_{ false }, ouvindo_{ false }, trocou_{ false };
    mutable std::mutex trava_;
    Som som_;
    std::wstring saida_;
    float teto_ = .002f, graveMedio_ = 0, descanso_ = 0;
};

// As saídas de som ligadas e o volume de cada uma, para a lista dos Ajustes. Só trabalha com a lista à vista.
struct SaidaDeSom { std::wstring id, nome; float nivel = 0; };
class Saidas {
public:
    ~Saidas() { sair_ = true; if (thread_.joinable()) thread_.join(); }
    void ligar(bool sim);
    std::vector<SaidaDeSom> agora() const { std::scoped_lock t(trava_); return lista_; }

private:
    void laco();
    std::thread thread_;
    std::atomic<bool> sair_{ false }, ativo_{ false };
    mutable std::mutex trava_;
    std::vector<SaidaDeSom> lista_;
};
