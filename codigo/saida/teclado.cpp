#include "saida/teclado.h"
#include <setupapi.h>
#include <hidsdi.h>
#include <cstring>
#include <string>
#include <vector>

/* SEGURANÇA: só existe um tipo de envio neste programa, o pacote de cores do modo música.
   Ele é temporário: quando os envios param, o teclado volta sozinho ao efeito salvo.
   Nada aqui grava configurações nem toca no firmware, e não deve passar a tocar: outros
   teclados com este mesmo código USB já foram inutilizados por comandos errados.
   O teclado se apresenta só como "Gaming Keyboard", então o programa não tem como saber o modelo:
   quem usa precisa confirmar que é um K500-B61 antes do primeiro envio. */
namespace {
constexpr USHORT FABRICANTE = 0x258A, PRODUTO = 0x0049;
constexpr USHORT TAMANHO = 382;                               // relatório + cabeçalho + 126 x RGB
constexpr BYTE CABECALHO[4] = { 0x08, 0x0A, 0x7A, 0x01 };     // 0x08 = relatório, 0x7A01 = 378 bytes

// Confere o formato do canal antes de aceitar: qualquer diferença, e nada é enviado.
bool canalConfere(HANDLE h) {
    HIDD_ATTRIBUTES id{ sizeof id };
    if (!HidD_GetAttributes(h, &id) || id.VendorID != FABRICANTE || id.ProductID != PRODUTO) return false;
    PHIDP_PREPARSED_DATA dados;
    if (!HidD_GetPreparsedData(h, &dados)) return false;
    HIDP_CAPS caps{};
    HIDP_VALUE_CAPS campo{};
    USHORT n = 1;
    const bool ok = HidP_GetCaps(dados, &caps) == HIDP_STATUS_SUCCESS
        && caps.UsagePage == 0xFF00 && caps.FeatureReportByteLength == TAMANHO && caps.NumberFeatureValueCaps == 1
        && HidP_GetValueCaps(HidP_Feature, &campo, &n, dados) == HIDP_STATUS_SUCCESS
        && campo.ReportID == CABECALHO[0] && campo.BitSize == 8 && campo.ReportCount == TAMANHO - 1;
    HidD_FreePreparsedData(dados);
    return ok;
}

std::wstring acharCanal() {
    GUID hid;
    HidD_GetHidGuid(&hid);
    HDEVINFO lista = SetupDiGetClassDevsW(&hid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (lista == INVALID_HANDLE_VALUE) return {};
    std::wstring achado;
    int quantos = 0;
    SP_DEVICE_INTERFACE_DATA item{ sizeof item };
    for (DWORD i = 0; SetupDiEnumDeviceInterfaces(lista, nullptr, &hid, i, &item); i++) {
        DWORD bytes = 0;
        SetupDiGetDeviceInterfaceDetailW(lista, &item, nullptr, 0, &bytes, nullptr);
        if (!bytes) continue;
        std::vector<BYTE> mem(bytes);
        auto* detalhe = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(mem.data());
        detalhe->cbSize = sizeof *detalhe;
        if (!SetupDiGetDeviceInterfaceDetailW(lista, &item, detalhe, bytes, nullptr, nullptr)) continue;
        // Sem pedir leitura nem escrita: só para ler a descrição.
        HANDLE h = CreateFileW(detalhe->DevicePath, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) continue;
        if (canalConfere(h)) { achado = detalhe->DevicePath; quantos++; }
        CloseHandle(h);
    }
    SetupDiDestroyDeviceInfoList(lista);
    return quantos == 1 ? achado : std::wstring{};
}
}

bool Teclado::parecido() { return !acharCanal().empty(); }

bool Teclado::abrir(bool modeloConfirmado) {
    fechar();
    if (!modeloConfirmado) return false;
    const std::wstring caminho = acharCanal();
    if (caminho.empty()) return false;
    canal_ = CreateFileW(caminho.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    return aberto();
}

bool Teclado::enviar(const Quadro& quadro) {
    if (!aberto()) return false;
    BYTE pacote[TAMANHO];
    std::memcpy(pacote, CABECALHO, sizeof CABECALHO);
    std::memcpy(pacote + sizeof CABECALHO, quadro.data(), sizeof quadro);
    return HidD_SetFeature(canal_, pacote, sizeof pacote) != FALSE;
}

void Teclado::fechar() {
    if (aberto()) CloseHandle(canal_);
    canal_ = INVALID_HANDLE_VALUE;
}
