#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace sd {

enum class ActionType {
    Exec,
    Batch,
    Open,
    Invalid
};

enum class ButtonState {
    Idle,
    Hover,
    Pressed,
    Executing,
    Error
};

struct ButtonAction {
    ActionType type = ActionType::Invalid;
    std::wstring path;
    std::wstring target;
    std::wstring args;
    std::wstring workDir;
    bool hidden = true;
};

struct ButtonItem {
    std::string id;
    std::wstring label;
    std::wstring iconPath;
    ButtonAction action;

    // Runtime state
    ButtonState state = ButtonState::Idle;
    bool isValid = true;
    std::wstring validationError;
    uint64_t stateExpireTick = 0;
};

struct WindowConfig {
    bool alwaysOnTop = true;
    int columns = 4;
    int rows = 3;
    int buttonSize = 96;
    int spacing = 8;
    double opacity = 0.95;
};

struct AppConfig {
    WindowConfig window;
    std::vector<ButtonItem> buttons;
    int executingFeedbackMs = 800;
};

struct WindowSettings {
    int x = -1; // -1 indicates auto-center on primary monitor
    int y = -1;
    bool alwaysOnTop = true;
};

} // namespace sd
