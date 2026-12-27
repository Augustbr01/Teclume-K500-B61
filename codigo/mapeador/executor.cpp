#include "mapeador/executor.h"
#include "saida/sons.h"
#include <shellapi.h>
#include <chrono>
#include <set>

INPUT entradaDe(int codigo, bool desce) {
    INPUT i{};
    i.type = INPUT_KEYBOARD;
    i.ki.dwExtraInfo = MARCA_ENVIO;
    i.ki.dwFlags = desce ? 0 : KEYEVENTF_KEYUP;
    if (codigo & SO_WINDOWS) i.ki.wVk = static_cast<WORD>(codigo & 0xFF);
    else {  // pela posição física: é assim que os jogos leem
        i.ki.wScan = static_cast<WORD>(codigo & 0xFF);
        i.ki.dwFlags |= KEYEVENTF_SCANCODE | (codigo & 0x100 ? KEYEVENTF_EXTENDEDKEY : 0);
    }
    return i;
}

namespace {
void enviarTecla(int codigo, bool desce) { INPUT i = entradaDe(codigo, desce); SendInput(1, &i, sizeof i); }

void mouse(int botao, bool desce) {
    INPUT i{};
    i.type = INPUT_MOUSE;
    i.mi.dwExtraInfo = MARCA_ENVIO;
    switch (botao) {
    case acao::ESQUERDO: i.mi.dwFlags = desce ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP; break;
    case acao::DIREITO: i.mi.dwFlags = desce ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP; break;
    case acao::MEIO: i.mi.dwFlags = desce ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP; break;
    case acao::VOLTAR: case acao::AVANCAR:
        i.mi.dwFlags = desce ? MOUSEEVENTF_XDOWN : MOUSEEVENTF_XUP;
        i.mi.mouseData = botao == acao::VOLTAR ? XBUTTON1 : XBUTTON2;
        break;
    default:
        if (!desce) return;
        i.mi.dwFlags = MOUSEEVENTF_WHEEL;
        i.mi.mouseData = static_cast<DWORD>(botao == acao::RODA_CIMA ? WHEEL_DELTA : -WHEEL_DELTA);
    }
    SendInput(1, &i, sizeof i);
}

void escrever(std::wstring s) {
    wchar_t data[80]{}, hora[80]{};  // no formato do Windows de quem usa: 27/12/2026 aqui, 12/27/2026 em outros
    GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_SHORTDATE, nullptr, nullptr, data, 80, nullptr);
    GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, nullptr, nullptr, hora, 80);
    for (const auto& [de, para] : { std::pair<std::wstring, std::wstring>{ L"{data}", data }, { L"{date}", data }, { L"{fecha}", data }, { L"{hora}", hora }, { L"{time}", hora } })
        for (size_t p; (p = s.find(de)) != std::wstring::npos;) s.replace(p, de.size(), para);
    int n = 0;
    for (wchar_t c : s) {
        if (c == L'\n') { enviarTecla(0x1C, true); enviarTecla(0x1C, false); }
        else {
            INPUT i[2]{};
            for (int k = 0; k < 2; k++) {
                i[k].type = INPUT_KEYBOARD;
                i[k].ki.wScan = c;
                i[k].ki.dwFlags = KEYEVENTF_UNICODE | (k ? KEYEVENTF_KEYUP : 0);
                i[k].ki.dwExtraInfo = MARCA_ENVIO;
            }
            SendInput(2, i, sizeof(INPUT));
        }
        if (++n % 8 == 0) Sleep(4);  // alguns programas perdem letras se vier tudo de uma vez
    }
}
}

Executor::Executor(std::function<void(int)> luzes) : luzes_(std::move(luzes)) {
    pedidos_ = std::thread([this] { lacoPedidos(); });
    macros_ = std::thread([this] { lacoMacros(); });
}
Executor::~Executor() {
    { std::scoped_lock t(trava_); sair_ = pararMacro_ = true; }
    aviso_.notify_all();
    avisoMacro_.notify_all();
    pedidos_.join();
    macros_.join();
}

void Executor::pedir(const Acao& a, bool comeca) {
    {
        std::scoped_lock t(trava_);
        if (a.tipo != acao::MACRO) { if (fila_.size() < 200) fila_.push_back({ a, comeca }); }
        else if (!comeca) { if (atual_ == a.codigo || (temProxima_ && proxima_.id == a.codigo)) soltou_ = true; }
        else if (m_) for (const Macro& x : m_->macros) if (x.id == a.codigo) {
            pararMacro_ = true;
            if (atual_ == x.id && x.modo == acao::LIGA_DESLIGA) break;  // segunda vez: só para
            proxima_ = x; esperaProxima_ = 0; temProxima_ = true; soltou_ = false;
            break;
        }
    }
    (a.tipo == acao::MACRO ? avisoMacro_ : aviso_).notify_all();
}
void Executor::tocar(const Macro& m, int espera) {
    { std::scoped_lock t(trava_); proxima_ = m; esperaProxima_ = espera; temProxima_ = pararMacro_ = true; soltou_ = false; if (m.modo != acao::VEZES) proxima_.modo = acao::UMA_VEZ; }
    avisoMacro_.notify_all();
}
void Executor::parar() {
    { std::scoped_lock t(trava_); pararMacro_ = true; temProxima_ = false; repete_ = {}; std::erase_if(fila_, [](const Pedido& p) { return p.comeca; }); }  // os "soltar" ficam
    avisoMacro_.notify_all();
}

void Executor::lacoPedidos() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    std::unique_lock t(trava_);
    int cada = 0;  // ms até repetir
    while (!sair_) {
        const auto pronto = [&] { return sair_ || !fila_.empty(); };
        if (repete_.tipo) aviso_.wait_for(t, std::chrono::milliseconds(cada), pronto);
        else aviso_.wait(t, pronto);
        if (sair_) break;
        if (fila_.empty()) {
            if (!repete_.tipo) continue;
            const Pedido r{ repete_, true };
            cada = r.acao.tipo == acao::MOUSE ? 70 : 90;
            t.unlock();
            executar(r);
            t.lock();
            continue;
        }
        const Pedido p = fila_.front();
        fila_.pop_front();
        if ((p.acao.tipo == acao::MOUSE && p.acao.codigo >= acao::RODA_CIMA) || (p.acao.tipo == acao::SOM && p.acao.codigo <= acao::PROG_MENOS)) {
            repete_ = p.comeca ? p.acao : Acao{};
            cada = p.acao.tipo == acao::MOUSE ? 70 : 380;  // no volume, um toque é um passo só
        }
        t.unlock();
        executar(p);
        t.lock();
    }
    while (!fila_.empty()) {  // fechando: nenhum botão do mouse fica preso
        const Pedido p = fila_.front();
        fila_.pop_front();
        if (p.comeca) continue;
        if (p.acao.tipo == acao::MOUSE) mouse(p.acao.codigo, false);
        else if (p.acao.tipo == acao::SOM) { t.unlock(); som(p.acao, false); t.lock(); }  // e o microfone não fica aberto
    }
    CoUninitialize();
}

void Executor::executar(const Pedido& p) {
    const Acao& a = p.acao;
    if (a.tipo == acao::MOUSE) mouse(a.codigo, p.comeca);
    else if (a.tipo == acao::SOM) som(a, p.comeca);
    else if (!p.comeca) return;
    else if (a.tipo == acao::TEXTO) escrever(a.texto);
    else if (a.tipo == acao::ABRIR && !a.texto.empty()) ShellExecuteW(nullptr, nullptr, paraAbrir(a.texto).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    else if (a.tipo == acao::LUZES && luzes_) luzes_(a.codigo);
    else if (a.tipo == acao::PERFIL && luzes_) luzes_(acao::PEDE_PERFIL + a.codigo);
}

void Executor::som(const Acao& a, bool comeca) {
    std::wstring mic;
    std::function<void(float)> avisar;
    { std::scoped_lock t(trava_); mic = microfone_; avisar = volume_; }
    if (a.codigo == acao::MIC_FALAR) { mudarMicrofone(mic, !comeca); return; }  // fica mudo; abre só enquanto segura
    if (!comeca) return;
    if (a.codigo == acao::MIC_ALTERNA) { mudarMicrofone(mic, -1); return; }
    const float v = a.codigo == acao::PROG_MUDO ? alternarMudo(a.texto) : mudarVolume(a.texto, a.codigo == acao::PROG_MAIS ? .05f : -.05f);
    if (v >= 0 && avisar) avisar(v);
}

void Executor::lacoMacros() {
    std::unique_lock t(trava_);
    while (true) {
        avisoMacro_.wait(t, [&] { return sair_ || temProxima_; });
        if (sair_) return;
        const Macro m = proxima_;
        const int espera = esperaProxima_;
        temProxima_ = pararMacro_ = false;
        atual_ = m.id;
        tocando_ = true;
        t.unlock();
        rodar(m, espera);
        t.lock();
        atual_ = 0;
        tocando_ = false;
    }
}

// Falso quando é para interromper.
bool Executor::esperar(int ms, bool soltarPara) {
    std::unique_lock t(trava_);
    return !avisoMacro_.wait_for(t, std::chrono::milliseconds(ms), [&] { return sair_ || pararMacro_ || (soltarPara && soltou_); });
}

void Executor::rodar(const Macro& m, int espera) {
    const bool segurando = m.modo == acao::SEGURANDO;
    std::set<int> embaixo;
    bool segue = !espera || esperar(espera, false);
    for (int volta = 0; segue; volta++) {
        if ((m.modo == acao::UMA_VEZ && volta) || (m.modo == acao::VEZES && volta >= m.vezes)) break;
        for (const Passo& p : m.passos) {
            if (p.tipo == acao::ESPERA) { if (!m.rapida && !esperar(p.valor, segurando)) { segue = false; break; } continue; }
            if (p.tipo == acao::CLIQUE) { mouse(p.valor, true); segue = esperar(12, segurando); mouse(p.valor, false); }
            else {
                enviarTecla(p.valor, p.tipo == acao::DESCE);
                if (p.tipo == acao::DESCE) embaixo.insert(p.valor); else embaixo.erase(p.valor);
            }
            if (segue && m.rapida) segue = esperar(12, segurando);
            if (!segue) break;
        }
        if (segue) segue = esperar(15, segurando);  // nunca gira sem pausa, mesmo com a macro vazia
    }
    for (int c : embaixo) enviarTecla(c, false);  // interrompida ou não, nada fica preso
}
