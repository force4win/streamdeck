#include "core/ConfigLoader.h"
#include "core/Logger.h"
#include "utils/StringUtils.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <algorithm>

using json = nlohmann::json;

namespace sd {

bool ConfigLoader::LoadFromFile(const std::wstring& filePath, const std::wstring& baseDir, AppConfig& outConfig, std::wstring& outFatalError) {
    std::ifstream file(filePath.c_str());
    if (!file.is_open()) {
        outFatalError = L"No se pudo abrir el archivo de configuracion: " + filePath;
        Logger::Instance().LogW(LogLevel::Error, outFatalError);
        return false;
    }

    json j;
    try {
        file >> j;
    } catch (const json::parse_error& e) {
        outFatalError = L"Error de sintaxis JSON en config.json:\n" + utils::Utf8ToWide(e.what());
        Logger::Instance().LogW(LogLevel::Error, outFatalError);
        return false;
    }

    AppConfig cfg;

    if (j.contains("window") && j["window"].is_object()) {
        const auto& w = j["window"];
        cfg.window.alwaysOnTop = w.value("alwaysOnTop", true);
        cfg.window.columns = std::clamp(w.value("columns", 4), 1, 16);
        cfg.window.rows = std::clamp(w.value("rows", 3), 1, 12);
        cfg.window.buttonSize = std::clamp(w.value("buttonSize", 96), 48, 256);
        cfg.window.spacing = std::clamp(w.value("spacing", 8), 0, 48);
        cfg.window.opacity = std::clamp(w.value("opacity", 0.95), 0.2, 1.0);
    }

    cfg.executingFeedbackMs = std::clamp(j.value("executingFeedbackMs", 800), 100, 5000);

    if (j.contains("buttons") && j["buttons"].is_array()) {
        for (const auto& jb : j["buttons"]) {
            if (!jb.is_object()) continue;

            ButtonItem item;
            item.id = jb.value("id", "");
            item.label = utils::Utf8ToWide(jb.value("label", ""));
            item.iconPath = utils::Utf8ToWide(jb.value("icon", ""));

            if (jb.contains("action") && jb["action"].is_object()) {
                const auto& ja = jb["action"];
                std::string typeStr = ja.value("type", "");
                if (typeStr == "exec") item.action.type = ActionType::Exec;
                else if (typeStr == "batch") item.action.type = ActionType::Batch;
                else if (typeStr == "open") item.action.type = ActionType::Open;
                else item.action.type = ActionType::Invalid;

                item.action.path = utils::Utf8ToWide(ja.value("path", ""));
                item.action.target = utils::Utf8ToWide(ja.value("target", ""));
                item.action.args = utils::Utf8ToWide(ja.value("args", ""));
                item.action.workDir = utils::Utf8ToWide(ja.value("workDir", ""));
                item.action.hidden = ja.value("hidden", true);
            } else {
                item.action.type = ActionType::Invalid;
            }

            cfg.buttons.push_back(std::move(item));
        }
    }

    ValidateButtons(baseDir, cfg);
    outConfig = std::move(cfg);
    Logger::Instance().Info("Configuracion cargada correctamente. Botones: " + std::to_string(outConfig.buttons.size()));
    return true;
}

void ConfigLoader::ValidateButtons(const std::wstring& baseDir, AppConfig& config) {
    for (auto& btn : config.buttons) {
        btn.isValid = true;
        btn.validationError.clear();
        btn.state = ButtonState::Idle;

        if (btn.action.type == ActionType::Invalid) {
            btn.isValid = false;
            btn.validationError = L"Tipo de accion no valido (use exec, batch u open)";
        } else if (btn.action.type == ActionType::Exec || btn.action.type == ActionType::Batch) {
            if (btn.action.path.empty()) {
                btn.isValid = false;
                btn.validationError = L"Ruta vacia en accion exec/batch";
            } else {
                std::wstring resolved = utils::ResolvePath(baseDir, btn.action.path);
                if (!utils::FileOrDirExists(resolved)) {
                    btn.isValid = false;
                    btn.validationError = L"Archivo no encontrado: " + resolved;
                }
            }
        } else if (btn.action.type == ActionType::Open) {
            if (btn.action.target.empty()) {
                btn.isValid = false;
                btn.validationError = L"Target vacio en accion open";
            } else if (!utils::IsUrlOrUri(btn.action.target)) {
                std::wstring resolved = utils::ResolvePath(baseDir, btn.action.target);
                if (!utils::FileOrDirExists(resolved)) {
                    btn.isValid = false;
                    btn.validationError = L"Destino no encontrado: " + resolved;
                }
            }
        }

        if (!btn.isValid) {
            btn.state = ButtonState::Error;
            Logger::Instance().LogW(LogLevel::Warning,
                L"Boton [" + utils::Utf8ToWide(btn.id) + L"] marcado con error: " + btn.validationError);
        }
    }
}

} // namespace sd
