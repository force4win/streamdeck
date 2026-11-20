#include "ui/MainWindow.h"
#include "ui/GridEngine.h"
#include "core/ConfigLoader.h"
#include "core/SettingsManager.h"
#include "core/Logger.h"
#include "exec/ProcessLauncher.h"
#include "utils/StringUtils.h"
#include <windowsx.h>
#include <dwmapi.h>
#include <shellapi.h>

namespace sd {

MainWindow::MainWindow(HINSTANCE hInstance, const std::wstring& baseDir)
    : m_hInstance(hInstance),
      m_baseDir(baseDir),
      m_configPath(baseDir + L"\\config.json"),
      m_settingsPath(baseDir + L"\\settings.json") {}

MainWindow::~MainWindow() {
    m_iconCache.Shutdown();
}

bool MainWindow::Initialize() {
    m_iconCache.Init();

    std::wstring fatalError;
    if (!ConfigLoader::LoadFromFile(m_configPath, m_baseDir, m_config, fatalError)) {
        MessageBoxW(nullptr, fatalError.c_str(), L"Stream Deck Virtual - Error de Configuracion", MB_ICONERROR | MB_OK);
        return false;
    }

    if (!SettingsManager::Load(m_settingsPath, m_settings)) {
        m_settings.alwaysOnTop = m_config.window.alwaysOnTop;
    }

    const wchar_t* className = L"StreamDeckVirtualWindowClass";

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MainWindow::WindowProc;
    wc.hInstance = m_hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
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

    // Apply opacity
    BYTE alpha = static_cast<BYTE>(m_config.window.opacity * 255.0);
    SetLayeredWindowAttributes(m_hwnd, 0, alpha, LWA_ALPHA);

    // Optional Windows 11 rounded corners
    DWM_WINDOW_CORNER_PREFERENCE cornerPref = DWMWCP_ROUND;
    DwmSetWindowAttribute(m_hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &cornerPref, sizeof(cornerPref));

    ShowWindow(m_hwnd, SW_SHOW);
    UpdateWindow(m_hwnd);
    return true;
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
    switch (uMsg) {
        case WM_ERASEBKGND:
            return 1; // Prevent flicker; handled in Double Buffered WM_PAINT

        case WM_PAINT:
            OnPaint();
            return 0;

        case WM_NCHITTEST: {
            POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            ScreenToClient(m_hwnd, &pt);

            RECT clientRect{};
            GetClientRect(m_hwnd, &clientRect);

            // Top-right close button area remains clickable
            if (pt.y < GridEngine::kHeaderHeight && pt.x >= clientRect.right - 32) {
                return HTCLIENT;
            }
            // Rest of header bar drags the floating window
            if (pt.y < GridEngine::kHeaderHeight) {
                return HTCAPTION;
            }
            return HTCLIENT;
        }

        case WM_MOUSEMOVE: {
            POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            OnMouseMove(pt);
            return 0;
        }

        case WM_MOUSELEAVE: {
            m_trackingMouse = false;
            if (m_hoveredIndex >= 0 && m_hoveredIndex < static_cast<int>(m_config.buttons.size())) {
                auto& btn = m_config.buttons[m_hoveredIndex];
                if (btn.state == ButtonState::Hover || btn.state == ButtonState::Pressed) {
                    btn.state = btn.isValid ? ButtonState::Idle : ButtonState::Error;
                }
            }
            m_hoveredIndex = -1;
            m_pressedIndex = -1;
            InvalidateRect(m_hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_LBUTTONDOWN: {
            POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            OnLButtonDown(pt);
            return 0;
        }

        case WM_LBUTTONUP: {
            POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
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

        case WM_EXITSIZEMOVE:
            SaveWindowState();
            return 0;

        case WM_DESTROY:
            SaveWindowState();
            KillTimer(m_hwnd, kFeedbackTimerId);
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

    // Double buffering in memory DC
    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, width, height);
    HGDIOBJ oldBitmap = SelectObject(memDC, memBitmap);

    GridEngine::Render(memDC, clientRect, m_config, m_baseDir, m_iconCache, m_settings.alwaysOnTop);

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

    int hit = GridEngine::HitTest(m_config.window, static_cast<int>(m_config.buttons.size()), pt);
    if (hit != m_hoveredIndex) {
        // Restore previous hovered button
        if (m_hoveredIndex >= 0 && m_hoveredIndex < static_cast<int>(m_config.buttons.size())) {
            auto& prevBtn = m_config.buttons[m_hoveredIndex];
            if (prevBtn.state == ButtonState::Hover || prevBtn.state == ButtonState::Pressed) {
                prevBtn.state = prevBtn.isValid ? ButtonState::Idle : ButtonState::Error;
            }
        }

        m_hoveredIndex = hit;

        if (m_hoveredIndex >= 0 && m_hoveredIndex < static_cast<int>(m_config.buttons.size())) {
            auto& currBtn = m_config.buttons[m_hoveredIndex];
            if (currBtn.state != ButtonState::Executing && currBtn.isValid) {
                currBtn.state = (m_pressedIndex == m_hoveredIndex) ? ButtonState::Pressed : ButtonState::Hover;
            }
        }

        InvalidateRect(m_hwnd, nullptr, FALSE);
    }
}

void MainWindow::OnLButtonDown(POINT pt) {
    RECT clientRect{};
    GetClientRect(m_hwnd, &clientRect);

    // Close X button on top-right header
    if (pt.y < GridEngine::kHeaderHeight && pt.x >= clientRect.right - 32) {
        PostMessageW(m_hwnd, WM_CLOSE, 0, 0);
        return;
    }

    int hit = GridEngine::HitTest(m_config.window, static_cast<int>(m_config.buttons.size()), pt);
    if (hit >= 0) {
        auto& btn = m_config.buttons[hit];
        // Ignore clicks while button is in Executing state (double-click protection)
        if (btn.state == ButtonState::Executing) {
            return;
        }
        m_pressedIndex = hit;
        if (btn.isValid) {
            btn.state = ButtonState::Pressed;
            InvalidateRect(m_hwnd, nullptr, FALSE);
        }
        SetCapture(m_hwnd);
    }
}

void MainWindow::OnLButtonUp(POINT pt) {
    if (GetCapture() == m_hwnd) {
        ReleaseCapture();
    }

    if (m_pressedIndex >= 0) {
        int releasedIndex = m_pressedIndex;
        m_pressedIndex = -1;

        int hit = GridEngine::HitTest(m_config.window, static_cast<int>(m_config.buttons.size()), pt);
        if (hit == releasedIndex) {
            TriggerButton(releasedIndex);
        } else if (releasedIndex < static_cast<int>(m_config.buttons.size())) {
            auto& btn = m_config.buttons[releasedIndex];
            if (btn.state == ButtonState::Pressed) {
                btn.state = btn.isValid ? ButtonState::Idle : ButtonState::Error;
                InvalidateRect(m_hwnd, nullptr, FALSE);
            }
        }
    }
}

void MainWindow::TriggerButton(int index) {
    if (index < 0 || index >= static_cast<int>(m_config.buttons.size())) return;

    auto& btn = m_config.buttons[index];
    if (btn.state == ButtonState::Executing) return;

    std::wstring errorMsg;
    bool ok = false;

    if (btn.isValid) {
        ok = ProcessLauncher::Execute(btn.action, m_baseDir, errorMsg);
    } else {
        errorMsg = btn.validationError;
    }

    btn.state = ok ? ButtonState::Executing : ButtonState::Error;
    btn.stateExpireTick = GetTickCount64() + static_cast<uint64_t>(m_config.executingFeedbackMs);

    SetTimer(m_hwnd, kFeedbackTimerId, kTimerTickMs, nullptr);
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::OnTimer(UINT_PTR timerId) {
    if (timerId != kFeedbackTimerId) return;

    uint64_t now = GetTickCount64();
    bool anyActive = false;
    bool needsRepaint = false;

    for (size_t i = 0; i < m_config.buttons.size(); ++i) {
        auto& btn = m_config.buttons[i];
        if (btn.stateExpireTick > 0) {
            if (now >= btn.stateExpireTick) {
                btn.stateExpireTick = 0;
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
    }

    if (needsRepaint) {
        InvalidateRect(m_hwnd, nullptr, FALSE);
    }
}

void MainWindow::OnRButtonUp(POINT screenPt) {
    HMENU menu = CreatePopupMenu();
    if (!menu) return;

    AppendMenuW(menu, MF_STRING, CmdReloadConfig, L"Recargar configuracion (config.json)");
    AppendMenuW(menu, MF_STRING | (m_settings.alwaysOnTop ? MF_CHECKED : MF_UNCHECKED),
                CmdToggleTopMost, L"Siempre visible (Always on Top)");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, CmdOpenConfigFile, L"Editar config.json");
    AppendMenuW(menu, MF_STRING, CmdOpenLogFile, L"Abrir streamdeck.log");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, CmdExit, L"Salir");

    SetForegroundWindow(m_hwnd);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON, screenPt.x, screenPt.y, 0, m_hwnd, nullptr);
    DestroyMenu(menu);
}

void MainWindow::OnCommand(WORD cmdId) {
    switch (cmdId) {
        case CmdReloadConfig:
            ReloadConfiguration();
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
            PostMessageW(m_hwnd, WM_CLOSE, 0, 0);
            break;
    }
}

void MainWindow::ReloadConfiguration() {
    AppConfig newConfig;
    std::wstring fatalError;
    if (!ConfigLoader::LoadFromFile(m_configPath, m_baseDir, newConfig, fatalError)) {
        MessageBoxW(m_hwnd, fatalError.c_str(), L"Error al recargar config.json", MB_ICONERROR | MB_OK);
        return;
    }

    m_iconCache.Clear();
    m_config = std::move(newConfig);
    m_hoveredIndex = -1;
    m_pressedIndex = -1;

    ApplyWindowLayout();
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
    SIZE winSize = GridEngine::CalculateWindowSize(m_config.window);
    HWND insertAfter = m_settings.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST;
    SetWindowPos(m_hwnd, insertAfter, 0, 0, winSize.cx, winSize.cy, SWP_NOMOVE | SWP_NOACTIVATE);

    BYTE alpha = static_cast<BYTE>(m_config.window.opacity * 255.0);
    SetLayeredWindowAttributes(m_hwnd, 0, alpha, LWA_ALPHA);
}

void MainWindow::SaveWindowState() {
    if (!m_hwnd) return;
    RECT rc{};
    if (GetWindowRect(m_hwnd, &rc)) {
        m_settings.x = rc.left;
        m_settings.y = rc.top;
        SettingsManager::Save(m_settingsPath, m_settings);
    }
}

} // namespace sd
