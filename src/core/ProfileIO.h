#pragma once

#include "core/Types.h"
#include <windows.h>
#include <string>
#include <vector>

namespace sd {

// M-06: Importación / exportación de perfiles en formato .sdprofile (ZIP renombrado).
//
// Contenido del paquete:
//   profile.json  -> { "format": "sdprofile", "version": 1, "profile": { ... } }
//   icons/        -> iconos de imagen referenciados por los botones
//   scripts/      -> scripts .bat / .cmd / .ps1 referenciados con ruta relativa
class ProfileIO {
public:
    // Diálogos de archivo (vacío si el usuario cancela)
    static std::wstring PromptExportPath(HWND owner, const std::wstring& suggestedName);
    static std::wstring PromptImportPath(HWND owner);

    // Empaqueta el perfil y sus recursos en destFile.
    static bool ExportProfile(const Profile& profile, const std::wstring& baseDir,
                              const std::wstring& destFile, std::wstring& outError);

    // Extrae el paquete, copia iconos/scripts a baseDir (pidiendo confirmación antes de sobrescribir)
    // y devuelve el perfil listo para añadir, con id único respecto a existingProfiles.
    // Si el usuario cancela devuelve false con outError vacío.
    static bool ImportProfile(HWND owner, const std::wstring& srcFile, const std::wstring& baseDir,
                              const std::vector<Profile>& existingProfiles,
                              Profile& outProfile, std::wstring& outError);
};

} // namespace sd
