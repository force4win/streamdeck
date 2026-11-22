#pragma once

#include "core/Types.h"
#include <string>

namespace sd {

// M-21: control del volumen del sistema y del micrófono (Core Audio).
class AudioController {
public:
    struct State {
        bool outputAvailable = false;
        int volume = 0;        // 0 - 100
        bool muted = false;
        bool micAvailable = false;
        bool micMuted = false;
    };

    // Comandos válidos para ButtonAction::audioCommand
    static bool IsValidCommand(const std::wstring& command);

    // Estado actual de la salida y del micrófono predeterminados.
    static State Query();

    // Ejecuta mute / micMute / volumeUp / volumeDown / volumeSet.
    static bool Execute(const ButtonAction& action, std::wstring& outError);
};

} // namespace sd
