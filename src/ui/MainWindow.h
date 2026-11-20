#pragma once

#include "core/Types.h"
#include "ui/IconCache.h"
#include <windows.h>
#include <string>

namespace sd {

class MainWindow {
public:
    MainWindow(HINSTANCE hInstance, const std::wstring& baseDir);
    ~MainWindow();

    bool Initialize();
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

    void TriggerButton(int index);
    void ReloadConfiguration();
    void ToggleAlwaysOnTop();
    void ApplyWindowLayout();
    void SaveWindowState();

    HINSTANCE m_hInstance;
    HWND m_hwnd = nullptr;
    std::wstring m_baseDir;
    std::wstring m_configPath;
    std::wstring m_settingsPath;

    AppConfig m_config;
    WindowSettings m_settings;
    IconCache m_iconCache;

    int m_hoveredIndex = -1;
    int m_pressedIndex = -1;
    bool m_trackingMouse = false;

    static constexpr UINT_PTR kFeedbackTimerId = 1001;
    static constexpr UINT_PTR kTimerTickMs = 50;

    enum MenuCommand : WORD {
        CmdReloadConfig = 2001,
        CmdToggleTopMost = 2002,
        CmdOpenConfigFile = 2003,
        CmdOpenLogFile = 2004,
        CmdExit = 2005
    };
};

} // namespace sd
