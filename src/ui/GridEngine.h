#pragma once

#include "core/Types.h"
#include "ui/IconCache.h"
#include <windows.h>
#include <string>

namespace sd {

struct RenderContext {
    int hoveredButtonIndex = -1;
    int pressedButtonIndex = -1;
    int hoveredProfileIndex = -1;
    bool hoveredPin = false;
    bool hoveredClose = false;
    bool isPinned = false;
    std::wstring statusMessage;
    int cpuPercent = 0;
    int ramUsedMB = 0;

    // M-02: Drag & Drop
    bool isDragging = false;
    int dragSourceIndex = -1;
    int dragTargetIndex = -1;
    POINT dragCursorPos{ 0, 0 };

    // M-21: estado de audio para los botones de tipo audio
    bool audioKnown = false;
    int audioVolume = 0;
    bool audioMuted = false;
    bool micKnown = false;
    bool micMuted = false;
};

class GridEngine {
public:
    static constexpr int kHeaderHeight = 36;
    static constexpr int kFooterHeight = 24;
    static constexpr int kPadding = 12;

    static SIZE CalculateWindowSize(const WindowConfig& cfg);
    static RECT GetButtonRect(const WindowConfig& cfg, int index);
    static int HitTestButton(const WindowConfig& cfg, int maxButtons, POINT pt);

    static RECT GetProfileTabRect(const AppConfig& config, int profileIndex, int windowWidth);
    static int HitTestProfileTab(const AppConfig& config, int windowWidth, POINT pt);
    // M-24: flechas de página en el pie (coordenadas lógicas)
    static RECT GetPagePrevRect(const WindowConfig& cfg);
    static RECT GetPageNextRect(const WindowConfig& cfg);

    static RECT GetPinButtonRect(int windowWidth);
    static RECT GetCloseButtonRect(int windowWidth);
    static bool IsInHeaderDraggableArea(const AppConfig& config, int windowWidth, POINT pt);

    static void Render(HDC hdc, const RECT& clientRect, const AppConfig& config,
                       const std::wstring& baseDir, IconCache& iconCache, const RenderContext& ctx);

private:
    static void DrawRoundedRect(Gdiplus::Graphics& g, Gdiplus::RectF rect, float radius,
                                const Gdiplus::Brush* fill, const Gdiplus::Pen* stroke);
    static void DrawFallbackGlyph(Gdiplus::Graphics& g, ActionType type, const Gdiplus::RectF& iconRect, Gdiplus::Color color);
    static Gdiplus::Color GetAccentColor(const std::wstring& accentName, ActionType actionType);
};

} // namespace sd
