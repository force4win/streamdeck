#pragma once

#include <windows.h>
#include <string>
#include <vector>

namespace sd {

// M-15: Simulación de teclado con SendInput.
class KeySender {
public:
    struct KeyCombo {
        UINT modifiers = 0; // MOD_CONTROL | MOD_ALT | MOD_SHIFT | MOD_WIN
        UINT vk = 0;
    };

    // "Ctrl+C, Alt+Tab, Ctrl+V" -> lista de combinaciones. Misma sintaxis que los hotkeys (M-03).
    // Devuelve false (y el fragmento inválido en outBadPart) si alguna combinación no es válida.
    static bool ParseKeySequence(const std::wstring& sequence, std::vector<KeyCombo>& outCombos,
                                 std::wstring* outBadPart = nullptr);

    // Pulsa y suelta cada combinación en orden. Devuelve false si SendInput no pudo inyectar los eventos.
    static bool SendKeySequence(const std::vector<KeyCombo>& combos, std::wstring& outError);

    // Escribe texto literal (Unicode). '\n' se envía como Enter y '\t' como Tab.
    static bool SendText(const std::wstring& text, std::wstring& outError);

    // Espera (máximo timeoutMs) a que el usuario suelte Ctrl / Alt / Shift / Win.
    static void WaitForModifiersReleased(DWORD timeoutMs = 1000);

    // Activa `target` (si existe y no es ya la ventana activa) antes de enviar teclas.
    static void RestoreForeground(HWND target);
};

} // namespace sd
