#pragma once

#include "core/Types.h"
#include "ui/IconCache.h"
#include "core/HotkeyManager.h"
#include "exec/ActionRunner.h"
#include <windows.h>
#include <shellapi.h>
#include <string>

namespace sd {

class MainWindow {
public:
    // Nombres compartidos con main.cpp para la detección de instancia única (M-04)
    static constexpr const wchar_t* kWindowClassName = L"StreamDeckVirtualWindowClass";
    static constexpr const wchar_t* kShowInstanceMsgName = L"StreamDeckVirtual_ShowInstance";
    static constexpr const wchar_t* kSingleInstanceMutexName = L"StreamDeckVirtualMutex";
    static constexpr int kAppIconResId = 101; // IDI_TRAYICON en resources/app.rc

    MainWindow(HINSTANCE hInstance, const std::wstring& baseDir);
    ~MainWindow();

    static constexpr const wchar_t* kStartHiddenArg = L"--tray"; // M-07: usado en el arranque automático

    bool Initialize(bool startHidden = false);
    // Modo aislado (--multi-instance): no toca el registro de inicio de Windows
    void SetIsolatedMode(bool isolated) { m_isolated = isolated; }
    int RunMessageLoop();

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam);

    void OnPaint();
    void OnMouseMove(POINT pt);
    void OnLButtonDown(POINT pt);
    void OnLButtonUp(POINT pt);
    void OnRButtonUp(POINT screenPt);
    void OnTimer(UINT_PTR timerId);
    void OnCommand(WORD cmdId);

    void TriggerButton(int index, bool fromHotkey = false);
    bool RunButtonAction(const ButtonAction& action, int index, const ButtonItem& btn, bool fromHotkey, std::wstring& outError);
    HWND KeysTargetWindow(bool fromHotkey) const;       // M-15
    void OnActionResult(const ActionResult& result);    // M-15 / M-16
    void OnForegroundChanged(HWND hwnd);                // M-15 / M-22
    void AutoSwitchProfileFor(HWND hwnd);               // M-22
    static void CALLBACK WinEventProc(HWINEVENTHOOK hook, DWORD event, HWND hwnd, LONG idObject,
                                      LONG idChild, DWORD threadId, DWORD timeMs);
    void ReloadConfiguration(bool silent = false); // M-18: silent = recarga automática (sin diálogos)
    void CheckConfigFileChanged();                  // M-18
    unsigned long long ReadConfigStamp() const;     // M-18: fecha de modificación + tamaño
    void MarkConfigWritten();                       // M-18: tras escribir config.json desde la app
    void ToggleAlwaysOnTop();
    void SelectProfile(int profileIndex);
    void SelectTheme(int themeIndex);
    void SetPage(int page);              // M-24
    void OnDropFiles(HDROP drop);        // M-20
    int HitTestAbsolute(POINT pt) const; // M-24: índice real del botón bajo el punto (-1 si ninguno)
    void ApplyWindowLayout();
    void EnsureWindowOnScreen(); // M-13: recoloca el panel si quedó fuera de los monitores

    // M-14: DPI. Coordenadas lógicas = las de config.json a 96 DPI.
    void UpdateDpiScale(UINT dpi = 0);
    SIZE PhysicalWindowSize() const;
    POINT ToLogical(POINT clientPt) const;
    int LogicalWidth() const;
    void SaveWindowState();
    void UpdateBackdropEffect();
    void RegisterHotkeys();   // M-03
    void ApplyToggleStates(); // M-05: aplica settings.toggleStates (o defaultState) a los conmutadores

    // M-02: Drag & Drop
    void StartDrag(int index);
    void EndDrag(int targetIndex);
    void CancelDrag();

    // M-04: System Tray
    void AddTrayIcon();
    void RemoveTrayIcon();
    void UpdateTrayTooltip();
    void ShowFromTray();
    void HideToTray();
    void ShowTrayMenu();
    void ExitApplication();
    void TogglePanelVisibility(); // M-17

    HINSTANCE m_hInstance;
    HWND m_hwnd = nullptr;
    std::wstring m_baseDir;
    std::wstring m_configPath;
    std::wstring m_settingsPath;

    AppConfig m_config;
    WindowSettings m_settings;
    IconCache m_iconCache;
    HotkeyManager m_hotkeyManager; // M-03

    int m_hoveredIndex = -1;
    int m_pressedIndex = -1;
    int m_hoveredProfileIndex = -1;
    int m_hoveredProfileSwitch = 0; // M-28: parte del selector de perfil bajo el cursor
    bool m_hoveredPin = false;
    bool m_hoveredClose = false;
    bool m_trackingMouse = false;

    // M-02: Drag & Drop state
    bool m_dragging = false;
    int m_dragSourceIndex = -1;
    int m_dragTargetIndex = -1;
    POINT m_dragStartPt{ 0, 0 };
    POINT m_dragCursorPos{ 0, 0 };
    uint64_t m_pressStartTick = 0;

    // M-04: System Tray state
    NOTIFYICONDATAW m_trayIcon{};
    bool m_trayAdded = false;
    bool m_minimizedToTray = false;
    bool m_exiting = false;
    bool m_isolated = false;
    bool m_editorOpen = false;                 // M-18: no recargar mientras el Editor Visual está abierto
    bool m_confirmOpen = false;                // M-23: diálogo de confirmación abierto
    unsigned long long m_configStamp = 0;      // M-18: última versión conocida de config.json
    unsigned long long m_pendingStamp = 0;     // M-18: cambio detectado pendiente de estabilizarse
    double m_scale = 1.0; // M-14: (DPI / 96) × window.uiScale

    // M-15: última ventana de otra aplicación que tuvo el foco (destino de las acciones keys)
    HWINEVENTHOOK m_foregroundHook = nullptr;
    HWND m_lastExternalForeground = nullptr;
    static MainWindow* s_instance;

    // M-28: modo compacto / vertical
    void CycleProfile(int delta);
    void ShowProfileMenu();
    void RotatePanel();
    bool m_trayBalloonShown = false;
    HICON m_iconSmall = nullptr;
    HICON m_iconLarge = nullptr;
    UINT m_taskbarCreatedMsg = 0;
    UINT m_showInstanceMsg = 0;

    std::wstring m_statusMessage;
    int m_cpuPercent = 0;
    // M-21: estado de audio (solo se consulta si el perfil activo tiene botones de audio)
    bool m_audioKnown = false;
    int m_audioVolume = 0;
    bool m_audioMuted = false;
    bool m_micKnown = false;
    bool m_micMuted = false;
    void RefreshAudioState();
    int m_ramUsedMB = 0;

    static constexpr UINT_PTR kFeedbackTimerId = 1001;
    static constexpr UINT_PTR kAnimTimerId = 1002;
    static constexpr UINT_PTR kStatsTimerId = 1003;
    static constexpr UINT_PTR kConfigWatchTimerId = 1004; // M-18
    static constexpr UINT kConfigWatchMs = 1000;
    static constexpr UINT_PTR kFeedbackTickMs = 40;
    static constexpr UINT_PTR kAnimTickMs = 25; // ~40 FPS suave para el shimmer
    static constexpr UINT_PTR kStatsTickMs = 2000;

    // M-04
    static constexpr UINT WM_TRAYICON = WM_APP + 1;
    static constexpr UINT kTrayIconId = 1;

    enum MenuCommand : WORD {
        CmdReloadConfig = 2001,
        CmdToggleTopMost = 2002,
        CmdOpenConfigFile = 2003,
        CmdOpenLogFile = 2004,
        CmdExit = 2005,
        CmdOpenConfigEditor = 2006,
        CmdToggleAutoStart = 2007, // reservado para M-07
        CmdShowFromTray = 2008,
        CmdHideToTray = 2009,
        CmdExportProfile = 2010, // M-06
        CmdImportProfile = 2011, // M-06
        CmdEditButton = 2012,    // M-19
        CmdAddButtonHere = 2013, // M-19
        CmdRotatePanel = 2014    // M-28
    };

    // M-06
    void ExportActiveProfile();
    void OpenConfigEditor(int initialTab, int buttonIndex, bool addNewButton); // M-19
    int m_contextButtonIndex = -1; // M-19: botón bajo el cursor al abrir el menú contextual
    void ImportProfile();

    // M-07: Auto-inicio (HKCU\Software\Microsoft\Windows\CurrentVersion\Run)
    void ToggleAutoStart();
    bool IsAutoStartEnabled() const;
    void SyncAutoStart(); // aplica window.autoStart al registro y corrige rutas obsoletas
};

} // namespace sd
