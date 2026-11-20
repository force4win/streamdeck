#pragma once

#include <string>
#include <unordered_map>
#include <memory>
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

namespace sd {

class IconCache {
public:
    IconCache();
    ~IconCache();

    void Init();
    void Shutdown();
    void Clear();

    // Returns pointer to cached Gdiplus::Bitmap (or nullptr if failed/missing)
    Gdiplus::Bitmap* GetIcon(const std::wstring& resolvedPath);

private:
    ULONG_PTR m_gdiplusToken = 0;
    bool m_initialized = false;
    std::unordered_map<std::wstring, std::unique_ptr<Gdiplus::Bitmap>> m_cache;
};

} // namespace sd
