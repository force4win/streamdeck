#pragma once

#include "core/Types.h"
#include <string>

namespace sd {

class ConfigLoader {
public:
    static bool LoadFromFile(const std::wstring& filePath, const std::wstring& baseDir, AppConfig& outConfig, std::wstring& outFatalError);
    static void ValidateButtons(const std::wstring& baseDir, AppConfig& config);
};

} // namespace sd
