#pragma once

#include <string>
#include <windows.h>

namespace sd::utils {

inline std::wstring Utf8ToWide(const std::string& str) {
    if (str.empty()) return L"";
    int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), nullptr, 0);
    if (sizeNeeded <= 0) return L"";
    std::wstring result(sizeNeeded, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), result.data(), sizeNeeded);
    return result;
}

inline std::string WideToUtf8(const std::wstring& wstr) {
    if (wstr.empty()) return "";
    int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, wstr.data(), static_cast<int>(wstr.size()), nullptr, 0, nullptr, nullptr);
    if (sizeNeeded <= 0) return "";
    std::string result(sizeNeeded, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.data(), static_cast<int>(wstr.size()), result.data(), sizeNeeded, nullptr, nullptr);
    return result;
}

inline std::wstring GetExecutableDir() {
    wchar_t buffer[MAX_PATH] = { 0 };
    GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    std::wstring path(buffer);
    size_t pos = path.find_last_of(L"\\/");
    if (pos != std::wstring::npos) {
        return path.substr(0, pos);
    }
    return L".";
}

inline std::wstring ResolvePath(const std::wstring& baseDir, const std::wstring& relativeOrAbsolute) {
    if (relativeOrAbsolute.empty()) return L"";
    // Check if URL or protocol (e.g., https://, ms-settings:)
    if (relativeOrAbsolute.find(L"://") != std::wstring::npos ||
        (relativeOrAbsolute.size() > 3 && relativeOrAbsolute.find(L':') != std::wstring::npos && relativeOrAbsolute[1] != L':')) {
        return relativeOrAbsolute;
    }
    // Check if already absolute Windows path (e.g., C:\ or \\server)
    if ((relativeOrAbsolute.size() >= 2 && relativeOrAbsolute[1] == L':') ||
        (relativeOrAbsolute.size() >= 2 && relativeOrAbsolute[0] == L'\\' && relativeOrAbsolute[1] == L'\\')) {
        return relativeOrAbsolute;
    }
    return baseDir + L"\\" + relativeOrAbsolute;
}

inline bool FileOrDirExists(const std::wstring& path) {
    if (path.empty()) return false;
    DWORD attr = GetFileAttributesW(path.c_str());
    return (attr != INVALID_FILE_ATTRIBUTES);
}

inline bool IsUrlOrUri(const std::wstring& target) {
    return target.find(L"://") != std::wstring::npos ||
           target.starts_with(L"ms-settings:") ||
           target.starts_with(L"mailto:");
}

} // namespace sd::utils
