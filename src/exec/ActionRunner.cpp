#include "exec/ActionRunner.h"
#include "exec/KeySender.h"
#include "exec/ProcessLauncher.h"
#include "exec/AudioController.h"
#include "core/Logger.h"
#include <objbase.h>
#include <thread>

namespace sd {

bool ActionRunner::NeedsWorkerThread(const ButtonAction& action) {
    return action.type == ActionType::Keys;
}

bool ActionRunner::Run(const ButtonAction& action, const RunContext& ctx, std::wstring& outError) {
    if (action.type == ActionType::Audio) {
        return AudioController::Execute(action, outError); // M-21
    }
    if (action.type != ActionType::Keys) {
        return ProcessLauncher::Execute(action, ctx.baseDir, outError);
    }

    // M-15: enviar teclas a la ventana que el usuario estaba usando
    if (ctx.waitModifiers) KeySender::WaitForModifiersReleased();
    KeySender::RestoreForeground(ctx.foreground);

    if (!action.keys.empty()) {
        std::vector<KeySender::KeyCombo> combos;
        std::wstring bad;
        if (!KeySender::ParseKeySequence(action.keys, combos, &bad)) {
            outError = L"Secuencia de teclas no valida: " + bad;
            return false;
        }
        if (!KeySender::SendKeySequence(combos, outError)) return false;
    }
    if (!action.text.empty()) {
        if (!action.keys.empty()) Sleep(40);
        if (!KeySender::SendText(action.text, outError)) return false;
    }
    return true;
}

void ActionRunner::RunAsync(HWND notifyHwnd, std::vector<RunStep> steps, bool stopOnError,
                            RunContext ctx, ActionResult identity) {
    std::thread([notifyHwnd, steps = std::move(steps), stopOnError, ctx = std::move(ctx), identity]() mutable {
        // ShellExecuteEx (acciones open) requiere COM inicializado en el hilo
        HRESULT hrCom = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

        for (size_t i = 0; i < steps.size(); ++i) {
            if (steps[i].delayMs > 0) Sleep(static_cast<DWORD>(steps[i].delayMs));
            std::wstring err;
            if (!Run(steps[i].action, ctx, err)) {
                if (identity.ok) {
                    identity.ok = false;
                    identity.error = steps.size() > 1 ? (L"Paso " + std::to_wstring(i + 1) + L": " + err) : err;
                }
                Logger::Instance().LogW(LogLevel::Error, L"Fallo de accion: " + identity.error);
                if (stopOnError) break;
            }
        }

        if (SUCCEEDED(hrCom)) CoUninitialize();

        auto* result = new ActionResult(identity);
        if (!notifyHwnd || !PostMessageW(notifyHwnd, kResultMessage, 0, reinterpret_cast<LPARAM>(result))) {
            delete result;
        }
    }).detach();
}

} // namespace sd
