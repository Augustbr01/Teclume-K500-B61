#include "tela/controles.h"
#include "nucleo/idioma.h"
using namespace tema;

namespace {
uint32_t entre(uint32_t a, uint32_t b, float t) {
    uint32_t r = 0;
    for (int d : { 16, 8, 0 }) r |= static_cast<uint32_t>(std::lround(std::lerp(static_cast<float>((a >> d) & 255), static_cast<float>((b >> d) & 255), t))) << d;
    return r;
}
}

bool Controles::clique(uint32_t id, Caixa c) {
    const bool s = sobre(id, c);
    if (s && e_.apertou) ativo_ = id;
    return s && e_.soltou && ativo_ == id;
}
bool Controles::arrastar(uint32_t id, Caixa c) {
    if (sobre(id, c) && e_.apertou) ativo_ = id;
    return ativo_ == id && (e_.baixo || e_.apertou);
}
float Controles::anima(uint32_t id, float alvo, float ritmo) {
    const auto [i, novo] = anima_.try_emplace(id, alvo);
    if (!novo) i->second += (alvo - i->second) * (1 - std::exp(-dt_ * ritmo));
    return i->second;
}

bool Controles::botao(uint32_t id, Caixa c, const std::wstring& texto, bool forte, wchar_t icone) {
    const bool foi = clique(id, c);
    const float s = anima(id, sobre(id, c) ? (ativo_ == id ? .5f : 1.f) : 0.f);
    p_.caixa(c, forte ? entre(DESTAQUE, 0xFFFFFF, s * .14f) : entre(RELEVO, 0x323744, s), 9);
    const uint32_t cor = forte ? 0x0D0A20 : TEXTO;
    const float l = icone ? 24.f : 0, w = p_.largura(texto, 13, 600), x = c.x + std::max(8.f, (c.w - w - l) / 2);
    if (icone) p_.icone(icone, { x - 2, c.y, 18, c.h }, 14, cor);
    p_.texto(texto, { x + l, c.y, c.x + c.w - x - l - 4, c.h }, 13, cor, 600);
    return foi;
}

bool Controles::chave(uint32_t id, Caixa c, const std::wstring& titulo, const std::wstring& explica, bool& v) {
    const bool foi = clique(id, c);
    if (foi) v = !v;
    const float t = anima(id, v ? 1.f : 0.f), y = c.y + c.h / 2;
    const Caixa b{ c.x + c.w - 42, y - 11, 42, 22 };
    p_.texto(titulo, { c.x, explica.empty() ? c.y : y - 19, c.w - 56, explica.empty() ? c.h : 20 }, 14, TEXTO, 500);
    if (!explica.empty()) p_.texto(explica, { c.x, y + 1, c.w - 56, 18 }, 12, FRACO);
    p_.caixa(b, entre(0x343946, DESTAQUE, t), 11);
    p_.circulo(b.x + 11 + 20 * t, y, 7.5f, 0xFFFFFF);
    return foi;
}

bool Controles::barra(uint32_t id, Caixa c, const std::wstring& titulo, int& v, int de, int ate, const std::wstring& valor) {
    const Caixa trilho{ c.x, c.y + c.h - 18, c.w, 18 };
    const int antes = v;
    if (arrastar(id, trilho)) v = de + static_cast<int>(std::lround(prender((e_.x - c.x - 8) / (c.w - 16)) * (ate - de)));
    const float t = static_cast<float>(v - de) / (ate - de), x = c.x + 8 + t * (c.w - 16), y = trilho.y + 9;
    p_.texto(titulo, { c.x, c.y, c.w - 60, 20 }, 13, FRACO);
    p_.texto(valor, { c.x + c.w - 90, c.y, 90, 20 }, 13, TEXTO, 600, Lado::Direita);
    p_.caixa({ c.x, y - 2.5f, c.w, 5 }, 0x343946, 2.5f);
    p_.caixa({ c.x, y - 2.5f, x - c.x, 5 }, DESTAQUE, 2.5f);
    p_.circulo(x, y, 7 + 1.5f * anima(id, sobre(id, trilho) ? 1.f : 0.f), 0xFFFFFF);
    return v != antes;
}

bool Controles::opcoes(uint32_t id, Caixa c, const std::vector<std::wstring>& itens, int& v) {
    const int antes = v;
    const float w = (c.w - 6) / itens.size();
    p_.caixa(c, FUNDO, 10);
    if (v >= 0) p_.caixa({ c.x + 3 + anima(id, static_cast<float>(v)) * w, c.y + 3, w, c.h - 6 }, 0x343946, 8);
    for (int i = 0; i < static_cast<int>(itens.size()); i++) {
        const Caixa b{ c.x + 3 + i * w, c.y, w, c.h };
        if (clique(id + 7919u * (i + 1), b)) v = i;
        p_.texto(itens[i], b, 13, i == v || b.tem(e_.x, e_.y) ? TEXTO : FRACO, i == v ? 600 : 400, Lado::Meio);
    }
    return v != antes;
}

// Uma linha de texto: clique para escrever; Backspace apaga, Ctrl+V cola, Enter ou Esc termina.
bool Controles::campo(uint32_t id, Caixa c, std::wstring& t, const std::wstring& dica) {
    if (clique(id, c)) { foco_ = id; tudo_ = false; }
    else if (foco_ == id && e_.apertou && !c.tem(e_.x, e_.y)) foco_ = 0;
    const std::wstring antes = t;
    if (foco_ == id) for (const wchar_t ch : e_.texto) {
        if (tudo_ && (ch == 8 || (ch >= 32 && ch != 127))) { t.clear(); tudo_ = false; if (ch == 8) continue; }
        if (ch == 8) { if (t.size() > 1 && IS_LOW_SURROGATE(t.back())) t.pop_back(); if (!t.empty()) t.pop_back(); }
        else if (ch == 13 || ch == 27) { foco_ = 0; break; }
        else if (ch >= 32 && ch != 127 && t.size() < 2000) t += ch;
    }
    const bool foco = foco_ == id;
    p_.caixa(c, FUNDO, 9);
    p_.borda(c, foco ? DESTAQUE : BORDA, 9, foco ? 1.5f : 1.f);
    const float l = p_.largura(cru(t), 14), sobra = std::max(0.f, l - (c.w - 26));  // texto comprido: mostra o fim
    p_.recortar({ c.x + 10, c.y, c.w - 20, c.h });
    if (foco && tudo_ && !t.empty()) p_.caixa({ c.x + 11 - sobra, c.y + 9, l + 3, c.h - 18 }, DESTAQUE, 3, .4f);
    if (t.empty() && !foco) p_.texto(dica, { c.x + 12, c.y, c.w - 24, c.h }, 14, 0x6B7080);
    else p_.texto(cru(t), { c.x + 12 - sobra, c.y, l + 20, c.h }, 14, TEXTO);
    if (foco && std::fmod(tempo_, 1.f) < .55f) p_.caixa({ c.x + 13 + l - sobra, c.y + 9, 1.5f, c.h - 18 }, TEXTO);
    p_.fimRecorte();
    return t != antes;
}

bool Controles::ficha(uint32_t id, Caixa c, const std::wstring& texto, bool marcada) {
    const bool foi = clique(id, c);
    p_.caixa(c, marcada ? 0x2C2747 : entre(RELEVO, 0x2B303C, anima(id, sobre(id, c) ? 1.f : 0.f)), 8);
    if (marcada) p_.borda(c, DESTAQUE, 8, 1.5f);
    p_.texto(texto, { c.x + 2, c.y, c.w - 4, c.h }, 12.5f, marcada ? TEXTO : 0xBFC4D0, marcada ? 600 : 400, Lado::Meio);
    return foi;
}

bool Controles::seletor(uint32_t id, Caixa c, uint32_t& cor) {
    Hsv& t = tons_[id];
    if (hsv(t.h, t.s, t.v) != cor) t = paraHsv(cor);  // guardado à parte para o preto e o branco não perderem o tom
    const Caixa q{ c.x, c.y, c.w, c.h - 26 }, f{ c.x, c.y + c.h - 16, c.w, 16 };
    const uint32_t antes = cor;
    if (arrastar(id, q)) { t.s = prender((e_.x - q.x) / q.w); t.v = 1 - prender((e_.y - q.y) / q.h); cor = hsv(t.h, t.s, t.v); }
    if (arrastar(id + 1, f)) { t.h = std::min(.999f, prender((e_.x - f.x) / f.w)); cor = hsv(t.h, t.s, t.v); }
    p_.degrade(q, { { 0xFFFFFF, 1 }, { hsv(std::round(t.h * 180) / 180, 1, 1), 1 } }, 10);
    p_.degrade(q, { { 0, 0 }, { 0, 1 } }, 10, false);
    p_.degrade(f, { { 0xFF0000, 1 }, { 0xFFFF00, 1 }, { 0x00FF00, 1 }, { 0x00FFFF, 1 }, { 0x0000FF, 1 }, { 0xFF00FF, 1 }, { 0xFF0000, 1 } }, 8);
    const float x = q.x + t.s * q.w, y = q.y + (1 - t.v) * q.h, hx = std::clamp(f.x + t.h * f.w, f.x + 8, f.x + f.w - 8);
    p_.circulo(x, y, 8, cor); p_.anel(x, y, 8, 0xFFFFFF, 2.5f);
    p_.circulo(hx, f.y + 8, 7, hsv(t.h, 1, 1)); p_.anel(hx, f.y + 8, 7, 0xFFFFFF, 2.5f);
    return cor != antes;
}
