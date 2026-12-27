// O que o PC está fazendo: uso, volume, programa em uso e tempo parado.
#pragma once
#include "nucleo/efeitos.h"
#include <windows.h>
#include <endpointvolume.h>
#include <mmdeviceapi.h>
#include <wrl/client.h>
#include <string>

class Computador {
public:
    ~Computador() { if (nvml_) FreeLibrary(nvml_); }
    Maquina uso();            // chamar a cada meio segundo, mais ou menos
    float volume();           // 0 a 1; negativo se não der para ler
    static std::wstring programaEmUso();
    static float minutosParado();
    static bool programaOficialAberto();

private:
    void abrirPlaca();
    ULONGLONG ocioso_ = 0, total_ = 0;
    HMODULE nvml_ = nullptr;
    bool tentouPlaca_ = false;
    void* placa_ = nullptr;
    int (*usoPlaca_)(void*, unsigned*) = nullptr;
    int (*calorPlaca_)(void*, int, unsigned*) = nullptr;
    Microsoft::WRL::ComPtr<IMMDeviceEnumerator> lista_;
};
