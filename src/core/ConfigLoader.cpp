#include "core/ConfigLoader.h"
#include "core/Logger.h"
#include "utils/StringUtils.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <algorithm>

using json = nlohmann::json;

namespace sd {

namespace {

ButtonItem ParseButtonItem(const json& jb) {
    ButtonItem item;
    if (!jb.is_object()) return item;

    item.id = jb.value("id", "");
    item.label = utils::Utf8ToWide(jb.value("label", ""));
    item.subLabel = utils::Utf8ToWide(jb.value("subLabel", ""));
    item.iconPath = utils::Utf8ToWide(jb.value("icon", ""));
    item.badge = utils::Utf8ToWide(jb.value("badge", ""));
    item.accentColor = utils::Utf8ToWide(jb.value("accent", ""));
    item.hotkey = utils::Utf8ToWide(jb.value("hotkey", ""));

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

    return item;
}

} // namespace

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
        cfg.window.theme = w.value("theme", "obsidian");
        cfg.window.showSystemStats = w.value("showSystemStats", true);
        cfg.window.minimizeToTray = w.value("minimizeToTray", false);
    }

    cfg.executingFeedbackMs = std::clamp(j.value("executingFeedbackMs", 800), 100, 5000);

    // 1. Cargar perfiles modernos si existen
    if (j.contains("profiles") && j["profiles"].is_array()) {
        for (const auto& jp : j["profiles"]) {
            if (!jp.is_object()) continue;

            Profile profile;
            profile.id = jp.value("id", "profile");
            profile.name = utils::Utf8ToWide(jp.value("name", "Perfil"));
            profile.icon = utils::Utf8ToWide(jp.value("icon", "⚡"));

            if (jp.contains("buttons") && jp["buttons"].is_array()) {
                for (const auto& jb : jp["buttons"]) {
                    profile.buttons.push_back(ParseButtonItem(jb));
                }
            }
            cfg.profiles.push_back(std::move(profile));
        }
    }

    // 2. Retrocompatibilidad: si no hay "profiles" pero hay "buttons" en la raíz
    if (cfg.profiles.empty() && j.contains("buttons") && j["buttons"].is_array()) {
        Profile defaultProfile;
        defaultProfile.id = "default";
        defaultProfile.name = L"General";
        defaultProfile.icon = L"⚡";

        for (const auto& jb : j["buttons"]) {
            defaultProfile.buttons.push_back(ParseButtonItem(jb));
        }
        cfg.profiles.push_back(std::move(defaultProfile));
    }

    // Asegurarse de tener al menos un perfil
    if (cfg.profiles.empty()) {
        Profile emptyProfile;
        emptyProfile.id = "default";
        emptyProfile.name = L"General";
        emptyProfile.icon = L"⚡";
        cfg.profiles.push_back(std::move(emptyProfile));
    }

    cfg.activeProfileIndex = 0;

    ValidateButtons(baseDir, cfg);
    outConfig = std::move(cfg);

    size_t totalButtons = 0;
    for (const auto& p : outConfig.profiles) {
        totalButtons += p.buttons.size();
    }
    Logger::Instance().Info("Configuracion cargada. Perfiles: " + std::to_string(outConfig.profiles.size()) +
                           ", Botones totales: " + std::to_string(totalButtons));
    return true;
}

void ConfigLoader::ValidateButtons(const std::wstring& baseDir, AppConfig& config) {
    for (auto& profile : config.profiles) {
        for (auto& btn : profile.buttons) {
            btn.isValid = true;
            btn.validationError.clear();
            btn.state = ButtonState::Idle;
            btn.animationProgress = 0.0f;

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
                }
            }
        }
    }
}

} // namespace sd
