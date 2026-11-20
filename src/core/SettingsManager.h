#pragma once

#include "core/Types.h"
#include <string>

namespace sd {

class SettingsManager {
public:
    static bool Load(const std::wstring& filePath, WindowSettings& outSettings);
    static bool Save(const std::wstring& filePath, const WindowSettings& settings);
};

} // namespace sd
