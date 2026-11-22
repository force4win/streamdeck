#include "exec/KeySender.h"
#include "core/HotkeyManager.h"

namespace sd {

namespace {

std::wstring Trim(const std::wstring& s) {
    size_t b = s.find_first_not_of(L" \t\r\n");
    if (b == std::wstring::npos) return L"";
    size_t e = s.find_last_not_of(L" \t\r\n");
    return s.substr(b, e - b + 1);
}

bool IsExtendedKey(UINT vk) {
    switch (vk) {
        case VK_INSERT: case VK_DELETE: case VK_HOME: case VK_END:
        case VK_PRIOR: case VK_NEXT: case VK_LEFT: case VK_RIGHT: case VK_UP: case VK_DOWN:
        case VK_DIVIDE: case VK_SNAPSHOT: case VK_RCONTROL: case VK_RMENU:
        case VK_LWIN: case VK_RWIN: case VK_APPS:
        case VK_MEDIA_PLAY_PAUSE: case VK_MEDIA_NEXT_TRACK: case VK_MEDIA_PREV_TRACK: case VK_MEDIA_STOP:
        case VK_VOLUME_UP: case VK_VOLUME_DOWN: case VK_VOLUME_MUTE:
            return true;
        default:
            return false;
    }
}

INPUT MakeKey(UINT vk, bool down) {
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = static_cast<WORD>(vk);
    in.ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
    in.ki.dwFlags = (down ? 0 : KEYEVENTF_KEYUP) | (IsExtendedKey(vk) ? KEYEVENTF_EXTENDEDKEY : 0);
    return in;
}

INPUT MakeUnicode(wchar_t ch, bool down) {
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wScan = ch;
    in.ki.dwFlags = KEYEVENTF_UNICODE | (down ? 0 : KEYEVENTF_KEYUP);
    return in;
}

bool Inject(std::vector<INPUT>& inputs, std::wstring& outError) {
    if (inputs.empty()) return true;
    UINT sent = SendInput(static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT));
    if (sent != inputs.size()) {
        outError = L"Windows bloqueó el envío de teclas (¿la aplicación de destino se ejecuta como administrador?)";
        return false;
    }
    return true;
}

} // namespace

bool KeySender::ParseKeySequence(const std::wstring& sequence, std::vector<KeyCombo>& outCombos, std::wstring* outBadPart) {
    outCombos.clear();
    size_t start = 0;
    while (start <= sequence.size()) {
        size_t comma = sequence.find(L',', start);
        std::wstring part = Trim(sequence.substr(start, comma == std::wstring::npos ? std::wstring::npos : comma - start));
        if (!part.empty()) {
            KeyCombo combo;
            if (!HotkeyManager::ParseHotkey(part, combo.modifiers, combo.vk)) {
                if (outBadPart) *outBadPart = part;
                outCombos.clear();
                return false;
            }
            outCombos.push_back(combo);
        }
        if (comma == std::wstring::npos) break;
        start = comma + 1;
    }
    if (outCombos.empty()) {
        if (outBadPart) *outBadPart = sequence;
        return false;
    }
    return true;
}

bool KeySender::SendKeySequence(const std::vector<KeyCombo>& combos, std::wstring& outError) {
    for (size_t i = 0; i < combos.size(); ++i) {
        const KeyCombo& c = combos[i];
        std::vector<INPUT> inputs;
        if (c.modifiers & MOD_CONTROL) inputs.push_back(MakeKey(VK_LCONTROL, true));
        if (c.modifiers & MOD_ALT) inputs.push_back(MakeKey(VK_LMENU, true));
        if (c.modifiers & MOD_SHIFT) inputs.push_back(MakeKey(VK_LSHIFT, true));
        if (c.modifiers & MOD_WIN) inputs.push_back(MakeKey(VK_LWIN, true));
        inputs.push_back(MakeKey(c.vk, true));
        inputs.push_back(MakeKey(c.vk, false));
        if (c.modifiers & MOD_WIN) inputs.push_back(MakeKey(VK_LWIN, false));
        if (c.modifiers & MOD_SHIFT) inputs.push_back(MakeKey(VK_LSHIFT, false));
        if (c.modifiers & MOD_ALT) inputs.push_back(MakeKey(VK_LMENU, false));
        if (c.modifiers & MOD_CONTROL) inputs.push_back(MakeKey(VK_LCONTROL, false));

        if (!Inject(inputs, outError)) return false;
        if (i + 1 < combos.size()) Sleep(40); // margen para que la aplicación procese cada combinación
    }
    return true;
}

bool KeySender::SendText(const std::wstring& text, std::wstring& outError) {
    std::vector<INPUT> inputs;
    inputs.reserve(text.size() * 2);
    for (wchar_t ch : text) {
        if (ch == L'\r') continue;
        if (ch == L'\n') {
            inputs.push_back(MakeKey(VK_RETURN, true));
            inputs.push_back(MakeKey(VK_RETURN, false));
        } else if (ch == L'\t') {
            inputs.push_back(MakeKey(VK_TAB, true));
            inputs.push_back(MakeKey(VK_TAB, false));
        } else {
            inputs.push_back(MakeUnicode(ch, true));
            inputs.push_back(MakeUnicode(ch, false));
        }
    }
    return Inject(inputs, outError);
}

void KeySender::WaitForModifiersReleased(DWORD timeoutMs) {
    const ULONGLONG deadline = GetTickCount64() + timeoutMs;
    auto anyDown = []() {
        const int keys[] = { VK_CONTROL, VK_MENU, VK_SHIFT, VK_LWIN, VK_RWIN };
        for (int k : keys) {
            if (GetAsyncKeyState(k) & 0x8000) return true;
        }
        return false;
    };
    while (anyDown() && GetTickCount64() < deadline) {
        Sleep(15);
    }
}

void KeySender::RestoreForeground(HWND target) {
    if (!target || !IsWindow(target)) return;
    if (GetForegroundWindow() == target) return;
    if (IsIconic(target)) ShowWindow(target, SW_RESTORE);
    SetForegroundWindow(target);
    // Dar tiempo a que la ventana reciba el foco antes de inyectar teclas
    for (int i = 0; i < 20 && GetForegroundWindow() != target; ++i) Sleep(10);
    Sleep(30);
}

} // namespace sd
