#include "entrada/captura.h"
#include <algorithm>
#include <cstring>

void Captura::parar() {
    copia_.Reset(); vista_.Reset(); niveis_.Reset(); leitura_.Reset(); ctx_.Reset(); gpu_.Reset();
}

bool Captura::iniciar() {
    parar();
    Ptr<IDXGIFactory1> fabrica;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&fabrica)))) return false;
    Ptr<IDXGIAdapter1> placa;
    for (UINT a = 0; fabrica->EnumAdapters1(a, &placa) != DXGI_ERROR_NOT_FOUND; a++) {
        Ptr<IDXGIOutput> monitor;
        for (UINT o = 0; placa->EnumOutputs(o, &monitor) != DXGI_ERROR_NOT_FOUND; o++) {
            DXGI_OUTPUT_DESC d;
            monitor->GetDesc(&d);
            const RECT& r = d.DesktopCoordinates;
            if (!d.AttachedToDesktop || r.left != 0 || r.top != 0) continue;  // o principal começa em 0,0
            Ptr<IDXGIOutput1> saida;
            if (FAILED(monitor.As(&saida))) return false;
            if (FAILED(D3D11CreateDevice(placa.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                         nullptr, 0, D3D11_SDK_VERSION, &gpu_, nullptr, &ctx_))) return false;
            Ptr<IDXGIOutputDuplication> copia;
            if (FAILED(saida->DuplicateOutput(gpu_.Get(), &copia))) return false;
            DXGI_OUTDUPL_DESC tela;
            copia->GetDesc(&tela);

            // Uma pilha de versões, cada uma com metade do tamanho: só a pequena volta para o processador.
            D3D11_TEXTURE2D_DESC t{};
            t.Width = tela.ModeDesc.Width; t.Height = tela.ModeDesc.Height;
            t.ArraySize = 1; t.SampleDesc.Count = 1; t.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
            t.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
            t.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
            if (FAILED(gpu_->CreateTexture2D(&t, nullptr, &niveis_))) return false;
            if (FAILED(gpu_->CreateShaderResourceView(niveis_.Get(), nullptr, &vista_))) return false;
            for (nivel_ = 0; (t.Width >> nivel_) > 64; nivel_++) {}
            largura_ = std::max(1u, t.Width >> nivel_); altura_ = std::max(1u, t.Height >> nivel_);
            t.Width = largura_; t.Height = altura_; t.MipLevels = 1; t.BindFlags = 0; t.MiscFlags = 0;
            t.Usage = D3D11_USAGE_STAGING; t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
            if (FAILED(gpu_->CreateTexture2D(&t, nullptr, &leitura_))) return false;
            copia_ = copia;
            primeira_ = true;
            return true;
        }
    }
    return false;
}

Captura::Resultado Captura::ler(Imagem& imagem) {
    DXGI_OUTDUPL_FRAME_INFO info;
    Ptr<IDXGIResource> recurso;
    const HRESULT hr = copia_->AcquireNextFrame(0, &info, &recurso);
    if (hr == DXGI_ERROR_WAIT_TIMEOUT) return Resultado::Igual;
    if (FAILED(hr)) { parar(); return Resultado::Perdida; }
    if (!primeira_ && info.LastPresentTime.QuadPart == 0) {  // só o mouse andou
        copia_->ReleaseFrame();
        return Resultado::Igual;
    }
    Ptr<ID3D11Texture2D> tela;
    D3D11_TEXTURE2D_DESC d{};
    if (SUCCEEDED(recurso.As(&tela))) tela->GetDesc(&d);
    if (d.Format != DXGI_FORMAT_B8G8R8A8_UNORM) { parar(); return Resultado::Perdida; }
    ctx_->CopySubresourceRegion(niveis_.Get(), 0, 0, 0, 0, tela.Get(), 0, nullptr);
    copia_->ReleaseFrame();
    ctx_->GenerateMips(vista_.Get());
    ctx_->CopySubresourceRegion(leitura_.Get(), 0, 0, 0, 0, niveis_.Get(), nivel_, nullptr);
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(ctx_->Map(leitura_.Get(), 0, D3D11_MAP_READ, 0, &m))) { parar(); return Resultado::Perdida; }
    imagem.largura = static_cast<int>(largura_);
    imagem.altura = static_cast<int>(altura_);
    imagem.bgra.resize(size_t{ largura_ } * altura_ * 4);
    for (UINT y = 0; y < altura_; y++)
        std::memcpy(&imagem.bgra[size_t{ y } * largura_ * 4], static_cast<BYTE*>(m.pData) + size_t{ y } * m.RowPitch, size_t{ largura_ } * 4);
    ctx_->Unmap(leitura_.Get(), 0);
    primeira_ = false;
    return Resultado::Nova;
}
