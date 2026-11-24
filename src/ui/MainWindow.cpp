#include "ui/MainWindow.h"
#include "ui/GridEngine.h"
#include "ui/ConfigDialog.h"
#include "core/ConfigLoader.h"
#include "core/ConfigWriter.h"
#include "core/SettingsManager.h"
#include "core/Logger.h"
#include "core/ProfileIO.h"
#include "core/ButtonFactory.h"
#include <set>
#include "exec/ProcessLauncher.h"
#include "exec/ActionRunner.h"
#include "exec/AudioController.h"
#include <memory>
#include "utils/StringUtils.h"
#include "utils/SystemStats.h"
#include <windowsx.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <algorithm>

namespace sd {

namespace {

// ==========================================
// M-07: Helpers de registro para el auto-inicio
// ==========================================
constexpr const wchar_t* kRunKeyPath = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr const wchar_t* kRunValueName = L"StreamDeckVirtual";

std::wstring GetExecutablePath() {
    std::wstring buffer(MAX_PATH, L'\0');
    for (;;) {
        DWORD len = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (len == 0) return L"";
        if (len < buffer.size()) {
            buffer.resize(len);
            return buffer;
        }
        buffer.resize(buffer.size() * 2);
    }
}

// Comando registrado: ruta absoluta entre comillas + argumento para arrancar oculto en la bandeja
std::wstring BuildAutoStartCommand() {
    return L"\"" + GetExecutablePath() + L"\" " + MainWindow::kStartHiddenArg;
}

bool ReadAutoStartValue(std::wstring& outValue) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_QUERY_VALUE, &hKey) != ERROR_SUCCESS) return false;

    DWORD type = 0;
    DWORD size = 0;
    bool ok = false;
    if (RegQueryValueExW(hKey, kRunValueName, nullptr, &type, nullptr, &size) == ERROR_SUCCESS &&
        (type == REG_SZ || type == REG_EXPAND_SZ) && size > 0) {
        std::wstring value(size / sizeof(wchar_t) + 1, L'\0');
        if (RegQueryValueExW(hKey, kRunValueName, nullptr, nullptr,
                             reinterpret_cast<LPBYTE>(value.data()), &size) == ERROR_SUCCESS) {
            value.resize(wcsnlen(value.c_str(), value.size()));
            outValue = value;
            ok = true;
        }
    }
    RegCloseKey(hKey);
    return ok;
}

bool WriteAutoStartValue(const std::wstring& command) {
    HKEY hKey = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &hKey, nullptr) != ERROR_SUCCESS) {
        return false;
    }
    LSTATUS st = RegSetValueExW(hKey, kRunValueName, 0, REG_SZ, reinterpret_cast<const BYTE*>(command.c_str()),
                                static_cast<DWORD>((command.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(hKey);
    return st == ERROR_SUCCESS;
}

bool DeleteAutoStartValue() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_SET_VALUE, &hKey) != ERROR_SUCCESS) return true;
    LSTATUS st = RegDeleteValueW(hKey, kRunValueName);
    RegCloseKey(hKey);
    return st == ERROR_SUCCESS || st == ERROR_FILE_NOT_FOUND;
}

} // namespace

MainWindow::MainWindow(HINSTANCE hInstance, const std::wstring& baseDir)
    : m_hInstance(hInstance),
      m_baseDir(baseDir),
      m_configPath(baseDir + L"\\config.json"),
      m_settingsPath(baseDir + L"\\settings.json") {
    // M-04: mensajes registrados (reinicio de explorer.exe y segunda instancia)
    m_taskbarCreatedMsg = RegisterWindowMessageW(L"TaskbarCreated");
    m_showInstanceMsg = RegisterWindowMessageW(kShowInstanceMsgName);
}

MainWindow::~MainWindow() {
    RemoveTrayIcon();
    if (m_iconSmall) DestroyIcon(m_iconSmall);
    if (m_iconLarge) DestroyIcon(m_iconLarge);
    m_iconCache.Shutdown();
}

// M-13: Devuelve una posición válida para una ventana de tamaño `size` que se quiere colocar en `pos`.
// Si no cae en ningún monitor, se centra en el principal; si sobresale del área de trabajo, se mete dentro.
static POINT FitToWorkArea(POINT pos, SIZE size) {
    RECT wanted{ pos.x, pos.y, pos.x + size.cx, pos.y + size.cy };
    HMONITOR mon = MonitorFromRect(&wanted, MONITOR_DEFAULTTONULL);
    bool offScreen = (mon == nullptr);
    if (offScreen) {
        mon = MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
    }

    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(mon, &mi)) return pos;
    const RECT& work = mi.rcWork;

    if (offScreen) {
        return POINT{ work.left + ((work.right - work.left) - size.cx) / 2,
                      work.top + ((work.bottom - work.top) - size.cy) / 2 };
    }

    POINT fitted = pos;
    if (fitted.x + size.cx > work.right) fitted.x = work.right - size.cx;
    if (fitted.y + size.cy > work.bottom) fitted.y = work.bottom - size.cy;
    if (fitted.x < work.left) fitted.x = work.left;
    if (fitted.y < work.top) fitted.y = work.top;
    return fitted;
}

MainWindow* MainWindow::s_instance = nullptr;

bool MainWindow::Initialize(bool startHidden) {
    m_iconCache.Init();

    std::wstring fatalError;
    if (!ConfigLoader::LoadFromFile(m_configPath, m_baseDir, m_config, fatalError)) {
        MessageBoxW(nullptr, fatalError.c_str(), L"Stream Deck Virtual - Error de Configuracion", MB_ICONERROR | MB_OK);
        return false;
    }

    if (SettingsManager::Load(m_settingsPath, m_settings)) {
        if (!m_config.profiles.empty()) {
            m_config.activeProfileIndex = std::clamp(m_settings.activeProfile, 0, static_cast<int>(m_config.profiles.size()) - 1);
        }
    } else {
        m_settings.alwaysOnTop = m_config.window.alwaysOnTop;
        m_settings.activeProfile = 0;
    }

    // M-05: restaurar estados ON/OFF de los conmutadores
    ApplyToggleStates();

    const wchar_t* className = kWindowClassName;

    // M-04: icono de la aplicación (recurso IDI_TRAYICON)
    m_iconSmall = static_cast<HICON>(LoadImageW(m_hInstance, MAKEINTRESOURCEW(kAppIconResId), IMAGE_ICON,
                                                GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0));
    m_iconLarge = static_cast<HICON>(LoadImageW(m_hInstance, MAKEINTRESOURCEW(kAppIconResId), IMAGE_ICON,
                                                GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), 0));

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MainWindow::WindowProc;
    wc.hInstance = m_hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = m_iconLarge;
    wc.hIconSm = m_iconSmall;
    wc.lpszClassName = className;

    if (!RegisterClassExW(&wc)) {
        Logger::Instance().Error("Fallo RegisterClassExW.");
        return false;
    }

    SIZE winSize = GridEngine::CalculateWindowSize(m_config.window);
    int posX = m_settings.x;
    int posY = m_settings.y;

    if (posX == -1 || posY == -1) {
        int screenW = GetSystemMetrics(SM_CXSCREEN);
        int screenH = GetSystemMetrics(SM_CYSCREEN);
        posX = (screenW - winSize.cx) / 2;
        posY = (screenH - winSize.cy) / 2;
    } else {
        // M-13: la posición guardada puede pertenecer a un monitor que ya no existe
        POINT fitted = FitToWorkArea(POINT{ posX, posY }, winSize);
        if (fitted.x != posX || fitted.y != posY) {
            Logger::Instance().Info("Posicion guardada fuera de pantalla; panel recolocado.");
        }
        posX = fitted.x;
        posY = fitted.y;
    }

    DWORD exStyle = WS_EX_TOOLWINDOW | WS_EX_LAYERED;
    if (m_settings.alwaysOnTop) {
        exStyle |= WS_EX_TOPMOST;
    }

    m_hwnd = CreateWindowExW(
        exStyle,
        className,
        L"Stream Deck Virtual",
        WS_POPUP,
        posX, posY,
        winSize.cx, winSize.cy,
        nullptr,
        nullptr,
        m_hInstance,
        this
    );

    if (!m_hwnd) {
        Logger::Instance().Error("Fallo CreateWindowExW.");
        return false;
    }

    // M-20: aceptar archivos arrastrados desde el Explorador
    DragAcceptFiles(m_hwnd, TRUE);
    // Si la app se ejecuta elevada, permitir el arrastre desde un Explorador sin privilegios (UIPI)
    ChangeWindowMessageFilterEx(m_hwnd, WM_DROPFILES, MSGFLT_ALLOW, nullptr);
    ChangeWindowMessageFilterEx(m_hwnd, WM_COPYDATA, MSGFLT_ALLOW, nullptr);
    ChangeWindowMessageFilterEx(m_hwnd, 0x0049 /* WM_COPYGLOBALDATA */, MSGFLT_ALLOW, nullptr);

    // M-14: ajustar el tamaño físico al DPI del monitor donde se creó la ventana
    UpdateDpiScale();
    {
        SIZE phys = PhysicalWindowSize();
        SetWindowPos(m_hwnd, nullptr, 0, 0, phys.cx, phys.cy, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        EnsureWindowOnScreen();
    }

    // Activar efectos modernos de Windows 11 (Mica / Dark Mode / Rounded Corners)
    UpdateBackdropEffect();

    // Actualizar telemetría inicial y timer de estadísticas
    utils::SystemStats::Instance().Update();
    m_cpuPercent = utils::SystemStats::Instance().GetCpuUsagePercent();
    m_ramUsedMB = utils::SystemStats::Instance().GetRamUsedMB();
    SetTimer(m_hwnd, kStatsTimerId, static_cast<UINT>(kStatsTickMs), nullptr);

    // M-18: vigilar cambios de config.json hechos con cualquier editor
    m_configStamp = ReadConfigStamp();
    SetTimer(m_hwnd, kConfigWatchTimerId, kConfigWatchMs, nullptr);

    // M-03: Registrar hotkeys globales del perfil activo
    RegisterHotkeys();

    // M-15: seguir la ventana activa de otras aplicaciones (destino de las acciones "keys")
    s_instance = this;
    m_foregroundHook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr,
                                       &MainWindow::WinEventProc, 0, 0,
                                       WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    OnForegroundChanged(GetForegroundWindow());

    // M-04: Icono en la bandeja del sistema
    AddTrayIcon();

    // M-07: sincronizar el registro con window.autoStart (corrige la ruta si el .exe se movió)
    SyncAutoStart();

    if (startHidden && m_trayAdded) {
        // Arranque automático con Windows: quedarse en la bandeja
        m_minimizedToTray = true;
        Logger::Instance().Info("Iniciado oculto en la bandeja del sistema.");
    } else {
        ShowWindow(m_hwnd, SW_SHOW);
        UpdateWindow(m_hwnd);
    }
    return true;
}

// ==========================================
// M-07: Auto-inicio con Windows
// ==========================================
bool MainWindow::IsAutoStartEnabled() const {
    std::wstring value;
    return ReadAutoStartValue(value) && !value.empty();
}

void MainWindow::SyncAutoStart() {
    if (m_isolated) return; // copia de pruebas: no modificar el inicio de Windows
    std::wstring current;
    bool exists = ReadAutoStartValue(current);

    if (m_config.window.autoStart) {
        std::wstring expected = BuildAutoStartCommand();
        if (!exists || _wcsicmp(current.c_str(), expected.c_str()) != 0) {
            if (WriteAutoStartValue(expected)) {
                Logger::Instance().LogW(LogLevel::Info, exists
                    ? L"Ruta de auto-inicio actualizada: " + expected
                    : L"Auto-inicio registrado: " + expected);
            } else {
                Logger::Instance().Error("No se pudo escribir la clave de auto-inicio en el registro.");
            }
        }
    } else if (exists) {
        if (DeleteAutoStartValue()) {
            Logger::Instance().Info("Auto-inicio eliminado del registro (autoStart = false).");
        }
    }
}

void MainWindow::ToggleAutoStart() {
    bool enable = !IsAutoStartEnabled();
    bool ok = enable ? WriteAutoStartValue(BuildAutoStartCommand()) : DeleteAutoStartValue();
    if (!ok) {
        MessageBoxW(m_hwnd, L"No se pudo modificar el registro de inicio de Windows.", L"Iniciar con Windows",
                    MB_ICONERROR | MB_OK);
        return;
    }

    // Persistir la preferencia en config.json
    m_config.window.autoStart = enable;
    ConfigWriter::WriteToFile(m_configPath, m_config);
    MarkConfigWritten(); // M-18

    m_statusMessage = enable ? L"Se iniciará con Windows (oculto en la bandeja)" : L"Inicio automático desactivado";
    Logger::Instance().Info(enable ? "Auto-inicio activado por el usuario." : "Auto-inicio desactivado por el usuario.");
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

// ==========================================
// M-04: System Tray
// ==========================================
void MainWindow::AddTrayIcon() {
    if (!m_hwnd || m_trayAdded) return;

    m_trayIcon = NOTIFYICONDATAW{};
    m_trayIcon.cbSize = sizeof(m_trayIcon);
    m_trayIcon.hWnd = m_hwnd;
    m_trayIcon.uID = kTrayIconId;
    m_trayIcon.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    m_trayIcon.uCallbackMessage = WM_TRAYICON;
    m_trayIcon.hIcon = m_iconSmall ? m_iconSmall : LoadIconW(nullptr, IDI_APPLICATION);

    std::wstring tip = L"Stream Deck Virtual";
    if (m_config.activeProfileIndex >= 0 && m_config.activeProfileIndex < static_cast<int>(m_config.profiles.size())) {
        tip += L" — " + m_config.profiles[m_config.activeProfileIndex].name;
    }
    lstrcpynW(m_trayIcon.szTip, tip.c_str(), ARRAYSIZE(m_trayIcon.szTip));

    if (Shell_NotifyIconW(NIM_ADD, &m_trayIcon)) {
        m_trayAdded = true;
    } else {
        Logger::Instance().Warn("No se pudo agregar el icono a la bandeja del sistema.");
    }
}

void MainWindow::RemoveTrayIcon() {
    if (!m_trayAdded) return;
    Shell_NotifyIconW(NIM_DELETE, &m_trayIcon);
    m_trayAdded = false;
}

void MainWindow::UpdateTrayTooltip() {
    if (!m_trayAdded) return;
    std::wstring tip = L"Stream Deck Virtual";
    if (m_config.activeProfileIndex >= 0 && m_config.activeProfileIndex < static_cast<int>(m_config.profiles.size())) {
        tip += L" — " + m_config.profiles[m_config.activeProfileIndex].name;
    }
    m_trayIcon.uFlags = NIF_TIP;
    lstrcpynW(m_trayIcon.szTip, tip.c_str(), ARRAYSIZE(m_trayIcon.szTip));
    Shell_NotifyIconW(NIM_MODIFY, &m_trayIcon);
}

void MainWindow::ShowFromTray() {
    if (!m_hwnd) return;
    m_minimizedToTray = false;
    ShowWindow(m_hwnd, SW_SHOW);
    if (IsIconic(m_hwnd)) ShowWindow(m_hwnd, SW_RESTORE);
    HWND insertAfter = m_settings.alwaysOnTop ? HWND_TOPMOST : HWND_TOP;
    SetWindowPos(m_hwnd, insertAfter, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    SetForegroundWindow(m_hwnd);
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::HideToTray() {
    if (!m_hwnd) return;
    if (m_dragging) CancelDrag();
    if (!m_trayAdded) AddTrayIcon();
    SaveWindowState();
    ShowWindow(m_hwnd, SW_HIDE);
    m_minimizedToTray = true;

    // Aviso informativo solo la primera vez por sesión
    if (m_trayAdded && !m_trayBalloonShown) {
        m_trayBalloonShown = true;
        m_trayIcon.uFlags = NIF_INFO;
        m_trayIcon.dwInfoFlags = NIIF_INFO;
        lstrcpynW(m_trayIcon.szInfoTitle, L"Stream Deck Virtual", ARRAYSIZE(m_trayIcon.szInfoTitle));
        lstrcpynW(m_trayIcon.szInfo, L"Sigue ejecutándose en la bandeja. Doble clic para mostrar el panel.",
                  ARRAYSIZE(m_trayIcon.szInfo));
        Shell_NotifyIconW(NIM_MODIFY, &m_trayIcon);
        m_trayIcon.szInfo[0] = L'\0';
    }
}

void MainWindow::ShowTrayMenu() {
    HMENU menu = CreatePopupMenu();
    if (!menu) return;

    AppendMenuW(menu, MF_STRING, CmdShowFromTray, L"Mostrar panel");
    SetMenuDefaultItem(menu, CmdShowFromTray, FALSE);
    AppendMenuW(menu, MF_STRING, CmdReloadConfig, L"Recargar config.json");
    AppendMenuW(menu, MF_STRING | (IsAutoStartEnabled() ? MF_CHECKED : MF_UNCHECKED),
                CmdToggleAutoStart, L"Iniciar con Windows");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, CmdExit, L"Salir");

    POINT pt{};
    GetCursorPos(&pt);
    SetForegroundWindow(m_hwnd);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, m_hwnd, nullptr);
    PostMessageW(m_hwnd, WM_NULL, 0, 0);
    DestroyMenu(menu);
}

void MainWindow::ExitApplication() {
    m_exiting = true;
    if (m_hwnd) DestroyWindow(m_hwnd);
}

void MainWindow::RegisterHotkeys() {
    if (!m_hwnd) return;
    m_hotkeyManager.RegisterAll(m_hwnd, m_config);

    int failed = 0;
    for (const auto& btn : m_config.CurrentButtons()) {
        if (btn.hotkeyFailed) ++failed;
    }
    // M-17: atajo global del panel (se registra después: RegisterAll limpia todos los ids)
    bool panelOk = m_hotkeyManager.RegisterPanelHotkey(m_hwnd, m_config.window.toggleHotkey);

    if (failed > 0) {
        m_statusMessage = L"⚠ " + std::to_wstring(failed) + L" atajo(s) no se pudieron registrar (ver log)";
    } else if (!panelOk) {
        m_statusMessage = L"⚠ No se pudo registrar el atajo del panel " + m_config.window.toggleHotkey + L" (ver log)";
    }
}

void MainWindow::TogglePanelVisibility() {
    // Oculto o detrás de otras ventanas -> mostrar al frente; visible y activo -> ocultar en la bandeja
    if (!IsWindowVisible(m_hwnd) || m_minimizedToTray || GetForegroundWindow() != m_hwnd) {
        ShowFromTray();
    } else {
        HideToTray();
    }
}

void MainWindow::UpdateBackdropEffect() {
    if (!m_hwnd) return;

    // Opacidad de ventana
    BYTE alpha = static_cast<BYTE>(std::clamp(m_config.window.opacity, 0.2, 1.0) * 255.0);
    SetLayeredWindowAttributes(m_hwnd, 0, alpha, LWA_ALPHA);

    // Windows 11 Immersive Dark Mode (20): adaptado según si el tema es claro u oscuro
    BOOL darkMode = (m_config.window.theme != "pearl") ? TRUE : FALSE;
    DwmSetWindowAttribute(m_hwnd, 20, &darkMode, sizeof(darkMode));

    // Windows 11 Rounded Corners (33) -> DWMWCP_ROUND (2)
    DWORD cornerPref = 2;
    DwmSetWindowAttribute(m_hwnd, 33, &cornerPref, sizeof(cornerPref));

    // Windows 11 System Backdrop (38) -> DWMSBT_TRANSIENTWINDOW (Acrylic = 3) o DWMSBT_TABBEDWINDOW (Mica Alt = 4)
    DWORD backdropType = 3;
    DwmSetWindowAttribute(m_hwnd, 38, &backdropType, sizeof(backdropType));
}

int MainWindow::RunMessageLoop() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK MainWindow::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    MainWindow* self = nullptr;
    if (uMsg == WM_NCCREATE) {
        auto* createStruct = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<MainWindow*>(createStruct->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hwnd = hwnd;
    } else {
        self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self) {
        return self->HandleMessage(uMsg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

LRESULT MainWindow::HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) {
    // M-04: mensajes registrados dinámicamente (no pueden ir en el switch)
    if (m_taskbarCreatedMsg != 0 && uMsg == m_taskbarCreatedMsg) {
        // explorer.exe se reinició: volver a añadir el icono de la bandeja
        m_trayAdded = false;
        AddTrayIcon();
        return 0;
    }
    if (m_showInstanceMsg != 0 && uMsg == m_showInstanceMsg) {
        // Una segunda instancia pidió mostrar esta ventana
        ShowFromTray();
        return 0;
    }

    switch (uMsg) {
        case WM_TRAYICON:
            if (LOWORD(lParam) == WM_LBUTTONDBLCLK) {
                ShowFromTray();
            } else if (LOWORD(lParam) == WM_RBUTTONUP || LOWORD(lParam) == WM_CONTEXTMENU) {
                ShowTrayMenu();
            }
            return 0;

        case WM_CLOSE:
            // M-04: con minimizeToTray, cerrar (✕ / Alt+F4) solo oculta el panel
            if (m_config.window.minimizeToTray && !m_exiting) {
                HideToTray();
                return 0;
            }
            DestroyWindow(m_hwnd);
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT:
            OnPaint();
            return 0;

        case WM_NCHITTEST: {
            POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            ScreenToClient(m_hwnd, &pt);
            pt = ToLogical(pt); // M-14

            int winWidth = LogicalWidth(); // M-14

            // Comprobar si está en el área arrastrable del header
            if (GridEngine::IsInHeaderDraggableArea(m_config, winWidth, pt)) {
                return HTCAPTION;
            }
            return HTCLIENT;
        }

        case WM_MOUSEMOVE: {
            POINT pt = ToLogical(POINT{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) }); // M-14
            OnMouseMove(pt);
            return 0;
        }

        case WM_DROPFILES:
            OnDropFiles(reinterpret_cast<HDROP>(wParam)); // M-20
            return 0;

        case WM_MOUSEWHEEL: {
            if (m_dragging) return 0;
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            // M-28: sobre la cabecera (pestañas o selector) la rueda cambia de perfil
            POINT wheelPt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            ScreenToClient(m_hwnd, &wheelPt);
            wheelPt = ToLogical(wheelPt);
            if (wheelPt.y >= 0 && wheelPt.y < GridEngine::HeaderHeight(m_config.window) && m_config.profiles.size() > 1) {
                CycleProfile(delta > 0 ? -1 : 1);
                return 0;
            }
            // M-24: la rueda cambia de página
            if (m_config.PageCount() > 1) {
                SetPage(m_config.activePage + (delta > 0 ? -1 : 1));
            }
            return 0;
        }

        case WM_MOUSELEAVE: {
            m_trackingMouse = false;
            if (!m_dragging) {
                auto& buttons = m_config.CurrentButtons();
                if (m_hoveredIndex >= 0 && m_hoveredIndex < static_cast<int>(buttons.size())) {
                    auto& btn = buttons[m_hoveredIndex];
                    if (btn.state == ButtonState::Hover || btn.state == ButtonState::Pressed) {
                        btn.state = btn.isValid ? ButtonState::Idle : ButtonState::Error;
                    }
                }
                m_hoveredIndex = -1;
                m_pressedIndex = -1;
                m_hoveredProfileIndex = -1;
                m_hoveredProfileSwitch = 0; // M-28
                m_hoveredPin = false;
                m_hoveredClose = false;
                InvalidateRect(m_hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            POINT pt = ToLogical(POINT{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) }); // M-14
            OnLButtonDown(pt);
            return 0;
        }

        case WM_LBUTTONUP: {
            POINT pt = ToLogical(POINT{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) }); // M-14
            OnLButtonUp(pt);
            return 0;
        }

        case WM_RBUTTONUP: {
            POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            ClientToScreen(m_hwnd, &pt);
            OnRButtonUp(pt);
            return 0;
        }

        case WM_TIMER:
            OnTimer(wParam);
            return 0;

        case WM_COMMAND:
            OnCommand(LOWORD(wParam));
            return 0;

        case WM_SETCURSOR:
            if (m_dragging) {
                SetCursor(LoadCursorW(nullptr, IDC_HAND));
                return TRUE;
            }
            return DefWindowProcW(m_hwnd, uMsg, wParam, lParam);

        case WM_KEYDOWN:
            if (wParam == VK_ESCAPE && m_dragging) {
                CancelDrag();
                return 0;
            }
            return DefWindowProcW(m_hwnd, uMsg, wParam, lParam);

        case WM_HOTKEY: {
            // M-17: atajo del panel
            if (static_cast<int>(wParam) == HotkeyManager::kPanelHotkeyId) {
                TogglePanelVisibility();
                return 0;
            }
            // M-03: Atajo global -> disparar botón del perfil activo
            int index = m_hotkeyManager.ButtonIndexFromId(static_cast<int>(wParam));
            if (index >= 0) {
                TriggerButton(index, true);
            }
            return 0;
        }

        case WM_EXITSIZEMOVE:
            SaveWindowState();
            return 0;

        case WM_DPICHANGED: {
            // M-14: el panel pasó a un monitor con otro escalado
            UpdateDpiScale(LOWORD(wParam));
            const RECT* suggested = reinterpret_cast<const RECT*>(lParam);
            SIZE phys = PhysicalWindowSize();
            SetWindowPos(m_hwnd, nullptr, suggested->left, suggested->top, phys.cx, phys.cy,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            InvalidateRect(m_hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_DISPLAYCHANGE:
            // M-13: cambió la resolución o se desconectó un monitor
            EnsureWindowOnScreen();
            return 0;

        case ActionRunner::kResultMessage: {
            // M-15 / M-16: resultado de una acción ejecutada en un hilo de trabajo
            std::unique_ptr<ActionResult> result(reinterpret_cast<ActionResult*>(lParam));
            if (result) OnActionResult(*result);
            return 0;
        }

        case WM_DESTROY:
            if (m_foregroundHook) {
                UnhookWinEvent(m_foregroundHook);
                m_foregroundHook = nullptr;
            }
            s_instance = nullptr;
            m_hotkeyManager.UnregisterAll();
            RemoveTrayIcon();
            SaveWindowState();
            KillTimer(m_hwnd, kFeedbackTimerId);
            KillTimer(m_hwnd, kAnimTimerId);
            KillTimer(m_hwnd, kStatsTimerId);
            KillTimer(m_hwnd, kConfigWatchTimerId);
            PostQuitMessage(0);
            return 0;

        default:
            return DefWindowProcW(m_hwnd, uMsg, wParam, lParam);
    }
}

void MainWindow::OnPaint() {
    PAINTSTRUCT ps{};
    HDC hdc = BeginPaint(m_hwnd, &ps);

    RECT clientRect{};
    GetClientRect(m_hwnd, &clientRect);
    int width = clientRect.right - clientRect.left;
    int height = clientRect.bottom - clientRect.top;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, width, height);
    HGDIOBJ oldBitmap = SelectObject(memDC, memBitmap);

    RenderContext ctx;
    ctx.hoveredButtonIndex = m_hoveredIndex;
    ctx.pressedButtonIndex = m_pressedIndex;
    ctx.hoveredProfileIndex = m_hoveredProfileIndex;
    ctx.hoveredProfileSwitch = m_hoveredProfileSwitch; // M-28
    ctx.hoveredPin = m_hoveredPin;
    ctx.hoveredClose = m_hoveredClose;
    ctx.isPinned = m_settings.alwaysOnTop;
    ctx.statusMessage = m_statusMessage;
    ctx.cpuPercent = m_cpuPercent;
    ctx.ramUsedMB = m_ramUsedMB;
    ctx.isDragging = m_dragging;
    ctx.dragSourceIndex = m_dragSourceIndex;
    ctx.dragTargetIndex = m_dragTargetIndex;
    ctx.dragCursorPos = m_dragCursorPos;
    ctx.audioKnown = m_audioKnown;     // M-21
    ctx.audioVolume = m_audioVolume;
    ctx.audioMuted = m_audioMuted;
    ctx.micKnown = m_micKnown;
    ctx.micMuted = m_micMuted;

    GridEngine::Render(memDC, clientRect, m_config, m_baseDir, m_iconCache, ctx);

    BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);

    SelectObject(memDC, oldBitmap);
    DeleteObject(memBitmap);
    DeleteDC(memDC);

    EndPaint(m_hwnd, &ps);
}

void MainWindow::OnMouseMove(POINT pt) {
    if (!m_trackingMouse) {
        TRACKMOUSEEVENT tme{};
        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = m_hwnd;
        TrackMouseEvent(&tme);
        m_trackingMouse = true;
    }

    // M-02: Manejo de arrastre en curso
    if (m_dragging) {
        m_dragCursorPos = pt;
        int newTarget = HitTestAbsolute(pt);
        if (newTarget != m_dragTargetIndex) {
            m_dragTargetIndex = newTarget;
        }
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return;
    }

    // M-02: Comprobar umbral para iniciar arrastre
    if (m_pressedIndex >= 0) {
        int dx = pt.x - m_dragStartPt.x;
        int dy = pt.y - m_dragStartPt.y;
        uint64_t elapsed = GetTickCount64() - m_pressStartTick;

        if ((dx * dx + dy * dy >= 25) || (elapsed >= 300)) {
            auto& buttons = m_config.CurrentButtons();
            if (m_pressedIndex < static_cast<int>(buttons.size())) {
                if (buttons[m_pressedIndex].state != ButtonState::Executing) {
                    StartDrag(m_pressedIndex);
                    return;
                }
            }
        }
    }

    int winWidth = LogicalWidth(); // M-14

    bool needsRepaint = false;

    // 1. Hover en Pestañas de Perfiles
    int hitTab = GridEngine::HitTestProfileTab(m_config, winWidth, pt);
    if (hitTab != m_hoveredProfileIndex) {
        m_hoveredProfileIndex = hitTab;
        needsRepaint = true;
    }

    // 1b. M-28: hover en el selector de perfil del modo compacto
    int hitSwitch = GridEngine::HitTestProfileSwitch(m_config, pt);
    if (hitSwitch != m_hoveredProfileSwitch) {
        m_hoveredProfileSwitch = hitSwitch;
        needsRepaint = true;
    }

    // 2. Hover en Pin
    RECT rPin = GridEngine::GetPinButtonRect(winWidth);
    bool pinHover = PtInRect(&rPin, pt) != FALSE;
    if (pinHover != m_hoveredPin) {
        m_hoveredPin = pinHover;
        needsRepaint = true;
    }

    // 3. Hover en Cerrar
    RECT rClose = GridEngine::GetCloseButtonRect(winWidth);
    bool closeHover = PtInRect(&rClose, pt) != FALSE;
    if (closeHover != m_hoveredClose) {
        m_hoveredClose = closeHover;
        needsRepaint = true;
    }

    // 4. Hover en Botones de Rejilla
    auto& buttons = m_config.CurrentButtons();
    int hitBtn = HitTestAbsolute(pt);

    if (hitBtn != m_hoveredIndex) {
        if (m_hoveredIndex >= 0 && m_hoveredIndex < static_cast<int>(buttons.size())) {
            auto& prevBtn = buttons[m_hoveredIndex];
            if (prevBtn.state == ButtonState::Hover || prevBtn.state == ButtonState::Pressed) {
                prevBtn.state = prevBtn.isValid ? ButtonState::Idle : ButtonState::Error;
            }
        }

        m_hoveredIndex = hitBtn;
        if (m_hoveredIndex >= 0 && m_hoveredIndex < static_cast<int>(buttons.size())) {
            auto& currBtn = buttons[m_hoveredIndex];
            if (currBtn.state != ButtonState::Executing && currBtn.isValid) {
                currBtn.state = (m_pressedIndex == m_hoveredIndex) ? ButtonState::Pressed : ButtonState::Hover;
            }
        }
        needsRepaint = true;
    }

    if (needsRepaint) {
        InvalidateRect(m_hwnd, nullptr, FALSE);
    }
}

void MainWindow::OnLButtonDown(POINT pt) {
    int winWidth = LogicalWidth(); // M-14

    // Clic en Cerrar
    RECT rClose = GridEngine::GetCloseButtonRect(winWidth);
    if (PtInRect(&rClose, pt)) {
        PostMessageW(m_hwnd, WM_CLOSE, 0, 0);
        return;
    }

    // Clic en Pin Always on Top
    RECT rPin = GridEngine::GetPinButtonRect(winWidth);
    if (PtInRect(&rPin, pt)) {
        ToggleAlwaysOnTop();
        return;
    }

    // Clic en Pestaña de Perfil
    int hitTab = GridEngine::HitTestProfileTab(m_config, winWidth, pt);
    if (hitTab >= 0 && hitTab != m_config.activeProfileIndex) {
        SelectProfile(hitTab);
        return;
    }

    // M-28: selector de perfil del modo compacto
    switch (GridEngine::HitTestProfileSwitch(m_config, pt)) {
        case GridEngine::SwitchPrev:  CycleProfile(-1); return;
        case GridEngine::SwitchNext:  CycleProfile(1); return;
        case GridEngine::SwitchLabel: ShowProfileMenu(); return;
        default: break;
    }

    // M-24: flechas de página en el pie
    if (m_config.PageCount() > 1) {
        RECT rPrev = GridEngine::GetPagePrevRect(m_config.window);
        RECT rNext = GridEngine::GetPageNextRect(m_config.window);
        if (PtInRect(&rPrev, pt)) { SetPage(m_config.activePage - 1); return; }
        if (PtInRect(&rNext, pt)) { SetPage(m_config.activePage + 1); return; }
    }

    // Clic en Botón de Rejilla
    auto& buttons = m_config.CurrentButtons();
    int hitBtn = HitTestAbsolute(pt);
    if (hitBtn >= 0) {
        auto& btn = buttons[hitBtn];
        if (btn.state == ButtonState::Executing) return; // Anti-doble clic

        m_pressedIndex = hitBtn;
        m_pressStartTick = GetTickCount64();
        m_dragStartPt = pt;
        m_dragCursorPos = pt;

        if (btn.isValid) {
            btn.state = ButtonState::Pressed;
            InvalidateRect(m_hwnd, nullptr, FALSE);
        }
        SetCapture(m_hwnd);
    }
}

void MainWindow::OnLButtonUp(POINT pt) {
    if (m_dragging) {
        int hit = HitTestAbsolute(pt);
        EndDrag(hit);
        return;
    }

    if (GetCapture() == m_hwnd) {
        ReleaseCapture();
    }

    if (m_pressedIndex >= 0) {
        int releasedIndex = m_pressedIndex;
        m_pressedIndex = -1;

        auto& buttons = m_config.CurrentButtons();
        int hit = HitTestAbsolute(pt);

        if (hit == releasedIndex) {
            TriggerButton(releasedIndex);
        } else if (releasedIndex < static_cast<int>(buttons.size())) {
            auto& btn = buttons[releasedIndex];
            if (btn.state == ButtonState::Pressed) {
                btn.state = btn.isValid ? ButtonState::Idle : ButtonState::Error;
                InvalidateRect(m_hwnd, nullptr, FALSE);
            }
        }
    }
}

void MainWindow::StartDrag(int index) {
    auto& buttons = m_config.CurrentButtons();
    if (index < 0 || index >= static_cast<int>(buttons.size())) return;

    m_dragging = true;
    m_dragSourceIndex = index;
    m_dragTargetIndex = index;
    m_statusMessage = L"Reordenando: " + buttons[index].label + L" (suelta en otro botón, ESC para cancelar)";
    SetCursor(LoadCursorW(nullptr, IDC_HAND));
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::EndDrag(int targetIndex) {
    auto& buttons = m_config.CurrentButtons();
    if (m_dragSourceIndex >= 0 && targetIndex >= 0 &&
        targetIndex < static_cast<int>(buttons.size()) &&
        m_dragSourceIndex != targetIndex) {
        std::swap(buttons[m_dragSourceIndex], buttons[targetIndex]);
        ConfigWriter::WriteToFile(m_configPath, m_config);
        MarkConfigWritten(); // M-18
        RegisterHotkeys(); // M-03: los índices de botón han cambiado
        m_statusMessage = L"Botones reordenados con éxito";
    } else {
        m_statusMessage = L"Listo • Stream Deck Virtual activo";
    }

    if (m_dragSourceIndex >= 0 && m_dragSourceIndex < static_cast<int>(buttons.size())) {
        auto& btn = buttons[m_dragSourceIndex];
        btn.state = btn.isValid ? ButtonState::Idle : ButtonState::Error;
    }

    m_dragging = false;
    m_dragSourceIndex = -1;
    m_dragTargetIndex = -1;
    m_pressedIndex = -1;

    if (GetCapture() == m_hwnd) {
        ReleaseCapture();
    }
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::CancelDrag() {
    if (!m_dragging) return;

    auto& buttons = m_config.CurrentButtons();
    if (m_dragSourceIndex >= 0 && m_dragSourceIndex < static_cast<int>(buttons.size())) {
        auto& btn = buttons[m_dragSourceIndex];
        btn.state = btn.isValid ? ButtonState::Idle : ButtonState::Error;
    }

    m_dragging = false;
    m_dragSourceIndex = -1;
    m_dragTargetIndex = -1;
    m_pressedIndex = -1;

    if (GetCapture() == m_hwnd) {
        ReleaseCapture();
    }
    m_statusMessage = L"Reordenamiento cancelado";
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::TriggerButton(int index, bool fromHotkey) {
    auto& buttons = m_config.CurrentButtons();
    if (index < 0 || index >= static_cast<int>(buttons.size())) return;

    if (m_confirmOpen) return; // M-23: ya hay una confirmación pendiente
    if (buttons[index].state == ButtonState::Executing || buttons[index].running) return;

    // M-23: confirmación opcional (botones peligrosos)
    if (buttons[index].confirm && buttons[index].isValid) {
        const std::string idBefore = buttons[index].id;
        const int profileBefore = m_config.activeProfileIndex;
        std::wstring label = buttons[index].label.empty() ? L"este botón" : buttons[index].label;
        m_confirmOpen = true;
        int answer = MessageBoxW(m_hwnd, (L"¿Ejecutar «" + label + L"»?").c_str(), L"Confirmar acción",
                                 MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2 | MB_TOPMOST | MB_SETFOREGROUND);
        m_confirmOpen = false;
        if (answer != IDYES) {
            m_statusMessage = L"Acción cancelada: " + label;
            InvalidateRect(m_hwnd, nullptr, FALSE);
            return;
        }
        // La configuración pudo cambiar mientras el diálogo estaba abierto
        auto& current = m_config.CurrentButtons();
        if (m_config.activeProfileIndex != profileBefore || index >= static_cast<int>(current.size()) ||
            current[index].id != idBefore) {
            return;
        }
    }

    auto& btn = m_config.CurrentButtons()[index];
    std::wstring errorMsg;
    bool ok = false;

    if (btn.isValid && btn.action.type == ActionType::Toggle) {
        // M-05: alternar estado y ejecutar la sub-acción correspondiente.
        // Si la acción falla, el estado ON/OFF no cambia.
        bool nextState = !btn.toggleState;
        const ButtonAction& subAction = nextState ? btn.toggleAction.onAction : btn.toggleAction.offAction;
        m_statusMessage = L"Ejecutando: " + btn.label + (nextState ? L" → ON" : L" → OFF");
        ok = RunButtonAction(subAction, index, btn, fromHotkey, errorMsg);
        if (ok) {
            btn.toggleState = nextState;
            if (!btn.id.empty()) {
                m_settings.toggleStates[btn.id] = nextState;
                SaveWindowState();
            }
        }
    } else if (btn.isValid && btn.action.type == ActionType::Multi) {
        // M-16: macro en hilo de trabajo; el botón queda "ejecutando" hasta recibir el resultado
        m_statusMessage = L"Ejecutando macro: " + btn.label + L" (" + std::to_wstring(btn.steps.size()) + L" pasos)";
        RunContext ctx;
        ctx.baseDir = m_baseDir;
        ctx.foreground = KeysTargetWindow(fromHotkey);
        ctx.waitModifiers = fromHotkey;
        ActionResult identity;
        identity.profileIndex = m_config.activeProfileIndex;
        identity.buttonIndex = index;
        identity.buttonId = btn.id;
        btn.running = true;
        ActionRunner::RunAsync(m_hwnd, btn.steps, btn.stopOnError, std::move(ctx), identity);
        ok = true;
    } else if (btn.isValid) {
        m_statusMessage = L"Ejecutando: " + btn.label;
        ok = RunButtonAction(btn.action, index, btn, fromHotkey, errorMsg);
    } else {
        errorMsg = btn.validationError;
    }

    btn.state = ok ? ButtonState::Executing : ButtonState::Error;
    btn.animationProgress = 0.0f;
    btn.stateExpireTick = GetTickCount64() + static_cast<uint64_t>(m_config.executingFeedbackMs);

    if (!ok) {
        m_statusMessage = L"Error: " + errorMsg;
    }

    SetTimer(m_hwnd, kFeedbackTimerId, static_cast<UINT>(kFeedbackTickMs), nullptr);
    SetTimer(m_hwnd, kAnimTimerId, static_cast<UINT>(kAnimTickMs), nullptr);
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

bool MainWindow::RunButtonAction(const ButtonAction& action, int index, const ButtonItem& btn,
                                 bool fromHotkey, std::wstring& outError) {
    if (!ActionRunner::NeedsWorkerThread(action)) {
        RunContext simple;
        simple.baseDir = m_baseDir;
        bool ok = ActionRunner::Run(action, simple, outError); // exec / batch / open / audio
        if (action.type == ActionType::Audio) RefreshAudioState(); // M-21: reflejar el cambio al instante
        return ok;
    }

    // M-15: acciones que simulan teclado -> hilo de trabajo, resultado vía ActionRunner::kResultMessage
    RunContext ctx;
    ctx.baseDir = m_baseDir;
    ctx.foreground = KeysTargetWindow(fromHotkey);
    ctx.waitModifiers = fromHotkey;

    ActionResult identity;
    identity.profileIndex = m_config.activeProfileIndex;
    identity.buttonIndex = index;
    identity.buttonId = btn.id;

    ActionRunner::RunAsync(m_hwnd, { RunStep{ action, 0 } }, true, std::move(ctx), identity);
    return true;
}

HWND MainWindow::KeysTargetWindow(bool fromHotkey) const {
    if (fromHotkey) {
        HWND fg = GetForegroundWindow();
        DWORD pid = 0;
        if (fg) GetWindowThreadProcessId(fg, &pid);
        if (fg && pid != GetCurrentProcessId()) return fg;
    }
    return m_lastExternalForeground;
}

void MainWindow::OnForegroundChanged(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd)) return;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == GetCurrentProcessId()) return;
    m_lastExternalForeground = hwnd;
    AutoSwitchProfileFor(hwnd); // M-22
}

// M-22: activa el perfil cuyo "autoSwitch" contiene el ejecutable de la ventana activa
void MainWindow::AutoSwitchProfileFor(HWND hwnd) {
    if (!m_config.window.autoSwitchProfiles || m_editorOpen || m_dragging || m_confirmOpen) return;

    bool anyRule = false;
    for (const auto& prof : m_config.profiles) {
        if (!prof.autoSwitch.empty()) { anyRule = true; break; }
    }
    if (!anyRule) return;

    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!proc) return;
    wchar_t buffer[MAX_PATH] = {};
    DWORD size = MAX_PATH;
    BOOL ok = QueryFullProcessImageNameW(proc, 0, buffer, &size);
    CloseHandle(proc);
    if (!ok) return;

    std::wstring exe(buffer, size);
    size_t slash = exe.find_last_of(L"\\/");
    if (slash != std::wstring::npos) exe = exe.substr(slash + 1);

    for (size_t i = 0; i < m_config.profiles.size(); ++i) {
        for (const auto& app : m_config.profiles[i].autoSwitch) {
            if (_wcsicmp(app.c_str(), exe.c_str()) == 0) {
                if (static_cast<int>(i) != m_config.activeProfileIndex) {
                    SelectProfile(static_cast<int>(i));
                    m_statusMessage = L"Perfil automático: " + m_config.profiles[i].name + L" (" + exe + L")";
                    Logger::Instance().LogW(LogLevel::Info, L"Cambio automatico de perfil a '" +
                                            m_config.profiles[i].name + L"' por " + exe);
                    InvalidateRect(m_hwnd, nullptr, FALSE);
                }
                return;
            }
        }
    }
}

void CALLBACK MainWindow::WinEventProc(HWINEVENTHOOK, DWORD event, HWND hwnd, LONG idObject,
                                       LONG, DWORD, DWORD) {
    if (event == EVENT_SYSTEM_FOREGROUND && idObject == OBJID_WINDOW && s_instance) {
        s_instance->OnForegroundChanged(hwnd);
    }
}

void MainWindow::OnActionResult(const ActionResult& result) {
    if (result.profileIndex < 0 || result.profileIndex >= static_cast<int>(m_config.profiles.size())) return;
    auto& buttons = m_config.profiles[result.profileIndex].buttons;
    if (result.buttonIndex < 0 || result.buttonIndex >= static_cast<int>(buttons.size())) return;
    auto& btn = buttons[result.buttonIndex];
    if (btn.id != result.buttonId) return; // la configuración cambió mientras se ejecutaba

    const bool wasMacro = btn.running;
    btn.running = false; // M-16
    if (result.ok && wasMacro) {
        m_statusMessage = L"Macro completada: " + btn.label;
        InvalidateRect(m_hwnd, nullptr, FALSE);
    }

    if (!result.ok) {
        m_statusMessage = L"Error: " + result.error;
        if (result.profileIndex == m_config.activeProfileIndex) {
            btn.state = ButtonState::Error;
            btn.animationProgress = 0.0f;
            btn.stateExpireTick = GetTickCount64() + static_cast<uint64_t>(m_config.executingFeedbackMs);
            SetTimer(m_hwnd, kFeedbackTimerId, static_cast<UINT>(kFeedbackTickMs), nullptr);
        }
        InvalidateRect(m_hwnd, nullptr, FALSE);
    }
}

void MainWindow::ApplyToggleStates() {
    for (auto& prof : m_config.profiles) {
        for (auto& btn : prof.buttons) {
            if (btn.action.type != ActionType::Toggle) continue;
            auto it = m_settings.toggleStates.find(btn.id);
            btn.toggleState = (it != m_settings.toggleStates.end()) ? it->second : btn.toggleAction.defaultOn;
        }
    }
}

void MainWindow::SelectProfile(int profileIndex) {
    if (profileIndex < 0 || profileIndex >= static_cast<int>(m_config.profiles.size())) return;

    m_config.activeProfileIndex = profileIndex;
    m_config.activePage = 0; // M-24
    m_settings.activeProfile = profileIndex;
    m_hoveredIndex = -1;
    m_pressedIndex = -1;

    m_statusMessage = L"Perfil activo: " + m_config.profiles[profileIndex].name;
    RefreshAudioState(); // M-21
    RegisterHotkeys(); // M-03: los hotkeys siguen al perfil activo
    UpdateTrayTooltip(); // M-04
    SaveWindowState();
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

// ==========================================
// M-24: Páginas
// ==========================================
void MainWindow::RefreshAudioState() {
    bool hasAudio = false;
    for (const auto& btn : m_config.CurrentButtons()) {
        if (btn.action.type == ActionType::Audio) { hasAudio = true; break; }
    }
    if (!hasAudio) {
        m_audioKnown = m_micKnown = false;
        return;
    }
    AudioController::State st = AudioController::Query();
    m_audioKnown = st.outputAvailable;
    m_audioVolume = st.volume;
    m_audioMuted = st.muted;
    m_micKnown = st.micAvailable;
    m_micMuted = st.micMuted;
}

void MainWindow::SetPage(int page) {
    int count = m_config.PageCount();
    page = std::clamp(page, 0, count - 1);
    if (page == m_config.activePage) return;
    // Limpiar estados de hover/pulsación de la página anterior
    for (auto& btn : m_config.CurrentButtons()) {
        if (btn.state == ButtonState::Hover || btn.state == ButtonState::Pressed) {
            btn.state = btn.isValid ? ButtonState::Idle : ButtonState::Error;
        }
    }
    m_config.activePage = page;
    m_hoveredIndex = -1;
    m_pressedIndex = -1;
    m_statusMessage = L"Página " + std::to_wstring(page + 1) + L" de " + std::to_wstring(count);
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

// ==========================================
// M-20: Crear botones soltando archivos
// ==========================================
void MainWindow::OnDropFiles(HDROP drop) {
    if (m_config.profiles.empty() || m_config.activeProfileIndex < 0) {
        DragFinish(drop);
        return;
    }

    std::set<std::string> usedIds;
    for (const auto& prof : m_config.profiles) {
        for (const auto& btn : prof.buttons) usedIds.insert(btn.id);
    }

    std::vector<ButtonItem> created;
    UINT count = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
    for (UINT i = 0; i < count; ++i) {
        UINT len = DragQueryFileW(drop, i, nullptr, 0);
        std::wstring path(len + 1, L'\0');
        DragQueryFileW(drop, i, path.data(), len + 1);
        path.resize(len);
        if (!path.empty()) created.push_back(ButtonFactory::FromPath(path, usedIds));
    }
    DragFinish(drop);
    if (created.empty()) return;

    auto& buttons = m_config.profiles[m_config.activeProfileIndex].buttons;
    for (auto& btn : created) buttons.push_back(std::move(btn));

    if (!ConfigWriter::WriteToFile(m_configPath, m_config)) {
        m_statusMessage = L"Error al guardar los botones creados (ver log)";
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return;
    }
    MarkConfigWritten(); // M-18
    Logger::Instance().Info("Botones creados por arrastre: " + std::to_string(created.size()));

    ReloadConfiguration();                  // valida rutas e iconos de los botones nuevos
    SetPage(m_config.PageCount() - 1);      // M-24: mostrar la página donde quedaron
    m_statusMessage = L"✓ " + std::to_wstring(created.size()) +
                      (created.size() == 1 ? L" botón creado" : L" botones creados") + L" (clic derecho → Editar para ajustarlos)";
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

int MainWindow::HitTestAbsolute(POINT pt) const {
    const int total = static_cast<int>(m_config.CurrentButtons().size());
    const int offset = m_config.PageOffset();
    const int onPage = std::clamp(total - offset, 0, m_config.PageCapacity());
    int slot = GridEngine::HitTestButton(m_config.window, onPage, pt);
    return slot >= 0 ? offset + slot : -1;
}

void MainWindow::OnTimer(UINT_PTR timerId) {
    if (timerId == kConfigWatchTimerId) {
        CheckConfigFileChanged(); // M-18
        return;
    }
    if (timerId == kStatsTimerId) {
        utils::SystemStats::Instance().Update();
        m_cpuPercent = utils::SystemStats::Instance().GetCpuUsagePercent();
        m_ramUsedMB = utils::SystemStats::Instance().GetRamUsedMB();
        RefreshAudioState(); // M-21
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return;
    }

    if (timerId == kAnimTimerId) {
        uint64_t now = GetTickCount64();
        bool anyExecuting = false;
        auto& buttons = m_config.CurrentButtons();

        for (auto& btn : buttons) {
            if (btn.state == ButtonState::Executing && btn.stateExpireTick > now) {
                anyExecuting = true;
                float elapsed = static_cast<float>(m_config.executingFeedbackMs - (btn.stateExpireTick - now));
                btn.animationProgress = std::clamp(elapsed / static_cast<float>(m_config.executingFeedbackMs), 0.0f, 1.0f);
            }
        }

        if (!anyExecuting) {
            KillTimer(m_hwnd, kAnimTimerId);
        } else {
            InvalidateRect(m_hwnd, nullptr, FALSE);
        }
        return;
    }

    if (timerId == kFeedbackTimerId) {
        uint64_t now = GetTickCount64();
        bool anyActive = false;
        bool needsRepaint = false;
        auto& buttons = m_config.CurrentButtons();

        for (size_t i = 0; i < buttons.size(); ++i) {
            auto& btn = buttons[i];
            if (btn.stateExpireTick > 0) {
                if (now >= btn.stateExpireTick && btn.running && btn.state == ButtonState::Executing) {
                    // M-16: la macro sigue en curso -> repetir la animación de ejecución
                    btn.stateExpireTick = now + static_cast<uint64_t>(m_config.executingFeedbackMs);
                    anyActive = true;
                } else if (now >= btn.stateExpireTick) {
                    btn.stateExpireTick = 0;
                    btn.animationProgress = 0.0f;
                    if (!btn.isValid) {
                        btn.state = ButtonState::Error;
                    } else if (static_cast<int>(i) == m_hoveredIndex) {
                        btn.state = ButtonState::Hover;
                    } else {
                        btn.state = ButtonState::Idle;
                    }
                    needsRepaint = true;
                } else {
                    anyActive = true;
                }
            }
        }

        if (!anyActive) {
            KillTimer(m_hwnd, kFeedbackTimerId);
            m_statusMessage = L"Listo • Stream Deck Virtual activo";
            needsRepaint = true;
        }

        if (needsRepaint) {
            InvalidateRect(m_hwnd, nullptr, FALSE);
        }
    }
}

void MainWindow::OnRButtonUp(POINT screenPt) {
    HMENU menu = CreatePopupMenu();
    if (!menu) return;

    // M-19: acciones sobre el botón (o hueco vacío) bajo el cursor
    m_contextButtonIndex = -1;
    {
        POINT clientPt = screenPt;
        ScreenToClient(m_hwnd, &clientPt);
        POINT logical = ToLogical(clientPt);
        const auto& buttons = m_config.CurrentButtons();
        const int capacity = m_config.window.columns * m_config.window.rows;
        int slot = GridEngine::HitTestButton(m_config.window, capacity, logical);
        if (slot >= 0) slot += m_config.PageOffset(); // M-24
        if (slot >= 0 && slot < static_cast<int>(buttons.size())) {
            m_contextButtonIndex = slot;
            std::wstring label = buttons[slot].label.empty() ? L"(sin título)" : buttons[slot].label;
            AppendMenuW(menu, MF_STRING, CmdEditButton, (L"✎ Editar «" + label + L"»...").c_str());
            AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        } else if (slot >= 0) {
            AppendMenuW(menu, MF_STRING, CmdAddButtonHere, L"+ Añadir botón aquí...");
            AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        }
    }

    // Submenú de perfiles rápidos
    HMENU profileSubMenu = CreatePopupMenu();
    for (size_t i = 0; i < m_config.profiles.size(); ++i) {
        const auto& prof = m_config.profiles[i];
        UINT flags = MF_STRING | (static_cast<int>(i) == m_config.activeProfileIndex ? MF_CHECKED : MF_UNCHECKED);
        std::wstring itemText = prof.icon.empty() ? prof.name : (prof.icon + L" " + prof.name);
        for (size_t pos = 0; (pos = itemText.find(L'&', pos)) != std::wstring::npos; pos += 2) itemText.insert(pos, 1, L'&'); // "&" literal en menús
        AppendMenuW(profileSubMenu, flags, 3000 + static_cast<WORD>(i), itemText.c_str());
    }
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(profileSubMenu), L"Cambiar Perfil");

    // Submenú rápido de temas visuales
    HMENU themeSubMenu = CreatePopupMenu();
    for (int t = 0; t < kThemeCount; ++t) {
        bool isCurrent = (m_config.window.theme == kThemes[t].id) ||
                         (t == 0 && m_config.window.theme.empty());
        UINT flags = MF_STRING | (isCurrent ? MF_CHECKED : MF_UNCHECKED);
        AppendMenuW(themeSubMenu, flags, 3500 + static_cast<WORD>(t), kThemes[t].displayName);
    }
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(themeSubMenu), L"Tema Visual");
    // M-28: intercambiar filas y columnas (p. ej. 4×2 → 2×4); 1 columna = modo vertical compacto
    {
        const bool canRotate = m_config.window.columns <= 12 && m_config.window.rows <= 16 &&
                               m_config.window.columns != m_config.window.rows;
        std::wstring rotateText = L"Girar panel (" + std::to_wstring(m_config.window.columns) + L"\u00D7" +
                                  std::to_wstring(m_config.window.rows) + L" \u2192 " +
                                  std::to_wstring(m_config.window.rows) + L"\u00D7" +
                                  std::to_wstring(m_config.window.columns) + L")";
        AppendMenuW(menu, MF_STRING | (canRotate ? 0 : MF_GRAYED), CmdRotatePanel, rotateText.c_str());
    }

    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, CmdOpenConfigEditor, L"Configuración visual (Editor GUI)...");
    AppendMenuW(menu, MF_STRING, CmdReloadConfig, L"Recargar configuracion (config.json)");
    AppendMenuW(menu, MF_STRING | (m_settings.alwaysOnTop ? MF_CHECKED : MF_UNCHECKED),
                CmdToggleTopMost, L"Siempre visible (Always on Top)");
    AppendMenuW(menu, MF_STRING | (IsAutoStartEnabled() ? MF_CHECKED : MF_UNCHECKED),
                CmdToggleAutoStart, L"Iniciar con Windows");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, CmdExportProfile, L"Exportar perfil actual...");
    AppendMenuW(menu, MF_STRING, CmdImportProfile, L"Importar perfil...");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, CmdOpenConfigFile, L"Editar config.json (Manual)");
    AppendMenuW(menu, MF_STRING, CmdOpenLogFile, L"Abrir streamdeck.log");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, CmdHideToTray, L"Ocultar en la bandeja del sistema");
    AppendMenuW(menu, MF_STRING, CmdExit, L"Salir");

    SetForegroundWindow(m_hwnd);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON, screenPt.x, screenPt.y, 0, m_hwnd, nullptr);
    DestroyMenu(menu);
}

void MainWindow::OnCommand(WORD cmdId) {
    if (cmdId >= 3000 && cmdId < 3000 + m_config.profiles.size()) {
        SelectProfile(cmdId - 3000);
        return;
    }
    if (cmdId >= 3500 && cmdId < 3500 + kThemeCount) {
        SelectTheme(cmdId - 3500);
        return;
    }

    switch (cmdId) {
        case CmdReloadConfig:
            ReloadConfiguration();
            break;
        case CmdOpenConfigEditor:
            OpenConfigEditor(0, -1, false);
            break;
        case CmdEditButton: // M-19
            OpenConfigEditor(2, m_contextButtonIndex, false);
            break;
        case CmdAddButtonHere: // M-19
            OpenConfigEditor(2, -1, true);
            break;
        case CmdToggleTopMost:
            ToggleAlwaysOnTop();
            break;
        case CmdOpenConfigFile:
            ShellExecuteW(nullptr, L"open", m_configPath.c_str(), nullptr, m_baseDir.c_str(), SW_SHOWNORMAL);
            break;
        case CmdOpenLogFile: {
            std::wstring logPath = m_baseDir + L"\\streamdeck.log";
            ShellExecuteW(nullptr, L"open", logPath.c_str(), nullptr, m_baseDir.c_str(), SW_SHOWNORMAL);
            break;
        }
        case CmdExit:
            // M-04: "Salir" cierra realmente la aplicación aunque minimizeToTray esté activo
            ExitApplication();
            break;
        case CmdShowFromTray:
            ShowFromTray();
            break;
        case CmdHideToTray:
            HideToTray();
            break;
        case CmdToggleAutoStart:
            ToggleAutoStart();
            break;
        case CmdExportProfile:
            ExportActiveProfile();
            break;
        case CmdImportProfile:
            ImportProfile();
            break;
        case CmdRotatePanel: // M-28
            RotatePanel();
            break;
    }
}

// ==========================================
// M-28: Modo compacto / vertical
// ==========================================
void MainWindow::CycleProfile(int delta) {
    const int n = static_cast<int>(m_config.profiles.size());
    if (n < 2) return;
    SelectProfile(((m_config.activeProfileIndex + delta) % n + n) % n);
}

void MainWindow::ShowProfileMenu() {
    if (m_config.profiles.empty()) return;
    HMENU menu = CreatePopupMenu();
    if (!menu) return;
    for (size_t i = 0; i < m_config.profiles.size(); ++i) {
        const auto& prof = m_config.profiles[i];
        UINT flags = MF_STRING | (static_cast<int>(i) == m_config.activeProfileIndex ? MF_CHECKED : MF_UNCHECKED);
        std::wstring itemText = prof.icon.empty() ? prof.name : (prof.icon + L" " + prof.name);
        for (size_t pos = 0; (pos = itemText.find(L'&', pos)) != std::wstring::npos; pos += 2) itemText.insert(pos, 1, L'&'); // "&" literal en menús
        AppendMenuW(menu, flags, 3000 + static_cast<WORD>(i), itemText.c_str());
    }

    // Debajo del selector, centrado (coordenadas lógicas → píxeles físicos de pantalla)
    RECT sw = GridEngine::GetProfileSwitchRect(m_config.window, GridEngine::SwitchNone);
    RECT rc{};
    GetClientRect(m_hwnd, &rc);
    SIZE logical = GridEngine::CalculateWindowSize(m_config.window);
    POINT pt{ MulDiv((sw.left + sw.right) / 2, rc.right, logical.cx), MulDiv(sw.bottom + 2, rc.bottom, logical.cy) };
    ClientToScreen(m_hwnd, &pt);

    SetForegroundWindow(m_hwnd);
    TrackPopupMenu(menu, TPM_CENTERALIGN | TPM_TOPALIGN | TPM_LEFTBUTTON, pt.x, pt.y, 0, m_hwnd, nullptr);
    DestroyMenu(menu);
}

void MainWindow::SelectTheme(int themeIndex) {
    if (themeIndex < 0 || themeIndex >= kThemeCount) return;
    std::string prevTheme = m_config.window.theme;
    m_config.window.theme = kThemes[themeIndex].id;
    if (m_config.window.theme == prevTheme) return;

    if (!ConfigWriter::WriteToFile(m_configPath, m_config)) {
        m_config.window.theme = prevTheme;
        m_statusMessage = L"Error al guardar config.json (ver log)";
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return;
    }
    MarkConfigWritten();
    UpdateBackdropEffect();
    m_statusMessage = std::wstring(L"Tema: ") + kThemes[themeIndex].displayName;
    Logger::Instance().Info("Tema visual cambiado a: " + m_config.window.theme);
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::RotatePanel() {
    auto& win = m_config.window;
    if (win.columns > 12 || win.rows > 16 || win.columns == win.rows) return;
    std::swap(win.columns, win.rows);
    if (!ConfigWriter::WriteToFile(m_configPath, m_config)) {
        std::swap(win.columns, win.rows);
        m_statusMessage = L"Error al guardar config.json (ver log)";
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return;
    }
    MarkConfigWritten(); // M-18

    m_hoveredIndex = -1;
    m_pressedIndex = -1;
    m_hoveredProfileIndex = -1;
    m_hoveredProfileSwitch = 0;
    ApplyWindowLayout();
    m_statusMessage = L"Panel " + std::to_wstring(win.columns) + L"\u00D7" + std::to_wstring(win.rows) +
                      (GridEngine::IsCompact(win) ? L" (compacto)" : L"");
    Logger::Instance().Info("Panel girado a " + std::to_string(win.columns) + "x" + std::to_string(win.rows));
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

unsigned long long MainWindow::ReadConfigStamp() const {
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (!GetFileAttributesExW(m_configPath.c_str(), GetFileExInfoStandard, &data)) return 0;
    unsigned long long time = (static_cast<unsigned long long>(data.ftLastWriteTime.dwHighDateTime) << 32) |
                              data.ftLastWriteTime.dwLowDateTime;
    unsigned long long size = (static_cast<unsigned long long>(data.nFileSizeHigh) << 32) | data.nFileSizeLow;
    return time ^ (size * 0x9E3779B97F4A7C15ULL);
}

void MainWindow::MarkConfigWritten() {
    m_configStamp = ReadConfigStamp();
    m_pendingStamp = 0;
}

void MainWindow::CheckConfigFileChanged() {
    if (m_editorOpen || m_dragging || m_confirmOpen) return;
    unsigned long long stamp = ReadConfigStamp();
    if (stamp == 0 || stamp == m_configStamp) {
        m_pendingStamp = 0;
        return;
    }
    if (stamp != m_pendingStamp) {
        // Primer aviso del cambio: esperar al siguiente tick para que el editor termine de guardar
        m_pendingStamp = stamp;
        return;
    }
    Logger::Instance().Info("config.json modificado externamente: recarga automatica.");
    ReloadConfiguration(true);
}

void MainWindow::OpenConfigEditor(int initialTab, int buttonIndex, bool addNewButton) {
    AppConfig newConfig = m_config;
    ConfigDialogOptions options;
    options.initialTab = initialTab;
    options.profileIndex = m_config.activeProfileIndex;
    options.buttonIndex = buttonIndex;
    options.addNewButton = addNewButton;

    // M-03: liberar hotkeys mientras el editor está abierto (permite grabar atajos ya asignados)
    m_hotkeyManager.UnregisterAll();
    m_editorOpen = true; // M-18
    bool saved = ConfigDialog::Show(m_hwnd, m_configPath, m_baseDir, newConfig, options);
    m_editorOpen = false;
    if (saved) {
        ReloadConfiguration();
    } else {
        RegisterHotkeys();
    }
}

void MainWindow::ReloadConfiguration(bool silent) {
    AppConfig newConfig;
    std::wstring fatalError;
    if (!ConfigLoader::LoadFromFile(m_configPath, m_baseDir, newConfig, fatalError)) {
        MarkConfigWritten(); // M-18: no reintentar hasta el próximo cambio del archivo
        if (silent) {
            // M-18: en recarga automática no se interrumpe al usuario con un diálogo
            std::wstring detail = fatalError;
            size_t nlPos = detail.find(L'\n');
            if (nlPos != std::wstring::npos) detail = detail.substr(nlPos + 1);
            size_t atPos = detail.find(L"at line");
            if (atPos != std::wstring::npos) detail = detail.substr(atPos + 3); // "line 1, column 29: ..." 
            if (detail.size() > 90) detail = detail.substr(0, 90) + L"…";
            m_statusMessage = L"⚠ Error en config.json, se mantiene la anterior: " + detail;
            InvalidateRect(m_hwnd, nullptr, FALSE);
        } else {
            MessageBoxW(m_hwnd, fatalError.c_str(), L"Error al recargar config.json", MB_ICONERROR | MB_OK);
        }
        return;
    }
    MarkConfigWritten(); // M-18

    m_iconCache.Clear();
    int previousProfile = m_config.activeProfileIndex;
    int previousPage = m_config.activePage; // M-24
    m_config = std::move(newConfig);
    if (!m_config.profiles.empty()) {
        m_config.activeProfileIndex = std::clamp(previousProfile, 0, static_cast<int>(m_config.profiles.size()) - 1);
    }
    ApplyToggleStates(); // M-05
    m_config.activePage = std::clamp(previousPage, 0, m_config.PageCount() - 1); // M-24
    m_hoveredIndex = -1;
    m_pressedIndex = -1;
    m_hoveredProfileIndex = -1;

    ApplyWindowLayout();
    m_statusMessage = silent ? L"✓ config.json recargado automáticamente" : L"Configuracion recargada con exito";
    RegisterHotkeys(); // M-03: re-registrar tras recargar
    UpdateTrayTooltip(); // M-04
    SyncAutoStart();     // M-07: el Editor Visual o una edición manual pueden cambiar autoStart
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

// ==========================================
// M-06: Importar / Exportar perfiles
// ==========================================
void MainWindow::ExportActiveProfile() {
    if (m_config.activeProfileIndex < 0 || m_config.activeProfileIndex >= static_cast<int>(m_config.profiles.size())) return;
    const Profile& profile = m_config.profiles[m_config.activeProfileIndex];

    std::wstring dest = ProfileIO::PromptExportPath(m_hwnd, profile.name);
    if (dest.empty()) return;

    HCURSOR oldCursor = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    std::wstring error;
    bool ok = ProfileIO::ExportProfile(profile, m_baseDir, dest, error);
    SetCursor(oldCursor);

    if (ok) {
        m_statusMessage = L"Perfil exportado: " + profile.name;
    } else {
        m_statusMessage = L"Error al exportar el perfil";
        MessageBoxW(m_hwnd, error.c_str(), L"Exportar perfil", MB_ICONERROR | MB_OK);
    }
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::ImportProfile() {
    std::wstring src = ProfileIO::PromptImportPath(m_hwnd);
    if (src.empty()) return;

    HCURSOR oldCursor = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    Profile imported;
    std::wstring error;
    bool ok = ProfileIO::ImportProfile(m_hwnd, src, m_baseDir, m_config.profiles, imported, error);
    SetCursor(oldCursor);

    if (!ok) {
        if (!error.empty()) {
            MessageBoxW(m_hwnd, error.c_str(), L"Importar perfil", MB_ICONERROR | MB_OK);
            m_statusMessage = L"Error al importar el perfil";
        } else {
            m_statusMessage = L"Importación cancelada";
        }
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return;
    }

    std::wstring importedName = imported.name;
    m_config.profiles.push_back(std::move(imported));
    bool written = ConfigWriter::WriteToFile(m_configPath, m_config);
    if (written) MarkConfigWritten(); // M-18
    if (!written) {
        m_config.profiles.pop_back();
        MessageBoxW(m_hwnd, L"No se pudo escribir config.json con el perfil importado.", L"Importar perfil", MB_ICONERROR | MB_OK);
        return;
    }

    ReloadConfiguration();
    SelectProfile(static_cast<int>(m_config.profiles.size()) - 1);
    m_statusMessage = L"Perfil importado: " + importedName;
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::ToggleAlwaysOnTop() {
    m_settings.alwaysOnTop = !m_settings.alwaysOnTop;
    HWND insertAfter = m_settings.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST;
    SetWindowPos(m_hwnd, insertAfter, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    SaveWindowState();
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::ApplyWindowLayout() {
    UpdateDpiScale(); // M-14: uiScale puede haber cambiado
    SIZE winSize = PhysicalWindowSize();
    HWND insertAfter = m_settings.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST;
    SetWindowPos(m_hwnd, insertAfter, 0, 0, winSize.cx, winSize.cy, SWP_NOMOVE | SWP_NOACTIVATE);

    UpdateBackdropEffect();
    EnsureWindowOnScreen(); // M-13: un panel más grande puede salirse de la pantalla
}

// ==========================================
// M-14: Escalado DPI
// ==========================================
void MainWindow::UpdateDpiScale(UINT dpi) {
    if (dpi == 0) dpi = m_hwnd ? GetDpiForWindow(m_hwnd) : 96;
    if (dpi == 0) dpi = 96;
    m_scale = (static_cast<double>(dpi) / 96.0) * m_config.window.uiScale;
}

SIZE MainWindow::PhysicalWindowSize() const {
    SIZE logical = GridEngine::CalculateWindowSize(m_config.window);
    return SIZE{ static_cast<LONG>(logical.cx * m_scale + 0.5), static_cast<LONG>(logical.cy * m_scale + 0.5) };
}

int MainWindow::LogicalWidth() const {
    return GridEngine::CalculateWindowSize(m_config.window).cx;
}

POINT MainWindow::ToLogical(POINT clientPt) const {
    RECT rc{};
    if (!m_hwnd || !GetClientRect(m_hwnd, &rc) || rc.right <= 0 || rc.bottom <= 0) return clientPt;
    SIZE logical = GridEngine::CalculateWindowSize(m_config.window);
    // Misma proporción que la ScaleTransform de GridEngine::Render
    return POINT{ MulDiv(clientPt.x, logical.cx, rc.right), MulDiv(clientPt.y, logical.cy, rc.bottom) };
}

void MainWindow::EnsureWindowOnScreen() {
    if (!m_hwnd) return;
    RECT rc{};
    if (!GetWindowRect(m_hwnd, &rc)) return;
    SIZE size{ rc.right - rc.left, rc.bottom - rc.top };
    POINT fitted = FitToWorkArea(POINT{ rc.left, rc.top }, size);
    if (fitted.x != rc.left || fitted.y != rc.top) {
        SetWindowPos(m_hwnd, nullptr, fitted.x, fitted.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        SaveWindowState();
        Logger::Instance().Info("Panel recolocado dentro del area visible.");
    }
}

void MainWindow::SaveWindowState() {
    if (!m_hwnd) return;
    RECT rc{};
    if (GetWindowRect(m_hwnd, &rc)) {
        m_settings.x = rc.left;
        m_settings.y = rc.top;
        m_settings.activeProfile = m_config.activeProfileIndex;
        SettingsManager::Save(m_settingsPath, m_settings);
    }
}

} // namespace sd
