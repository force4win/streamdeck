#pragma once

#include "core/Types.h"
#include "ui/IconCache.h"
#include <windows.h>

namespace sd {

class GridEngine {
public:
    static constexpr int kHeaderHeight = 28;
    static constexpr int kPadding = 12;

    static SIZE CalculateWindowSize(const WindowConfig& cfg);
    static RECT GetButtonRect(const WindowConfig& cfg, int index);
    static int HitTest(const WindowConfig& cfg, int maxButtons, POINT pt);

    static void Render(HDC hdc, const RECT& clientRect, const AppConfig& config,
                       const std::wstring& baseDir, IconCache& iconCache, bool isPinned);

private:
    static void DrawRoundedRect(Gdiplus::Graphics& g, Gdiplus::RectF rect, float radius,
                                const Gdiplus::Brush* fill, const Gdiplus::Pen* stroke);
    static void DrawFallbackGlyph(Gdiplus::Graphics& g, ActionType type, const Gdiplus::RectF& iconRect);
};

} // namespace sd
