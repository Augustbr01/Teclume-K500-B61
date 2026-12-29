#include "nucleo/ajustes.h"
#include "nucleo/cor.h"
#include "nucleo/idioma.h"
#include <windows.h>
#include <fstream>
#include <sstream>

Tons tonsDe(const Visual& v, const Tons& capa) {
    if (v.paleta == coresDoAlbum()) return capaOuPadrao(capa);
    Tons t;
    if (v.paleta == minhasCores()) for (int c : v.minhas) t.push_back(deHex(static_cast<uint32_t>(c)));
    else for (uint32_t c : paletas()[v.paleta].cores) t.push_back(deHex(c));
    return t;
}

Visual visualSemSom(const Ajustes& a) {
    Visual v = a.silencio.visual;
    v.reacao = a.visual.reacao; v.corReacao = a.visual.corReacao; v.wasd = a.visual.wasd;
    return v;
}

std::wstring arquivoAoLado(const wchar_t* nome) {
    if (!pastaDeTeste.empty()) return pastaDeTeste + L"\\" + nome;
    wchar_t p[MAX_PATH];
    const std::wstring s(p, GetModuleFileNameW(nullptr, p, MAX_PATH));
    return s.substr(0, s.find_last_of(L'\\') + 1) + nome;
}
std::string lerArquivo(const std::wstring& caminho) {
    std::ifstream f(caminho, std::ios::binary);
    std::stringstream s;
    if (f) s << f.rdbuf();
    return s.str();
}
bool trocarArquivo(const std::wstring& caminho, const std::string& texto) {
    const std::wstring novo = caminho + L".novo";
    {
        std::ofstream s(novo, std::ios::binary | std::ios::trunc);
        s << texto;
        if (!s.flush()) return false;
    }
    return MoveFileExW(novo.c_str(), caminho.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}

namespace {
std::vector<int> numeros(const std::wstring& s) {
    std::vector<int> v;
    std::wstringstream f(s);
    for (std::wstring x; std::getline(f, x, L',');) v.push_back(_wtoi(x.c_str()));
    return v;
}
// Uma lista só, usada para escrever e para ler: campo novo entra no fim.
template <class F> void campos(Visual& v, F f) {
    f(v.modo, 0, N_MODOS - 1); f(v.paleta, 0, coresDoAlbum()); f(v.velocidade, 0, 100); f(v.estiloMusica, 0, N_ESTILOS - 1);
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

void passarLuzes(const Ajustes& de, Ajustes& para) {
    para.ligado = de.ligado; para.brilho = de.brilho; para.visual = de.visual; para.silencio = de.silencio; para.desenho = de.desenho; para.teclas = de.teclas;
    para.regras = de.regras; para.paletaDoModo = de.paletaDoModo; para.caps = de.caps; para.barraVolume = de.barraVolume;
}

std::vector<std::pair<std::wstring, std::wstring>> escreverLuzes(const Ajustes& a) {
    const auto juntar = [](auto&& lista) { std::wstring s; for (const auto& x : lista) s += (s.empty() ? L"" : L",") + std::to_wstring(x); return s; };
    std::vector<int> teclas;
    for (PorTecla p : a.teclas) campos(p, [&](int& x, int, int) { teclas.push_back(x); });
    return { { L"ligado", std::to_wstring(a.ligado) }, { L"brilho", std::to_wstring(a.brilho) }, { L"visual", escrever(a.visual) }, { L"caps", std::to_wstring(a.caps) },
             { L"volume", std::to_wstring(a.barraVolume) }, { L"desenho", juntar(a.desenho) }, { L"paletas", juntar(a.paletaDoModo) }, { L"teclas", juntar(teclas) },
             { L"silencio", juntar(std::array{ static_cast<int>(a.silencio.ligado), a.silencio.onde, a.silencio.espera }) }, { L"visualSilencio", escrever(a.silencio.visual) } };
}

void lerLuzes(const std::function<std::wstring(const std::wstring&)>& valor, Ajustes& a) {
    const Ajustes fabrica;
    const auto num = [&](const wchar_t* k, int padrao, int de, int ate) { const std::wstring v = valor(k); return v.empty() ? padrao : std::clamp(_wtoi(v.c_str()), de, ate); };
    a.ligado = num(L"ligado", fabrica.ligado, 0, 1);
    a.brilho = num(L"brilho", fabrica.brilho, 5, 100);
    a.visual = lerVisual(valor(L"visual"));
    a.caps = num(L"caps", fabrica.caps, 0, 1);
    a.barraVolume = num(L"volume", fabrica.barraVolume, 0, 1);
    const auto d = numeros(valor(L"desenho"));
    for (size_t i = 0; i < N_TECLAS; i++) a.desenho[i] = d.empty() ? hsv(TECLAS[i].x0 / 640, .85f, 1) : i < d.size() ? static_cast<uint32_t>(d[i]) & 0xFFFFFF : 0;
    const auto q = numeros(valor(L"paletas"));
    a.paletaDoModo = fabrica.paletaDoModo;
    for (size_t i = 0; i < std::min(q.size(), a.paletaDoModo.size()); i++) a.paletaDoModo[i] = std::clamp(q[i], 0, coresDoAlbum());
    const auto t = numeros(valor(L"teclas"));
    size_t k = 0;
    a.teclas = fabrica.teclas;
    if (t.size() == N_TECLAS * 5) for (PorTecla& p : a.teclas) campos(p, [&](int& x, int de, int ate) { x = std::clamp(t[k++], de, ate); });
    const auto s = numeros(valor(L"silencio"));
    a.silencio = fabrica.silencio;
    if (s.size() == 3) { a.silencio.ligado = s[0] != 0; a.silencio.onde = std::clamp<int>(s[1], SOM_DA_SAIDA, SOM_DO_PC); a.silencio.espera = std::clamp(s[2], 1, 600); }
    if (const std::wstring t2 = valor(L"visualSilencio"); !t2.empty()) a.silencio.visual = lerVisual(t2);
}

std::wstring escreverRegra(const Regra& r) { return r.programa + L"|" + escrever(r.visual); }
bool lerRegra(const std::wstring& texto, Ajustes& a) {
    const size_t b = texto.find(L'|');
    if (b == std::wstring::npos) return false;
    a.regras.push_back({ texto.substr(0, b), lerVisual(texto.substr(b + 1)) });
    return true;
}

Ajustes lerAjustes() {
    const std::wstring f = arquivoAoLado(L"luzes.ini");
    const auto texto = [&](const wchar_t* s, const std::wstring& k) {
        std::vector<wchar_t> b(4096);
        GetPrivateProfileStringW(s, k.c_str(), L"", b.data(), static_cast<DWORD>(b.size()), f.c_str());
        return std::wstring(b.data());
    };
    const auto num = [&](const wchar_t* k, int padrao, int de, int ate) {
        return std::clamp(static_cast<int>(GetPrivateProfileIntW(L"luzes", k, padrao, f.c_str())), de, ate);
    };
    Ajustes a;
    lerLuzes([&](const std::wstring& k) { return texto(L"luzes", k); }, a);
    if (texto(L"luzes", L"visual").empty()) {  // arquivo da primeira versão: aproveita o que já tinha sido escolhido
        a.visual.transicao = num(L"suavidade", a.visual.transicao, 0, 2);
        a.visual.vivacidade = num(L"vivacidade", a.visual.vivacidade, 0, 2);
        a.visual.realcar = num(L"realcar", a.visual.realcar, 0, 1);
    }
    for (int i = 0; i < 32 && lerRegra(texto(L"programas", std::to_wstring(i)), a); i++) {}
    a.modelo = num(L"modelo", a.modelo, NAO_PERGUNTADO, OUTRO_TECLADO);
    a.fluidez = num(L"fluidez", a.fluidez, 30, 60);
    a.apagarBloqueado = num(L"bloqueado", a.apagarBloqueado, 0, 1);
    a.dormir = num(L"dormir", a.dormir, 0, 240);
    a.noite = num(L"noite", a.noite, 0, 1);
    a.brilhoNoite = num(L"brilhoNoite", a.brilhoNoite, 0, 100);
    a.idioma = num(L"idioma", a.idioma, IDIOMA_AUTO, N_IDIOMAS - 1);
    a.viuAvisoJogos = num(L"avisoJogos", a.viuAvisoJogos, 0, 1);
    a.saidaSom = texto(L"luzes", L"saida");
    a.microfone = texto(L"luzes", L"microfone");
    a.perfil = num(L"perfil", 0, 0, 1000000);
    return a;
}

void salvarAjustes(const Ajustes& a) {
    std::wstring t = L"\xFEFF[luzes]\r\n";  // com esta marca no começo, o Windows lê o arquivo aceitando acentos
    const auto por = [&](const std::wstring& k, const std::wstring& v) { t += k + L"=" + v + L"\r\n"; };
    const auto num = [&](const wchar_t* k, int v) { por(k, std::to_wstring(v)); };
    num(L"perfil", a.perfil);
    for (const auto& [k, v] : escreverLuzes(a)) por(k, v);
    num(L"modelo", a.modelo); num(L"fluidez", a.fluidez); num(L"bloqueado", a.apagarBloqueado);
    num(L"dormir", a.dormir); num(L"noite", a.noite); num(L"brilhoNoite", a.brilhoNoite); num(L"idioma", a.idioma); num(L"avisoJogos", a.viuAvisoJogos);
    por(L"saida", a.saidaSom);
    por(L"microfone", a.microfone);
    t += L"[programas]\r\n";
    for (size_t i = 0; i < a.regras.size(); i++) por(std::to_wstring(i), escreverRegra(a.regras[i]));
    trocarArquivo(arquivoAoLado(L"luzes.ini"), std::string(reinterpret_cast<const char*>(t.data()), t.size() * sizeof(wchar_t)));
}
