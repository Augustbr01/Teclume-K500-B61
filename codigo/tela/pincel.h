// Desenho da janela: caixas, textos, brilhos e degradês (Direct2D, pela placa de vídeo).
#pragma once
#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wrl/client.h>
#include <cstdint>
#include <map>
#include <string>
#include <tuple>
#include <vector>

struct Caixa {
    float x = 0, y = 0, w = 0, h = 0;
    bool tem(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; }
    Caixa menor(float m) const { return { x + m, y + m, w - 2 * m, h - 2 * m }; }
};
enum class Lado { Esquerda, Meio, Direita };

namespace tema {
constexpr uint32_t FUNDO = 0x0D0E12, PAINEL = 0x15171D, RELEVO = 0x1F222B, BORDA = 0x2B2F3A, TEXTO = 0xEDEFF4, FRACO = 0x9298A8, DESTAQUE = 0x8B7BFF;
}

class Pincel {
public:
    bool iniciar();
    ID2D1Factory* fabrica() const { return d2d_.Get(); }
    void usar(ID2D1RenderTarget* alvo);
    void soltar();

    void caixa(Caixa c, uint32_t cor, float raio = 0, float alfa = 1);
    void borda(Caixa c, uint32_t cor, float raio, float grossura = 1, float alfa = 1);
    void circulo(float x, float y, float r, uint32_t cor, float alfa = 1);
    void anel(float x, float y, float r, uint32_t cor, float grossura);
    void brilho(Caixa c, uint32_t cor, float alfa);
    struct Parada { uint32_t cor; float alfa; bool operator<(const Parada& o) const { return std::tie(cor, alfa) < std::tie(o.cor, o.alfa); } };
    void degrade(Caixa c, const std::vector<Parada>& cores, float raio, bool deitado = true);
    void texto(const std::wstring& s, Caixa c, float tamanho, uint32_t cor, int peso = 400, Lado lado = Lado::Esquerda, bool quebrar = false);
    void recortar(Caixa c) { rt_->PushAxisAlignedClip({ c.x, c.y, c.x + c.w, c.y + c.h }, D2D1_ANTIALIAS_MODE_ALIASED); }
    void fimRecorte() { rt_->PopAxisAlignedClip(); }
    void icone(wchar_t simbolo, Caixa c, float tamanho, uint32_t cor);
    float largura(const std::wstring& s, float tamanho, int peso = 400);
    struct Medido { std::wstring pediu, mostrou; Caixa c; float w, h; Lado lado; bool quebrar; };
    static inline std::vector<Medido>* olho = nullptr;  // só na conferência: tudo o que foi escrito e o tamanho que precisava

private:
    template <class T> using Ptr = Microsoft::WRL::ComPtr<T>;
    DWRITE_TEXT_METRICS medir(const std::wstring& s, IDWriteTextFormat* f, float cabe);
    IDWriteTextFormat* letra(float tamanho, int peso, Lado lado, bool quebrar, bool simbolos);
    Ptr<ID2D1Factory> d2d_;
    Ptr<IDWriteFactory> dw_;
    std::map<std::tuple<int, int, int, bool, bool>, Ptr<IDWriteTextFormat>> letras_;
    ID2D1RenderTarget* rt_ = nullptr;
    Ptr<ID2D1SolidColorBrush> cor_;
    Ptr<ID2D1Bitmap> mancha_;
    std::map<std::vector<Parada>, Ptr<ID2D1LinearGradientBrush>> degrades_;
};
