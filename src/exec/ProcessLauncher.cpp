#include "exec/ProcessLauncher.h"
#include "core/Logger.h"
#include "utils/StringUtils.h"
#include <windows.h>
#include <shellapi.h>

namespace sd {

std::wstring ProcessLauncher::FormatWin32Error(unsigned long errorCode) {
    wchar_t* msgBuf = nullptr;
    DWORD len = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, errorCode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPWSTR>(&msgBuf), 0, nullptr);

    std::wstring message = L"Win32 Error " + std::to_wstring(errorCode);
    if (len > 0 && msgBuf) {
        message += L": " + std::wstring(msgBuf, len);
        LocalFree(msgBuf);
        while (!message.empty() && (message.back() == L'\r' || message.back() == L'\n')) {
            message.pop_back();
        }
    }
    return message;
}

bool ProcessLauncher::Execute(const ButtonAction& action, const std::wstring& baseDir, std::wstring& outError) {
    std::wstring resolvedWorkDir = action.workDir.empty() ? L"" : utils::ResolvePath(baseDir, action.workDir);

    // M-10: variables de entorno también en los argumentos (CreateProcess no las expande)
    const std::wstring args = utils::ExpandEnvVars(action.args);

    switch (action.type) {
        case ActionType::Exec: {
            std::wstring resolvedExe = utils::ResolvePath(baseDir, action.path);
            return LaunchExecutable(resolvedExe, args, resolvedWorkDir, action.hidden, outError);
        }
        case ActionType::Batch: {
            std::wstring resolvedBat = utils::ResolvePath(baseDir, action.path);
            return LaunchBatch(resolvedBat, args, resolvedWorkDir, action.hidden, outError);
        }
        case ActionType::Open: {
            std::wstring resolvedTarget = utils::IsUrlOrUri(action.target)
                ? action.target
                : utils::ResolvePath(baseDir, action.target);
            return LaunchOpen(resolvedTarget, args, resolvedWorkDir, outError);
        }
        default:
            outError = L"Tipo de accion invalido.";
            return false;
    }
}

bool ProcessLauncher::LaunchExecutable(const std::wstring& exePath, const std::wstring& args,
                                       const std::wstring& workDir, bool hidden, std::wstring& outError) {
    if (!utils::FileOrDirExists(exePath)) {
        outError = L"Ejecutable no encontrado: " + exePath;
        Logger::Instance().LogW(LogLevel::Error, outError);
        return false;
    }

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    if (hidden) {
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
    }

    PROCESS_INFORMATION pi{};
    DWORD creationFlags = CREATE_NEW_PROCESS_GROUP | (hidden ? CREATE_NO_WINDOW : 0);

    std::wstring cmdLine = L"\"" + exePath + L"\"";
    if (!args.empty()) {
        cmdLine += L" " + args;
    }

    std::wstring effectiveWorkDir = workDir;
    if (effectiveWorkDir.empty()) {
        size_t pos = exePath.find_last_of(L"\\/");
        if (pos != std::wstring::npos) {
            effectiveWorkDir = exePath.substr(0, pos);
        }
    }

    BOOL created = CreateProcessW(
        nullptr,
        cmdLine.data(),
        nullptr,
        nullptr,
        FALSE,
        creationFlags,
        nullptr,
        effectiveWorkDir.empty() ? nullptr : effectiveWorkDir.c_str(),
        &si,
        &pi
    );

    if (!created) {
        outError = FormatWin32Error(GetLastError()) + L" (" + exePath + L")";
        Logger::Instance().LogW(LogLevel::Error, outError);
        return false;
    }

    // Immediate decoupling: close handles without waiting
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return true;
}

bool ProcessLauncher::LaunchBatch(const std::wstring& scriptPath, const std::wstring& args,
                                  const std::wstring& workDir, bool hidden, std::wstring& outError) {
    if (!utils::FileOrDirExists(scriptPath)) {
        outError = L"Script batch no encontrado: " + scriptPath;
        Logger::Instance().LogW(LogLevel::Error, outError);
        return false;
    }

    wchar_t cmdPath[MAX_PATH] = { 0 };
    if (GetSystemDirectoryW(cmdPath, MAX_PATH) == 0) {
        wcscpy_s(cmdPath, L"C:\\Windows\\System32");
    }
    std::wstring cmdExe = std::wstring(cmdPath) + L"\\cmd.exe";

    // cmd.exe /c ""C:\path with spaces\script.bat" args"
    std::wstring cmdLine = L"\"" + cmdExe + L"\" /c \"\"" + scriptPath + L"\"";
    if (!args.empty()) {
        cmdLine += L" " + args;
    }
    cmdLine += L"\"";

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    if (hidden) {
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
    }

    PROCESS_INFORMATION pi{};
    DWORD creationFlags = CREATE_NEW_PROCESS_GROUP | (hidden ? CREATE_NO_WINDOW : 0);

    std::wstring effectiveWorkDir = workDir;
    if (effectiveWorkDir.empty()) {
        size_t pos = scriptPath.find_last_of(L"\\/");
        if (pos != std::wstring::npos) {
            effectiveWorkDir = scriptPath.substr(0, pos);
        }
    }

    BOOL created = CreateProcessW(
        cmdExe.c_str(),
        cmdLine.data(),
        nullptr,
        nullptr,
        FALSE,
        creationFlags,
        nullptr,
        effectiveWorkDir.empty() ? nullptr : effectiveWorkDir.c_str(),
        &si,
        &pi
    );

    if (!created) {
        outError = FormatWin32Error(GetLastError()) + L" (" + scriptPath + L")";
        Logger::Instance().LogW(LogLevel::Error, outError);
        return false;
    }

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return true;
}

bool ProcessLauncher::LaunchOpen(const std::wstring& target, const std::wstring& args,
                                 const std::wstring& workDir, std::wstring& outError) {
    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    sei.lpVerb = L"open";
    sei.lpFile = target.c_str();
    sei.lpParameters = args.empty() ? nullptr : args.c_str();
    sei.lpDirectory = workDir.empty() ? nullptr : workDir.c_str();
    sei.nShow = SW_SHOWNORMAL;

    if (!ShellExecuteExW(&sei)) {
        outError = FormatWin32Error(GetLastError()) + L" (" + target + L")";
        Logger::Instance().LogW(LogLevel::Error, outError);
        return false;
    }

    if (sei.hProcess) {
        CloseHandle(sei.hProcess);
    }
    return true;
}

} // namespace sd
