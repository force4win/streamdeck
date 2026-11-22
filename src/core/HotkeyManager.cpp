#include "core/HotkeyManager.h"
#include "core/Logger.h"
#include "utils/StringUtils.h"
#include <algorithm>
#include <cwctype>
#include <vector>

namespace sd {

namespace {

struct KeyName {
    const wchar_t* name;
    UINT vk;
};

// Primer nombre de cada VK = nombre canónico usado al formatear.
const KeyName kKeyNames[] = {
    { L"Insert", VK_INSERT },   { L"Ins", VK_INSERT },
    { L"Delete", VK_DELETE },   { L"Del", VK_DELETE },
    { L"Home", VK_HOME },
    { L"End", VK_END },
    { L"PgUp", VK_PRIOR },      { L"PageUp", VK_PRIOR },
    { L"PgDn", VK_NEXT },       { L"PageDown", VK_NEXT },
    { L"Up", VK_UP },           { L"Down", VK_DOWN },
    { L"Left", VK_LEFT },       { L"Right", VK_RIGHT },
    { L"Space", VK_SPACE },
    { L"Tab", VK_TAB },
    { L"Enter", VK_RETURN },    { L"Return", VK_RETURN },
    { L"Esc", VK_ESCAPE },      { L"Escape", VK_ESCAPE },
    { L"Backspace", VK_BACK },
    { L"PrintScreen", VK_SNAPSHOT }, { L"PrtSc", VK_SNAPSHOT },
    { L"Pause", VK_PAUSE },
    { L"ScrollLock", VK_SCROLL },
    { L"NumMultiply", VK_MULTIPLY }, { L"NumAdd", VK_ADD },
    { L"NumSubtract", VK_SUBTRACT }, { L"NumDecimal", VK_DECIMAL },
    { L"NumDivide", VK_DIVIDE },
    { L"MediaPlayPause", VK_MEDIA_PLAY_PAUSE },
    { L"MediaNext", VK_MEDIA_NEXT_TRACK },
    { L"MediaPrev", VK_MEDIA_PREV_TRACK },
    { L"MediaStop", VK_MEDIA_STOP },
    { L"VolumeUp", VK_VOLUME_UP },
    { L"VolumeDown", VK_VOLUME_DOWN },
    { L"VolumeMute", VK_VOLUME_MUTE },
};

std::wstring Trim(const std::wstring& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::iswspace(s[a])) ++a;
    while (b > a && std::iswspace(s[b - 1])) --b;
    return s.substr(a, b - a);
}

std::wstring ToLower(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return s;
}

bool ParseKeyToken(const std::wstring& token, UINT& outVk) {
    if (token.size() == 1) {
        wchar_t c = static_cast<wchar_t>(std::towupper(token[0]));
        if ((c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9')) {
            outVk = static_cast<UINT>(c);
            return true;
        }
        return false;
    }

    std::wstring lower = ToLower(token);

    // F1 - F24
    if (lower.size() >= 2 && lower.size() <= 3 && lower[0] == L'f') {
        int n = 0;
        for (size_t i = 1; i < lower.size(); ++i) {
            if (!std::iswdigit(lower[i])) return false;
            n = n * 10 + (lower[i] - L'0');
        }
        if (n >= 1 && n <= 24) {
            outVk = VK_F1 + static_cast<UINT>(n - 1);
            return true;
        }
        return false;
    }

    // Num0 - Num9
    if (lower.size() == 4 && lower.rfind(L"num", 0) == 0 && std::iswdigit(lower[3])) {
        outVk = VK_NUMPAD0 + static_cast<UINT>(lower[3] - L'0');
        return true;
    }

    for (const auto& k : kKeyNames) {
        if (lower == ToLower(k.name)) {
            outVk = k.vk;
            return true;
        }
    }
    return false;
}

std::wstring KeyNameFromVk(UINT vk) {
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) {
        return std::wstring(1, static_cast<wchar_t>(vk));
    }
    if (vk >= VK_F1 && vk <= VK_F24) {
        return L"F" + std::to_wstring(vk - VK_F1 + 1);
    }
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) {
        return L"Num" + std::to_wstring(vk - VK_NUMPAD0);
    }
    for (const auto& k : kKeyNames) {
        if (k.vk == vk) return k.name;
    }
    return L"";
}

} // namespace

bool HotkeyManager::ParseHotkey(const std::wstring& str, UINT& outModifiers, UINT& outVk) {
    outModifiers = 0;
    outVk = 0;

    std::wstring s = Trim(str);
    if (s.empty()) return false;

    // Separar por '+'. Caso especial: la tecla '+' no se soporta (usar NumAdd).
    std::vector<std::wstring> tokens;
    size_t start = 0;
    while (start <= s.size()) {
        size_t pos = s.find(L'+', start);
        if (pos == std::wstring::npos) pos = s.size();
        tokens.push_back(Trim(s.substr(start, pos - start)));
        start = pos + 1;
    }

    UINT mods = 0;
    UINT vk = 0;
    for (size_t i = 0; i < tokens.size(); ++i) {
        const std::wstring& tok = tokens[i];
        if (tok.empty()) return false;
        std::wstring lower = ToLower(tok);

        if (lower == L"ctrl" || lower == L"control") { mods |= MOD_CONTROL; continue; }
        if (lower == L"alt") { mods |= MOD_ALT; continue; }
        if (lower == L"shift") { mods |= MOD_SHIFT; continue; }
        if (lower == L"win" || lower == L"windows") { mods |= MOD_WIN; continue; }

        // Solo se permite una tecla no modificadora y debe ser la última
        if (vk != 0 || i != tokens.size() - 1) return false;
        if (!ParseKeyToken(tok, vk)) return false;
    }

    if (vk == 0) return false;

    outModifiers = mods;
    outVk = vk;
    return true;
}

std::wstring HotkeyManager::FormatHotkey(UINT modifiers, UINT vk) {
    std::wstring keyName = KeyNameFromVk(vk);
    if (keyName.empty()) return L"";

    std::wstring out;
    if (modifiers & MOD_CONTROL) out += L"Ctrl+";
    if (modifiers & MOD_ALT) out += L"Alt+";
    if (modifiers & MOD_SHIFT) out += L"Shift+";
    if (modifiers & MOD_WIN) out += L"Win+";
    return out + keyName;
}

std::wstring HotkeyManager::Normalize(const std::wstring& str) {
    UINT mods = 0, vk = 0;
    if (!ParseHotkey(str, mods, vk)) return L"";
    return FormatHotkey(mods, vk);
}

int HotkeyManager::RegisterAll(HWND hwnd, AppConfig& config) {
    UnregisterAll();
    m_hwnd = hwnd;

    // Limpiar marcas previas en todos los perfiles
    for (auto& prof : config.profiles) {
        for (auto& btn : prof.buttons) {
            btn.hotkeyFailed = false;
        }
    }

    auto& buttons = config.CurrentButtons();
    int registered = 0;

    for (size_t i = 0; i < buttons.size(); ++i) {
        auto& btn = buttons[i];
        if (btn.hotkey.empty()) continue;

        UINT mods = 0, vk = 0;
        if (!ParseHotkey(btn.hotkey, mods, vk)) {
            btn.hotkeyFailed = true;
            Logger::Instance().LogW(LogLevel::Warning, L"Hotkey con formato invalido en boton '" +
                                    btn.label + L"': " + btn.hotkey);
            continue;
        }

        if (static_cast<int>(m_idToButton.size()) >= kMaxHotkeys) {
            btn.hotkeyFailed = true;
            Logger::Instance().Warn("Limite de hotkeys globales alcanzado (" + std::to_string(kMaxHotkeys) + ").");
            continue;
        }

        int id = kBaseHotkeyId + static_cast<int>(i);
        if (RegisterHotKey(hwnd, id, mods | MOD_NOREPEAT, vk)) {
            m_idToButton[id] = static_cast<int>(i);
            ++registered;
            Logger::Instance().LogW(LogLevel::Info, L"Hotkey registrado: " + btn.hotkey + L" -> " + btn.label);
        } else {
            btn.hotkeyFailed = true;
            Logger::Instance().LogW(LogLevel::Error, L"No se pudo registrar el hotkey " + btn.hotkey +
                                    L" (boton '" + btn.label + L"'). Posiblemente ya esta en uso por otra aplicacion. Error " +
                                    std::to_wstring(GetLastError()));
        }
    }

    return registered;
}

bool HotkeyManager::RegisterPanelHotkey(HWND hwnd, const std::wstring& hotkey) {
    if (m_panelRegistered && m_hwnd) {
        UnregisterHotKey(m_hwnd, kPanelHotkeyId);
        m_panelRegistered = false;
    }
    m_hwnd = hwnd;
    if (hotkey.empty()) return true;

    UINT mods = 0, vk = 0;
    if (!ParseHotkey(hotkey, mods, vk)) {
        Logger::Instance().LogW(LogLevel::Warning, L"Atajo del panel con formato invalido: " + hotkey);
        return false;
    }
    if (!RegisterHotKey(hwnd, kPanelHotkeyId, mods | MOD_NOREPEAT, vk)) {
        Logger::Instance().LogW(LogLevel::Error, L"No se pudo registrar el atajo del panel " + hotkey +
                                L" (posiblemente en uso por otra aplicacion). Error " + std::to_wstring(GetLastError()));
        return false;
    }
    m_panelRegistered = true;
    Logger::Instance().LogW(LogLevel::Info, L"Atajo del panel registrado: " + hotkey);
    return true;
}

void HotkeyManager::UnregisterAll() {
    if (m_hwnd) {
        for (const auto& [id, idx] : m_idToButton) {
            UnregisterHotKey(m_hwnd, id);
        }
        if (m_panelRegistered) UnregisterHotKey(m_hwnd, kPanelHotkeyId);
    }
    m_idToButton.clear();
    m_panelRegistered = false;
}

int HotkeyManager::ButtonIndexFromId(int hotkeyId) const {
    auto it = m_idToButton.find(hotkeyId);
    return it != m_idToButton.end() ? it->second : -1;
}

} // namespace sd
