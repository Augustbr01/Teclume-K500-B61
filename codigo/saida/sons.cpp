#include "saida/sons.h"
#include "nucleo/idioma.h"
#include "nucleo/nome.h"
#include "entrada/computador.h"
#include <audiopolicy.h>
#include <functiondiscoverykeys_devpkey.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>

namespace {
using Microsoft::WRL::ComPtr;

ComPtr<IMMDeviceEnumerator> aparelhos() {
    ComPtr<IMMDeviceEnumerator> l;
    CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&l));
    return l;
}
std::wstring programaDe(DWORD pid) {
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!p) return {};
    wchar_t c[MAX_PATH];
    DWORD n = MAX_PATH;
    const bool ok = QueryFullProcessImageNameW(p, 0, c, &n);
    CloseHandle(p);
    if (!ok) return {};
    const std::wstring s(c, n);
    return s.substr(s.find_last_of(L'\\') + 1);
}
// Papel de parede não conta como som: o do Wallpaper Engine aparece tocando o tempo todo, até com a música parada, e o silêncio nunca chegaria.
bool papelDeParede(const std::wstring& p) { for (const wchar_t* n : { L"wallpaper", L"webwallpaper", L"edgewallpaper" }) if (!_wcsnicmp(p.c_str(), n, wcslen(n))) return true; return false; }
// Peças do próprio som do Windows e do SteelSeries: mexer nelas mudaria o volume de tudo.
bool deSistema(const std::wstring& p) { return p.empty() || !_wcsicmp(p.c_str(), L"audiodg.exe") || !_wcsnicmp(p.c_str(), L"SteelSeries", 11) || estePrograma(p); }

// Passa por cada som aberto, em todas as saídas ligadas: um programa pode estar em mais de uma.
void cadaSom(const std::function<void(const std::wstring&, ISimpleAudioVolume*, bool tocando)>& f) {
    const auto lista = aparelhos();
    ComPtr<IMMDeviceCollection> saidas;
    UINT n = 0;
    if (!lista || FAILED(lista->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &saidas))) return;
    saidas->GetCount(&n);
    std::map<DWORD, std::wstring> nomes;
    for (UINT i = 0; i < n; i++) {
        ComPtr<IMMDevice> d;
        ComPtr<IAudioSessionManager2> g;
        ComPtr<IAudioSessionEnumerator> e;
        int m = 0;
        if (FAILED(saidas->Item(i, &d)) || FAILED(d->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, &g)) || FAILED(g->GetSessionEnumerator(&e))) continue;
        e->GetCount(&m);
        for (int k = 0; k < m; k++) {
            ComPtr<IAudioSessionControl> c;
            ComPtr<IAudioSessionControl2> c2;
            ComPtr<ISimpleAudioVolume> v;
            AudioSessionState estado = AudioSessionStateExpired;
            DWORD pid = 0;
            if (FAILED(e->GetSession(k, &c)) || FAILED(c.As(&c2)) || FAILED(c.As(&v)) || FAILED(c->GetState(&estado)) || estado == AudioSessionStateExpired) continue;
            if (FAILED(c2->GetProcessId(&pid)) || !pid) continue;
            auto [nome, novo] = nomes.try_emplace(pid);
            if (novo) nome->second = programaDe(pid);
            if (!deSistema(nome->second)) f(nome->second, v.Get(), estado == AudioSessionStateActive);
        }
    }
}
struct Achados { std::vector<ComPtr<ISimpleAudioVolume>> todos; float volume = -1; bool mudo = true, tocando = false; };
Achados achar(std::wstring programa) {
    if (programa == PROGRAMA_NA_FRENTE) programa = Computador::programaEmUso();
    Achados a;
    cadaSom([&](const std::wstring& p, ISimpleAudioVolume* v, bool tocando) {
        float x = 0;
        BOOL m = FALSE;
        if (_wcsicmp(p.c_str(), programa.c_str()) || FAILED(v->GetMasterVolume(&x)) || FAILED(v->GetMute(&m))) return;
        a.todos.emplace_back(v);
        if (tocando && !a.tocando) { a.volume = x; a.mudo = m; a.tocando = true; }  // vale o que está soando
        else if (tocando == a.tocando) { a.volume = std::max(a.volume, x); a.mudo = a.mudo && m; }
    });
    return a;
}
ComPtr<IAudioEndpointVolume> abrirMicrofone(const std::wstring& id) {
    const auto lista = aparelhos();
    ComPtr<IMMDevice> d;
    ComPtr<IAudioEndpointVolume> v;
    if (lista && SUCCEEDED(id.empty() ? lista->GetDefaultAudioEndpoint(eCapture, eCommunications, &d) : lista->GetDevice(id.c_str(), &d))) d->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, &v);
    return v;
}
}

std::vector<ProgramaComSom> programasComSom() {
    std::vector<ProgramaComSom> l;
    cadaSom([&](const std::wstring& p, ISimpleAudioVolume* v, bool tocando) {
        float x = 1;
        BOOL m = FALSE;
        v->GetMasterVolume(&x);
        v->GetMute(&m);
        const auto i = std::find_if(l.begin(), l.end(), [&](const ProgramaComSom& y) { return !_wcsicmp(y.programa.c_str(), p.c_str()); });
        if (i == l.end()) l.push_back({ p, x, m != FALSE, tocando });
        else if (tocando && !i->tocando) *i = { p, x, m != FALSE, true };
    });
    std::sort(l.begin(), l.end(), [](const ProgramaComSom& a, const ProgramaComSom& b) { return _wcsicmp(a.programa.c_str(), b.programa.c_str()) < 0; });  // ordem fixa: nada muda de lugar na hora do clique
    return l;
}

float mudarVolume(const std::wstring& programa, float passo) {
    const Achados a = achar(programa);
    if (a.todos.empty()) return -1;
    const float novo = std::clamp(std::round((a.volume + passo) * 20) / 20, 0.f, 1.f);
    for (const auto& v : a.todos) { v->SetMasterVolume(novo, nullptr); if (passo > 0) v->SetMute(FALSE, nullptr); }
    return a.mudo && passo <= 0 ? 0 : novo;
}
float alternarMudo(const std::wstring& programa) {
    const Achados a = achar(programa);
    if (a.todos.empty()) return -1;
    for (const auto& v : a.todos) v->SetMute(!a.mudo, nullptr);
    return a.mudo ? a.volume : 0;
}

std::vector<MicrofoneLigado> microfones() {
    std::vector<MicrofoneLigado> l{ { L"", L"Padrão do Windows" } };
    const auto lista = aparelhos();
    ComPtr<IMMDevice> padrao;
    ComPtr<IMMDeviceCollection> todos;
    LPWSTR idPadrao = nullptr;
    UINT n = 0;
    if (!lista) return l;
    if (SUCCEEDED(lista->GetDefaultAudioEndpoint(eCapture, eCommunications, &padrao))) padrao->GetId(&idPadrao);
    if (SUCCEEDED(lista->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE, &todos))) todos->GetCount(&n);
    for (UINT i = 0; i < n; i++) {
        ComPtr<IMMDevice> d;
        ComPtr<IPropertyStore> ficha;
        ComPtr<IAudioSessionManager2> g;
        ComPtr<IAudioSessionEnumerator> e;
        LPWSTR id = nullptr;
        if (FAILED(todos->Item(i, &d)) || FAILED(d->GetId(&id))) continue;
        MicrofoneLigado m{ id, tr(L"Microfone sem nome") };
        CoTaskMemFree(id);
        PROPVARIANT v;
        PropVariantInit(&v);
        if (SUCCEEDED(d->OpenPropertyStore(STGM_READ, &ficha)) && SUCCEEDED(ficha->GetValue(PKEY_Device_FriendlyName, &v)) && v.vt == VT_LPWSTR) m.nome = v.pwszVal;
        PropVariantClear(&v);
        int quantas = 0;
        if (SUCCEEDED(d->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, &g)) && SUCCEEDED(g->GetSessionEnumerator(&e))) e->GetCount(&quantas);
        for (int k = 0; k < quantas; k++) {
            ComPtr<IAudioSessionControl> c;
            AudioSessionState s = AudioSessionStateInactive;
            if (SUCCEEDED(e->GetSession(k, &c)) && SUCCEEDED(c->GetState(&s)) && s == AudioSessionStateActive) m.emUso = true;
        }
        if (idPadrao && m.id == idPadrao) { l[0].nome = trf(L"Padrão: {}", m.nome); l[0].emUso = m.emUso; }
        l.push_back(m);
    }
    CoTaskMemFree(idPadrao);
    return l;
}

bool mudarMicrofone(const std::wstring& id, int mudo) {
    const auto v = abrirMicrofone(id);  // o escolhido desligado: não mexe em outro no lugar
    BOOL era = FALSE;
    if (!v || FAILED(v->GetMute(&era))) return false;
    return SUCCEEDED(v->SetMute(mudo < 0 ? !era : mudo != 0, nullptr));
}

int OlhoNoMicrofone::mudo(const std::wstring& id) {
    const ULONGLONG t = GetTickCount64();
    if (id != id_ || !visto_ || t - visto_ > 6000) { volume_ = abrirMicrofone(id); id_ = id; visto_ = t; }  // o padrão pode ter mudado
    BOOL m = FALSE;
    return volume_ && SUCCEEDED(volume_->GetMute(&m)) ? m != FALSE : -1;
}

void Sons::ligar(bool sim) {
    ativo_ = sim;
    if (sim && !thread_.joinable()) thread_ = std::thread([this] { laco(); });
}
void Sons::laco() {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    while (!sair_) {
        if (!ativo_) { Sleep(60); continue; }
        auto p = programasComSom();
        auto m = ::microfones();
        { std::scoped_lock t(trava_); programas_ = std::move(p); microfones_ = std::move(m); }
        pronto_ = true;
        for (int i = 0; i < 10 && !sair_ && ativo_; i++) Sleep(50);
    }
    CoUninitialize();
}

void VigiaDoSom::ligar(bool sim) {
    ativo_ = sim;
    if (sim && !thread_.joinable()) thread_ = std::thread([this] { laco(); });
}
void VigiaDoSom::olhar(int onde, const std::wstring& saida) {
    std::scoped_lock t(trava_);
    if (onde == onde_ && saida == saida_) return;
    onde_ = onde;
    saida_ = saida;
    trocou_ = true;
}
void VigiaDoSom::laco() {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    struct Medidor { ComPtr<IAudioMeterInformation> nivel; ComPtr<ISimpleAudioVolume> volume; std::wstring programa; };
    constexpr float MINIMO = .001f;  // -60 dB: abaixo disso ninguém ouve
    constexpr ULONGLONG REFAZER = 2000;  // ms: programas abrem e fecham sons, e a saída padrão muda
    {
        std::vector<Medidor> lista;
        ULONGLONG feita = 0;
        while (!sair_) {
            if (!ativo_) { lista.clear(); feita = 0; tem_ = false; Sleep(60); continue; }
            if (trocou_.exchange(false) || !feita || GetTickCount64() - feita > REFAZER) {
                int onde;
                std::wstring saida;
                { std::scoped_lock t(trava_); onde = onde_; saida = saida_; }
                lista.clear();
                // Por programa, e não por saída: assim o microfone que o SteelSeries repassa por uma saída não conta como som.
                if (onde != SOM_DA_SAIDA) cadaSom([&](const std::wstring& p, ISimpleAudioVolume* v, bool) {
                    if (onde == SOM_DO_SPOTIFY && _wcsicmp(p.c_str(), L"Spotify.exe")) return;
                    if (papelDeParede(p)) return;
                    ComPtr<IAudioMeterInformation> m;
                    if (SUCCEEDED(v->QueryInterface(IID_PPV_ARGS(&m)))) lista.push_back({ m, v, p });
                });
                else if (const auto todos = aparelhos()) {
                    ComPtr<IMMDevice> d;
                    ComPtr<IAudioMeterInformation> m;
                    if (SUCCEEDED(saida.empty() ? todos->GetDefaultAudioEndpoint(eRender, eConsole, &d) : todos->GetDevice(saida.c_str(), &d))
                        && SUCCEEDED(d->Activate(__uuidof(IAudioMeterInformation), CLSCTX_ALL, nullptr, &m))) lista.push_back({ m, nullptr, L"" });
                }
                feita = GetTickCount64();
            }
            float maior = 0;
            std::wstring quem;
            for (const Medidor& m : lista) {
                float p = 0;
                BOOL mudo = FALSE;
                if (m.volume) m.volume->GetMute(&mudo);
                if (!mudo && SUCCEEDED(m.nivel->GetPeakValue(&p)) && p > maior) { maior = p; quem = m.programa; }
            }
            tem_ = maior > MINIMO;
            { std::scoped_lock t(trava_); quem_ = quem; }
            Sleep(80);
        }
    }
    CoUninitialize();
}
