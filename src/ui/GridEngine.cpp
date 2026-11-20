#include "ui/GridEngine.h"
#include "utils/StringUtils.h"
#include <gdiplus.h>
#include <algorithm>

namespace sd {

SIZE GridEngine::CalculateWindowSize(const WindowConfig& cfg) {
    int width = (kPadding * 2) + (cfg.columns * cfg.buttonSize) + ((cfg.columns - 1) * cfg.spacing);
    int height = kHeaderHeight + kPadding + (cfg.rows * cfg.buttonSize) + ((cfg.rows - 1) * cfg.spacing) + kPadding;
    return SIZE{ width, height };
}

RECT GridEngine::GetButtonRect(const WindowConfig& cfg, int index) {
    int col = index % cfg.columns;
    int row = index / cfg.columns;

    int x = kPadding + col * (cfg.buttonSize + cfg.spacing);
    int y = kHeaderHeight + kPadding + row * (cfg.buttonSize + cfg.spacing);

    return RECT{ x, y, x + cfg.buttonSize, y + cfg.buttonSize };
}

int GridEngine::HitTest(const WindowConfig& cfg, int maxButtons, POINT pt) {
    int totalSlots = std::min(maxButtons, cfg.columns * cfg.rows);
    for (int i = 0; i < totalSlots; ++i) {
        RECT r = GetButtonRect(cfg, i);
        if (PtInRect(&r, pt)) {
            return i;
        }
    }
    return -1;
}

void GridEngine::DrawRoundedRect(Gdiplus::Graphics& g, Gdiplus::RectF rect, float radius,
                                 const Gdiplus::Brush* fill, const Gdiplus::Pen* stroke) {
    Gdiplus::GraphicsPath path;
    float d = radius * 2.0f;

    path.AddArc(rect.X, rect.Y, d, d, 180.0f, 90.0f);
    path.AddArc(rect.X + rect.Width - d, rect.Y, d, d, 270.0f, 90.0f);
    path.AddArc(rect.X + rect.Width - d, rect.Y + rect.Height - d, d, d, 0.0f, 90.0f);
    path.AddArc(rect.X, rect.Y + rect.Height - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();

    if (fill) g.FillPath(fill, &path);
    if (stroke) g.DrawPath(stroke, &path);
}

void GridEngine::DrawFallbackGlyph(Gdiplus::Graphics& g, ActionType type, const Gdiplus::RectF& iconRect) {
    Gdiplus::Color glyphColor(220, 180, 195, 220);
    if (type == ActionType::Batch) glyphColor = Gdiplus::Color(220, 130, 210, 165);
    else if (type == ActionType::Open) glyphColor = Gdiplus::Color(220, 240, 190, 110);

    Gdiplus::Pen pen(glyphColor, 2.2f);
    float cx = iconRect.X + iconRect.Width * 0.5f;
    float cy = iconRect.Y + iconRect.Height * 0.5f;
    float r = std::min(iconRect.Width, iconRect.Height) * 0.35f;

    if (type == ActionType::Batch) {
        // Terminal >_ symbol
        g.DrawRectangle(&pen, cx - r, cy - r * 0.75f, r * 2.0f, r * 1.5f);
        g.DrawLine(&pen, cx - r * 0.5f, cy - r * 0.25f, cx - r * 0.1f, cy);
        g.DrawLine(&pen, cx - r * 0.1f, cy, cx - r * 0.5f, cy + r * 0.25f);
        g.DrawLine(&pen, cx + r * 0.05f, cy + r * 0.25f, cx + r * 0.55f, cy + r * 0.25f);
    } else if (type == ActionType::Open) {
        // Folder symbol
        g.DrawRectangle(&pen, cx - r, cy - r * 0.55f, r * 2.0f, r * 1.3f);
        g.DrawLine(&pen, cx - r, cy - r * 0.55f, cx - r * 0.2f, cy - r * 0.85f);
        g.DrawLine(&pen, cx - r * 0.2f, cy - r * 0.85f, cx + r * 0.15f, cy - r * 0.55f);
    } else {
        // Play / Exec triangle
        Gdiplus::SolidBrush brush(glyphColor);
        Gdiplus::PointF pts[3] = {
            { cx - r * 0.45f, cy - r * 0.65f },
            { cx + r * 0.65f, cy },
            { cx - r * 0.45f, cy + r * 0.65f }
        };
        g.FillPolygon(&brush, pts, 3);
    }
}

void GridEngine::Render(HDC hdc, const RECT& clientRect, const AppConfig& config,
                        const std::wstring& baseDir, IconCache& iconCache, bool isPinned) {
    Gdiplus::Graphics g(hdc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);

    float w = static_cast<float>(clientRect.right - clientRect.left);
    float h = static_cast<float>(clientRect.bottom - clientRect.top);

    // Panel background & subtle border
    Gdiplus::SolidBrush bgBrush(Gdiplus::Color(255, 22, 24, 29));
    Gdiplus::Pen windowBorderPen(Gdiplus::Color(255, 52, 56, 68), 1.5f);
    g.FillRectangle(&bgBrush, 0.0f, 0.0f, w, h);
    g.DrawRectangle(&windowBorderPen, 0.5f, 0.5f, w - 1.0f, h - 1.0f);

    // Drag header bar
    Gdiplus::SolidBrush headerBrush(Gdiplus::Color(255, 30, 33, 40));
    g.FillRectangle(&headerBrush, 1.0f, 1.0f, w - 2.0f, static_cast<float>(kHeaderHeight - 1));

    Gdiplus::FontFamily fontFamily(L"Segoe UI");
    Gdiplus::Font titleFont(&fontFamily, 8.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::SolidBrush titleBrush(Gdiplus::Color(200, 160, 168, 185));
    Gdiplus::StringFormat leftFormat;
    leftFormat.SetAlignment(Gdiplus::StringAlignmentNear);
    leftFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    std::wstring titleText = isPinned ? L"STREAM DECK  [PIN]" : L"STREAM DECK";
    Gdiplus::RectF headerTextRect(12.0f, 0.0f, w - 40.0f, static_cast<float>(kHeaderHeight));
    g.DrawString(titleText.c_str(), -1, &titleFont, headerTextRect, &leftFormat, &titleBrush);

    // Close indicator ("X" on top right)
    Gdiplus::RectF closeRect(w - 28.0f, 4.0f, 20.0f, 20.0f);
    g.DrawString(L"✕", -1, &titleFont, closeRect, &leftFormat, &titleBrush);

    // Buttons Grid
    int totalSlots = config.window.columns * config.window.rows;
    Gdiplus::Font labelFont(&fontFamily, 8.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
    Gdiplus::StringFormat centerFormat;
    centerFormat.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    centerFormat.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    centerFormat.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    for (int i = 0; i < totalSlots; ++i) {
        RECT r = GetButtonRect(config.window, i);
        Gdiplus::RectF btnRect(
            static_cast<float>(r.left),
            static_cast<float>(r.top),
            static_cast<float>(r.right - r.left),
            static_cast<float>(r.bottom - r.top)
        );

        if (i >= static_cast<int>(config.buttons.size())) {
            // Empty slot
            Gdiplus::SolidBrush emptyFill(Gdiplus::Color(255, 28, 31, 38));
            Gdiplus::Pen emptyStroke(Gdiplus::Color(255, 40, 44, 54), 1.0f);
            DrawRoundedRect(g, btnRect, 12.0f, &emptyFill, &emptyStroke);
            continue;
        }

        const auto& btn = config.buttons[i];

        Gdiplus::Color fillColor(255, 38, 42, 52);
        Gdiplus::Color borderColor(255, 62, 68, 84);
        float borderWidth = 1.2f;
        float offsetY = 0.0f;

        switch (btn.state) {
            case ButtonState::Hover:
                fillColor = Gdiplus::Color(255, 48, 54, 68);
                borderColor = Gdiplus::Color(255, 95, 110, 140);
                break;
            case ButtonState::Pressed:
                fillColor = Gdiplus::Color(255, 28, 31, 38);
                borderColor = Gdiplus::Color(255, 120, 140, 180);
                offsetY = 1.5f;
                break;
            case ButtonState::Executing:
                fillColor = Gdiplus::Color(255, 32, 62, 50);
                borderColor = Gdiplus::Color(255, 52, 211, 153); // Emerald active ring
                borderWidth = 2.4f;
                break;
            case ButtonState::Error:
                fillColor = Gdiplus::Color(255, 64, 32, 36);
                borderColor = Gdiplus::Color(255, 248, 113, 113); // Coral red error ring
                borderWidth = 2.4f;
                break;
            case ButtonState::Idle:
            default:
                break;
        }

        Gdiplus::RectF shiftedRect = btnRect;
        shiftedRect.Y += offsetY;

        Gdiplus::SolidBrush fillBrush(fillColor);
        Gdiplus::Pen borderPen(borderColor, borderWidth);
        DrawRoundedRect(g, shiftedRect, 12.0f, &fillBrush, &borderPen);

        // Icon area (top 65% of button)
        float iconAreaHeight = shiftedRect.Height * 0.62f;
        float iconSize = std::min(shiftedRect.Width * 0.44f, iconAreaHeight * 0.72f);
        Gdiplus::RectF iconRect(
            shiftedRect.X + (shiftedRect.Width - iconSize) * 0.5f,
            shiftedRect.Y + (iconAreaHeight - iconSize) * 0.55f + 4.0f,
            iconSize,
            iconSize
        );

        std::wstring resolvedIcon = utils::ResolvePath(baseDir, btn.iconPath);
        Gdiplus::Bitmap* bmp = iconCache.GetIcon(resolvedIcon);
        if (bmp) {
            g.DrawImage(bmp, iconRect);
        } else {
            DrawFallbackGlyph(g, btn.action.type, iconRect);
        }

        // Label area (bottom 35% of button)
        Gdiplus::RectF labelRect(
            shiftedRect.X + 6.0f,
            shiftedRect.Y + iconAreaHeight,
            shiftedRect.Width - 12.0f,
            shiftedRect.Height - iconAreaHeight - 4.0f
        );

        Gdiplus::SolidBrush textBrush(Gdiplus::Color(245, 236, 240, 248));
        g.DrawString(btn.label.c_str(), -1, &labelFont, labelRect, &centerFormat, &textBrush);
    }
}

} // namespace sd
