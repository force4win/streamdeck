#include "ui/IconCache.h"
#include "core/Logger.h"
#include "utils/StringUtils.h"
#include <shellapi.h>
#include <cwctype>

namespace sd {

IconCache::IconCache() = default;

IconCache::~IconCache() {
    Shutdown();
}

void IconCache::Init() {
    if (m_initialized) return;
    Gdiplus::GdiplusStartupInput input;
    if (Gdiplus::GdiplusStartup(&m_gdiplusToken, &input, nullptr) == Gdiplus::Ok) {
        m_initialized = true;
    } else {
        Logger::Instance().Error("Fallo al inicializar GDI+.");
    }
}

void IconCache::Shutdown() {
    Clear();
    if (m_initialized) {
        Gdiplus::GdiplusShutdown(m_gdiplusToken);
        m_initialized = false;
    }
}

void IconCache::Clear() {
    m_cache.clear();
}

Gdiplus::Bitmap* IconCache::GetIcon(const std::wstring& resolvedPath) {
    if (!m_initialized || resolvedPath.empty()) return nullptr;

    auto it = m_cache.find(resolvedPath);
    if (it != m_cache.end()) {
        return it->second.get();
    }

    if (!utils::FileOrDirExists(resolvedPath)) {
        m_cache[resolvedPath] = nullptr;
        return nullptr;
    }

    std::wstring lowerPath = resolvedPath;
    for (auto& c : lowerPath) c = towlower(c);

    // 1. Si es un ejecutable (.exe, .dll, .ico), extraer icono nativo de Windows mediante SHGetFileInfoW
    if (lowerPath.ends_with(L".exe") || lowerPath.ends_with(L".ico") || lowerPath.ends_with(L".dll")) {
        SHFILEINFOW sfi{};
        DWORD_PTR res = SHGetFileInfoW(resolvedPath.c_str(), 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_LARGEICON);
        if (res && sfi.hIcon) {
            auto bmp = std::unique_ptr<Gdiplus::Bitmap>(Gdiplus::Bitmap::FromHICON(sfi.hIcon));
            DestroyIcon(sfi.hIcon);
            if (bmp && bmp->GetLastStatus() == Gdiplus::Ok) {
                Gdiplus::Bitmap* rawPtr = bmp.get();
                m_cache[resolvedPath] = std::move(bmp);
                return rawPtr;
            }
        }
    }

    // 2. Cargar como imagen directa con GDI+ (PNG, JPG, BMP)
    auto bmp = std::make_unique<Gdiplus::Bitmap>(resolvedPath.c_str());
    if (bmp->GetLastStatus() == Gdiplus::Ok) {
        Gdiplus::Bitmap* rawPtr = bmp.get();
        m_cache[resolvedPath] = std::move(bmp);
        return rawPtr;
    }

    // 3. Fallback: intentar SHGetFileInfoW en caso de ser otro tipo de archivo con icono registrado
    SHFILEINFOW sfi{};
    DWORD_PTR res = SHGetFileInfoW(resolvedPath.c_str(), 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_LARGEICON);
    if (res && sfi.hIcon) {
        auto fbBmp = std::unique_ptr<Gdiplus::Bitmap>(Gdiplus::Bitmap::FromHICON(sfi.hIcon));
        DestroyIcon(sfi.hIcon);
        if (fbBmp && fbBmp->GetLastStatus() == Gdiplus::Ok) {
            Gdiplus::Bitmap* rawPtr = fbBmp.get();
            m_cache[resolvedPath] = std::move(fbBmp);
            return rawPtr;
        }
    }

    Logger::Instance().LogW(LogLevel::Warning, L"No se pudo decodificar icono: " + resolvedPath);
    m_cache[resolvedPath] = nullptr;
    return nullptr;
}

} // namespace sd
