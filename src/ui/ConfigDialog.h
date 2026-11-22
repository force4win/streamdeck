#pragma once

#include "core/Types.h"
#include <windows.h>
#include <string>

namespace sd {

// M-19: cómo abrir el editor (pestaña y elemento preseleccionados)
struct ConfigDialogOptions {
    int initialTab = 0;      // 0 = Apariencia, 1 = Perfiles, 2 = Botones
    int profileIndex = -1;   // -1 = perfil activo
    int buttonIndex = -1;    // botón a seleccionar en la pestaña Botones
    bool addNewButton = false; // crear un botón nuevo al abrir y seleccionarlo
};

class ConfigDialog {
public:
    // Construye el diálogo con una copia del config actual.
    // Si el usuario da "Guardar", modifica outConfig y retorna true.
    static bool Show(HWND parentHwnd, const std::wstring& configFilePath,
                     const std::wstring& baseDir, AppConfig& outConfig,
                     const ConfigDialogOptions& options = {});
};

} // namespace sd
