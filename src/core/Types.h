#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <map>
#include <algorithm>

namespace sd {

enum class ActionType {
    Exec,
    Batch,
    Open,
    Toggle, // M-05: conmutador con onAction / offAction
    Keys,   // M-15: enviar pulsaciones de teclado / texto
    Multi,  // M-16: secuencia de acciones (macro)
    Audio,  // M-21: volumen / silencio del sistema y micrófono
    Invalid
};

enum class ButtonState {
    Idle,
    Hover,
    Pressed,
    Executing,
    Error
};

struct ButtonAction {
    ActionType type = ActionType::Invalid;
    std::wstring path;
    std::wstring target;
    std::wstring args;
    std::wstring workDir;
    bool hidden = true;
    std::wstring keys;  // M-15: "Ctrl+Shift+M, Alt+Tab"
    std::wstring text;  // M-15: texto literal a escribir
    std::wstring audioCommand; // M-21: mute | micMute | volumeUp | volumeDown | volumeSet
    int audioStep = 5;         // M-21: % para volumeUp / volumeDown (1 - 50)
    int audioLevel = 50;       // M-21: % para volumeSet (0 - 100)
};

// M-16: paso de una multi-acción (exec / batch / open / keys)
struct MultiStep {
    ButtonAction action;
    int delayMs = 0; // espera antes de ejecutar este paso (0 - 60000)
};

// M-05: acción conmutadora. Las sub-acciones solo pueden ser exec, batch u open.
struct ToggleAction {
    ButtonAction onAction;
    ButtonAction offAction;
    bool defaultOn = false;
};

struct ButtonItem {
    std::string id;
    std::wstring label;
    std::wstring subLabel;
    std::wstring iconPath;
    std::wstring badge;
    std::wstring accentColor; // "blue", "emerald", "amber", "rose", "cyan", "purple", "orange"
    std::wstring hotkey;      // M-03: atajo global, ej. L"Ctrl+Alt+T" (vacío = sin hotkey)
    bool confirm = false;     // M-23: pedir confirmación antes de ejecutar
    ButtonAction action;          // action.type == Toggle -> usar toggleAction
    ToggleAction toggleAction;    // M-05
    std::vector<MultiStep> steps; // M-16: pasos si action.type == Multi
    bool stopOnError = true;      // M-16

    // Runtime state
    bool toggleState = false;     // M-05: true = ON (persistido en settings.json -> toggleStates)
    bool running = false;         // M-16: macro en ejecución (no admite nuevas pulsaciones)
    ButtonState state = ButtonState::Idle;
    bool isValid = true;
    std::wstring validationError;
    uint64_t stateExpireTick = 0;
    float animationProgress = 0.0f; // 0.0f a 1.0f para animación shimmer durante ejecución
    bool hotkeyFailed = false;      // M-03: el hotkey no pudo registrarse (badge de aviso)
};

struct Profile {
    std::string id;
    std::wstring name;
    std::wstring icon; // Emoji o abreviatura (ej. L"💻", L"🎧", L"⚡")
    std::vector<std::wstring> autoSwitch; // M-22: ejecutables que activan este perfil (ej. L"Code.exe")
    std::vector<ButtonItem> buttons;
};

struct ThemeInfo {
    const char* id;
    const wchar_t* displayName;
    bool isLight = false;
};

inline constexpr ThemeInfo kThemes[] = {
    { "obsidian", L"Obsidian Mica (Oscuro Elegante)",   false },
    { "cyber",    L"Cyber Neon (Cian y Magenta)",       false },
    { "titanium", L"Titanium Dark (Gris Metálico)",     false },
    { "nord",     L"Arctic Nord (Azul Escandinavo)",    false },
    { "emerald",  L"Matrix Emerald (Verde Terminal)",   false },
    { "crimson",  L"Crimson Gaming (Negro y Rubí)",     false },
    { "sunset",   L"Synthwave Sunset (Violeta y Ámbar)",false },
    { "amethyst", L"Royal Amethyst (Púrpura Cristal)",  false },
    { "gold",     L"Carbon Gold (Negro y Oro)",         false },
    { "pearl",    L"Pearl Light (Claro Minimalista)",   true  }
};
inline constexpr int kThemeCount = static_cast<int>(sizeof(kThemes) / sizeof(kThemes[0]));

struct WindowConfig {
    bool alwaysOnTop = true;
    int columns = 4;
    int rows = 3;
    int buttonSize = 96;
    int iconScale = 45;          // % del tamaño del ícono relativo al botón (25 - 100), independiente de buttonSize
    int spacing = 8;
    double opacity = 0.95;
    std::string theme = "obsidian"; // ID en kThemes ("obsidian", "cyber", "titanium", "nord", ...)
    bool showSystemStats = true;
    bool minimizeToTray = false; // M-04: ✕ / Alt+F4 ocultan en la bandeja en vez de cerrar
    bool autoStart = false;      // M-07: registrar en HKCU\...\Run al iniciar Windows
    double uiScale = 1.0;        // M-14: zoom manual de la interfaz (0.75 - 2.0), además del DPI
    std::wstring toggleHotkey;   // M-17: atajo global para mostrar/ocultar el panel (vacío = desactivado)
    bool autoSwitchProfiles = true; // M-22: cambiar de perfil según la aplicación activa
};

struct AppConfig {
    WindowConfig window;
    std::vector<Profile> profiles;
    int activeProfileIndex = 0;
    int activePage = 0;          // M-24: página visible del perfil activo (estado de ejecución)
    int executingFeedbackMs = 800;

    // M-24: paginación (capacidad = huecos de la rejilla)
    int PageCapacity() const { return std::max(1, window.columns * window.rows); }
    int PageCount() const {
        int n = static_cast<int>(CurrentButtons().size());
        return std::max(1, (n + PageCapacity() - 1) / PageCapacity());
    }
    int PageOffset() const { return activePage * PageCapacity(); }

    // Métodos para acceder a los botones del perfil actual
    const std::vector<ButtonItem>& CurrentButtons() const {
        if (activeProfileIndex >= 0 && activeProfileIndex < static_cast<int>(profiles.size())) {
            return profiles[activeProfileIndex].buttons;
        }
        static const std::vector<ButtonItem> s_empty;
        return s_empty;
    }

    std::vector<ButtonItem>& CurrentButtons() {
        if (activeProfileIndex >= 0 && activeProfileIndex < static_cast<int>(profiles.size())) {
            return profiles[activeProfileIndex].buttons;
        }
        static std::vector<ButtonItem> s_empty;
        return s_empty;
    }
};

struct WindowSettings {
    int x = -1; // -1 indica autocentrado
    int y = -1;
    bool alwaysOnTop = true;
    int activeProfile = 0;
    std::map<std::string, bool> toggleStates; // M-05: id de botón -> estado ON/OFF
};

} // namespace sd
