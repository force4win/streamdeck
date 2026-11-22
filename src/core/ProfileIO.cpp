#include "core/ProfileIO.h"
#include "core/ConfigLoader.h"
#include "core/ConfigWriter.h"
#include "core/Logger.h"
#include "utils/StringUtils.h"
#include "miniz.h" // M-27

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

// ------------------------------------------------------------
// M-27: ZIP con miniz (sin PowerShell). Todo en memoria para soportar rutas Unicode.
// ------------------------------------------------------------
constexpr unsigned long long kMaxUnzippedBytes = 200ULL * 1024ULL * 1024ULL; // protección contra "bombas ZIP"

bool ReadWholeFile(const fs::path& p, std::string& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f.is_open()) return false;
    std::ostringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}

bool WriteWholeFile(const fs::path& p, const void* data, size_t size) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    if (!f.is_open()) return false;
    f.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
    return f.good();
}

// Rechaza entradas peligrosas del ZIP (zip-slip): rutas absolutas, unidades o componentes ".."
bool IsSafeArchivePath(const std::wstring& rel) {
    if (rel.empty() || rel[0] == L'/' || rel[0] == L'\\' || rel.find(L':') != std::wstring::npos) return false;
    for (const auto& part : fs::path(rel)) {
        if (part == L"..") return false;
    }
    return true;
}

bool ZipDirectory(const std::wstring& srcDir, const std::wstring& destFile, std::wstring& outError) {
    mz_zip_archive zip{};
    if (!mz_zip_writer_init_heap(&zip, 0, 64 * 1024)) {
        outError = L"No se pudo inicializar el compresor ZIP.";
        return false;
    }

    std::error_code ec;
    bool ok = true;
    for (const auto& entry : fs::recursive_directory_iterator(fs::path(srcDir), ec)) {
        if (!entry.is_regular_file(ec)) continue;
        std::wstring rel = fs::relative(entry.path(), fs::path(srcDir), ec).generic_wstring();
        std::string data;
        if (ec || !ReadWholeFile(entry.path(), data)) {
            outError = L"No se pudo leer: " + entry.path().wstring();
            ok = false;
            break;
        }
        std::string name = utils::WideToUtf8(rel); // nombres UTF-8 dentro del ZIP
        if (!mz_zip_writer_add_mem(&zip, name.c_str(), data.data(), data.size(), MZ_DEFAULT_COMPRESSION)) {
            outError = L"No se pudo añadir al ZIP: " + rel;
            ok = false;
            break;
        }
    }
    if (ok && ec) {
        outError = L"No se pudo recorrer la carpeta temporal del perfil.";
        ok = false;
    }

    void* buffer = nullptr;
    size_t size = 0;
    if (ok && !mz_zip_writer_finalize_heap_archive(&zip, &buffer, &size)) {
        outError = L"No se pudo finalizar el archivo ZIP.";
        ok = false;
    }
    mz_zip_writer_end(&zip);

    if (ok && !WriteWholeFile(fs::path(destFile), buffer, size)) {
        outError = L"No se pudo escribir el archivo: " + destFile;
        ok = false;
    }
    if (buffer) mz_free(buffer);
    return ok;
}

bool UnzipToDirectory(const std::wstring& srcFile, const std::wstring& destDir, std::wstring& outError) {
    std::string archive;
    if (!ReadWholeFile(fs::path(srcFile), archive)) {
        outError = L"No se pudo leer el archivo: " + srcFile;
        return false;
    }

    mz_zip_archive zip{};
    if (!mz_zip_reader_init_mem(&zip, archive.data(), archive.size(), 0)) {
        outError = L"El archivo no es un paquete .sdprofile válido (ZIP dañado o de otro formato).";
        return false;
    }

    bool ok = true;
    unsigned long long total = 0;
    const mz_uint count = mz_zip_reader_get_num_files(&zip);
    for (mz_uint i = 0; i < count && ok; ++i) {
        mz_zip_archive_file_stat st{};
        if (!mz_zip_reader_file_stat(&zip, i, &st)) {
            outError = L"Entrada ZIP ilegible.";
            ok = false;
            break;
        }
        if (mz_zip_reader_is_file_a_directory(&zip, i)) continue;

        std::wstring rel = utils::Utf8ToWide(st.m_filename);
        if (!IsSafeArchivePath(rel)) {
            outError = L"El paquete contiene una ruta no permitida: " + rel;
            ok = false;
            break;
        }
        total += st.m_uncomp_size;
        if (total > kMaxUnzippedBytes) {
            outError = L"El paquete es demasiado grande (más de 200 MB descomprimido).";
            ok = false;
            break;
        }

        size_t size = 0;
        void* data = mz_zip_reader_extract_to_heap(&zip, i, &size, 0);
        if (!data) {
            outError = L"No se pudo descomprimir: " + rel;
            ok = false;
            break;
        }
        fs::path target = fs::path(destDir) / fs::path(rel);
        std::error_code ec;
        fs::create_directories(target.parent_path(), ec);
        if (!WriteWholeFile(target, data, size)) {
            outError = L"No se pudo escribir: " + target.wstring();
            ok = false;
        }
        mz_free(data);
    }
    mz_zip_reader_end(&zip);
    return ok;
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
