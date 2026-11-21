#pragma once

#include "core/Types.h"
#include <windows.h>
#include <string>

namespace sd {

class ConfigDialog {
public:
    // Construye el diálogo con una copia del config actual.
    // Si el usuario da "Guardar", modifica outConfig y retorna true.
    static bool Show(HWND parentHwnd, const std::wstring& configFilePath,
                     const std::wstring& baseDir, AppConfig& outConfig);
};

} // namespace sd
