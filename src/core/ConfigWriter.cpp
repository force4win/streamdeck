#include "core/ConfigWriter.h"
#include "core/Logger.h"
#include "utils/StringUtils.h"
#include <nlohmann/json.hpp>
#include <fstream>

using json = nlohmann::json;

namespace sd {

namespace {

json SerializeSimpleAction(const ButtonAction& action) {
    json ja = json::object();
    switch (action.type) {
        case ActionType::Exec:
            ja["type"] = "exec";
            ja["path"] = utils::WideToUtf8(action.path);
            break;
        case ActionType::Batch:
            ja["type"] = "batch";
            ja["path"] = utils::WideToUtf8(action.path);
            break;
        case ActionType::Open:
            ja["type"] = "open";
            ja["target"] = utils::WideToUtf8(action.target);
            break;
        case ActionType::Audio:
            // M-21
            ja["type"] = "audio";
            ja["command"] = utils::WideToUtf8(action.audioCommand);
            if (action.audioCommand == L"volumeUp" || action.audioCommand == L"volumeDown") ja["step"] = action.audioStep;
            if (action.audioCommand == L"volumeSet") ja["level"] = action.audioLevel;
            return ja;
        case ActionType::Keys:
            // M-15
            ja["type"] = "keys";
            if (!action.keys.empty()) ja["keys"] = utils::WideToUtf8(action.keys);
            if (!action.text.empty()) ja["text"] = utils::WideToUtf8(action.text);
            return ja;
        default:
            ja["type"] = "invalid";
            break;
    }

    if (!action.args.empty()) {
        ja["args"] = utils::WideToUtf8(action.args);
    }
    if (!action.workDir.empty()) {
        ja["workDir"] = utils::WideToUtf8(action.workDir);
    }
    // M-11: "hidden" siempre explícito en exec / batch (su valor por defecto depende del tipo)
    if (action.type == ActionType::Exec || action.type == ActionType::Batch) {
        ja["hidden"] = action.hidden;
    }
    return ja;
}

json SerializeButtonItem(const ButtonItem& item) {
    json jb = json::object();
    jb["id"] = item.id;
    jb["label"] = utils::WideToUtf8(item.label);

    if (!item.subLabel.empty()) {
        jb["subLabel"] = utils::WideToUtf8(item.subLabel);
    }
    if (!item.iconPath.empty()) {
        jb["icon"] = utils::WideToUtf8(item.iconPath);
    }
    if (!item.badge.empty()) {
        jb["badge"] = utils::WideToUtf8(item.badge);
    }
    if (!item.accentColor.empty()) {
        jb["accent"] = utils::WideToUtf8(item.accentColor);
    }
    if (!item.hotkey.empty()) {
        jb["hotkey"] = utils::WideToUtf8(item.hotkey);
    }
    if (item.confirm) {
        jb["confirm"] = true; // M-23
    }

    if (item.action.type == ActionType::Toggle) {
        // M-05: conmutador con sub-acciones
        json ja = json::object();
        ja["type"] = "toggle";
        ja["onAction"] = SerializeSimpleAction(item.toggleAction.onAction);
        ja["offAction"] = SerializeSimpleAction(item.toggleAction.offAction);
        ja["defaultState"] = item.toggleAction.defaultOn ? "on" : "off";
        jb["action"] = ja;
    } else if (item.action.type == ActionType::Multi) {
        // M-16: multi-acción
        json ja = json::object();
        ja["type"] = "multi";
        json jSteps = json::array();
        for (const auto& step : item.steps) {
            json js = SerializeSimpleAction(step.action);
            if (step.delayMs > 0) js["delayMs"] = step.delayMs;
            jSteps.push_back(js);
        }
        ja["steps"] = jSteps;
        if (!item.stopOnError) ja["stopOnError"] = false;
        jb["action"] = ja;
    } else {
        jb["action"] = SerializeSimpleAction(item.action);
    }
    return jb;
}

json SerializeProfile(const Profile& prof) {
    json jp = json::object();
    jp["id"] = prof.id;
    jp["name"] = utils::WideToUtf8(prof.name);
    jp["icon"] = utils::WideToUtf8(prof.icon);
    if (!prof.autoSwitch.empty()) { // M-22
        json apps = json::array();
        for (const auto& app : prof.autoSwitch) apps.push_back(utils::WideToUtf8(app));
        jp["autoSwitch"] = apps;
    }

    json jButtons = json::array();
    for (const auto& btn : prof.buttons) {
        jButtons.push_back(SerializeButtonItem(btn));
    }
    jp["buttons"] = jButtons;
    return jp;
}

json BuildJsonConfig(const AppConfig& config) {
    json j = json::object();

    // Window settings
    json jw = json::object();
    jw["alwaysOnTop"] = config.window.alwaysOnTop;
    jw["columns"] = config.window.columns;
    jw["rows"] = config.window.rows;
    jw["buttonSize"] = config.window.buttonSize;
    jw["iconScale"] = config.window.iconScale;
    jw["spacing"] = config.window.spacing;
    jw["opacity"] = config.window.opacity;
    jw["theme"] = config.window.theme;
    jw["showSystemStats"] = config.window.showSystemStats;
    jw["minimizeToTray"] = config.window.minimizeToTray;
    jw["autoStart"] = config.window.autoStart;
    jw["uiScale"] = config.window.uiScale;
    jw["toggleHotkey"] = utils::WideToUtf8(config.window.toggleHotkey);
    jw["autoSwitchProfiles"] = config.window.autoSwitchProfiles;
    j["window"] = jw;

    j["executingFeedbackMs"] = config.executingFeedbackMs;

    // Profiles vs buttons format
    // Si solo hay 1 perfil y su id es "default", podemos usar v1 o v2.
    // Sin embargo, mantener formato moderno profiles si hay más de 1 o tiene nombre personalizado.
    bool useV1 = (config.profiles.size() == 1 && config.profiles[0].id == "default" && config.profiles[0].name == L"General");

    if (useV1) {
        json jButtons = json::array();
        for (const auto& btn : config.profiles[0].buttons) {
            jButtons.push_back(SerializeButtonItem(btn));
        }
        j["buttons"] = jButtons;
    } else {
        json jProfiles = json::array();
        for (const auto& prof : config.profiles) {
            jProfiles.push_back(SerializeProfile(prof));
        }
        j["profiles"] = jProfiles;
    }

    return j;
}

} // namespace

bool ConfigWriter::WriteToFile(const std::wstring& filePath, const AppConfig& config) {
    try {
        json j = BuildJsonConfig(config);
        std::ofstream file(filePath.c_str());
        if (!file.is_open()) {
            Logger::Instance().Error("No se pudo abrir para escritura el archivo: " + utils::WideToUtf8(filePath));
            return false;
        }
        file << j.dump(4);
        file.close();
        Logger::Instance().Info("Configuracion guardada exitosamente en: " + utils::WideToUtf8(filePath));
        return true;
    } catch (const std::exception& e) {
        Logger::Instance().Error("Excepcion al escribir configuracion: " + std::string(e.what()));
        return false;
    }
}

std::string ConfigWriter::ProfileToJsonString(const Profile& profile) {
    json j = json::object();
    j["format"] = "sdprofile";
    j["version"] = 1;
    j["profile"] = SerializeProfile(profile);
    return j.dump(4);
}

std::string ConfigWriter::ToJsonString(const AppConfig& config) {
    try {
        json j = BuildJsonConfig(config);
        return j.dump(4);
    } catch (...) {
        return "{}";
    }
}

} // namespace sd
