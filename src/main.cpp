#include "ui/MainWindow.h"
#include "core/Logger.h"
#include "utils/StringUtils.h"
#include <windows.h>

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR pCmdLine, int) {
    // M-07: "--tray" (usado por el auto-inicio) arranca oculto en la bandeja
    bool startHidden = pCmdLine && wcsstr(pCmdLine, sd::MainWindow::kStartHiddenArg) != nullptr;

    // Opción de desarrollo/pruebas: permite una copia aislada junto a la instancia normal
    bool multiInstance = pCmdLine && wcsstr(pCmdLine, L"--multi-instance") != nullptr;

    // M-04: Instancia única. Si ya hay una en ejecución, pedirle que se muestre y salir.
    HANDLE instanceMutex = multiInstance ? nullptr
                                         : CreateMutexW(nullptr, TRUE, sd::MainWindow::kSingleInstanceMutexName);
    if (instanceMutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(sd::MainWindow::kWindowClassName, nullptr);
        if (existing) {
            DWORD pid = 0;
            GetWindowThreadProcessId(existing, &pid);
            AllowSetForegroundWindow(pid);
            PostMessageW(existing, RegisterWindowMessageW(sd::MainWindow::kShowInstanceMsgName), 0, 0);
        }
        CloseHandle(instanceMutex);
        return 0;
    }

    // Enable Per-Monitor V2 DPI Awareness programmatically as fallback
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    std::wstring baseDir = sd::utils::GetExecutableDir();
    sd::Logger::Instance().Init(baseDir + L"\\streamdeck.log");
    sd::Logger::Instance().Info("=== Iniciando Stream Deck Virtual v1.0 ===");

    int exitCode = 1;
    {
        sd::MainWindow mainWindow(hInstance, baseDir);
        mainWindow.SetIsolatedMode(multiInstance);
        if (mainWindow.Initialize(startHidden)) {
            exitCode = mainWindow.RunMessageLoop();
        }
    }

    sd::Logger::Instance().Info("=== Cerrando Stream Deck Virtual ===");
    if (instanceMutex) {
        ReleaseMutex(instanceMutex);
        CloseHandle(instanceMutex);
    }
    return exitCode;
}
