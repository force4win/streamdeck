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
};

} // namespace sd
