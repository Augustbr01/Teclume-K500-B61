// Volume de cada programa e microfone, no misturador do próprio Windows. Só muda o que a pessoa mandou mudar.
// PRIVACIDADE: o microfone é ligado e desligado, nunca ouvido.
#pragma once
#include "nucleo/ajustes.h"
#include <windows.h>
#include <endpointvolume.h>
#include <mmdeviceapi.h>
#include <wrl/client.h>
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

constexpr const wchar_t* PROGRAMA_NA_FRENTE = L"*";
struct ProgramaComSom { std::wstring programa; float volume = 1; bool mudo = false, tocando = false; };
struct MicrofoneLigado { std::wstring id, nome; bool emUso = false; };  // id vazio = o padrão do Windows

std::vector<ProgramaComSom> programasComSom();
float mudarVolume(const std::wstring& programa, float passo);  // volta o novo volume; negativo se o programa não está com som aberto
float alternarMudo(const std::wstring& programa);
std::vector<MicrofoneLigado> microfones();
bool mudarMicrofone(const std::wstring& id, int mudo);         // 1 corta, 0 volta, -1 inverte

// Sabe se o microfone está mudo, mesmo quando outro programa mudou isso.
class OlhoNoMicrofone {
public:
    int mudo(const std::wstring& id);  // 1 sim, 0 não, -1 sem microfone

private:
    Microsoft::WRL::ComPtr<IAudioEndpointVolume> volume_;
    std::wstring id_;
    ULONGLONG visto_ = 0;
};

// Percebe se há som agora, pelos medidores do próprio Windows. Não abre nem ouve som nenhum.
class VigiaDoSom {
public:
    ~VigiaDoSom() { sair_ = true; if (thread_.joinable()) thread_.join(); }
    void ligar(bool sim);
    void olhar(int onde, const std::wstring& saida);  // SOM_DA_SAIDA, SOM_DO_SPOTIFY ou SOM_DO_PC; saída vazia = a padrão do Windows
    bool tem() const { return tem_; }
    std::wstring quem() const { std::scoped_lock t(trava_); return quem_; }  // o programa que está soando; vazio quando se olha uma saída

private:
    void laco();
    std::thread thread_;
    std::atomic<bool> sair_{ false }, ativo_{ false }, tem_{ false }, trocou_{ false };
    mutable std::mutex trava_;
    int onde_ = SOM_DA_SAIDA;
    std::wstring saida_, quem_;
};

// As listas para escolher. Só trabalha com elas à vista.
class Sons {
public:
    ~Sons() { sair_ = true; if (thread_.joinable()) thread_.join(); }
    void ligar(bool sim);
    std::vector<ProgramaComSom> programas() const { std::scoped_lock t(trava_); return programas_; }
    bool pronto() const { return pronto_; }
    std::vector<MicrofoneLigado> microfones() const { std::scoped_lock t(trava_); return microfones_; }

private:
    void laco();
    std::thread thread_;
    std::atomic<bool> sair_{ false }, ativo_{ false }, pronto_{ false };
    mutable std::mutex trava_;
    std::vector<ProgramaComSom> programas_;
    std::vector<MicrofoneLigado> microfones_;
};
