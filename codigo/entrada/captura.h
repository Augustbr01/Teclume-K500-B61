// A tela: uma versão bem pequena do monitor principal, reduzida pela placa de vídeo.
#pragma once
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>
#include "nucleo/espelho.h"



class Captura {
public:
    enum class Resultado { Nova, Igual, Perdida };
    bool iniciar();
    void parar();
    bool pronta() const { return copia_ != nullptr; }
    Resultado ler(Imagem& imagem);

private:
    template <class T> using Ptr = Microsoft::WRL::ComPtr<T>;
    Ptr<ID3D11Device> gpu_;
    Ptr<ID3D11DeviceContext> ctx_;
    Ptr<IDXGIOutputDuplication> copia_;
    Ptr<ID3D11Texture2D> niveis_, leitura_;
    Ptr<ID3D11ShaderResourceView> vista_;
    UINT nivel_ = 0, largura_ = 0, altura_ = 0;
    bool primeira_ = true;
};
