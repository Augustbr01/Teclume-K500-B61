// A música tocando agora (Spotify, navegador...): nome e cores da capa, pelo próprio Windows.
#pragma once
#include "nucleo/cor.h"
#include <atomic>
#include <mutex>
#include <string>
#include <thread>

struct Faixa { std::wstring titulo, artista; Tons cores; };

class Album {
public:
    ~Album() { sair_ = true; if (thread_.joinable()) thread_.join(); }
    void ligar(bool sim);
    Faixa agora() const { std::scoped_lock t(trava_); return faixa_; }

private:
    void laco();
    std::thread thread_;
    std::atomic<bool> sair_{ false }, ativo_{ false };
    mutable std::mutex trava_;
    Faixa faixa_;
};
Tons coresDaCapa(const std::vector<unsigned char>& bgra);
