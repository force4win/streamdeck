#pragma once

#include "core/Types.h"
#include <set>
#include <string>

namespace sd {

// M-20: creación de botones a partir de archivos o carpetas soltados sobre el panel.
class ButtonFactory {
public:
    // .exe/.com -> exec (visible) · .bat/.cmd -> batch (visible) · resto (accesos directos, .url,
    // carpetas, documentos) -> open. La etiqueta es el nombre sin extensión.
    // `usedIds` se actualiza con el id generado ("drop_<n>").
    static ButtonItem FromPath(const std::wstring& path, std::set<std::string>& usedIds);
};

} // namespace sd
