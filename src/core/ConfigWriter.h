#pragma once

#include "core/Types.h"
#include <string>

namespace sd {

class ConfigWriter {
public:
    // Serializa el AppConfig completo a un archivo JSON formateado con indentación
    static bool WriteToFile(const std::wstring& filePath, const AppConfig& config);

    // Serializa a string JSON (para vista previa o debug)
    static std::string ToJsonString(const AppConfig& config);

    // M-06: serializa un perfil individual con el envoltorio .sdprofile
    // { "format": "sdprofile", "version": 1, "profile": { ... } }
    static std::string ProfileToJsonString(const Profile& profile);
};

} // namespace sd
