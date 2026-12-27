// Contas com cor. "Luz" é intensidade de verdade (linear), que é como os LEDs respondem.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <vector>

struct Luz {
    float r = 0, g = 0, b = 0;
    Luz operator+(Luz o) const { return { r + o.r, g + o.g, b + o.b }; }
    Luz operator*(float k) const { return { r * k, g * k, b * k }; }
    Luz& operator+=(Luz o) { return *this = *this + o; }
    float maior() const { return std::max({ r, g, b }); }
};
inline Luz misturar(Luz a, Luz b, float t) { return a * (1 - t) + b * t; }
inline float prender(float v) { return std::clamp(v, 0.f, 1.f); }
inline float suave(float v) { v = prender(v); return v * v * (3 - 2 * v); }

inline float telaParaLuz(float c) { return std::pow(prender(c), 2.2f); }
inline float luzParaTela(float c) { return std::pow(prender(c), 1 / 2.2f); }
inline Luz deHex(uint32_t h) {
    return { telaParaLuz(((h >> 16) & 255) / 255.f), telaParaLuz(((h >> 8) & 255) / 255.f), telaParaLuz((h & 255) / 255.f) };
}
inline uint32_t paraHex(Luz l) {
    const auto b = [](float c) { return static_cast<uint32_t>(std::lround(luzParaTela(c) * 255)); };
    return b(l.r) << 16 | b(l.g) << 8 | b(l.b);
}
inline uint32_t hsv(float h, float s, float v) {  // h em voltas: 0 a 1
    const auto f = [&](float n) {
        const float k = std::fmod(n + (h - std::floor(h)) * 6, 6.f);
        return static_cast<uint32_t>(std::lround(255 * (v - v * s * std::max(0.f, std::min({ k, 4 - k, 1.f })))));
    };
    return f(5) << 16 | f(3) << 8 | f(1);
}
struct Hsv { float h, s, v; };
inline Hsv paraHsv(uint32_t c) {
    const float r = ((c >> 16) & 255) / 255.f, g = ((c >> 8) & 255) / 255.f, b = (c & 255) / 255.f;
    const float mx = std::max({ r, g, b }), d = mx - std::min({ r, g, b });
    float h = 0;
    if (d > 0) h = mx == r ? std::fmod((g - b) / d + 6, 6.f) : mx == g ? (b - r) / d + 2 : (r - g) / d + 4;
    return { h / 6, mx > 0 ? d / mx : 0, mx };
}

using Tons = std::vector<Luz>;
// Um ponto da paleta: t dá a volta e emenda no começo.
inline Luz tom(const Tons& p, float t) {
    if (p.empty()) return {};
    t = (t - std::floor(t)) * p.size();
    const size_t i = std::min(static_cast<size_t>(t), p.size() - 1);
    return misturar(p[i], p[(i + 1) % p.size()], t - i);
}
// O mesmo, sem emendar: 0 é a primeira cor e 1 é a última.
inline Luz faixa(const Tons& p, float t) {
    if (p.size() < 2) return p.empty() ? Luz{} : p[0];
    t = prender(t) * (p.size() - 1);
    const size_t i = std::min(static_cast<size_t>(t), p.size() - 2);
    return misturar(p[i], p[i + 1], t - i);
}

struct Paleta { const wchar_t* nome; std::vector<uint32_t> cores; };
inline const std::vector<Paleta>& paletas() {
    static const std::vector<Paleta> p = {
        { L"Arco-íris", { 0xFF0000, 0xFFC800, 0x20FF00, 0x00FFD0, 0x0040FF, 0xE000FF } },
        { L"Neon", { 0xFF1E7A, 0x8A2CFF, 0x10D8FF } },
        { L"Aurora", { 0x10F79A, 0x18A8FF, 0x7A3CFF } },
        { L"Pôr do sol", { 0xFF2A2A, 0xFF8210, 0xFF2E9C } },
        { L"Oceano", { 0x0038FF, 0x00B4FF, 0x00FFC0 } },
        { L"Fogo", { 0xFF1400, 0xFF5A00, 0xFFB400 } },
        { L"Floresta", { 0x08C040, 0x98E018, 0x00A080 } },
        { L"Algodão-doce", { 0xFF60BC, 0x70A0FF, 0xB878FF } },
        { L"Gelo", { 0xFFFFFF, 0x90C0FF, 0xD8ECFF } },
        { L"Still Ink", { 0x4A54FF, 0x20B0D0, 0xA040D0 } },
        { L"Still Dusk", { 0xFF5AA0, 0x5C40F0, 0xFF8848 } },
        { L"Still Moss", { 0x30D8A0, 0x98E040, 0x3090E0 } },
        { L"Still Ember", { 0xFF5C28, 0xE03860, 0xFFB030 } },
        { L"Minhas cores", {} },
        { L"Álbum", {} },  // as cores da capa da música tocando
    };
    return p;
}
inline int minhasCores() { return static_cast<int>(paletas().size()) - 2; }
inline int coresDoAlbum() { return static_cast<int>(paletas().size()) - 1; }

// A capa muda de uma vez quando muda a música; as luzes vão até ela aos poucos. São sempre três cores, para dar para misturar.
inline Tons capaOuPadrao(const Tons& capa) { return capa.empty() ? Tons{ deHex(0x8A2CFF), deHex(0x10D8FF) } : capa; }
inline void seguirCapa(Tons& agora, const Tons& capa, float dt) {
    Tons alvo = capaOuPadrao(capa);
    while (alvo.size() < 3) alvo.insert(alvo.begin() + 1, misturar(alvo.front(), alvo.back(), .5f));
    alvo.resize(3);
    if (agora.size() != 3) { agora = alvo; return; }
    for (int i = 0; i < 3; i++) agora[i] = misturar(agora[i], alvo[i], 1 - std::exp(-dt / .6f));
}
