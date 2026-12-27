#include "nucleo/efeitos.h"

namespace {
constexpr float PASSO_TECLA = 39.4f, LARGURA = (DIREITA - ESQUERDA) / PASSO_TECLA, ALTURA = 4.75f, MEIO_X = LARGURA / 2, MEIO_Y = 2.35f;
constexpr float VOLTA = 6.2831853f;

float sorteFixa(int x, int y) {
    uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xFFFF) / 65535.f;
}
float nuvem(float x, float y) {  // ruído suave, de 0 a 1
    const int i = static_cast<int>(std::floor(x)), j = static_cast<int>(std::floor(y));
    const float u = suave(x - i), v = suave(y - j);
    return std::lerp(std::lerp(sorteFixa(i, j), sorteFixa(i + 1, j), u), std::lerp(sorteFixa(i, j + 1), sorteFixa(i + 1, j + 1), u), v);
}
Luz medida(float v) { static const Tons T = { deHex(0x00E070), deHex(0xE8E000), deHex(0xFF7000), deHex(0xFF0800) }; return faixa(T, v); }
}

const std::array<Ponto, N_TECLAS> PONTOS = [] {
    std::array<Ponto, N_TECLAS> p{};
    for (size_t i = 0; i < N_TECLAS; i++) {
        const Tecla& t = TECLAS[i];
        const float y = ((t.y0 + t.y1) / 2 - TOPO) / PASSO_TECLA;
        p[i] = { ((t.x0 + t.x1) / 2 - ESQUERDA) / PASSO_TECLA, y, static_cast<int>(y) };
    }
    return p;
}();

void Efeitos::desenhar(const Cena& c, Luzes& luzes) {
    const float passo = c.dt * std::exp2((c.visual.velocidade - 50) / 25.f);  // de 1/4 a 4 vezes
    fase_ = std::fmod(fase_ + passo, 10000.f);
    const float f = fase_;
    const Tons& p = c.paleta;
    const auto cada = [&](auto cor) { for (size_t i = 0; i < N_TECLAS; i++) luzes[i] = cor(PONTOS[i], i); };

    switch (c.visual.modo) {
    case TELA: luzes = c.tela; break;
    case AMBIENTE: {  // uma cor só: a média puxada para as teclas mais coloridas
        Luz soma; float peso = 0;
        for (const Luz& l : c.tela) { const float w = .02f + l.maior() * (l.maior() - std::min({ l.r, l.g, l.b })); soma += l * w; peso += w; }
        soma = soma * (1 / peso);
        cada([&](Ponto, size_t) { return soma; });
        break;
    }
    case MUSICA: musica(c, luzes); break;
    case ALBUM: {
        const float pulso = .45f + .55f * c.som.grave;
        cada([&](Ponto k, size_t) { return tom(c.album, k.x / LARGURA * .8f + .06f * std::sin(k.y * 1.3f + f) + f * .05f) * pulso; });
        break;
    }
    case ONDA: cada([&](Ponto k, size_t) { return tom(p, k.x / LARGURA + k.y * .04f - f * .22f); }); break;
    case AURORA:
        cada([&](Ponto k, size_t) {
            const float a = .5f + .5f * std::sin(k.x * .42f + f * .7f + 1.3f * std::sin(k.y * .9f + f * .43f));
            const float b = nuvem(k.x * .33f - f * .35f, k.y * .5f + f * .18f);
            return tom(p, a * .55f + f * .03f) * (.12f + .88f * suave(b * 1.5f - .25f));
        });
        break;
    case RESPIRAR: {
        const float n = f * .25f, s = std::sin((n - std::floor(n)) * VOLTA / 2);
        const Luz l = p.empty() ? Luz{} : p[static_cast<size_t>(n) % p.size()] * (.02f + .98f * s * s);
        cada([&](Ponto, size_t) { return l; });
        break;
    }
    case DEGRADE: cada([&](Ponto k, size_t) { return faixa(p, k.x / LARGURA); }); break;
    case FOGO:
        cada([&](Ponto k, size_t) {
            const float n = .65f * nuvem(k.x * .75f, k.y * .8f + f * 2.4f) + .35f * nuvem(k.x * 1.7f + 9, k.y * 1.6f + f * 4.1f);
            const float q = prender(n * 1.5f - (ALTURA - k.y) / ALTURA * .75f);
            return faixa(p, q * 1.1f) * suave(q * 1.7f);
        });
        break;
    case CHUVA: chuva(c, luzes, passo); break;
    case ESTRELAS: estrelas(c, luzes, passo); break;
    case LAVA:
        cada([&](Ponto k, size_t) {
            const float d = std::hypot(k.x - MEIO_X - 4 * std::sin(f * .31f), (k.y - MEIO_Y) * 1.6f - 2 * std::cos(f * .43f));
            const float v = std::sin(k.x * .5f + f * .6f) + std::sin(k.y * .8f - f * .5f) + std::sin(d * .7f - f * .9f);
            return tom(p, v / 6 + f * .02f) * (.35f + .65f * suave(.5f + v * .3f));
        });
        break;
    case VARREDURA: {
        const float n = std::fmod(f * .5f, 2.f), x = (n < 1 ? n : 2 - n) * LARGURA, lado = n < 1 ? 1.f : -1.f;
        cada([&](Ponto k, size_t) {
            const float d = (x - k.x) * lado;  // positivo: já passou, é o rastro
            const float b = d < 0 ? std::exp(-d * d * 2.5f) : std::exp(-d * .55f);
            return tom(p, k.x / LARGURA * .6f + f * .05f) * (.015f + b);
        });
        break;
    }
    case SISTEMA: {
        const float v[] = { c.maquina.cpu, c.maquina.gpu, c.maquina.memoria, c.maquina.calor };
        cada([&](Ponto k, size_t) {
            if (k.linha > 3) return Luz{ .01f, .01f, .02f };
            const float x = k.x / LARGURA;
            return medida(x) * (.012f + prender((v[k.linha] - x) * LARGURA + .5f));
        });
        break;
    }
    case CALOR: {
        static const Tons T = { deHex(0x0010A0), deHex(0x00A0FF), deHex(0x00FF60), deHex(0xFFE000), deHex(0xFF1000) };
        for (float& q : calor_) q *= std::exp(-c.dt / 90);
        cada([&](Ponto, size_t i) { return faixa(T, calor_[i]) * (.12f + .88f * std::sqrt(calor_[i])); });
        break;
    }
    case DESENHO: cada([&](Ponto, size_t i) { return deHex(c.desenho[i]); }); break;
    }
}

void Efeitos::musica(const Cena& c, Luzes& luzes) {
    const Tons& p = c.paleta;
    const auto nivel = [&](float x) {  // entre duas barras vizinhas
        const float b = prender(x) * 13;
        const int i = std::min(static_cast<int>(b), 12);
        return std::lerp(c.som.barras[i], c.som.barras[i + 1], b - i);
    };
    if (c.som.batidas != batidasVistas_) {
        batidasVistas_ = c.som.batidas;
        circulos_.push_back({ sorte(2, LARGURA - 2), sorte(.8f, 4), 0, batidasVistas_ * .37f });
        if (circulos_.size() > 8) circulos_.erase(circulos_.begin());
    }
    for (Circulo& o : circulos_) o.idade += c.dt;
    std::erase_if(circulos_, [](const Circulo& o) { return o.idade > 1.4f; });

    for (size_t i = 0; i < N_TECLAS; i++) {
        const Ponto k = PONTOS[i];
        const float x = k.x / LARGURA, meio = std::abs(k.x - MEIO_X) / MEIO_X;
        switch (c.visual.estiloMusica) {
        case BARRAS: {
            const float altura = (ALTURA - k.y) / ALTURA;
            luzes[i] = tom(p, x * .9f + fase_ * .03f) * (.015f + prender((nivel(x) - altura) * 5 + .8f));
            break;
        }
        case ESPELHO:
            luzes[i] = tom(p, meio * .8f - fase_ * .05f) * (.015f + prender((nivel(meio) * 1.05f - std::abs(k.y - MEIO_Y) / 2.4f) * 4 + .6f));
            break;
        case PULSO: luzes[i] = tom(p, x * .7f + fase_ * .06f) * (.04f + .96f * c.som.grave); break;
        default: {
            Luz l = tom(p, x + fase_ * .04f) * (.03f + .12f * c.som.grave);
            for (const Circulo& o : circulos_) {
                const float d = std::hypot(k.x - o.x, k.y - o.y) - o.idade * 11;
                l += tom(p, o.cor) * (std::exp(-d * d * .7f) * (1 - o.idade / 1.4f));
            }
            luzes[i] = l;
        }
        }
    }
}

void Efeitos::chuva(const Cena& c, Luzes& luzes, float passo) {
    if (sorte() < passo * 7 && gotas_.size() < 24) gotas_.push_back({ sorte(0, LARGURA), -1, sorte(4, 8), sorte() });
    for (Gota& g : gotas_) g.y += g.vel * passo;
    std::erase_if(gotas_, [](const Gota& g) { return g.y > ALTURA + 3.5f; });
    for (size_t i = 0; i < N_TECLAS; i++) {
        Luz l = tom(c.paleta, .5f) * .012f;
        for (const Gota& g : gotas_) {
            const float rastro = g.y - PONTOS[i].y;
            if (std::abs(PONTOS[i].x - g.x) > .55f || rastro < -.5f || rastro > 3) continue;
            const float b = 1 - std::max(0.f, rastro) / 3;
            l += misturar(tom(c.paleta, g.cor), Luz{ 1, 1, 1 }, rastro < .5f ? .45f : 0) * (b * b);
        }
        luzes[i] = l;
    }
}

void Efeitos::estrelas(const Cena& c, Luzes& luzes, float passo) {
    if (sorte() < passo * 9 && estrelas_.size() < 40) estrelas_.push_back({ static_cast<size_t>(sorte(0, N_TECLAS - .01f)), 0, sorte(.8f, 2.4f), sorte() });
    for (size_t i = 0; i < N_TECLAS; i++) luzes[i] = tom(c.paleta, PONTOS[i].x / LARGURA) * .018f;
    for (Estrela& e : estrelas_) {
        e.idade += passo;
        const float b = std::sin(prender(e.idade / e.vida) * VOLTA / 2);
        luzes[e.tecla] += tom(c.paleta, e.cor) * (b * b);
    }
    std::erase_if(estrelas_, [](const Estrela& e) { return e.idade > e.vida; });
}

Luz luzDaTecla(const PorTecla& t, size_t i, float fase, Luz comum, const std::vector<Luzes>& porModo) {
    const Luz cor = deHex(static_cast<uint32_t>(t.cor));
    switch (t.efeito) {
    case PADRAO: return comum;
    case FIXA: return cor;
    case PULSA: { const float s = std::sin(fase * .3f * VOLTA / 2); return cor * (.03f + .97f * s * s); }
    case PISCA: return cor * (std::fmod(fase * .6f, 1.f) < .5f ? 1.f : 0.f);  // no máximo 2,4 vezes por segundo
    case APAGADA: return {};
    default: return porModo[t.efeito - DE_MODO][i];
    }
}

void Reacoes::aplicar(const Visual& v, const std::array<PorTecla, N_TECLAS>& teclas, const Tons& paleta, float dt, Luzes& luzes) {
    for (Toque& t : toques_) t.idade += dt;
    std::erase_if(toques_, [](const Toque& t) { return t.idade > 1.6f; });
    for (const Toque& t : toques_) {
        const PorTecla& propria = teclas[t.tecla];
        const bool geral = propria.reacao < 0;
        const int reacao = geral ? v.reacao : propria.reacao, tipo = geral ? v.corReacao : propria.corReacao;
        if (reacao == SEM_REACAO) continue;
        const Luz cor = tipo == 0 ? Luz{ 1, 1, 1 } : tipo == 1 ? tom(paleta, t.cor) : tipo == 2 ? deHex(hsv(t.cor, 1, 1)) : deHex(static_cast<uint32_t>(propria.corToque));
        const Ponto o = PONTOS[t.tecla];
        for (size_t i = 0; i < N_TECLAS; i++) {
            const Ponto k = PONTOS[i];
            const float d = std::hypot(k.x - o.x, k.y - o.y);
            float b = 0;
            switch (reacao) {
            case BRILHO: b = i == t.tecla ? std::exp(-t.idade * 3.2f) : 0; break;
            case ANEL: { const float a = d - t.idade * 12; b = std::exp(-a * a * .9f) * (1 - t.idade / 1.6f); break; }
            case EXPLOSAO: { const float r = .5f + t.idade * 5; b = std::exp(-d * d / (2 * r * r)) * std::exp(-t.idade * 4.5f); break; }
            case CRUZ: {
                const bool perto = k.linha == o.linha ? std::abs(k.x - o.x) < t.idade * 26 + .4f : std::abs(k.x - o.x) < .55f;
                b = perto ? std::exp(-t.idade * 4) : 0;
                break;
            }
            }
            if (b > .004f) luzes[i] = misturar(luzes[i], cor, prender(b));
        }
    }
}
