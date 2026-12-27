#include "entrada/computador.h"
#include <tlhelp32.h>

namespace {
ULONGLONG junto(FILETIME t) { return static_cast<ULONGLONG>(t.dwHighDateTime) << 32 | t.dwLowDateTime; }
}

// A biblioteca da NVIDIA que vem com o driver. Sem ela, só ficam apagadas as duas fileiras da placa.
void Computador::abrirPlaca() {
    tentouPlaca_ = true;
    nvml_ = LoadLibraryExW(L"nvml.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!nvml_) return;
    const auto iniciar = reinterpret_cast<int (*)()>(GetProcAddress(nvml_, "nvmlInit_v2"));
    const auto pegar = reinterpret_cast<int (*)(unsigned, void**)>(GetProcAddress(nvml_, "nvmlDeviceGetHandleByIndex_v2"));
    usoPlaca_ = reinterpret_cast<int (*)(void*, unsigned*)>(GetProcAddress(nvml_, "nvmlDeviceGetUtilizationRates"));
    calorPlaca_ = reinterpret_cast<int (*)(void*, int, unsigned*)>(GetProcAddress(nvml_, "nvmlDeviceGetTemperature"));
    if (!iniciar || !pegar || iniciar() != 0 || pegar(0, &placa_) != 0) placa_ = nullptr;
}

Maquina Computador::uso() {
    Maquina m;
    FILETIME o, k, u;
    if (GetSystemTimes(&o, &k, &u)) {
        const ULONGLONG ocioso = junto(o), total = junto(k) + junto(u);  // o tempo do sistema já inclui o ocioso
        if (total_ && total > total_) m.cpu = prender(1 - static_cast<float>(ocioso - ocioso_) / (total - total_));
        ocioso_ = ocioso; total_ = total;
    }
    MEMORYSTATUSEX mem{ sizeof mem };
    if (GlobalMemoryStatusEx(&mem)) m.memoria = mem.dwMemoryLoad / 100.f;
    if (!tentouPlaca_) abrirPlaca();
    unsigned v[2]{}, graus = 0;
    if (placa_ && usoPlaca_ && usoPlaca_(placa_, v) == 0) m.gpu = v[0] / 100.f;
    if (placa_ && calorPlaca_ && calorPlaca_(placa_, 0, &graus) == 0) m.calor = prender((graus - 30.f) / 60);  // 30 a 90 °C
    return m;
}

float Computador::volume() {
    if (!lista_ && FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&lista_)))) return -1;
    Microsoft::WRL::ComPtr<IMMDevice> saida;
    Microsoft::WRL::ComPtr<IAudioEndpointVolume> vol;
    float v = -1;
    BOOL mudo = FALSE;
    if (FAILED(lista_->GetDefaultAudioEndpoint(eRender, eConsole, &saida))) return -1;
    if (FAILED(saida->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, &vol))) return -1;
    if (FAILED(vol->GetMasterVolumeLevelScalar(&v))) return -1;
    vol->GetMute(&mudo);
    return mudo ? 0 : v;
}

std::wstring Computador::programaEmUso() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    HANDLE p = pid ? OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid) : nullptr;
    if (!p) return {};
    wchar_t c[MAX_PATH];
    DWORD n = MAX_PATH;
    const bool ok = QueryFullProcessImageNameW(p, 0, c, &n);
    CloseHandle(p);
    if (!ok) return {};
    const std::wstring s(c, n);
    return s.substr(s.find_last_of(L'\\') + 1);
}

float Computador::minutosParado() {
    LASTINPUTINFO i{ sizeof i };
    return GetLastInputInfo(&i) ? (GetTickCount() - i.dwTime) / 60000.f : 0;
}

bool Computador::programaOficialAberto() {
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (s == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W p{ sizeof p };
    bool achou = false;
    for (BOOL ok = Process32FirstW(s, &p); ok && !achou; ok = Process32NextW(s, &p)) achou = _wcsicmp(p.szExeFile, L"KeyboardDrv.exe") == 0;
    CloseHandle(s);
    return achou;
}
