#include "nucleo/ajustes.h"
#include "nucleo/cor.h"
#include "nucleo/idioma.h"
#include <windows.h>
#include <sstream>

namespace {
std::wstring arquivo() {
    wchar_t p[MAX_PATH];
    const std::wstring s(p, GetModuleFileNameW(nullptr, p, MAX_PATH));
    return s.substr(0, s.find_last_of(L'\\') + 1) + L"luzes.ini";
}
std::vector<int> numeros(const std::wstring& s) {
    std::vector<int> v;
    std::wstringstream f(s);
    for (std::wstring x; std::getline(f, x, L',');) v.push_back(_wtoi(x.c_str()));
    return v;
}
// Uma lista só, usada para escrever e para ler: campo novo entra no fim.
template <class F> void campos(Visual& v, F f) {
    f(v.modo, 0, N_MODOS - 1); f(v.paleta, 0, minhasCores()); f(v.velocidade, 0, 100); f(v.estiloMusica, 0, N_ESTILOS - 1);
    f(v.vivacidade, 0, 2); f(v.transicao, 0, 2); f(v.realcar, 0, 1); f(v.reacao, 0, N_REACOES - 1); f(v.corReacao, 0, 2); f(v.wasd, 0, 1);
    for (int& c : v.minhas) f(c, 0, 0xFFFFFF);
}
template <class F> void campos(PorTecla& t, F f) {
    f(t.efeito, 0, DE_MODO + N_MODOS - 1); f(t.cor, 0, 0xFFFFFF); f(t.reacao, -1, N_REACOES - 1); f(t.corReacao, 0, 3); f(t.corToque, 0, 0xFFFFFF);
}
std::wstring escrever(Visual v) {
    std::wstring s;
    campos(v, [&](int& x, int, int) { s += (s.empty() ? L"" : L",") + std::to_wstring(x); });
    return s;
}
Visual lerVisual(const std::wstring& s) {
    Visual v;
    const auto n = numeros(s);
    size_t i = 0;
    campos(v, [&](int& x, int de, int ate) { if (i < n.size()) x = std::clamp(n[i], de, ate); i++; });
    return v;
}
}

Ajustes lerAjustes() {
    const std::wstring f = arquivo();
    const auto texto = [&](const wchar_t* s, const std::wstring& k) {
        std::vector<wchar_t> b(4096);
        GetPrivateProfileStringW(s, k.c_str(), L"", b.data(), static_cast<DWORD>(b.size()), f.c_str());
        return std::wstring(b.data());
    };
    const auto num = [&](const wchar_t* k, int padrao, int de, int ate) {
        return std::clamp(static_cast<int>(GetPrivateProfileIntW(L"luzes", k, padrao, f.c_str())), de, ate);
    };
    Ajustes a;
    a.ligado = num(L"ligado", a.ligado, 0, 1);
    a.modelo = num(L"modelo", a.modelo, NAO_PERGUNTADO, OUTRO_TECLADO);
    a.brilho = num(L"brilho", a.brilho, 5, 100);
    a.fluidez = num(L"fluidez", a.fluidez, 30, 60);
    const std::wstring visual = texto(L"luzes", L"visual");
    a.visual = lerVisual(visual);
    if (visual.empty()) {  // arquivo da primeira versão: aproveita o que já tinha sido escolhido
        a.visual.transicao = num(L"suavidade", a.visual.transicao, 0, 2);
        a.visual.vivacidade = num(L"vivacidade", a.visual.vivacidade, 0, 2);
        a.visual.realcar = num(L"realcar", a.visual.realcar, 0, 1);
    }
    a.caps = num(L"caps", a.caps, 0, 1);
    a.barraVolume = num(L"volume", a.barraVolume, 0, 1);
    a.apagarBloqueado = num(L"bloqueado", a.apagarBloqueado, 0, 1);
    a.dormir = num(L"dormir", a.dormir, 0, 240);
    a.noite = num(L"noite", a.noite, 0, 1);
    a.brilhoNoite = num(L"brilhoNoite", a.brilhoNoite, 0, 100);
    a.idioma = num(L"idioma", a.idioma, IDIOMA_AUTO, N_IDIOMAS - 1);
    const auto d = numeros(texto(L"luzes", L"desenho"));
    for (size_t i = 0; i < std::min(d.size(), N_TECLAS); i++) a.desenho[i] = static_cast<uint32_t>(d[i]) & 0xFFFFFF;
    if (d.empty()) for (size_t i = 0; i < N_TECLAS; i++) a.desenho[i] = hsv(TECLAS[i].x0 / 640, .85f, 1);
    a.saidaSom = texto(L"luzes", L"saida");
    a.microfone = texto(L"luzes", L"microfone");
    const auto t = numeros(texto(L"luzes", L"teclas"));
    size_t k = 0;
    if (t.size() == N_TECLAS * 5) for (PorTecla& p : a.teclas) campos(p, [&](int& x, int de, int ate) { x = std::clamp(t[k++], de, ate); });
    const auto q = numeros(texto(L"luzes", L"paletas"));
    for (size_t i = 0; i < std::min(q.size(), a.paletaDoModo.size()); i++) a.paletaDoModo[i] = std::clamp(q[i], 0, minhasCores());
    for (int i = 0; i < 32; i++) {
        const std::wstring r = texto(L"programas", std::to_wstring(i));
        const size_t b = r.find(L'|');
        if (b == std::wstring::npos) break;
        a.regras.push_back({ r.substr(0, b), lerVisual(r.substr(b + 1)) });
    }
    return a;
}

void salvarAjustes(const Ajustes& a) {
    const std::wstring f = arquivo();
    // Com esta marca no começo, o Windows guarda o arquivo aceitando acentos. Tudo é escrito de novo logo abaixo.
    HANDLE h = CreateFileW(f.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        BYTE marca[2]{};
        DWORD n = 0;
        ReadFile(h, marca, 2, &n, nullptr);
        if (n != 2 || marca[0] != 0xFF || marca[1] != 0xFE) {
            SetFilePointer(h, 0, nullptr, FILE_BEGIN);
            SetEndOfFile(h);
            WriteFile(h, "\xFF\xFE", 2, &n, nullptr);
        }
        CloseHandle(h);
    }
    const auto por = [&](const wchar_t* k, const std::wstring& v) { WritePrivateProfileStringW(L"luzes", k, v.c_str(), f.c_str()); };
    const auto num = [&](const wchar_t* k, int v) { por(k, std::to_wstring(v)); };
    num(L"ligado", a.ligado); num(L"modelo", a.modelo); num(L"brilho", a.brilho); num(L"fluidez", a.fluidez);
    por(L"visual", escrever(a.visual));
    num(L"caps", a.caps); num(L"volume", a.barraVolume); num(L"bloqueado", a.apagarBloqueado);
    num(L"dormir", a.dormir); num(L"noite", a.noite); num(L"brilhoNoite", a.brilhoNoite); num(L"idioma", a.idioma);
    std::wstring d;
    for (uint32_t c : a.desenho) d += (d.empty() ? L"" : L",") + std::to_wstring(c);
    por(L"desenho", d);
    std::wstring q;
    for (int p : a.paletaDoModo) q += (q.empty() ? L"" : L",") + std::to_wstring(p);
    por(L"paletas", q);
    std::wstring t;
    for (PorTecla p : a.teclas) campos(p, [&](int& x, int, int) { t += (t.empty() ? L"" : L",") + std::to_wstring(x); });
    por(L"teclas", t);
    por(L"saida", a.saidaSom);
    por(L"microfone", a.microfone);
    WritePrivateProfileStringW(L"programas", nullptr, nullptr, f.c_str());
    for (size_t i = 0; i < a.regras.size(); i++)
        WritePrivateProfileStringW(L"programas", std::to_wstring(i).c_str(), (a.regras[i].programa + L"|" + escrever(a.regras[i].visual)).c_str(), f.c_str());
}
