#include "core/ProfileIO.h"
#include "core/ConfigLoader.h"
#include "core/ConfigWriter.h"
#include "core/Logger.h"
#include "utils/StringUtils.h"

#include <commdlg.h>
#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>

namespace fs = std::filesystem;

namespace sd {

namespace {

constexpr DWORD kPowerShellTimeoutMs = 120000;

// ------------------------------------------------------------
// Utilidades de cadenas y rutas
// ------------------------------------------------------------
std::wstring ToLower(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return s;
}

// Forma comparable de una ruta relativa: minúsculas y separadores '/'
std::wstring NormalizeRel(const std::wstring& p) {
    std::wstring s = ToLower(p);
    std::replace(s.begin(), s.end(), L'\\', L'/');
    while (s.rfind(L"./", 0) == 0) s.erase(0, 2);
    return s;
}

bool IsRelativePath(const std::wstring& p) {
    if (p.empty()) return false;
    if (utils::IsUrlOrUri(p)) return false;
    if (p.find(L'%') != std::wstring::npos) return false; // M-10: rutas con variables ya son portables
    if (p.size() >= 2 && p[1] == L':') return false;
    if (p[0] == L'\\' || p[0] == L'/') return false;
    return true;
}

// Misma heurística que GridEngine: cadena corta sin '.', '\' ni '/' => emoji
bool LooksLikeEmoji(const std::wstring& icon) {
    return !icon.empty() && icon.length() <= 4 &&
           icon.find(L'.') == std::wstring::npos &&
           icon.find(L'\\') == std::wstring::npos &&
           icon.find(L'/') == std::wstring::npos;
}

bool HasExtension(const std::wstring& path, std::initializer_list<const wchar_t*> exts) {
    std::wstring ext = ToLower(fs::path(path).extension().wstring());
    for (const auto* e : exts) {
        if (ext == e) return true;
    }
    return false;
}

std::wstring PsQuote(const std::wstring& s) {
    std::wstring out = L"'";
    for (wchar_t c : s) {
        out += c;
        if (c == L'\'') out += L'\'';
    }
    return out + L"'";
}

std::string Base64Encode(const unsigned char* data, size_t len) {
    static const char* tbl = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((len + 2) / 3) * 4);
    for (size_t i = 0; i < len; i += 3) {
        unsigned v = data[i] << 16;
        if (i + 1 < len) v |= data[i + 1] << 8;
        if (i + 2 < len) v |= data[i + 2];
        out += tbl[(v >> 18) & 63];
        out += tbl[(v >> 12) & 63];
        out += (i + 1 < len) ? tbl[(v >> 6) & 63] : '=';
        out += (i + 2 < len) ? tbl[v & 63] : '=';
    }
    return out;
}

// Ejecuta un script de PowerShell oculto (vía -EncodedCommand para soportar rutas Unicode)
bool RunPowerShell(const std::wstring& script, std::wstring& outError) {
    std::wstring b64 = utils::Utf8ToWide(Base64Encode(reinterpret_cast<const unsigned char*>(script.data()),
                                                      script.size() * sizeof(wchar_t)));

    wchar_t sysDir[MAX_PATH] = { 0 };
    GetSystemDirectoryW(sysDir, MAX_PATH);
    std::wstring psExe = std::wstring(sysDir) + L"\\WindowsPowerShell\\v1.0\\powershell.exe";

    std::wstring cmdLine = L"\"" + psExe + L"\" -NoProfile -NonInteractive -ExecutionPolicy Bypass -EncodedCommand " + b64;

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi{};

    if (!CreateProcessW(nullptr, cmdLine.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                        nullptr, nullptr, &si, &pi)) {
        outError = L"No se pudo iniciar PowerShell (error " + std::to_wstring(GetLastError()) + L").";
        return false;
    }

    DWORD wait = WaitForSingleObject(pi.hProcess, kPowerShellTimeoutMs);
    DWORD exitCode = 1;
    if (wait == WAIT_OBJECT_0) {
        GetExitCodeProcess(pi.hProcess, &exitCode);
    } else {
        TerminateProcess(pi.hProcess, 1);
        outError = L"La operación ZIP tardó demasiado y fue cancelada.";
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    if (wait == WAIT_OBJECT_0 && exitCode != 0) {
        outError = L"PowerShell devolvió el código de error " + std::to_wstring(exitCode) + L".";
    }
    return wait == WAIT_OBJECT_0 && exitCode == 0;
}

bool ZipDirectory(const std::wstring& srcDir, const std::wstring& destFile, std::wstring& outError) {
    std::wstring script =
        L"$ErrorActionPreference='Stop';"
        L"Add-Type -AssemblyName System.IO.Compression.FileSystem;"
        L"if (Test-Path -LiteralPath " + PsQuote(destFile) + L") { Remove-Item -LiteralPath " + PsQuote(destFile) + L" -Force };"
        L"[System.IO.Compression.ZipFile]::CreateFromDirectory(" + PsQuote(srcDir) + L", " + PsQuote(destFile) + L")";
    return RunPowerShell(script, outError);
}

bool UnzipToDirectory(const std::wstring& srcFile, const std::wstring& destDir, std::wstring& outError) {
    std::wstring script =
        L"$ErrorActionPreference='Stop';"
        L"Add-Type -AssemblyName System.IO.Compression.FileSystem;"
        L"[System.IO.Compression.ZipFile]::ExtractToDirectory(" + PsQuote(srcFile) + L", " + PsQuote(destDir) + L")";
    return RunPowerShell(script, outError);
}

fs::path MakeTempDir(const wchar_t* prefix) {
    wchar_t tmp[MAX_PATH] = { 0 };
    GetTempPathW(MAX_PATH, tmp);
    fs::path dir = fs::path(tmp) / (std::wstring(prefix) + std::to_wstring(GetCurrentProcessId()) + L"_" +
                                    std::to_wstring(GetTickCount64()));
    std::error_code ec;
    fs::create_directories(dir, ec);
    return dir;
}

void RemoveTempDir(const fs::path& dir) {
    std::error_code ec;
    fs::remove_all(dir, ec);
}

bool ReadFileBytes(const fs::path& p, std::string& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f.is_open()) return false;
    std::ostringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}

bool FilesAreIdentical(const fs::path& a, const fs::path& b) {
    std::error_code ec;
    if (fs::file_size(a, ec) != fs::file_size(b, ec)) return false;
    std::string da, db;
    return ReadFileBytes(a, da) && ReadFileBytes(b, db) && da == db;
}

// Nombre único dentro de una carpeta: "nombre (2).ext", "nombre (3).ext", ...
std::wstring UniqueFileName(const fs::path& dir, const std::wstring& fileName,
                            const std::set<std::wstring>* takenLower = nullptr) {
    fs::path fp(fileName);
    std::wstring stem = fp.stem().wstring();
    std::wstring ext = fp.extension().wstring();
    for (int n = 2; n < 10000; ++n) {
        std::wstring candidate = stem + L" (" + std::to_wstring(n) + L")" + ext;
        bool taken = takenLower && takenLower->count(ToLower(candidate));
        if (!taken && !fs::exists(dir / candidate)) return candidate;
    }
    return stem + L"_" + std::to_wstring(GetTickCount64()) + ext;
}

// ------------------------------------------------------------
// Empaquetado de recursos referenciados
// ------------------------------------------------------------
class ResourcePacker {
public:
    ResourcePacker(const std::wstring& baseDir, const fs::path& packageDir)
        : m_baseDir(baseDir), m_packageDir(packageDir) {}

    // Copia el archivo a <sub>/ dentro del paquete y devuelve la nueva ruta relativa ("icons/x.png").
    std::wstring Pack(const std::wstring& resolvedPath, const wchar_t* sub) {
        std::wstring key = ToLower(resolvedPath);
        auto it = m_packed.find(key);
        if (it != m_packed.end()) return it->second;

        fs::path subDir = m_packageDir / sub;
        std::error_code ec;
        fs::create_directories(subDir, ec);

        std::wstring name = fs::path(resolvedPath).filename().wstring();
        auto& used = m_usedNames[sub];
        if (used.count(ToLower(name))) {
            name = UniqueFileName(subDir, name, &used);
        }
        fs::copy_file(resolvedPath, subDir / name, fs::copy_options::overwrite_existing, ec);
        if (ec) {
            Logger::Instance().LogW(LogLevel::Warning, L"No se pudo empaquetar: " + resolvedPath);
            return L"";
        }
        used.insert(ToLower(name));

        std::wstring rel = std::wstring(sub) + L"/" + name;
        m_packed[key] = rel;
        ++m_count;
        return rel;
    }

    void PackIcon(std::wstring& iconPath) {
        if (iconPath.empty() || LooksLikeEmoji(iconPath)) return;
        if (!HasExtension(iconPath, { L".png", L".jpg", L".jpeg", L".ico", L".bmp", L".gif" })) return;
        std::wstring resolved = utils::ResolvePath(m_baseDir, iconPath);
        std::error_code ec;
        if (!fs::is_regular_file(resolved, ec)) return;
        std::wstring rel = Pack(resolved, L"icons");
        if (!rel.empty()) iconPath = rel;
    }

    void PackScript(ButtonAction& action) {
        if (action.type != ActionType::Exec && action.type != ActionType::Batch) return;
        if (!IsRelativePath(action.path)) return; // solo rutas relativas son portables
        if (!HasExtension(action.path, { L".bat", L".cmd", L".ps1" })) return;
        std::wstring resolved = utils::ResolvePath(m_baseDir, action.path);
        std::error_code ec;
        if (!fs::is_regular_file(resolved, ec)) return;
        std::wstring rel = Pack(resolved, L"scripts");
        if (!rel.empty()) action.path = rel;
    }

    int Count() const { return m_count; }

private:
    std::wstring m_baseDir;
    fs::path m_packageDir;
    std::map<std::wstring, std::wstring> m_packed;                 // ruta resuelta (lower) -> rel
    std::map<std::wstring, std::set<std::wstring>> m_usedNames;    // subcarpeta -> nombres (lower)
    int m_count = 0;
};

// Sustituye referencias "icons/a.png" -> "icons/a (2).png" tras renombrar al importar
void RewriteReference(std::wstring& value, const std::map<std::wstring, std::wstring>& renames) {
    if (value.empty()) return;
    auto it = renames.find(NormalizeRel(value));
    if (it != renames.end()) value = it->second;
}

void RewriteProfileReferences(Profile& profile, const std::map<std::wstring, std::wstring>& renames) {
    if (renames.empty()) return;
    for (auto& btn : profile.buttons) {
        RewriteReference(btn.iconPath, renames);
        for (ButtonAction* a : { &btn.action, &btn.toggleAction.onAction, &btn.toggleAction.offAction }) {
            RewriteReference(a->path, renames);
            RewriteReference(a->target, renames);
        }
        for (auto& step : btn.steps) { // M-16
            RewriteReference(step.action.path, renames);
            RewriteReference(step.action.target, renames);
        }
    }
}

std::wstring SanitizeFileName(const std::wstring& name) {
    std::wstring out;
    for (wchar_t c : name) {
        if (wcschr(L"<>:\"/\\|?*", c) || c < 32) out += L'_';
        else out += c;
    }
    while (!out.empty() && (out.back() == L' ' || out.back() == L'.')) out.pop_back();
    return out.empty() ? std::wstring(L"perfil") : out;
}

} // namespace

// ------------------------------------------------------------
// Diálogos
// ------------------------------------------------------------
std::wstring ProfileIO::PromptExportPath(HWND owner, const std::wstring& suggestedName) {
    wchar_t fileName[MAX_PATH] = { 0 };
    std::wstring initial = SanitizeFileName(suggestedName) + L".sdprofile";
    lstrcpynW(fileName, initial.c_str(), MAX_PATH);

    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"Perfil de Stream Deck (*.sdprofile)\0*.sdprofile\0Todos los archivos (*.*)\0*.*\0";
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"sdprofile";
    ofn.lpstrTitle = L"Exportar perfil";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    return GetSaveFileNameW(&ofn) ? std::wstring(fileName) : L"";
}

std::wstring ProfileIO::PromptImportPath(HWND owner) {
    wchar_t fileName[MAX_PATH] = { 0 };
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"Perfil de Stream Deck (*.sdprofile)\0*.sdprofile\0Todos los archivos (*.*)\0*.*\0";
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = L"Importar perfil";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    return GetOpenFileNameW(&ofn) ? std::wstring(fileName) : L"";
}

// ------------------------------------------------------------
// Exportación
// ------------------------------------------------------------
bool ProfileIO::ExportProfile(const Profile& profile, const std::wstring& baseDir,
                              const std::wstring& destFile, std::wstring& outError) {
    fs::path work = MakeTempDir(L"sdprofile_export_");
    if (!fs::exists(work)) {
        outError = L"No se pudo crear una carpeta temporal.";
        return false;
    }

    Profile pkg = profile;
    ResourcePacker packer(baseDir, work);
    for (auto& btn : pkg.buttons) {
        packer.PackIcon(btn.iconPath);
        if (btn.action.type == ActionType::Toggle) {
            packer.PackScript(btn.toggleAction.onAction);
            packer.PackScript(btn.toggleAction.offAction);
        } else if (btn.action.type == ActionType::Multi) {
            for (auto& step : btn.steps) packer.PackScript(step.action); // M-16
        } else {
            packer.PackScript(btn.action);
        }
    }

    {
        std::ofstream f(work / L"profile.json", std::ios::binary | std::ios::trunc);
        if (!f.is_open()) {
            RemoveTempDir(work);
            outError = L"No se pudo escribir profile.json en la carpeta temporal.";
            return false;
        }
        f << ConfigWriter::ProfileToJsonString(pkg);
    }

    bool ok = ZipDirectory(work.wstring(), destFile, outError);
    RemoveTempDir(work);

    if (ok) {
        Logger::Instance().LogW(LogLevel::Info, L"Perfil '" + profile.name + L"' exportado a " + destFile +
                                L" (" + std::to_wstring(packer.Count()) + L" recursos)");
    } else {
        outError = L"No se pudo crear el archivo .sdprofile.\n" + outError;
        Logger::Instance().LogW(LogLevel::Error, outError);
    }
    return ok;
}

// ------------------------------------------------------------
// Importación
// ------------------------------------------------------------
bool ProfileIO::ImportProfile(HWND owner, const std::wstring& srcFile, const std::wstring& baseDir,
                              const std::vector<Profile>& existingProfiles,
                              Profile& outProfile, std::wstring& outError) {
    fs::path work = MakeTempDir(L"sdprofile_import_");
    if (!fs::exists(work)) {
        outError = L"No se pudo crear una carpeta temporal.";
        return false;
    }

    if (!UnzipToDirectory(srcFile, work.wstring(), outError)) {
        RemoveTempDir(work);
        outError = L"El archivo no es un paquete .sdprofile válido (ZIP).\n" + outError;
        return false;
    }

    std::string jsonText;
    if (!ReadFileBytes(work / L"profile.json", jsonText)) {
        RemoveTempDir(work);
        outError = L"El paquete no contiene profile.json.";
        return false;
    }

    Profile profile;
    if (!ConfigLoader::ParseProfileJson(jsonText, profile, outError)) {
        RemoveTempDir(work);
        return false;
    }

    // Copiar recursos, sin sobrescribir sin confirmación
    std::map<std::wstring, std::wstring> renames; // "icons/a.png" (normalizado) -> "icons/a (2).png"
    for (const wchar_t* sub : { L"icons", L"scripts" }) {
        fs::path srcSub = work / sub;
        std::error_code ec;
        if (!fs::is_directory(srcSub, ec)) continue;

        fs::path dstSub = fs::path(baseDir) / sub;
        fs::create_directories(dstSub, ec);

        for (const auto& entry : fs::directory_iterator(srcSub, ec)) {
            if (!entry.is_regular_file()) continue;
            std::wstring name = entry.path().filename().wstring();
            fs::path dst = dstSub / name;

            if (fs::exists(dst)) {
                if (FilesAreIdentical(entry.path(), dst)) continue; // mismo contenido: nada que hacer

                std::wstring msg = L"El archivo \"" + std::wstring(sub) + L"\\" + name +
                                   L"\" ya existe con un contenido diferente.\n\n"
                                   L"Sí: sobrescribir el archivo existente\n"
                                   L"No: conservar ambos (el importado se renombrará)\n"
                                   L"Cancelar: abortar la importación";
                int choice = MessageBoxW(owner, msg.c_str(), L"Importar perfil - Conflicto de archivos",
                                         MB_ICONQUESTION | MB_YESNOCANCEL);
                if (choice == IDCANCEL) {
                    RemoveTempDir(work);
                    outError.clear(); // cancelado por el usuario
                    return false;
                }
                if (choice == IDNO) {
                    std::wstring newName = UniqueFileName(dstSub, name);
                    renames[NormalizeRel(std::wstring(sub) + L"/" + name)] = std::wstring(sub) + L"/" + newName;
                    dst = dstSub / newName;
                }
            }

            fs::copy_file(entry.path(), dst, fs::copy_options::overwrite_existing, ec);
            if (ec) {
                Logger::Instance().LogW(LogLevel::Warning, L"No se pudo copiar el recurso importado: " + dst.wstring());
            }
        }
    }
    RemoveTempDir(work);

    RewriteProfileReferences(profile, renames);

    // Garantizar id único
    auto idTaken = [&](const std::string& id) {
        return std::any_of(existingProfiles.begin(), existingProfiles.end(),
                           [&](const Profile& p) { return p.id == id; });
    };
    if (profile.id.empty()) profile.id = "importado";
    if (idTaken(profile.id)) {
        std::string base = profile.id;
        int n = 2;
        while (idTaken(base + "_" + std::to_string(n))) ++n;
        profile.id = base + "_" + std::to_string(n);
    }

    // Evitar nombres de pestaña duplicados
    auto nameTaken = [&](const std::wstring& name) {
        return std::any_of(existingProfiles.begin(), existingProfiles.end(),
                           [&](const Profile& p) { return p.name == name; });
    };
    if (nameTaken(profile.name)) {
        std::wstring base = profile.name;
        int n = 2;
        while (nameTaken(base + L" (" + std::to_wstring(n) + L")")) ++n;
        profile.name = base + L" (" + std::to_wstring(n) + L")";
    }

    Logger::Instance().LogW(LogLevel::Info, L"Perfil importado desde " + srcFile + L": " + profile.name);
    outProfile = std::move(profile);
    return true;
}

} // namespace sd
