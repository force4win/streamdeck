#include "core/ButtonFactory.h"
#include <windows.h>
#include <algorithm>
#include <cwctype>

namespace sd {

namespace {

std::wstring ToLower(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return s;
}

std::wstring ToUpper(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towupper(c)); });
    return s;
}

} // namespace

ButtonItem ButtonFactory::FromPath(const std::wstring& rawPath, std::set<std::string>& usedIds) {
    std::wstring path = rawPath;
    while (path.size() > 3 && (path.back() == L'\\' || path.back() == L'/')) path.pop_back();

    const DWORD attr = GetFileAttributesW(path.c_str());
    const bool isDir = (attr != INVALID_FILE_ATTRIBUTES) && (attr & FILE_ATTRIBUTE_DIRECTORY);

    size_t slash = path.find_last_of(L"\\/");
    std::wstring name = (slash == std::wstring::npos) ? path : path.substr(slash + 1);
    std::wstring ext;
    if (!isDir) {
        size_t dot = name.find_last_of(L'.');
        if (dot != std::wstring::npos && dot > 0) {
            ext = ToLower(name.substr(dot));
            name = name.substr(0, dot);
        }
    }
    if (name.empty()) name = path; // p. ej. una unidad "C:\"

    ButtonItem btn;
    int n = 1;
    do {
        btn.id = "drop_" + std::to_string(n++);
    } while (usedIds.count(btn.id) > 0);
    usedIds.insert(btn.id);

    btn.label = name;
    if (ext == L".exe" || ext == L".com") {
        btn.action.type = ActionType::Exec;
        btn.action.path = path;
        btn.action.hidden = false;
        btn.badge = L"APP";
        // el icono se extrae automáticamente del ejecutable
    } else if (ext == L".bat" || ext == L".cmd") {
        btn.action.type = ActionType::Batch;
        btn.action.path = path;
        btn.action.hidden = false;
        btn.badge = ToUpper(ext.substr(1));
        btn.iconPath = path; // icono del tipo de archivo (shell)
    } else {
        btn.action.type = ActionType::Open;
        btn.action.target = path;
        btn.badge = isDir ? L"DIR" : (ext.empty() ? L"" : ToUpper(ext.substr(1)));
        btn.iconPath = path; // icono del acceso directo, carpeta o documento (shell)
    }
    return btn;
}

} // namespace sd
