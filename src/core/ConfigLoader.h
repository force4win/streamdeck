#pragma once

#include "core/Types.h"
#include <string>

namespace sd {

class ConfigLoader {
public:
    static bool LoadFromFile(const std::wstring& filePath, const std::wstring& baseDir, AppConfig& outConfig, std::wstring& outFatalError);
    static void ValidateButtons(const std::wstring& baseDir, AppConfig& config);

    // M-06: parsea un perfil individual (objeto perfil o envoltorio .sdprofile con clave "profile")
    static bool ParseProfileJson(const std::string& utf8Json, Profile& outProfile, std::wstring& outError);
};

} // namespace sd
