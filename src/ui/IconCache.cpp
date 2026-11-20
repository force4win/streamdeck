#include "ui/IconCache.h"
#include "core/Logger.h"
#include "utils/StringUtils.h"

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

    auto bmp = std::make_unique<Gdiplus::Bitmap>(resolvedPath.c_str());
    if (bmp->GetLastStatus() != Gdiplus::Ok) {
        Logger::Instance().LogW(LogLevel::Warning, L"No se pudo decodificar icono: " + resolvedPath);
        m_cache[resolvedPath] = nullptr;
        return nullptr;
    }

    Gdiplus::Bitmap* rawPtr = bmp.get();
    m_cache[resolvedPath] = std::move(bmp);
    return rawPtr;
}

} // namespace sd
