#include "mapeador/mapa.h"
#include "entrada/digitacao.h"
#include <algorithm>

namespace {
constexpr double TOQUE = 25, TURBO = 55;         // ms
constexpr int MODS[4][2] = { { acao::CTRL, 0x1D }, { acao::SHIFT, 0x2A }, { acao::ALT, 0x38 }, { acao::WIN, 0x15B } };
const Gestos NENHUM{};
}

void Mapa::usar(std::shared_ptr<const Mapeamento> m, size_t perfil) {
    if (m && m->dono != dono()) soltarTudo(false);  // outro perfil: solta o que o anterior apertava
    m_ = std::move(m);
    perfil_ = perfil;
    if (!m_ || !m_->ligado) soltarTudo();
}

const Gestos& Mapa::gestos(int k) const {
    if (!m_ || !m_->ligado || perfil_ >= m_->perfis.size() || m_->perfis[perfil_].pausado) return NENHUM;
    const Perfil& p = m_->perfis[perfil_];
    const int c = camada();
    return c && configurada(p.camadas[c][k]) ? p.camadas[c][k] : p.camadas[0][k];
}
int Mapa::camada() const {
    if (!m_ || !m_->ligado || perfil_ >= m_->perfis.size() || m_->perfis[perfil_].pausado) return 0;
    return seguras_.empty() ? travada_ : seguras_.back();
}
bool Mapa::troca(int k) const { return f_[k].baixo ? f_[k].estado != PASSA : configurada(gestos(k)); }
bool Mapa::parado() const { return std::all_of(f_.begin(), f_.end(), [](const Fisica& f) { return !f.baixo && f.estado == LIVRE; }); }
bool Mapa::usada(int c, int k, bool& acender) const {
    if (!m_ || perfil_ >= m_->perfis.size()) return false;
    acender = m_->acender;
    return configurada(m_->perfis[perfil_].camadas[c][k]);
}
Acao Mapa::propria(const Acao& a, int k) const { return a.tipo == acao::NORMAL ? Acao{ acao::TECLA, VARREDURAS[k] } : a; }

void Mapa::apertar(int c) { if (embaixo_[c]++ == 0) saidas.push_back({ Saida::DESCE, c, {} }); }
void Mapa::soltar(int c) {
    const auto i = embaixo_.find(c);
    if (i == embaixo_.end()) return;
    if (--i->second <= 0) { embaixo_.erase(i); saidas.push_back({ Saida::SOBE, c, {} }); }
}

void Mapa::comecar(const Acao& a, double t) {
    switch (a.tipo) {
    case acao::NORMAL: case acao::NADA: break;
    case acao::TECLA:
        for (const auto& m : MODS) if (a.mods & m[0]) apertar(m[1]);
        apertar(a.codigo);
        if (a.turbo) turbo_.push_back({ a.codigo, t + TURBO });
        break;
    case acao::CAMADA: seguras_.push_back(a.codigo); break;
    case acao::TRAVA: travada_ = travada_ == a.codigo ? 0 : a.codigo; break;
    default: saidas.push_back({ Saida::COMECA, 0, a });
    }
}
void Mapa::terminar(const Acao& a) {
    switch (a.tipo) {
    case acao::NORMAL: case acao::NADA: case acao::TRAVA: break;
    case acao::TECLA:
        if (a.turbo) std::erase_if(turbo_, [&](const Turbo& x) { return x.codigo == a.codigo; });
        soltar(a.codigo);
        for (const auto& m : MODS) if (a.mods & m[0]) soltar(m[1]);
        break;
    case acao::CAMADA:
        for (size_t i = seguras_.size(); i--;) if (seguras_[i] == a.codigo) { seguras_.erase(seguras_.begin() + i); break; }
        break;
    default: saidas.push_back({ Saida::TERMINA, 0, a });
    }
}

// Passou do prazo, ou outra tecla desceu: é "segurar". Sem nada em "segurar", vale o toque, segurado.
void Mapa::decidir(int k, double t) {
    Fisica& f = f_[k];
    f.acao = propria(f.gestos[f.gestos[acao::SEGURAR].tipo ? acao::SEGURAR : acao::TOCAR], k);
    f.estado = ATIVA;
    comecar(f.acao, t);
}
void Mapa::tocar(int k, double t) {
    const Acao a = propria(f_[k].gestos[acao::TOCAR], k);
    f_[k].estado = LIVRE;
    comecar(a, t);
    agenda_.push_back({ t + TOQUE, a });  // um toque instantâneo passaria despercebido em alguns jogos
}

bool Mapa::evento(int k, bool desce, double t) {
    passar(t);
    Fisica& f = f_[k];
    if (desce) {
        if (f.baixo) {  // repetição automática de quem fica segurando
            if (f.estado == PASSA) return false;
            if (f.estado == ATIVA && f.acao.tipo == acao::TECLA && !f.acao.turbo) saidas.push_back({ Saida::DESCE, f.acao.codigo, {} });
            return true;
        }
        if (k == 0) {  // Esc cinco vezes seguidas desliga tudo, aconteça o que acontecer
            std::erase_if(esc_, [&](double x) { return t - x > 2000; });
            esc_.push_back(t);
            if (esc_.size() >= 5) { esc_.clear(); if (m_ && m_->ligado) { soltarTudo(); saidas.push_back({ Saida::PANICO, 0, {} }); } }
        } else esc_.clear();
        for (int j = 0; j < static_cast<int>(N_TECLAS); j++) {
            if (j == k) continue;
            if (f_[j].estado == DUVIDA) decidir(j, t);
            else if (f_[j].estado == ESPERA_DUPLO) tocar(j, t);
        }
        f.baixo = true;
        if (f.estado == ESPERA_DUPLO) { f.acao = f.gestos[acao::DUPLO]; f.estado = ATIVA; comecar(f.acao, t); return true; }
        f.gestos = gestos(k);
        if (f.gestos[acao::SEGURAR].tipo || f.gestos[acao::DUPLO].tipo) { f.estado = DUVIDA; f.prazo = t + m_->prazo; return true; }
        // Se algo acabou de sair por causa desta tecla, ela vai atrás, na ordem certa.
        if (!f.gestos[acao::TOCAR].tipo && saidas.empty()) { f.estado = PASSA; return false; }
        f.acao = propria(f.gestos[acao::TOCAR], k);
        f.estado = ATIVA;
        comecar(f.acao, t);
        return true;
    }
    if (!f.baixo) return false;
    f.baixo = false;
    switch (f.estado) {
    case ATIVA: f.estado = LIVRE; terminar(f.acao); return true;
    case DUVIDA:
        if (f.gestos[acao::DUPLO].tipo) { f.estado = ESPERA_DUPLO; f.prazo = t + m_->prazo; }
        else tocar(k, t);
        return true;
    default: f.estado = LIVRE; return false;
    }
}

void Mapa::passar(double t) {
    for (int k = 0; k < static_cast<int>(N_TECLAS); k++) {
        if (f_[k].estado == DUVIDA && t >= f_[k].prazo) decidir(k, t);
        else if (f_[k].estado == ESPERA_DUPLO && t >= f_[k].prazo) tocar(k, t);
    }
    for (size_t i = 0; i < agenda_.size();) {
        if (agenda_[i].t > t) { i++; continue; }
        const Acao a = agenda_[i].acao;
        agenda_.erase(agenda_.begin() + i);
        terminar(a);
    }
    for (Turbo& x : turbo_) if (t >= x.t) {
        saidas.push_back({ Saida::SOBE, x.codigo, {} });
        saidas.push_back({ Saida::DESCE, x.codigo, {} });
        x.t = t + TURBO;
    }
}

double Mapa::proximo() const {
    double p = std::numeric_limits<double>::infinity();
    for (const Fisica& f : f_) if (f.estado == DUVIDA || f.estado == ESPERA_DUPLO) p = std::min(p, f.prazo);
    for (const Agendada& a : agenda_) p = std::min(p, a.t);
    for (const Turbo& x : turbo_) p = std::min(p, x.t);
    return p;
}

void Mapa::soltarTudo(bool esquecerDedos) {
    for (Fisica& f : f_) {
        if (f.estado == ATIVA) terminar(f.acao);
        if (esquecerDedos || !f.baixo) f = {};
        else if (f.estado != PASSA) { f = {}; f.baixo = true; f.estado = ATIVA; f.acao = { acao::NADA }; }  // a que já era normal segue normal
    }
    for (const Agendada& a : agenda_) terminar(a.acao);
    agenda_.clear();
    turbo_.clear();
    seguras_.clear();
    travada_ = 0;
    while (!embaixo_.empty()) { embaixo_.begin()->second = 1; soltar(embaixo_.begin()->first); }
}
