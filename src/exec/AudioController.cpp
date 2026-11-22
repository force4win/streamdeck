#include "exec/AudioController.h"
#include <windows.h>
#include <objbase.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <algorithm>

namespace sd {

namespace {

// GUIDs definidos localmente para no depender de bibliotecas de uuid del compilador
const CLSID kClsidMMDeviceEnumerator = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } };
const IID kIidIMMDeviceEnumerator = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } };
const IID kIidIAudioEndpointVolume = { 0x5CDF2C82, 0x841E, 0x4546, { 0x97, 0x22, 0x0C, 0xF7, 0x40, 0x78, 0x22, 0x9A } };

template <typename T>
void SafeRelease(T*& p) {
    if (p) { p->Release(); p = nullptr; }
}

// Inicializa COM en el hilo actual mientras viva el objeto (tolera un modo ya inicializado distinto)
struct ComScope {
    HRESULT hr;
    ComScope() : hr(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)) {}
    ~ComScope() { if (SUCCEEDED(hr)) CoUninitialize(); }
};

IAudioEndpointVolume* GetEndpointVolume(EDataFlow flow, ERole role) {
    IMMDeviceEnumerator* enumerator = nullptr;
    IMMDevice* device = nullptr;
    IAudioEndpointVolume* volume = nullptr;

    if (FAILED(CoCreateInstance(kClsidMMDeviceEnumerator, nullptr, CLSCTX_ALL, kIidIMMDeviceEnumerator,
                                reinterpret_cast<void**>(&enumerator)))) {
        return nullptr;
    }
    if (SUCCEEDED(enumerator->GetDefaultAudioEndpoint(flow, role, &device))) {
        device->Activate(kIidIAudioEndpointVolume, CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&volume));
    }
    SafeRelease(device);
    SafeRelease(enumerator);
    return volume;
}

} // namespace

bool AudioController::IsValidCommand(const std::wstring& c) {
    return c == L"mute" || c == L"micMute" || c == L"volumeUp" || c == L"volumeDown" || c == L"volumeSet";
}

AudioController::State AudioController::Query() {
    ComScope com;
    State st;

    if (IAudioEndpointVolume* out = GetEndpointVolume(eRender, eMultimedia)) {
        float level = 0.0f;
        BOOL muted = FALSE;
        if (SUCCEEDED(out->GetMasterVolumeLevelScalar(&level)) && SUCCEEDED(out->GetMute(&muted))) {
            st.outputAvailable = true;
            st.volume = static_cast<int>(level * 100.0f + 0.5f);
            st.muted = muted != FALSE;
        }
        out->Release();
    }
    if (IAudioEndpointVolume* mic = GetEndpointVolume(eCapture, eCommunications)) {
        BOOL muted = FALSE;
        if (SUCCEEDED(mic->GetMute(&muted))) {
            st.micAvailable = true;
            st.micMuted = muted != FALSE;
        }
        mic->Release();
    }
    return st;
}

bool AudioController::Execute(const ButtonAction& action, std::wstring& outError) {
    ComScope com;
    const std::wstring& cmd = action.audioCommand;
    if (!IsValidCommand(cmd)) {
        outError = L"Comando de audio no valido: " + cmd;
        return false;
    }

    const bool isMic = (cmd == L"micMute");
    IAudioEndpointVolume* vol = isMic ? GetEndpointVolume(eCapture, eCommunications)
                                      : GetEndpointVolume(eRender, eMultimedia);
    if (!vol) {
        outError = isMic ? L"No hay un microfono predeterminado disponible" : L"No hay un dispositivo de audio predeterminado";
        return false;
    }

    HRESULT hr = S_OK;
    if (cmd == L"mute" || cmd == L"micMute") {
        BOOL muted = FALSE;
        hr = vol->GetMute(&muted);
        if (SUCCEEDED(hr)) hr = vol->SetMute(!muted, nullptr);
    } else if (cmd == L"volumeSet") {
        float level = std::clamp(action.audioLevel, 0, 100) / 100.0f;
        hr = vol->SetMasterVolumeLevelScalar(level, nullptr);
    } else {
        float level = 0.0f;
        hr = vol->GetMasterVolumeLevelScalar(&level);
        if (SUCCEEDED(hr)) {
            float step = std::clamp(action.audioStep, 1, 50) / 100.0f;
            level = std::clamp(level + (cmd == L"volumeUp" ? step : -step), 0.0f, 1.0f);
            hr = vol->SetMasterVolumeLevelScalar(level, nullptr);
        }
    }
    vol->Release();

    if (FAILED(hr)) {
        outError = L"No se pudo cambiar el audio (HRESULT " + std::to_wstring(static_cast<long>(hr)) + L")";
        return false;
    }
    return true;
}

} // namespace sd
