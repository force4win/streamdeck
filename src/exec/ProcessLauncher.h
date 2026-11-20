#pragma once

#include "core/Types.h"
#include <string>

namespace sd {

class ProcessLauncher {
public:
    static bool Execute(const ButtonAction& action, const std::wstring& baseDir, std::wstring& outError);

private:
    static bool LaunchExecutable(const std::wstring& exePath, const std::wstring& args,
                                 const std::wstring& workDir, bool hidden, std::wstring& outError);
    static bool LaunchBatch(const std::wstring& scriptPath, const std::wstring& args,
                            const std::wstring& workDir, bool hidden, std::wstring& outError);
    static bool LaunchOpen(const std::wstring& target, const std::wstring& args,
                           const std::wstring& workDir, std::wstring& outError);
    static std::wstring FormatWin32Error(unsigned long errorCode);
};

} // namespace sd
