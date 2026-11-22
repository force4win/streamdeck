#pragma once

#include "core/Types.h"
#include <windows.h>
#include <string>
#include <vector>

namespace sd {

// M-15 / M-16: ejecución de acciones fuera del hilo de la interfaz.
struct RunContext {
    std::wstring baseDir;
    HWND foreground = nullptr;   // ventana que debe recibir las teclas (acciones keys)
    bool waitModifiers = false;  // disparado por hotkey: esperar a que se suelten los modificadores
};

struct RunStep {
    ButtonAction action;
    int delayMs = 0;             // espera antes de ejecutar el paso
};

// Resultado que el hilo de trabajo envía a la ventana principal (WM_APP + 2, lParam = ActionResult*)
struct ActionResult {
    int profileIndex = -1;
    int buttonIndex = -1;
    std::string buttonId;
    bool ok = true;
    std::wstring error;
};

class ActionRunner {
public:
    static constexpr UINT kResultMessage = WM_APP + 2;

    // true si la acción debe ejecutarse en un hilo de trabajo (simula teclado, puede esperar)
    static bool NeedsWorkerThread(const ButtonAction& action);

    // Ejecuta una acción de forma síncrona (exec / batch / open / keys).
    static bool Run(const ButtonAction& action, const RunContext& ctx, std::wstring& outError);

    // Ejecuta los pasos en un hilo de trabajo y notifica el resultado a notifyHwnd con kResultMessage.
    static void RunAsync(HWND notifyHwnd, std::vector<RunStep> steps, bool stopOnError,
                         RunContext ctx, ActionResult identity);
};

} // namespace sd
