#include "mapeador/conjuntos.h"
#include "nucleo/idioma.h"
#include <algorithm>
#include <map>
#include <sstream>

std::string escreverConjuntos(const Conjuntos& c) {
    std::ostringstream f;
    f << "perfis|" << (c.lista.empty() ? 0 : c.lista[c.atual].id) << '|' << c.proximo << '\n';
    for (const Conjunto& x : c.lista) {
        f << "conjunto|" << x.id << '|' << proteger(x.nome) << '|' << x.cor << '|' << x.simbolo << '\n';
        for (const auto& [k, v] : escreverLuzes(x.luzes)) f << "luz|" << proteger(k) << '|' << proteger(v) << '\n';
        for (const Regra& r : x.luzes.regras) f << "regra|" << proteger(escreverRegra(r)) << '\n';
        f << escreverMapa(x.teclas);
    }
    return f.str();
}

Conjuntos lerConjuntos(const std::string& texto) {
    Conjuntos c;
    int emUso = 0;
    std::map<std::wstring, std::wstring> luzes;
    std::string teclas;
    const auto fechar = [&] {  // terminou a parte de um perfil
        if (!c.lista.empty()) {
            Conjunto& x = c.lista.back();
            lerLuzes([&](const std::wstring& k) { const auto i = luzes.find(k); return i == luzes.end() ? std::wstring{} : i->second; }, x.luzes);
            x.teclas = lerMapa(teclas);
            x.luzes.perfil = x.teclas.dono = x.id;
        }
        luzes.clear();
        teclas.clear();
    };
    std::istringstream f(texto);
    for (std::string l; std::getline(f, l);) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        const std::vector<std::string> p = partir(l, '|');
        const auto n = [&](size_t i) { return i < p.size() ? std::atoi(p[i].c_str()) : 0; };
        const auto t = [&](size_t i) { return i < p.size() ? abrirTexto(p[i]) : std::wstring{}; };
        if (p.empty()) continue;
        if (p[0] == "perfis") { emUso = n(1); c.proximo = n(2); }
        else if (p[0] == "conjunto") {
            if (static_cast<int>(c.lista.size()) >= MAX_CONJUNTOS) break;
            fechar();
            Conjunto x;
            x.id = std::max(1, n(1));
            x.nome = t(2).substr(0, MAX_NOME);
            x.cor = std::clamp(n(3), 0, static_cast<int>(std::size(CORES_CONJUNTO)) - 1);
            x.simbolo = std::clamp(n(4), 0, static_cast<int>(std::size(SIMBOLOS_CONJUNTO)) - 1);
            c.lista.push_back(std::move(x));
        }
        else if (c.lista.empty()) continue;
        else if (p[0] == "luz") luzes[t(1)] = t(2);
        else if (p[0] == "regra") lerRegra(t(1), c.lista.back().luzes);
        else teclas += l + '\n';
    }
    fechar();
    for (size_t i = 0; i < c.lista.size(); i++) {
        if (c.lista[i].id == emUso) c.atual = static_cast<int>(i);
        c.proximo = std::max(c.proximo, c.lista[i].id + 1);
    }
    return c;
}

Conjuntos abrirConjuntos(Ajustes& a, Mapeamento& m) {
    Conjuntos c = lerConjuntos(lerArquivo(arquivoAoLado(L"perfis.txt")));
    if (c.lista.empty()) {  // primeira vez: o que já estava em uso vira o primeiro perfil
        c.lista.emplace_back();
        c.lista[0].nome = tr(L"Principal");
        a.perfil = m.dono = 0;
    }
    const Conjunto& x = c.lista[c.atual];
    if (a.perfil && a.perfil != x.id) passarLuzes(x.luzes, a);
    if (m.dono && m.dono != x.id) passarTeclas(x.teclas, m);
    a.perfil = m.dono = x.id;
    return c;
}
bool guardarConjuntos(const Conjuntos& c) { return trocarArquivo(arquivoAoLado(L"perfis.txt"), escreverConjuntos(c)); }

namespace {
std::map<int, std::wstring> nomes;
std::wstring paraMostrar(const std::wstring& n) { return n.find_first_not_of(L' ') == std::wstring::npos ? tr(L"Sem nome") : cru(n); }
}
void lembrarNomes(const Conjuntos& c) {
    nomes.clear();
    for (const Conjunto& x : c.lista) nomes[x.id] = x.nome;
}
std::wstring nomeConjunto(int id) { const auto i = nomes.find(id); return i == nomes.end() ? tr(L"Perfil apagado") : paraMostrar(i->second); }
std::wstring nomeConjunto(const Conjunto& c) { return paraMostrar(c.nome); }
