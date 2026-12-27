#include "mapeador/acoes.h"
#include "nucleo/idioma.h"
#include <windows.h>
#include <algorithm>
#include <fstream>
#include <sstream>

const std::array<const wchar_t*, 5> GRUPOS_ALVO = { L"Navegação", L"F1 a F24", L"Mídia", L"Letras", L"Outras" };

const std::vector<Alvo>& alvos() {
    static const std::vector<Alvo> lista = [] {
        std::vector<Alvo> a = {
            { 0x148, L"↑", 0 }, { 0x150, L"↓", 0 }, { 0x14B, L"←", 0 }, { 0x14D, L"→", 0 }, { 0x147, L"Home", 0 }, { 0x14F, L"End", 0 },
            { 0x149, L"PgUp", 0 }, { 0x151, L"PgDn", 0 }, { 0x152, L"Insert", 0 }, { 0x153, L"Delete", 0 }, { SO_WINDOWS | VK_SNAPSHOT, L"PrtSc", 0 },
            { SO_WINDOWS | VK_MEDIA_PLAY_PAUSE, L"Tocar", 2 }, { SO_WINDOWS | VK_MEDIA_NEXT_TRACK, L"Próxima", 2 }, { SO_WINDOWS | VK_MEDIA_PREV_TRACK, L"Anterior", 2 },
            { SO_WINDOWS | VK_MEDIA_STOP, L"Parar", 2 }, { SO_WINDOWS | VK_VOLUME_UP, L"Vol +", 2 }, { SO_WINDOWS | VK_VOLUME_DOWN, L"Vol −", 2 }, { SO_WINDOWS | VK_VOLUME_MUTE, L"Mudo", 2 },
            { SO_WINDOWS | VK_BROWSER_BACK, L"Voltar", 2 }, { SO_WINDOWS | VK_BROWSER_FORWARD, L"Avançar", 2 }, { SO_WINDOWS | VK_BROWSER_REFRESH, L"Atualizar", 2 },
            { SO_WINDOWS | VK_LAUNCH_APP2, L"Calculadora", 2 }, { SO_WINDOWS | VK_LAUNCH_MAIL, L"E-mail", 2 },
            { 0x01, L"Esc", 4 }, { 0x0F, L"Tab", 4 }, { 0x3A, L"Caps", 4 }, { 0x1C, L"Enter", 4 }, { 0x39, L"Espaço", 4 }, { 0x0E, L"Backspace", 4 },
            { 0x2A, L"Shift", 4 }, { 0x1D, L"Ctrl", 4 }, { 0x38, L"Alt", 4 }, { 0x15B, L"Win", 4 }, { 0x36, L"Shift dir.", 4 }, { 0x11D, L"Ctrl dir.", 4 },
            { 0x138, L"Alt dir.", 4 }, { 0x15D, L"Menu", 4 }, { 0x29, L"`", 4 }, { 0x0C, L"-", 4 }, { 0x0D, L"=", 4 }, { 0x1A, L"[", 4 }, { 0x1B, L"]", 4 },
            { 0x2B, L"\\", 4 }, { 0x27, L";", 4 }, { 0x28, L"'", 4 }, { 0x33, L",", 4 }, { 0x34, L".", 4 }, { 0x35, L"/", 4 },
        };
        static std::vector<std::wstring> nomes;  // guardados aqui para os ponteiros continuarem valendo
        nomes.reserve(64);
        const auto por = [&](int codigo, std::wstring nome, int grupo) { nomes.push_back(std::move(nome)); a.push_back({ codigo, nomes.back().c_str(), grupo }); };
        for (int i = 1; i <= 24; i++) por(i <= 10 ? 0x3A + i : i <= 12 ? 0x57 + i - 11 : SO_WINDOWS | (VK_F1 + i - 1), L"F" + std::to_wstring(i), 1);
        constexpr int LETRAS[] = { 0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32, 0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C };
        for (int i = 0; i < 26; i++) por(LETRAS[i], std::wstring(1, static_cast<wchar_t>(L'A' + i)), 3);
        for (int i = 1; i <= 10; i++) por(1 + i, std::to_wstring(i % 10), 3);
        return a;
    }();
    return lista;
}

std::wstring nomeAlvo(int codigo) {
    for (const Alvo& a : alvos()) if (a.codigo == codigo) return tr(a.nome);
    return trf(L"Tecla {}", std::to_wstring(codigo));
}

std::wstring rotulo(const Acao& a, const Mapeamento& m) {
    constexpr const wchar_t* BOTOES[] = { L"Clique", L"Clique dir.", L"Clique meio", L"Voltar", L"Avançar", L"Rolar ↑", L"Rolar ↓" };
    constexpr const wchar_t* LUZES_[] = { L"Luz", L"Efeito +", L"Cores +", L"Brilho +", L"Brilho −", L"Surpresa", L"Foco" };
    switch (a.tipo) {
    case acao::NADA: return L"—";
    case acao::TECLA: {
        std::wstring s;
        if (a.mods & acao::CTRL) s += L"Ctrl+";
        if (a.mods & acao::SHIFT) s += L"Shift+";
        if (a.mods & acao::ALT) s += L"Alt+";
        if (a.mods & acao::WIN) s += L"Win+";
        return s + nomeAlvo(a.codigo);
    }
    case acao::TEXTO: return tr(L"Texto");
    case acao::ABRIR: return tr(L"Abrir");
    case acao::MACRO: for (const Macro& x : m.macros) if (x.id == a.codigo) return cru(x.nome); return L"Macro";
    case acao::MOUSE: return tr(BOTOES[std::clamp(a.codigo, 0, acao::N_BOTOES - 1)]);
    case acao::LUZES: return tr(LUZES_[std::clamp(a.codigo, 0, acao::N_LUZES - 1)]);
    case acao::SOM: return tr(a.codigo == acao::PROG_MAIS ? L"Vol +" : a.codigo == acao::PROG_MENOS ? L"Vol −" : a.codigo == acao::PROG_MUDO ? L"Mudo" : L"Mic");
    case acao::CAMADA: return a.codigo ? L"Camada " + std::to_wstring(a.codigo) : L"Camada ?";
    case acao::TRAVA: return L"Trava " + std::to_wstring(a.codigo);
    }
    return L"";
}

// Arquivo: uma linha por coisa, em texto simples. Nos textos, "\" protege barra, traço vertical e quebra de linha.
namespace {
std::string proteger(const std::wstring& w) {
    std::string u(w.empty() ? 0 : WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr), 0), s;
    if (!u.empty()) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), u.data(), static_cast<int>(u.size()), nullptr, nullptr);
    for (char c : u) { if (c == '\\') s += "\\\\"; else if (c == '|') s += "\\p"; else if (c == '\n') s += "\\n"; else if (c != '\r') s += c; }
    return s;
}
std::wstring abrirTexto(const std::string& p) {
    std::string u;
    for (size_t i = 0; i < p.size(); i++) {
        if (p[i] != '\\' || i + 1 == p.size()) { u += p[i]; continue; }
        const char c = p[++i];
        u += c == 'p' ? '|' : c == 'n' ? '\n' : c;
    }
    std::wstring w(u.empty() ? 0 : MultiByteToWideChar(CP_UTF8, 0, u.data(), static_cast<int>(u.size()), nullptr, 0), 0);
    if (!w.empty()) MultiByteToWideChar(CP_UTF8, 0, u.data(), static_cast<int>(u.size()), w.data(), static_cast<int>(w.size()));
    return w;
}
std::vector<std::string> partir(const std::string& s, char sep) {
    std::vector<std::string> v;
    std::stringstream f(s);
    for (std::string x; std::getline(f, x, sep);) v.push_back(x);
    return v;
}
std::wstring arquivoMapa() {
    wchar_t p[MAX_PATH];
    const std::wstring s(p, GetModuleFileNameW(nullptr, p, MAX_PATH));
    return s.substr(0, s.find_last_of(L'\\') + 1) + L"teclas.txt";
}
}

std::string escreverMapa(const Mapeamento& m) {
    std::ostringstream f;
    f << "geral|" << m.ligado << '|' << m.acender << '|' << m.prazo << '|' << m.cola << '|' << m.colaLugar << '|' << m.colaTamanho << '\n';
    for (const Macro& x : m.macros) {
        f << "macro|" << x.id << '|' << proteger(x.nome) << '|' << x.modo << '|' << x.vezes << '|' << x.rapida << '|';
        for (size_t i = 0; i < x.passos.size(); i++) f << (i ? "," : "") << x.passos[i].tipo << ':' << x.passos[i].valor;
        f << '\n';
    }
    for (const Perfil& p : m.perfis) {
        f << "perfil|" << proteger(p.programa) << '|' << p.pausado << '\n';
        for (int c = 0; c < N_CAMADAS; c++)
            for (size_t k = 0; k < N_TECLAS; k++)
                for (int g = 0; g < acao::N_GESTOS; g++) {
                    const Acao& a = p.camadas[c][k][g];
                    if (a.tipo) f << "tecla|" << c << '|' << k << '|' << g << '|' << a.tipo << '|' << a.codigo << '|' << a.mods << '|' << a.turbo << '|' << proteger(a.texto) << '\n';
                }
    }
    return f.str();
}

Mapeamento lerMapa(const std::string& texto) {
    Mapeamento m;
    m.perfis.clear();
    std::istringstream f(texto);
    for (std::string l; std::getline(f, l);) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        std::vector<std::string> c = partir(l, '|');
        const auto n = [&](size_t i) { return i < c.size() ? std::atoi(c[i].c_str()) : 0; };
        const auto t = [&](size_t i) { return i < c.size() ? abrirTexto(c[i]) : std::wstring{}; };
        if (c.empty()) continue;
        if (c[0] == "geral") { m.ligado = n(1); m.acender = n(2); m.prazo = std::clamp(n(3), 100, 500); if (c.size() > 6) { m.cola = n(4); m.colaLugar = std::clamp(n(5), 0, 2); m.colaTamanho = std::clamp(n(6), 0, 2); } }
        else if (c[0] == "macro" && m.macros.size() < 40) {
            Macro x{ n(1), t(2), {}, std::clamp(n(3), 0, 3), std::clamp(n(4), 1, 999), n(5) != 0 };
            if (c.size() > 6) for (const std::string& p : partir(c[6], ',')) {
                const size_t d = p.find(':');
                if (d != std::string::npos && x.passos.size() < 2000) x.passos.push_back({ std::clamp(std::atoi(p.c_str()), 0, 3), std::clamp(std::atoi(p.c_str() + d + 1), 0, 60000) });
            }
            m.macros.push_back(x);
        }
        else if (c[0] == "perfil") { m.perfis.emplace_back(); m.perfis.back().programa = t(1); m.perfis.back().pausado = n(2); }
        else if (c[0] == "tecla" && !m.perfis.empty() && n(1) >= 0 && n(1) < N_CAMADAS && n(2) >= 0 && n(2) < static_cast<int>(N_TECLAS) && n(3) >= 0 && n(3) < acao::N_GESTOS) {
            Acao a{ std::clamp(n(4), 0, acao::N_TIPOS - 1), n(5), n(6) & 15, n(7) != 0, t(8) };
            if ((a.tipo == acao::CAMADA || a.tipo == acao::TRAVA) && (a.codigo < 1 || a.codigo >= N_CAMADAS)) continue;
            if (a.tipo == acao::SOM && (a.codigo < 0 || a.codigo >= acao::N_SONS)) continue;
            m.perfis.back().camadas[n(1)][n(2)][n(3)] = a;
        }
    }
    if (m.perfis.empty() || !m.perfis[0].programa.empty()) m.perfis.insert(m.perfis.begin(), Perfil{});
    for (Perfil& p : m.perfis) consertarChamadas(p);
    return m;
}

std::vector<Chamada> chamadas(const Perfil& p, int camada) {
    std::vector<Chamada> v;
    for (int c = 0; c < N_CAMADAS; c++) {
        if (c == camada) continue;
        for (int k = 0; k < static_cast<int>(N_TECLAS); k++)
            for (int g = 0; g < acao::N_GESTOS; g++) {
                const Acao& a = p.camadas[c][k][g];
                if ((a.tipo == acao::CAMADA || a.tipo == acao::TRAVA) && a.codigo == camada) v.push_back({ c, k, g, a.tipo == acao::TRAVA });
            }
    }
    return v;
}
static void esquecerChamadas(Perfil& p, int camada) {
    for (const Chamada& c : chamadas(p, camada)) p.camadas[c.camada][c.tecla][c.gesto] = {};
}
void escolherChamada(Perfil& p, int camada, int tecla, bool trava) {
    esquecerChamadas(p, camada);
    if (trava) p.camadas[0][tecla][acao::TOCAR] = { acao::TRAVA, camada };
    else p.camadas[0][tecla][acao::SEGURAR] = { acao::CAMADA, camada };  // o toque rápido continua com a função dele
    p.camadas[camada][tecla] = {};
}
void apagarCombinacao(Perfil& p, int camada) {
    esquecerChamadas(p, camada);
    p.camadas[camada] = {};
}
void consertarChamadas(Perfil& p) {
    for (int c = 1; c < N_CAMADAS; c++)
        for (int k = 0; k < static_cast<int>(N_TECLAS); k++)
            for (Acao& a : p.camadas[c][k]) {
                if (a.tipo != acao::CAMADA || a.codigo != c) continue;
                a = {};
                if (!configurada(p.camadas[0][k]) && chamadas(p, c).empty()) escolherChamada(p, c, k);
            }
}

std::wstring paraAbrir(std::wstring t) {
    while (!t.empty() && (iswspace(t.back()) || t.back() == L'"')) t.pop_back();
    while (!t.empty() && (iswspace(t.front()) || t.front() == L'"')) t.erase(t.begin());
    if (t.find_first_of(L":\\ ") != std::wstring::npos) return t;
    const size_t barra = t.find(L'/'), ponto = t.substr(0, barra).find_last_of(L'.');
    if (barra == 0 || ponto == std::wstring::npos || ponto == 0) return t;
    std::wstring fim = t.substr(ponto + 1, barra == std::wstring::npos ? barra : barra - ponto - 1);
    for (wchar_t& c : fim) c = static_cast<wchar_t>(towlower(c));
    if (fim.size() < 2 || !std::all_of(fim.begin(), fim.end(), [](wchar_t c) { return c >= L'a' && c <= L'z'; })) return t;
    static const std::wstring ARQUIVOS = L" exe lnk bat cmd url msi txt pdf png jpg jpeg gif mp3 mp4 wav doc docx xls xlsx ppt pptx zip rar ini htm html vbs reg cpl msc ";
    if (barra == std::wstring::npos && t.rfind(L"www.", 0) != 0 && ARQUIVOS.find(L" " + fim + L" ") != std::wstring::npos) return t;
    return L"https://" + t;
}

Mapeamento abrirMapa() {
    std::ifstream f(arquivoMapa(), std::ios::binary);
    std::stringstream s;
    if (f) s << f.rdbuf();
    return lerMapa(s.str());
}
void guardarMapa(const Mapeamento& m) {  // escreve ao lado e só depois troca: uma queda de luz não perde as teclas
    const std::wstring f = arquivoMapa(), novo = f + L".novo";
    {
        std::ofstream s(novo, std::ios::binary | std::ios::trunc);
        s << escreverMapa(m);
        if (!s.flush()) return;
    }
    MoveFileExW(novo.c_str(), f.c_str(), MOVEFILE_REPLACE_EXISTING);
}

namespace {
constexpr int CAPS_ = 28;
Acao tecla(int codigo) { return { acao::TECLA, codigo }; }
Acao win(int vk) { return tecla(SO_WINDOWS | vk); }
Acao luz(int qual) { return { acao::LUZES, qual }; }
constexpr int CIMA = 0x148, BAIXO = 0x150, ESQ = 0x14B, DIR = 0x14D;
}

const std::vector<Pronta>& prontas() {
    static const std::vector<Pronta> p = {
        { L"Setas no I J K L", L"Segure Caps Lock e use I J K L. O W A S D continua livre, até ao mesmo tempo.", true,
          { { 1, 22, tecla(CIMA) }, { 1, 35, tecla(ESQ) }, { 1, 36, tecla(BAIXO) }, { 1, 37, tecla(DIR) } } },
        { L"Setas à direita", L"Shift, Alt, Menu e Ctrl da direita viram ↑ ← ↓ →, sem segurar nada.", false,
          { { 0, 52, tecla(CIMA) }, { 0, 57, tecla(ESQ) }, { 0, 59, tecla(BAIXO) }, { 0, 60, tecla(DIR) } } },
        { L"Setas travadas", L"Caps + Espaço liga e desliga as setas no I J K L, sem precisar segurar.", true,
          { { 1, 56, { acao::TRAVA, 2 } }, { 2, 22, tecla(CIMA) }, { 2, 35, tecla(ESQ) }, { 2, 36, tecla(BAIXO) }, { 2, 37, tecla(DIR) } } },
        { L"Setas no W A S D", L"Segure Caps Lock e use W A S D. Soltou, voltam as letras.", true,
          { { 1, 16, tecla(CIMA) }, { 1, 29, tecla(ESQ) }, { 1, 30, tecla(BAIXO) }, { 1, 31, tecla(DIR) } } },
        { L"F1 a F12", L"Caps com a fileira de números, de 1 até =.", true,
          { { 1, 1, tecla(0x3B) }, { 1, 2, tecla(0x3C) }, { 1, 3, tecla(0x3D) }, { 1, 4, tecla(0x3E) }, { 1, 5, tecla(0x3F) }, { 1, 6, tecla(0x40) },
            { 1, 7, tecla(0x41) }, { 1, 8, tecla(0x42) }, { 1, 9, tecla(0x43) }, { 1, 10, tecla(0x44) }, { 1, 11, tecla(0x57) }, { 1, 12, tecla(0x58) } } },
        { L"Edição", L"Caps com Backspace apaga à frente, U e O são Home e End, Y e H são PgUp e PgDn, P é PrtSc.", true,
          { { 1, 13, tecla(0x153) }, { 1, 21, tecla(0x147) }, { 1, 23, tecla(0x14F) }, { 1, 20, tecla(0x149) }, { 1, 34, tecla(0x151) }, { 1, 24, win(VK_SNAPSHOT) } } },
        { L"Música e volume", L"Caps com Z X C: anterior, tocar, próxima. V, B e N: volume menos, mais e mudo.", true,
          { { 1, 42, win(VK_MEDIA_PREV_TRACK) }, { 1, 43, win(VK_MEDIA_PLAY_PAUSE) }, { 1, 44, win(VK_MEDIA_NEXT_TRACK) },
            { 1, 45, win(VK_VOLUME_DOWN) }, { 1, 46, win(VK_VOLUME_UP) }, { 1, 47, win(VK_VOLUME_MUTE) } } },
        { L"Luzes", L"Caps com M troca o efeito, vírgula e ponto mudam o brilho e / surpreende.", true,
          { { 1, 48, luz(acao::PROXIMO_MODO) }, { 1, 49, luz(acao::MENOS_BRILHO) }, { 1, 50, luz(acao::MAIS_BRILHO) }, { 1, 51, luz(acao::SURPRESA) } } },
    };
    return p;
}
bool emUso(const Pronta& p, const Perfil& f) {
    return std::all_of(p.itens.begin(), p.itens.end(), [&](const Pronta::Item& i) { return f.camadas[i.camada][i.tecla][acao::TOCAR] == i.acao; })
        && (!p.usaCaps || f.camadas[0][CAPS_][acao::SEGURAR] == Acao{ acao::CAMADA, 1 });
}
void aplicarPronta(const Pronta& p, Perfil& f) {
    for (const Pronta::Item& i : p.itens) { f.camadas[i.camada][i.tecla] = {}; f.camadas[i.camada][i.tecla][acao::TOCAR] = i.acao; }
    if (p.usaCaps) { f.camadas[0][CAPS_] = {}; f.camadas[0][CAPS_][acao::SEGURAR] = { acao::CAMADA, 1 }; }  // um toque continua sendo Caps Lock
}
void tirarPronta(const Pronta& p, Perfil& f) {
    for (const Pronta::Item& i : p.itens) f.camadas[i.camada][i.tecla] = {};
    if (p.usaCaps && std::none_of(f.camadas[1].begin(), f.camadas[1].end(), configurada)) f.camadas[0][CAPS_] = {};
}
