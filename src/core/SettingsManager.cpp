#include "core/SettingsManager.h"
#include "core/Logger.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <windows.h>

using json = nlohmann::json;

namespace sd {

bool SettingsManager::Load(const std::wstring& filePath, WindowSettings& outSettings) {
    std::ifstream file(filePath.c_str());
    if (!file.is_open()) {
        return false;
    }

    try {
        json j;
        file >> j;
        outSettings.x = j.value("x", -1);
        outSettings.y = j.value("y", -1);
        outSettings.alwaysOnTop = j.value("alwaysOnTop", true);
        outSettings.activeProfile = j.value("activeProfile", 0);

        // M-05: estados de botones conmutadores
        outSettings.toggleStates.clear();
        if (j.contains("toggleStates") && j["toggleStates"].is_object()) {
            for (auto it = j["toggleStates"].begin(); it != j["toggleStates"].end(); ++it) {
                if (it.value().is_boolean()) {
                    outSettings.toggleStates[it.key()] = it.value().get<bool>();
                }
            }
        }

        // Ensure saved coordinates are within current virtual desktop bounds
        int vLeft = GetSystemMetrics(SM_XVIRTUALSCREEN);
        int vTop = GetSystemMetrics(SM_YVIRTUALSCREEN);
        int vWidth = GetSystemMetrics(SM_CXVIRTUALSCREEN);
        int vHeight = GetSystemMetrics(SM_CYVIRTUALSCREEN);

        if (outSettings.x < vLeft - 50 || outSettings.x > vLeft + vWidth - 50 ||
            outSettings.y < vTop - 50 || outSettings.y > vTop + vHeight - 50) {
            outSettings.x = -1;
            outSettings.y = -1;
        }
        return true;
    } catch (...) {
        Logger::Instance().Warn("settings.json corrupto o ilegible; usando valores por defecto.");
        return false;
    }
}

bool SettingsManager::Save(const std::wstring& filePath, const WindowSettings& settings) {
    json j = {
        {"x", settings.x},
        {"y", settings.y},
        {"alwaysOnTop", settings.alwaysOnTop},
        {"activeProfile", settings.activeProfile}
    };

    // M-05: estados de botones conmutadores
    json jt = json::object();
    for (const auto& [id, on] : settings.toggleStates) {
        jt[id] = on;
    }
    j["toggleStates"] = jt;

    std::ofstream file(filePath.c_str(), std::ios::trunc);
    if (!file.is_open()) {
        Logger::Instance().Error("No se pudo guardar settings.json");
        return false;
    }

    file << j.dump(2);
    return true;
}

} // namespace sd
