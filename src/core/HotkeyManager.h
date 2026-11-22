#pragma once

#include "core/Types.h"
#include <windows.h>
#include <string>
#include <unordered_map>

namespace sd {

// M-03: Registro de atajos de teclado globales (RegisterHotKey / UnregisterHotKey).
// Solo se registran los hotkeys de los botones del perfil activo.
class HotkeyManager {
public:
    static constexpr int kMaxHotkeys = 100;   // Límite práctico del sistema
    static constexpr int kBaseHotkeyId = 0x0100;
    static constexpr int kPanelHotkeyId = 0x00FF; // M-17: mostrar/ocultar el panel

    // Convierte "Ctrl+Alt+T" en modificadores MOD_* y virtual key. Devuelve false si no es válido.
    static bool ParseHotkey(const std::wstring& str, UINT& outModifiers, UINT& outVk);

    // Construye la representación canónica ("Ctrl+Alt+T") a partir de modificadores y VK.
    static std::wstring FormatHotkey(UINT modifiers, UINT vk);

    // Normaliza un string de hotkey (ej. "ctrl + alt + t" -> "Ctrl+Alt+T"). Vacío si no es válido.
    static std::wstring Normalize(const std::wstring& str);

    // Registra los hotkeys del perfil activo. Marca btn.hotkeyFailed en los que fallan.
    // Devuelve el número de hotkeys registrados correctamente.
    int RegisterAll(HWND hwnd, AppConfig& config);

    // M-17: registra el atajo del panel (window.toggleHotkey). Devuelve false si no se pudo.
    bool RegisterPanelHotkey(HWND hwnd, const std::wstring& hotkey);

    // Desregistra todos los hotkeys previamente registrados (botones y panel).
    void UnregisterAll();

    // Traduce el id recibido en WM_HOTKEY al índice de botón del perfil activo (-1 si no existe).
    int ButtonIndexFromId(int hotkeyId) const;

private:
    HWND m_hwnd = nullptr;
    std::unordered_map<int, int> m_idToButton;
    bool m_panelRegistered = false;
};

} // namespace sd
