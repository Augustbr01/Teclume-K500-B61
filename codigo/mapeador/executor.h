// Faz o que não é uma simples troca de tecla: escreve textos, abre programas, clica e toca macros.
#pragma once
#include "mapeador/acoes.h"
#include <windows.h>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

// Marca do que sai daqui, para o próprio programa não reagir às teclas que ele mesmo envia.
constexpr ULONG_PTR MARCA_ENVIO = 0x4C555A32;
INPUT entradaDe(int codigo, bool desce);

class Executor {
public:
    explicit Executor(std::function<void(int)> luzes);
    ~Executor();
    void usar(std::shared_ptr<const Mapeamento> m) { std::scoped_lock t(trava_); m_ = std::move(m); }
    void pedir(const Acao& a, bool comeca);
    void tocar(const Macro& m, int esperaMs);
    void parar();
    bool tocando() const { return tocando_; }
    void microfone(const std::wstring& id) { std::scoped_lock t(trava_); microfone_ = id; }  // vazio = o padrão do Windows
    void aoMudarVolume(std::function<void(float)> f) { std::scoped_lock t(trava_); volume_ = std::move(f); }

private:
    struct Pedido { Acao acao; bool comeca; };
    void lacoPedidos();
    void lacoMacros();
    void executar(const Pedido& p);
    void rodar(const Macro& m, int espera);
    bool esperar(int ms, bool soltarPara);

    std::function<void(int)> luzes_;
    std::function<void(float)> volume_;
    std::wstring microfone_;
    void som(const Acao& a, bool comeca);
    std::mutex trava_;
    std::condition_variable aviso_, avisoMacro_;
    std::shared_ptr<const Mapeamento> m_;
    std::deque<Pedido> fila_;
    Macro proxima_;
    int esperaProxima_ = 0, atual_ = 0;
    bool temProxima_ = false, sair_ = false, pararMacro_ = false, soltou_ = false;
    Acao repete_;  // segurando a roda do mouse ou o volume, continua
    std::atomic<bool> tocando_{ false };
    std::thread pedidos_, macros_;
};
