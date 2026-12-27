// O teclado: acha o canal de cores ao vivo do K500-B61 e envia um quadro por vez.
#pragma once
#include <windows.h>
#include <array>

struct Cor { BYTE r = 0, g = 0, b = 0; bool operator==(const Cor&) const = default; };

constexpr int LUZES = 126;  // posições do pacote; o K500-B61 usa 61 delas
using Quadro = std::array<Cor, LUZES>;
static_assert(sizeof(Quadro) == LUZES * 3);

class Teclado {
public:
    Teclado() = default;
    Teclado(const Teclado&) = delete;
    Teclado& operator=(const Teclado&) = delete;
    ~Teclado() { fechar(); }

    static bool parecido();            // há um teclado com este canal de cores? Só lê a descrição, não envia nada
    bool abrir(bool modeloConfirmado);  // sem a confirmação da pessoa, nunca abre
    bool enviar(const Quadro& quadro);
    void fechar();
    bool aberto() const { return canal_ != INVALID_HANDLE_VALUE; }

private:
    HANDLE canal_ = INVALID_HANDLE_VALUE;
};
