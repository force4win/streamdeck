#include "ui/MainWindow.h"
#include "core/Logger.h"
#include "utils/StringUtils.h"
#include <windows.h>

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int) {
    // Enable Per-Monitor V2 DPI Awareness programmatically as fallback
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    std::wstring baseDir = sd::utils::GetExecutableDir();
    sd::Logger::Instance().Init(baseDir + L"\\streamdeck.log");
    sd::Logger::Instance().Info("=== Iniciando Stream Deck Virtual v1.0 ===");

    sd::MainWindow mainWindow(hInstance, baseDir);
    if (!mainWindow.Initialize()) {
        return 1;
    }

    int exitCode = mainWindow.RunMessageLoop();
    sd::Logger::Instance().Info("=== Cerrando Stream Deck Virtual ===");
    return exitCode;
}
