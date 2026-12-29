#include "mapeador/gancho.h"
#include "entrada/digitacao.h"
#include <algorithm>
#include <chrono>
#include <cmath>

Gancho* Gancho::eu_ = nullptr;

namespace {
constexpr int ALT_DIREITO = 57, CTRL_FALSO = 0x21D;  // em alguns layouts, o Alt direito chega com um Ctrl inventado antes
double agora() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
int teclaDe(int codigo) {
    static const std::array<signed char, 0x200> t = [] {
        std::array<signed char, 0x200> v;
        v.fill(-1);
        for (size_t i = 0; i < N_TECLAS; i++) if (VARREDURAS[i] >= 0) v[VARREDURAS[i]] = static_cast<signed char>(i);
        return v;
    }();
    return codigo >= 0 && codigo < 0x200 ? t[codigo] : -1;
}
}

Gancho::Gancho(bool instalar, std::function<void(int)> luzes, AoMudarCamada camada, std::function<void(int, bool)> trocada, std::function<void(int, bool)> aoVivo)
    : executor(std::move(luzes)), instalar_(instalar), aoMudarCamada_(std::move(camada)), trocada_(std::move(trocada)), aoVivo_(std::move(aoVivo)), m_(std::make_shared<Mapeamento>()) {
    eu_ = this;
    pronto_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    thread_ = std::thread([this] { laco(); });
    WaitForSingleObject(pronto_, INFINITE);
}
Gancho::~Gancho() {
    executor.parar();
    PostThreadMessageW(id_, WM_QUIT, 0, 0);
    thread_.join();
    CloseHandle(pronto_);
    eu_ = nullptr;
}

void Gancho::mudar(const Mapeamento& m) {
    auto novo = std::make_shared<const Mapeamento>(m);
    executor.usar(novo);
    { std::scoped_lock t(trava_); m_ = std::move(novo); }
    PostThreadMessageW(id_, ATUALIZAR, 0, 0);
}
void Gancho::programa(const std::wstring& nome) {
    { std::scoped_lock t(trava_); if (nome == programa_) return; programa_ = nome; }
    PostThreadMessageW(id_, ATUALIZAR, 0, 0);
}
void Gancho::gravar(bool sim) {
    {
        std::scoped_lock t(trava_);
        if (sim == gravando_) return;
        if (sim) { gravados_.clear(); gravadasEmbaixo_.clear(); }
        else for (int c : gravadasEmbaixo_) gravados_.push_back({ acao::SOBE, c });  // o que ficou apertado no fim
        gravando_ = sim;
    }
    PostThreadMessageW(id_, ATUALIZAR, 0, 0);
}

void Gancho::laco() {
    MSG m;
    PeekMessageW(&m, nullptr, WM_USER, WM_USER, PM_NOREMOVE);  // cria a fila de mensagens desta thread
    id_ = GetCurrentThreadId();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    SetEvent(pronto_);
    for (bool vivo = true; vivo;) {
        const double p = quer_ ? std::min(mapa_.proximo(), renova_) : mapa_.proximo();
        const DWORD ms = p > 1e300 ? INFINITE : static_cast<DWORD>(std::clamp(std::ceil(p - agora()), 0., 1000.));
        MsgWaitForMultipleObjectsEx(0, nullptr, ms, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) { vivo = false; break; }
            if (m.message == ATUALIZAR) atualizar();
            else if (m.message == SOLTAR) { mapa_.soltarTudo(); executor.parar(); despachar(); for (auto& a : apertadas_) a = false; }
            else if (m.message == PERDER && gancho_) UnhookWindowsHookEx(gancho_);
        }
        mapa_.passar(agora());
        despachar();
        renovar(agora());
    }
    mapa_.soltarTudo();
    despachar();
    if (gancho_) UnhookWindowsHookEx(gancho_);
}

void Gancho::atualizar() {
    std::shared_ptr<const Mapeamento> m;
    size_t perfil = 0;
    {
        std::scoped_lock t(trava_);
        m = m_;
        for (size_t i = 1; i < m->perfis.size(); i++) if (!_wcsicmp(m->perfis[i].programa.c_str(), programa_.c_str())) perfil = i;
    }
    const bool outroDono = m->dono != mapa_.dono();
    mapa_.usar(m, perfil);
    if (gravando_) mapa_.soltarTudo();
    if (!m->ligado || outroDono) executor.parar();
    quer_ = instalar_ && (m->ligado || gravando_);
    instalar();
    camada_ = -1;  // as teclas acesas dependem do programa: refaz
    despachar();
}

void Gancho::instalar() {
    const HHOOK antigo = gancho_;
    if (!antigo) for (auto& a : apertadas_) a = false;  // estava desligado: não viu quem soltou
    gancho_ = quer_ ? SetWindowsHookExW(WH_KEYBOARD_LL, aoTeclar, GetModuleHandleW(nullptr), 0) : nullptr;
    if (antigo) UnhookWindowsHookEx(antigo);
    instalado_ = gancho_ != nullptr;
    refeito_ = agora();
    renova_ = refeito_ + RENOVA;
}

// Durante um jogo as trocas podiam parar por dois motivos, os dois sem aviso: o Windows solta o gancho se o PC engasgar,
// e um gancho posto depois (o do próprio jogo, por exemplo) fica na frente e pode segurar as teclas. Refazer resolve os dois.
void Gancho::renovar(double t) {
    if (!quer_ || t < renova_) return;
    // Espera soltarem as teclas, mas não para sempre: sem o gancho, o aviso de que soltaram também se perde.
    if (!mapa_.parado() && t - refeito_ < 3 * RENOVA) renova_ = t + 100;
    else instalar();
}

LRESULT CALLBACK Gancho::aoTeclar(int n, WPARAM w, LPARAM l) {
    if (n == HC_ACTION && eu_ && eu_->tratar(*reinterpret_cast<const KBDLLHOOKSTRUCT*>(l), w == WM_KEYDOWN || w == WM_SYSKEYDOWN)) return 1;
    return CallNextHookEx(nullptr, n, w, l);
}

bool Gancho::tratar(const KBDLLHOOKSTRUCT& e, bool desce) {
    int codigo = static_cast<int>(e.scanCode & 0xFF) | (e.flags & LLKHF_EXTENDED ? 0x100 : 0);
    if (codigo == 0x136) codigo = 0x36;  // o Shift direito vem marcado como estendido
    if (emTeste && e.dwExtraInfo == MARCA_ENVIO) { chegaram.push_back(desce ? codigo : -codigo); return true; }
    if (emTeste ? e.dwExtraInfo != TESTE : (e.flags & LLKHF_INJECTED) != 0) return false;  // só teclas de verdade
    if (emTeste) vistas++;

    const int k = teclaDe(codigo);
    const bool mudou = k >= 0 && e.scanCode != CTRL_FALSO && apertadas_[k].exchange(desce) != desce;
    if (gravando_) {
        std::scoped_lock t(trava_);
        const auto i = std::find(gravadasEmbaixo_.begin(), gravadasEmbaixo_.end(), codigo);
        if (e.scanCode == CTRL_FALSO || gravados_.size() >= 1900 || desce == (i != gravadasEmbaixo_.end())) return emTeste;
        const double a = agora();
        if (!gravados_.empty()) gravados_.push_back({ acao::ESPERA, static_cast<int>(std::clamp(a - ultimaGravada_, 1., 10000.)) });
        ultimaGravada_ = a;
        gravados_.push_back({ desce ? acao::DESCE : acao::SOBE, codigo });
        if (desce) gravadasEmbaixo_.push_back(codigo); else gravadasEmbaixo_.erase(i);
        return emTeste;
    }
    if (e.scanCode == CTRL_FALSO) return mapa_.troca(ALT_DIREITO);
    const bool engole = k >= 0 && mapa_.evento(k, desce, agora());
    if (engole && trocada_) trocada_(k, desce);
    despachar();
    if (mudou && camada_ && aoVivo_) aoVivo_(k, desce);  // depois: esta tecla pode ter ligado a combinação
    return engole || emTeste;  // em teste, nada segue para os outros programas
}

void Gancho::despachar() {
    if (!mapa_.saidas.empty()) {
        std::vector<Saida> saidas;
        saidas.swap(mapa_.saidas);  // antes de enviar: o envio passa por aqui de novo
        std::vector<INPUT> teclas;
        for (const Saida& s : saidas) {
            if (s.tipo == Saida::DESCE || s.tipo == Saida::SOBE) teclas.push_back(entradaDe(s.codigo, s.tipo == Saida::DESCE));
            else if (s.tipo == Saida::PANICO) {
                auto m = std::make_shared<Mapeamento>();
                { std::scoped_lock t(trava_); *m = *m_; m->ligado = false; m_ = m; }
                panico_ = true;
                PostThreadMessageW(id_, ATUALIZAR, 0, 0);
            }
            else executor.pedir(s.acao, s.tipo == Saida::COMECA);
        }
        if (!teclas.empty()) SendInput(static_cast<UINT>(teclas.size()), teclas.data(), sizeof(INPUT));
    }
    const int c = mapa_.camada();
    if (c != camada_ || mapa_.travada() != travada_) {
        camada_ = c;
        travada_ = mapa_.travada();
        CamadaAtiva a{ c, mapa_.perfil(), travada_ };
        if (c) for (size_t i = 0; i < N_TECLAS; i++) a.usadas[i] = mapa_.usada(c, static_cast<int>(i), a.acender);
        if (aoMudarCamada_) aoMudarCamada_(a);
    }
}
