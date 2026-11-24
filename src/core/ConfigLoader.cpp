#include "core/ConfigLoader.h"
#include "core/Logger.h"
#include "utils/StringUtils.h"
#include "exec/KeySender.h"
#include "exec/AudioController.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <algorithm>

using json = nlohmann::json;

namespace sd {

namespace {

ActionType ParseActionType(const std::string& typeStr) {
    if (typeStr == "exec") return ActionType::Exec;
    if (typeStr == "batch") return ActionType::Batch;
    if (typeStr == "open") return ActionType::Open;
    if (typeStr == "toggle") return ActionType::Toggle;
    if (typeStr == "keys") return ActionType::Keys;
    if (typeStr == "multi") return ActionType::Multi;
    if (typeStr == "audio") return ActionType::Audio;
    return ActionType::Invalid;
}

// Parsea una acción simple (exec / batch / open). Las sub-acciones de un toggle no pueden ser toggle.
ButtonAction ParseSimpleAction(const json& ja) {
    ButtonAction action;
    if (!ja.is_object()) return action;

    action.type = ParseActionType(ja.value("type", ""));
    if (action.type == ActionType::Toggle || action.type == ActionType::Multi) action.type = ActionType::Invalid;

    action.path = utils::Utf8ToWide(ja.value("path", ""));
    action.target = utils::Utf8ToWide(ja.value("target", ""));
    action.args = utils::Utf8ToWide(ja.value("args", ""));
    action.workDir = utils::Utf8ToWide(ja.value("workDir", ""));
    action.keys = utils::Utf8ToWide(ja.value("keys", ""));   // M-15
    action.text = utils::Utf8ToWide(ja.value("text", ""));   // M-15
    action.audioCommand = utils::Utf8ToWide(ja.value("command", ""));      // M-21
    action.audioStep = std::clamp(ja.value("step", 5), 1, 50);
    action.audioLevel = std::clamp(ja.value("level", 50), 0, 100);
    // M-11: por defecto los programas se muestran y los scripts se ejecutan en silencio
    action.hidden = ja.value("hidden", action.type == ActionType::Batch);
    return action;
}

// Valida una acción simple. Devuelve false y rellena outError si no es válida.
bool ValidateSimpleAction(const std::wstring& baseDir, const ButtonAction& action, std::wstring& outError) {
    if (action.type == ActionType::Invalid || action.type == ActionType::Toggle || action.type == ActionType::Multi) {
        outError = L"Tipo de accion no valido (use exec, batch, open, keys o audio)";
        return false;
    }
    if (action.type == ActionType::Audio) {
        // M-21
        if (!AudioController::IsValidCommand(action.audioCommand)) {
            outError = L"Comando de audio no valido: '" + action.audioCommand +
                       L"' (use mute, micMute, volumeUp, volumeDown o volumeSet)";
            return false;
        }
        return true;
    }
    if (action.type == ActionType::Keys) {
        // M-15: al menos una secuencia de teclas válida o un texto
        if (action.keys.empty() && action.text.empty()) {
            outError = L"Accion keys sin 'keys' ni 'text'";
            return false;
        }
        if (!action.keys.empty()) {
            std::vector<KeySender::KeyCombo> combos;
            std::wstring bad;
            if (!KeySender::ParseKeySequence(action.keys, combos, &bad)) {
                outError = L"Secuencia de teclas no valida: " + bad;
                return false;
            }
        }
        return true;
    }
    if (action.type == ActionType::Exec || action.type == ActionType::Batch) {
        if (action.path.empty()) {
            outError = L"Ruta vacia en accion exec/batch";
            return false;
        }
        std::wstring resolved = utils::ResolvePath(baseDir, action.path);
        if (!utils::FileOrDirExists(resolved)) {
            outError = L"Archivo no encontrado: " + resolved;
            return false;
        }
    } else if (action.type == ActionType::Open) {
        if (action.target.empty()) {
            outError = L"Target vacio en accion open";
            return false;
        }
    }
    return true;
}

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
    item.confirm = jb.value("confirm", false); // M-23

    if (jb.contains("action") && jb["action"].is_object()) {
        const auto& ja = jb["action"];
        if (ParseActionType(ja.value("type", "")) == ActionType::Toggle) {
            // M-05: botón conmutador
            item.action = ButtonAction{};
            item.action.type = ActionType::Toggle;
            if (ja.contains("onAction")) item.toggleAction.onAction = ParseSimpleAction(ja["onAction"]);
            if (ja.contains("offAction")) item.toggleAction.offAction = ParseSimpleAction(ja["offAction"]);
            item.toggleAction.defaultOn = (ja.value("defaultState", "off") == "on");
            item.toggleState = item.toggleAction.defaultOn;
        } else if (ParseActionType(ja.value("type", "")) == ActionType::Multi) {
            // M-16: multi-acción
            item.action = ButtonAction{};
            item.action.type = ActionType::Multi;
            item.stopOnError = ja.value("stopOnError", true);
            if (ja.contains("steps") && ja["steps"].is_array()) {
                for (const auto& js : ja["steps"]) {
                    MultiStep step;
                    step.action = ParseSimpleAction(js);
                    step.delayMs = js.is_object() ? std::clamp(js.value("delayMs", 0), 0, 60000) : 0;
                    item.steps.push_back(std::move(step));
                }
            }
        } else {
            item.action = ParseSimpleAction(ja);
        }
    } else {
        item.action.type = ActionType::Invalid;
    }

    return item;
}

Profile ParseProfile(const json& jp) {
    Profile profile;
    profile.id = jp.value("id", "profile");
    profile.name = utils::Utf8ToWide(jp.value("name", "Perfil"));
    profile.icon = utils::Utf8ToWide(jp.value("icon", "⚡"));
    // M-22: aplicaciones que activan el perfil
    if (jp.contains("autoSwitch") && jp["autoSwitch"].is_array()) {
        for (const auto& app : jp["autoSwitch"]) {
            if (app.is_string() && !app.get<std::string>().empty()) {
                profile.autoSwitch.push_back(utils::Utf8ToWide(app.get<std::string>()));
            }
        }
    }

    if (jp.contains("buttons") && jp["buttons"].is_array()) {
        for (const auto& jb : jp["buttons"]) {
            profile.buttons.push_back(ParseButtonItem(jb));
        }
    }
    return profile;
}

} // namespace

bool ConfigLoader::ParseProfileJson(const std::string& utf8Json, Profile& outProfile, std::wstring& outError) {
    try {
        json j = json::parse(utf8Json);
        // Formato .sdprofile: { "format": "sdprofile", "version": 1, "profile": { ... } }
        const json* jp = &j;
        if (j.is_object() && j.contains("profile") && j["profile"].is_object()) {
            jp = &j["profile"];
        }
        if (!jp->is_object()) {
            outError = L"El JSON del perfil no es un objeto valido.";
            return false;
        }
        outProfile = ParseProfile(*jp);
        return true;
    } catch (const std::exception& e) {
        outError = L"Error de sintaxis JSON en el perfil:\n" + utils::Utf8ToWide(e.what());
        return false;
    }
}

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
        cfg.window.iconScale = std::clamp(w.value("iconScale", 45), 25, 100);
        cfg.window.spacing = std::clamp(w.value("spacing", 8), 0, 48);
        cfg.window.opacity = std::clamp(w.value("opacity", 0.95), 0.2, 1.0);
        cfg.window.theme = w.value("theme", "obsidian");
        cfg.window.showSystemStats = w.value("showSystemStats", true);
        cfg.window.minimizeToTray = w.value("minimizeToTray", false);
        cfg.window.autoStart = w.value("autoStart", false);
        cfg.window.uiScale = std::clamp(w.value("uiScale", 1.0), 0.75, 2.0);
        cfg.window.toggleHotkey = utils::Utf8ToWide(w.value("toggleHotkey", ""));
        cfg.window.autoSwitchProfiles = w.value("autoSwitchProfiles", true);
    }

    cfg.executingFeedbackMs = std::clamp(j.value("executingFeedbackMs", 800), 100, 5000);

    // 1. Cargar perfiles modernos si existen
    if (j.contains("profiles") && j["profiles"].is_array()) {
        for (const auto& jp : j["profiles"]) {
            if (!jp.is_object()) continue;
            cfg.profiles.push_back(ParseProfile(jp));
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

            std::wstring err;
            if (btn.action.type == ActionType::Toggle) {
                // M-05: validar ambas sub-acciones
                if (!ValidateSimpleAction(baseDir, btn.toggleAction.onAction, err)) {
                    btn.isValid = false;
                    btn.validationError = L"onAction: " + err;
                } else if (!ValidateSimpleAction(baseDir, btn.toggleAction.offAction, err)) {
                    btn.isValid = false;
                    btn.validationError = L"offAction: " + err;
                }
            } else if (btn.action.type == ActionType::Multi) {
                // M-16: validar cada paso
                if (btn.steps.empty()) {
                    btn.isValid = false;
                    btn.validationError = L"Multi-accion sin pasos";
                }
                for (size_t i = 0; i < btn.steps.size() && btn.isValid; ++i) {
                    if (!ValidateSimpleAction(baseDir, btn.steps[i].action, err)) {
                        btn.isValid = false;
                        btn.validationError = L"Paso " + std::to_wstring(i + 1) + L": " + err;
                    }
                }
            } else if (!ValidateSimpleAction(baseDir, btn.action, err)) {
                btn.isValid = false;
                btn.validationError = err;
            }
        }
    }
}

} // namespace sd
