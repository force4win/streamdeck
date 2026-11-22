#include "ui/GridEngine.h"
#include "utils/StringUtils.h"
#include <gdiplus.h>
#include <algorithm>

namespace sd {

SIZE GridEngine::CalculateWindowSize(const WindowConfig& cfg) {
    int gridW = (kPadding * 2) + (cfg.columns * cfg.buttonSize) + ((cfg.columns - 1) * cfg.spacing);
    int gridH = kHeaderHeight + kPadding + (cfg.rows * cfg.buttonSize) + ((cfg.rows - 1) * cfg.spacing) + kPadding + kFooterHeight;
    // Asegurar ancho suficiente para acomodar header con marca, pestañas y telemetría
    int minW = 460;
    int finalW = std::max(gridW, minW);
    return SIZE{ finalW, gridH };
}

RECT GridEngine::GetButtonRect(const WindowConfig& cfg, int index) {
    SIZE winSize = CalculateWindowSize(cfg);
    int totalGridW = (cfg.columns * cfg.buttonSize) + ((cfg.columns - 1) * cfg.spacing);
    int startX = (winSize.cx - totalGridW) / 2;

    int col = index % cfg.columns;
    int row = index / cfg.columns;

    int x = startX + col * (cfg.buttonSize + cfg.spacing);
    int y = kHeaderHeight + kPadding + row * (cfg.buttonSize + cfg.spacing);

    return RECT{ x, y, x + cfg.buttonSize, y + cfg.buttonSize };
}

int GridEngine::HitTestButton(const WindowConfig& cfg, int maxButtons, POINT pt) {
    int totalSlots = std::min(maxButtons, cfg.columns * cfg.rows);
    for (int i = 0; i < totalSlots; ++i) {
        RECT r = GetButtonRect(cfg, i);
        if (PtInRect(&r, pt)) {
            return i;
        }
    }
    return -1;
}

RECT GridEngine::GetProfileTabRect(const AppConfig& config, int profileIndex, int windowWidth) {
    if (config.profiles.empty() || profileIndex < 0 || profileIndex >= static_cast<int>(config.profiles.size())) {
        return RECT{ 0, 0, 0, 0 };
    }

    int startX = 138; // Inicia tras la píldora STREAM DECK
    int tabW = 82;
    int tabH = 24;
    int tabY = (kHeaderHeight - tabH) / 2;
    int spacing = 5;

    int x = startX + profileIndex * (tabW + spacing);
    // Limitar para que no invada la zona de telemetría a la derecha
    int maxRight = windowWidth - 175;
    if (x + tabW > maxRight) {
        tabW = std::max(55, (maxRight - startX - (static_cast<int>(config.profiles.size()) - 1) * spacing) / static_cast<int>(config.profiles.size()));
        x = startX + profileIndex * (tabW + spacing);
    }

    return RECT{ x, tabY, x + tabW, tabY + tabH };
}

int GridEngine::HitTestProfileTab(const AppConfig& config, int windowWidth, POINT pt) {
    if (pt.y < 0 || pt.y > kHeaderHeight) return -1;
    for (size_t i = 0; i < config.profiles.size(); ++i) {
        RECT r = GetProfileTabRect(config, static_cast<int>(i), windowWidth);
        if (PtInRect(&r, pt)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

RECT GridEngine::GetPinButtonRect(int windowWidth) {
    int pinW = 24;
    int pinH = 22;
    int y = (kHeaderHeight - pinH) / 2;
    int x = windowWidth - 58;
    return RECT{ x, y, x + pinW, y + pinH };
}

RECT GridEngine::GetCloseButtonRect(int windowWidth) {
    int closeW = 24;
    int closeH = 22;
    int y = (kHeaderHeight - closeH) / 2;
    int x = windowWidth - 30;
    return RECT{ x, y, x + closeW, y + closeH };
}

bool GridEngine::IsInHeaderDraggableArea(const AppConfig& config, int windowWidth, POINT pt) {
    if (pt.y >= kHeaderHeight || pt.y < 0) return false;

    // Si coincide con alguna pestaña interactiva o botones, no es arrastre
    if (HitTestProfileTab(config, windowWidth, pt) >= 0) return false;

    RECT rPin = GetPinButtonRect(windowWidth);
    if (PtInRect(&rPin, pt)) return false;

    RECT rClose = GetCloseButtonRect(windowWidth);
    if (PtInRect(&rClose, pt)) return false;

    return true;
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

Gdiplus::Color GridEngine::GetAccentColor(const std::wstring& accentName, ActionType actionType) {
    if (accentName == L"blue") return Gdiplus::Color(255, 59, 130, 246);
    if (accentName == L"emerald") return Gdiplus::Color(255, 16, 185, 129);
    if (accentName == L"amber") return Gdiplus::Color(255, 245, 158, 11);
    if (accentName == L"rose") return Gdiplus::Color(255, 244, 63, 94);
    if (accentName == L"cyan") return Gdiplus::Color(255, 6, 182, 212);
    if (accentName == L"purple") return Gdiplus::Color(255, 168, 85, 247);
    if (accentName == L"orange") return Gdiplus::Color(255, 249, 115, 22);

    // Color por defecto según el tipo de acción
    if (actionType == ActionType::Batch) return Gdiplus::Color(255, 16, 185, 129); // Emerald
    if (actionType == ActionType::Open) return Gdiplus::Color(255, 14, 165, 233);  // Sky Blue
    if (actionType == ActionType::Toggle) return Gdiplus::Color(255, 245, 158, 11); // Amber (M-05)
    return Gdiplus::Color(255, 99, 102, 241);                                     // Indigo Exec
}

void GridEngine::DrawFallbackGlyph(Gdiplus::Graphics& g, ActionType type, const Gdiplus::RectF& iconRect, Gdiplus::Color color) {
    Gdiplus::Pen pen(color, 2.0f);
    float cx = iconRect.X + iconRect.Width * 0.5f;
    float cy = iconRect.Y + iconRect.Height * 0.5f;
    float r = std::min(iconRect.Width, iconRect.Height) * 0.36f;

    if (type == ActionType::Batch) {
        // Terminal / Prompt >_
        g.DrawRectangle(&pen, cx - r, cy - r * 0.7f, r * 2.0f, r * 1.4f);
        g.DrawLine(&pen, cx - r * 0.5f, cy - r * 0.25f, cx - r * 0.1f, cy);
        g.DrawLine(&pen, cx - r * 0.1f, cy, cx - r * 0.5f, cy + r * 0.25f);
        g.DrawLine(&pen, cx + r * 0.05f, cy + r * 0.25f, cx + r * 0.5f, cy + r * 0.25f);
    } else if (type == ActionType::Open) {
        // Carpeta / Enlace
        g.DrawRectangle(&pen, cx - r, cy - r * 0.5f, r * 2.0f, r * 1.25f);
        g.DrawLine(&pen, cx - r, cy - r * 0.5f, cx - r * 0.2f, cy - r * 0.8f);
        g.DrawLine(&pen, cx - r * 0.2f, cy - r * 0.8f, cx + r * 0.2f, cy - r * 0.5f);
    } else if (type == ActionType::Toggle) {
        // M-05: interruptor (píldora con perilla)
        Gdiplus::RectF pill(cx - r, cy - r * 0.5f, r * 2.0f, r);
        DrawRoundedRect(g, pill, r * 0.5f, nullptr, &pen);
        Gdiplus::SolidBrush knob(color);
        g.FillEllipse(&knob, cx + r * 0.1f, cy - r * 0.35f, r * 0.7f, r * 0.7f);
    } else {
        // Play / Exec triángulo
        Gdiplus::SolidBrush brush(color);
        Gdiplus::PointF pts[3] = {
            { cx - r * 0.45f, cy - r * 0.65f },
            { cx + r * 0.65f, cy },
            { cx - r * 0.45f, cy + r * 0.65f }
        };
        g.FillPolygon(&brush, pts, 3);
    }
}

void GridEngine::Render(HDC hdc, const RECT& clientRect, const AppConfig& config,
                        const std::wstring& baseDir, IconCache& iconCache, const RenderContext& ctx) {
    Gdiplus::Graphics g(hdc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);

    float w = static_cast<float>(clientRect.right - clientRect.left);
    float h = static_cast<float>(clientRect.bottom - clientRect.top);

    // ==========================================
    // 1. Fondo de Ventana Fluent Glass
    // ==========================================
    Gdiplus::Color bgTop(250, 16, 19, 26);
    Gdiplus::Color bgBottom(250, 10, 12, 17);
    Gdiplus::Color winBorderColor(200, 48, 54, 70);

    if (config.window.theme == "cyber") {
        bgTop = Gdiplus::Color(252, 8, 14, 26);
        bgBottom = Gdiplus::Color(252, 5, 8, 16);
        winBorderColor = Gdiplus::Color(220, 6, 182, 212);
    } else if (config.window.theme == "titanium") {
        bgTop = Gdiplus::Color(252, 28, 30, 36);
        bgBottom = Gdiplus::Color(252, 20, 22, 26);
        winBorderColor = Gdiplus::Color(200, 70, 75, 86);
    }

    Gdiplus::LinearGradientBrush bgBrush(
        Gdiplus::PointF(0.0f, 0.0f),
        Gdiplus::PointF(0.0f, h),
        bgTop, bgBottom
    );
    g.FillRectangle(&bgBrush, 0.0f, 0.0f, w, h);

    Gdiplus::Pen winBorderPen(winBorderColor, 1.2f);
    g.DrawRectangle(&winBorderPen, 0.5f, 0.5f, w - 1.0f, h - 1.0f);

    Gdiplus::FontFamily fontFamily(L"Segoe UI");
    Gdiplus::Font headerFont(&fontFamily, 8.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::Font regularFont(&fontFamily, 8.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
    Gdiplus::Font smallFont(&fontFamily, 7.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
    Gdiplus::Font badgeFont(&fontFamily, 6.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);

    Gdiplus::StringFormat centerFormat;
    centerFormat.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    Gdiplus::StringFormat leftFormat;
    leftFormat.SetAlignment(Gdiplus::StringAlignmentNear);
    leftFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    // ==========================================
    // 2. Header Bar (36px de altura)
    // ==========================================
    Gdiplus::SolidBrush headerBg(Gdiplus::Color(160, 24, 28, 38));
    g.FillRectangle(&headerBg, 1.0f, 1.0f, w - 2.0f, static_cast<float>(kHeaderHeight - 1));

    Gdiplus::Pen dividerPen(Gdiplus::Color(45, 255, 255, 255), 1.0f);
    g.DrawLine(&dividerPen, 0.0f, static_cast<float>(kHeaderHeight), w, static_cast<float>(kHeaderHeight));

    // 2.1 Logo / Marca STREAM DECK
    Gdiplus::RectF brandRect(10.0f, 6.0f, 118.0f, 24.0f);
    Gdiplus::SolidBrush brandPillFill(Gdiplus::Color(180, 18, 21, 30));
    Gdiplus::Pen brandPillStroke(Gdiplus::Color(80, 255, 255, 255), 1.0f);
    DrawRoundedRect(g, brandRect, 6.0f, &brandPillFill, &brandPillStroke);

    // Punto LED verde vivo
    Gdiplus::SolidBrush ledBrush(Gdiplus::Color(255, 52, 211, 153));
    g.FillEllipse(&ledBrush, 17.0f, 15.0f, 6.0f, 6.0f);

    Gdiplus::SolidBrush brandTextBrush(Gdiplus::Color(255, 230, 235, 245));
    Gdiplus::RectF brandTextRect(27.0f, 6.0f, 98.0f, 24.0f);
    g.DrawString(L"STREAM DECK", -1, &headerFont, brandTextRect, &leftFormat, &brandTextBrush);

    // 2.2 Pestañas de Perfiles (si hay perfiles configurados)
    for (size_t i = 0; i < config.profiles.size(); ++i) {
        RECT tabR = GetProfileTabRect(config, static_cast<int>(i), static_cast<int>(w));
        if (tabR.right <= tabR.left) continue;

        Gdiplus::RectF rTab(static_cast<float>(tabR.left), static_cast<float>(tabR.top),
                            static_cast<float>(tabR.right - tabR.left), static_cast<float>(tabR.bottom - tabR.top));

        bool isActive = (static_cast<int>(i) == config.activeProfileIndex);
        bool isHover = (static_cast<int>(i) == ctx.hoveredProfileIndex);

        Gdiplus::Color tabFill = isActive ? Gdiplus::Color(240, 48, 56, 76)
                                          : (isHover ? Gdiplus::Color(160, 34, 40, 56) : Gdiplus::Color(100, 20, 24, 34));
        Gdiplus::Color tabBorder = isActive ? Gdiplus::Color(255, 99, 102, 241)
                                            : (isHover ? Gdiplus::Color(120, 255, 255, 255) : Gdiplus::Color(40, 255, 255, 255));

        Gdiplus::SolidBrush fBrush(tabFill);
        Gdiplus::Pen sPen(tabBorder, isActive ? 1.5f : 1.0f);
        DrawRoundedRect(g, rTab, 6.0f, &fBrush, &sPen);

        const auto& prof = config.profiles[i];
        std::wstring tabLabel = prof.icon.empty() ? prof.name : (prof.icon + L" " + prof.name);

        Gdiplus::SolidBrush tBrush(isActive ? Gdiplus::Color(255, 255, 255, 255)
                                           : (isHover ? Gdiplus::Color(240, 220, 225, 235) : Gdiplus::Color(180, 160, 170, 185)));
        g.DrawString(tabLabel.c_str(), -1, &regularFont, rTab, &centerFormat, &tBrush);
    }

    // 2.3 Telemetría en Header: Widget CPU
    if (config.window.showSystemStats) {
        int cpuX = static_cast<int>(w) - 138;
        Gdiplus::RectF cpuRect(static_cast<float>(cpuX), 6.0f, 72.0f, 24.0f);
        Gdiplus::SolidBrush cpuFill(Gdiplus::Color(180, 18, 21, 30));
        Gdiplus::Pen cpuStroke(Gdiplus::Color(50, 255, 255, 255), 1.0f);
        DrawRoundedRect(g, cpuRect, 6.0f, &cpuFill, &cpuStroke);

        Gdiplus::Color cpuColor = (ctx.cpuPercent > 75) ? Gdiplus::Color(255, 244, 63, 94)
                                                        : ((ctx.cpuPercent > 40) ? Gdiplus::Color(255, 245, 158, 11)
                                                                                 : Gdiplus::Color(255, 6, 182, 212));
        Gdiplus::SolidBrush cpuDotBrush(cpuColor);
        g.FillEllipse(&cpuDotBrush, cpuRect.X + 8.0f, cpuRect.Y + 9.0f, 6.0f, 6.0f);

        std::wstring cpuText = L"CPU " + std::to_wstring(ctx.cpuPercent) + L"%";
        Gdiplus::RectF cpuTextRect(cpuRect.X + 18.0f, cpuRect.Y, 50.0f, 24.0f);
        Gdiplus::SolidBrush cpuTextBrush(Gdiplus::Color(220, 200, 210, 225));
        g.DrawString(cpuText.c_str(), -1, &smallFont, cpuTextRect, &leftFormat, &cpuTextBrush);
    }

    // 2.4 Botón Pin Always on Top
    RECT pinR = GetPinButtonRect(static_cast<int>(w));
    Gdiplus::RectF rPin(static_cast<float>(pinR.left), static_cast<float>(pinR.top),
                        static_cast<float>(pinR.right - pinR.left), static_cast<float>(pinR.bottom - pinR.top));
    Gdiplus::SolidBrush pinFill(ctx.hoveredPin ? Gdiplus::Color(160, 48, 54, 72) : Gdiplus::Color(120, 24, 28, 38));
    Gdiplus::Pen pinStroke(Gdiplus::Color(60, 255, 255, 255), 1.0f);
    DrawRoundedRect(g, rPin, 5.0f, &pinFill, &pinStroke);

    Gdiplus::Color pinIconColor = ctx.isPinned ? Gdiplus::Color(255, 245, 158, 11) : Gdiplus::Color(180, 160, 170, 185);
    Gdiplus::SolidBrush pinIconBrush(pinIconColor);
    g.DrawString(L"📌", -1, &smallFont, rPin, &centerFormat, &pinIconBrush);

    // 2.5 Botón Cerrar (✕)
    RECT closeR = GetCloseButtonRect(static_cast<int>(w));
    Gdiplus::RectF rClose(static_cast<float>(closeR.left), static_cast<float>(closeR.top),
                          static_cast<float>(closeR.right - closeR.left), static_cast<float>(closeR.bottom - closeR.top));
    Gdiplus::SolidBrush closeFill(ctx.hoveredClose ? Gdiplus::Color(220, 220, 38, 38) : Gdiplus::Color(120, 24, 28, 38));
    Gdiplus::Pen closeStroke(Gdiplus::Color(60, 255, 255, 255), 1.0f);
    DrawRoundedRect(g, rClose, 5.0f, &closeFill, &closeStroke);

    Gdiplus::SolidBrush closeTextBrush(ctx.hoveredClose ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(200, 180, 190, 205));
    g.DrawString(L"✕", -1, &smallFont, rClose, &centerFormat, &closeTextBrush);

    // ==========================================
    // 3. Rejilla de Botones Táctiles
    // ==========================================
    const auto& currentButtons = config.CurrentButtons();
    int totalSlots = config.window.columns * config.window.rows;

    for (int i = 0; i < totalSlots; ++i) {
        RECT r = GetButtonRect(config.window, i);
        Gdiplus::RectF btnRect(
            static_cast<float>(r.left),
            static_cast<float>(r.top),
            static_cast<float>(r.right - r.left),
            static_cast<float>(r.bottom - r.top)
        );

        if (i >= static_cast<int>(currentButtons.size())) {
            // Slot vacío con borde sutil
            Gdiplus::SolidBrush emptyFill(Gdiplus::Color(80, 20, 24, 32));
            Gdiplus::Pen emptyStroke(Gdiplus::Color(35, 255, 255, 255), 1.0f);
            DrawRoundedRect(g, btnRect, 14.0f, &emptyFill, &emptyStroke);
            continue;
        }

        const auto& btn = currentButtons[i];

        // Colores base con iluminación cenital (neumorfismo oscuro)
        Gdiplus::Color colTop(255, 34, 40, 52);
        Gdiplus::Color colBottom(255, 20, 24, 32);
        Gdiplus::Color borderColor(100, 255, 255, 255);
        float borderWidth = 1.0f;
        float offsetY = 0.0f;

        Gdiplus::Color accent = GetAccentColor(btn.accentColor, btn.action.type);

        switch (btn.state) {
            case ButtonState::Hover:
                colTop = Gdiplus::Color(255, 46, 54, 72);
                colBottom = Gdiplus::Color(255, 28, 34, 46);
                borderColor = accent;
                borderWidth = 1.8f;
                offsetY = -1.5f; // Elevación en hover
                break;
            case ButtonState::Pressed:
                colTop = Gdiplus::Color(255, 18, 22, 28);
                colBottom = Gdiplus::Color(255, 14, 16, 22);
                borderColor = accent;
                borderWidth = 2.0f;
                offsetY = 1.5f; // Presión física
                break;
            case ButtonState::Executing:
                colTop = Gdiplus::Color(255, 24, 52, 42);
                colBottom = Gdiplus::Color(255, 14, 34, 26);
                borderColor = Gdiplus::Color(255, 52, 211, 153); // Emerald Glow ring
                borderWidth = 2.4f;
                break;
            case ButtonState::Error:
                colTop = Gdiplus::Color(255, 58, 26, 32);
                colBottom = Gdiplus::Color(255, 34, 16, 20);
                borderColor = Gdiplus::Color(255, 244, 63, 94); // Coral Red
                borderWidth = 2.4f;
                break;
            case ButtonState::Idle:
            default:
                break;
        }

        // M-05: apariencia de conmutador (ON = borde de acento, OFF = tonos apagados)
        bool isToggle = (btn.action.type == ActionType::Toggle);
        if (isToggle && btn.state != ButtonState::Executing && btn.state != ButtonState::Error) {
            if (btn.toggleState) {
                if (btn.state == ButtonState::Idle) {
                    borderColor = accent;
                    borderWidth = 1.6f;
                }
            } else {
                auto dim = [](const Gdiplus::Color& c) {
                    return Gdiplus::Color(c.GetA(), static_cast<BYTE>(c.GetR() * 0.72f),
                                          static_cast<BYTE>(c.GetG() * 0.72f), static_cast<BYTE>(c.GetB() * 0.72f));
                };
                colTop = dim(colTop);
                colBottom = dim(colBottom);
            }
        }

        // M-02: Efectos visuales de arrastre
        bool isDragSource = (ctx.isDragging && i == ctx.dragSourceIndex);
        bool isDragTarget = (ctx.isDragging && i == ctx.dragTargetIndex && i != ctx.dragSourceIndex);

        if (isDragSource) {
            // Opacidad reducida / fantasma en posición de origen
            colTop = Gdiplus::Color(60, 34, 40, 52);
            colBottom = Gdiplus::Color(60, 20, 24, 32);
            borderColor = Gdiplus::Color(60, 100, 110, 130);
            borderWidth = 1.0f;
            offsetY = 0.0f;
        } else if (isDragTarget) {
            // Indicador de destino
            colTop = Gdiplus::Color(255, 28, 48, 64);
            colBottom = Gdiplus::Color(255, 18, 32, 44);
            borderColor = Gdiplus::Color(255, 6, 182, 212); // Cian brillante
            borderWidth = 2.2f;
        }

        Gdiplus::RectF shiftedRect = btnRect;
        shiftedRect.Y += offsetY;

        // Gradiente vertical de botón
        Gdiplus::LinearGradientBrush btnGradient(
            Gdiplus::PointF(shiftedRect.X, shiftedRect.Y),
            Gdiplus::PointF(shiftedRect.X, shiftedRect.Y + shiftedRect.Height),
            colTop, colBottom
        );
        Gdiplus::Pen btnPen(borderColor, borderWidth);
        if (isDragTarget) {
            btnPen.SetDashStyle(Gdiplus::DashStyleDash);
        }

        // M-05: resplandor sutil alrededor del conmutador encendido
        if (isToggle && btn.toggleState && !isDragSource) {
            Gdiplus::RectF glowRect = shiftedRect;
            glowRect.Inflate(1.5f, 1.5f);
            Gdiplus::Pen glowPen(Gdiplus::Color(70, accent.GetR(), accent.GetG(), accent.GetB()), 4.0f);
            DrawRoundedRect(g, glowRect, 15.5f, nullptr, &glowPen);
        }

        DrawRoundedRect(g, shiftedRect, 14.0f, &btnGradient, &btnPen);

        // Bisel superior iluminado de 1px (efecto tecla táctil)
        if (btn.state != ButtonState::Pressed) {
            Gdiplus::Pen highlightPen(Gdiplus::Color(65, 255, 255, 255), 1.0f);
            g.DrawArc(&highlightPen, shiftedRect.X + 3.0f, shiftedRect.Y + 1.0f, 22.0f, 22.0f, 180.0f, 90.0f);
            g.DrawLine(&highlightPen, shiftedRect.X + 14.0f, shiftedRect.Y + 1.0f, shiftedRect.X + shiftedRect.Width - 14.0f, shiftedRect.Y + 1.0f);
            g.DrawArc(&highlightPen, shiftedRect.X + shiftedRect.Width - 25.0f, shiftedRect.Y + 1.0f, 22.0f, 22.0f, 270.0f, 90.0f);
        }

        // Shimmer wave animado durante Executing
        if (btn.state == ButtonState::Executing) {
            float progress = std::clamp(btn.animationProgress, 0.0f, 1.0f);
            float shimmerX = shiftedRect.X + (shiftedRect.Width * 1.5f) * progress - (shiftedRect.Width * 0.25f);
            Gdiplus::LinearGradientBrush shimmerBrush(
                Gdiplus::PointF(shimmerX - 25.0f, shiftedRect.Y),
                Gdiplus::PointF(shimmerX + 25.0f, shiftedRect.Y),
                Gdiplus::Color(0, 255, 255, 255),
                Gdiplus::Color(90, 255, 255, 255)
            );
            // Máscara recortada al botón
            DrawRoundedRect(g, shiftedRect, 14.0f, &shimmerBrush, nullptr);
        }

        // 3.1 Badge en esquina superior derecha
        // M-03: si el hotkey no pudo registrarse se muestra un badge de aviso "⚠"
        // M-05: los conmutadores muestran automáticamente ON / OFF
        std::wstring badgeStr = btn.hotkeyFailed ? std::wstring(L"⚠ HK")
                              : (isToggle ? std::wstring(btn.toggleState ? L"ON" : L"OFF") : btn.badge);
        if (!badgeStr.empty()) {
            float badgeW = std::min(45.0f, static_cast<float>(badgeStr.length() * 7 + 10));
            Gdiplus::RectF badgeRect(shiftedRect.X + shiftedRect.Width - badgeW - 6.0f, shiftedRect.Y + 6.0f, badgeW, 14.0f);
            Gdiplus::SolidBrush badgeFill(btn.hotkeyFailed ? Gdiplus::Color(220, 120, 70, 10) : Gdiplus::Color(190, 10, 12, 18));
            Gdiplus::Pen badgeStroke(btn.hotkeyFailed ? Gdiplus::Color(255, 245, 158, 11) : Gdiplus::Color(80, 255, 255, 255), 0.8f);
            DrawRoundedRect(g, badgeRect, 4.0f, &badgeFill, &badgeStroke);

            Gdiplus::SolidBrush badgeText(Gdiplus::Color(240, 210, 220, 235));
            g.DrawString(badgeStr.c_str(), -1, &badgeFont, badgeRect, &centerFormat, &badgeText);
        }

        // M-05: LED indicador en la esquina inferior izquierda
        if (isToggle) {
            float ledSize = 7.0f;
            float ledX = shiftedRect.X + 9.0f;
            float ledY = shiftedRect.Y + shiftedRect.Height - ledSize - 8.0f;
            if (btn.toggleState) {
                Gdiplus::SolidBrush ledGlow(Gdiplus::Color(90, 52, 211, 153));
                g.FillEllipse(&ledGlow, ledX - 3.0f, ledY - 3.0f, ledSize + 6.0f, ledSize + 6.0f);
                Gdiplus::SolidBrush ledOn(Gdiplus::Color(255, 52, 230, 160));
                g.FillEllipse(&ledOn, ledX, ledY, ledSize, ledSize);
            } else {
                Gdiplus::SolidBrush ledOff(Gdiplus::Color(255, 110, 32, 40));
                Gdiplus::Pen ledRing(Gdiplus::Color(120, 244, 63, 94), 0.8f);
                g.FillEllipse(&ledOff, ledX, ledY, ledSize, ledSize);
                g.DrawEllipse(&ledRing, ledX, ledY, ledSize, ledSize);
            }
        }

        // 3.2 Icono (en el centro superior)
        float iconAreaHeight = shiftedRect.Height * (btn.subLabel.empty() ? 0.60f : 0.54f);
        float iconSize = std::min(shiftedRect.Width * 0.42f, iconAreaHeight * 0.76f);
        Gdiplus::RectF iconRect(
            shiftedRect.X + (shiftedRect.Width - iconSize) * 0.5f,
            shiftedRect.Y + (iconAreaHeight - iconSize) * 0.55f + 4.0f,
            iconSize,
            iconSize
        );

        // Comprobar si el icono especificado es un Emoji directo (longitud <= 4 y sin barras/puntos)
        bool isEmoji = false;
        if (!btn.iconPath.empty() && btn.iconPath.length() <= 4) {
            if (btn.iconPath.find(L'.') == std::wstring::npos &&
                btn.iconPath.find(L'\\') == std::wstring::npos &&
                btn.iconPath.find(L'/') == std::wstring::npos) {
                isEmoji = true;
            }
        }

        if (isEmoji) {
            Gdiplus::FontFamily emojiFamily(L"Segoe UI Emoji");
            Gdiplus::Font emojiFont(&emojiFamily, iconSize * 0.58f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
            Gdiplus::SolidBrush emojiBrush(Gdiplus::Color(255, 255, 255, 255));
            g.DrawString(btn.iconPath.c_str(), -1, &emojiFont, iconRect, &centerFormat, &emojiBrush);
        } else {
            std::wstring resolvedIcon = utils::ResolvePath(baseDir, btn.iconPath);
            Gdiplus::Bitmap* bmp = iconCache.GetIcon(resolvedIcon);

            // Si no se encuentra icono por ruta y la accion es exec, intentar extraer icono del ejecutable
            // (en conmutadores se usa el ejecutable de onAction)
            const ButtonAction& iconAction = isToggle ? btn.toggleAction.onAction : btn.action;
            if (!bmp && iconAction.type == ActionType::Exec && !iconAction.path.empty()) {
                std::wstring exeResolved = utils::ResolvePath(baseDir, iconAction.path);
                bmp = iconCache.GetIcon(exeResolved);
            }

            if (bmp) {
                g.DrawImage(bmp, iconRect);
            } else {
                DrawFallbackGlyph(g, btn.action.type, iconRect, accent);
            }
        }

        // 3.3 Etiquetas de texto
        if (!btn.subLabel.empty()) {
            // Título
            Gdiplus::RectF labelRect(shiftedRect.X + 4.0f, shiftedRect.Y + iconAreaHeight, shiftedRect.Width - 8.0f, 15.0f);
            Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 240, 244, 252));
            g.DrawString(btn.label.c_str(), -1, &headerFont, labelRect, &centerFormat, &textBrush);

            // Sub-título
            Gdiplus::RectF subRect(shiftedRect.X + 4.0f, shiftedRect.Y + iconAreaHeight + 14.0f, shiftedRect.Width - 8.0f, 13.0f);
            Gdiplus::SolidBrush subBrush(Gdiplus::Color(190, 150, 160, 175));
            g.DrawString(btn.subLabel.c_str(), -1, &smallFont, subRect, &centerFormat, &subBrush);
        } else {
            // Solo etiqueta principal centrada
            Gdiplus::RectF labelRect(shiftedRect.X + 4.0f, shiftedRect.Y + iconAreaHeight + 2.0f, shiftedRect.Width - 8.0f, shiftedRect.Height - iconAreaHeight - 6.0f);
            Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 240, 244, 252));
            g.DrawString(btn.label.c_str(), -1, &regularFont, labelRect, &centerFormat, &textBrush);
        }
    }

    // ==========================================
    // 3.4 Botón Fantasma Flotante (M-02 Drag & Drop)
    // ==========================================
    if (ctx.isDragging && ctx.dragSourceIndex >= 0 && ctx.dragSourceIndex < static_cast<int>(currentButtons.size())) {
        const auto& dragBtn = currentButtons[ctx.dragSourceIndex];
        float ghostW = static_cast<float>(config.window.buttonSize);
        float ghostH = static_cast<float>(config.window.buttonSize);
        Gdiplus::RectF ghostRect(
            static_cast<float>(ctx.dragCursorPos.x) - ghostW * 0.5f,
            static_cast<float>(ctx.dragCursorPos.y) - ghostH * 0.5f,
            ghostW,
            ghostH
        );

        // Sombra de elevación profunda
        Gdiplus::RectF shadowRect = ghostRect;
        shadowRect.X += 5.0f;
        shadowRect.Y += 6.0f;
        Gdiplus::SolidBrush shadowBrush(Gdiplus::Color(120, 0, 0, 0));
        DrawRoundedRect(g, shadowRect, 16.0f, &shadowBrush, nullptr);

        // Cuerpo flotante semitransparente con iluminación
        Gdiplus::Color ghostTop(220, 48, 58, 78);
        Gdiplus::Color ghostBottom(220, 24, 30, 42);
        Gdiplus::LinearGradientBrush ghostGradient(
            Gdiplus::PointF(ghostRect.X, ghostRect.Y),
            Gdiplus::PointF(ghostRect.X, ghostRect.Y + ghostRect.Height),
            ghostTop, ghostBottom
        );
        Gdiplus::Color ghostAccent = GetAccentColor(dragBtn.accentColor, dragBtn.action.type);
        Gdiplus::Pen ghostPen(ghostAccent, 2.5f);
        DrawRoundedRect(g, ghostRect, 14.0f, &ghostGradient, &ghostPen);

        // Bisel superior de tecla
        Gdiplus::Pen gHighlightPen(Gdiplus::Color(100, 255, 255, 255), 1.0f);
        g.DrawArc(&gHighlightPen, ghostRect.X + 3.0f, ghostRect.Y + 1.0f, 22.0f, 22.0f, 180.0f, 90.0f);
        g.DrawLine(&gHighlightPen, ghostRect.X + 14.0f, ghostRect.Y + 1.0f, ghostRect.X + ghostRect.Width - 14.0f, ghostRect.Y + 1.0f);
        g.DrawArc(&gHighlightPen, ghostRect.X + ghostRect.Width - 25.0f, ghostRect.Y + 1.0f, 22.0f, 22.0f, 270.0f, 90.0f);

        // Badge en botón fantasma
        if (!dragBtn.badge.empty()) {
            float bW = std::min(45.0f, static_cast<float>(dragBtn.badge.length() * 7 + 10));
            Gdiplus::RectF bRect(ghostRect.X + ghostRect.Width - bW - 6.0f, ghostRect.Y + 6.0f, bW, 14.0f);
            Gdiplus::SolidBrush bFill(Gdiplus::Color(220, 10, 12, 18));
            Gdiplus::Pen bStroke(Gdiplus::Color(120, 255, 255, 255), 0.8f);
            DrawRoundedRect(g, bRect, 4.0f, &bFill, &bStroke);
            Gdiplus::SolidBrush bText(Gdiplus::Color(255, 255, 255, 255));
            g.DrawString(dragBtn.badge.c_str(), -1, &badgeFont, bRect, &centerFormat, &bText);
        }

        // Icono en botón fantasma
        float gIconArea = ghostRect.Height * (dragBtn.subLabel.empty() ? 0.60f : 0.54f);
        float gIconSize = std::min(ghostRect.Width * 0.42f, gIconArea * 0.76f);
        Gdiplus::RectF gIconRect(
            ghostRect.X + (ghostRect.Width - gIconSize) * 0.5f,
            ghostRect.Y + (gIconArea - gIconSize) * 0.55f + 4.0f,
            gIconSize, gIconSize
        );

        bool isEmoji = false;
        if (!dragBtn.iconPath.empty() && dragBtn.iconPath.length() <= 4) {
            if (dragBtn.iconPath.find(L'.') == std::wstring::npos &&
                dragBtn.iconPath.find(L'\\') == std::wstring::npos &&
                dragBtn.iconPath.find(L'/') == std::wstring::npos) {
                isEmoji = true;
            }
        }

        if (isEmoji) {
            Gdiplus::FontFamily emojiFamily(L"Segoe UI Emoji");
            Gdiplus::Font emojiFont(&emojiFamily, gIconSize * 0.58f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
            Gdiplus::SolidBrush emojiBrush(Gdiplus::Color(255, 255, 255, 255));
            g.DrawString(dragBtn.iconPath.c_str(), -1, &emojiFont, gIconRect, &centerFormat, &emojiBrush);
        } else {
            std::wstring resolvedIcon = utils::ResolvePath(baseDir, dragBtn.iconPath);
            Gdiplus::Bitmap* bmp = iconCache.GetIcon(resolvedIcon);
            if (!bmp && dragBtn.action.type == ActionType::Exec && !dragBtn.action.path.empty()) {
                std::wstring exeResolved = utils::ResolvePath(baseDir, dragBtn.action.path);
                bmp = iconCache.GetIcon(exeResolved);
            }
            if (bmp) {
                g.DrawImage(bmp, gIconRect);
            } else {
                DrawFallbackGlyph(g, dragBtn.action.type, gIconRect, ghostAccent);
            }
        }

        // Texto en botón fantasma
        if (!dragBtn.subLabel.empty()) {
            Gdiplus::RectF gLabelRect(ghostRect.X + 4.0f, ghostRect.Y + gIconArea, ghostRect.Width - 8.0f, 15.0f);
            Gdiplus::SolidBrush gTextBrush(Gdiplus::Color(255, 255, 255, 255));
            g.DrawString(dragBtn.label.c_str(), -1, &headerFont, gLabelRect, &centerFormat, &gTextBrush);

            Gdiplus::RectF gSubRect(ghostRect.X + 4.0f, ghostRect.Y + gIconArea + 14.0f, ghostRect.Width - 8.0f, 13.0f);
            Gdiplus::SolidBrush gSubBrush(Gdiplus::Color(220, 200, 210, 225));
            g.DrawString(dragBtn.subLabel.c_str(), -1, &smallFont, gSubRect, &centerFormat, &gSubBrush);
        } else {
            Gdiplus::RectF gLabelRect(ghostRect.X + 4.0f, ghostRect.Y + gIconArea + 2.0f, ghostRect.Width - 8.0f, ghostRect.Height - gIconArea - 6.0f);
            Gdiplus::SolidBrush gTextBrush(Gdiplus::Color(255, 255, 255, 255));
            g.DrawString(dragBtn.label.c_str(), -1, &regularFont, gLabelRect, &centerFormat, &gTextBrush);
        }
    }

    // ==========================================
    // 4. Micro-Dock Inferior / Barra de Estado (24px)
    // ==========================================
    float footerY = h - static_cast<float>(kFooterHeight);
    Gdiplus::SolidBrush footerBg(Gdiplus::Color(140, 14, 17, 24));
    g.FillRectangle(&footerBg, 1.0f, footerY, w - 2.0f, static_cast<float>(kFooterHeight - 1));

    g.DrawLine(&dividerPen, 0.0f, footerY, w, footerY);

    // LED de Estado
    Gdiplus::Color ledColor = ctx.statusMessage.find(L"Ejecutando") != std::wstring::npos
        ? Gdiplus::Color(255, 245, 158, 11)   // Ámbar en ejecución
        : Gdiplus::Color(255, 52, 211, 153);  // Esmeralda en listo
    Gdiplus::SolidBrush statusLedBrush(ledColor);
    g.FillEllipse(&statusLedBrush, 14.0f, footerY + 8.5f, 6.0f, 6.0f);

    std::wstring statusStr = ctx.statusMessage.empty() ? L"Listo • Stream Deck Virtual activo" : ctx.statusMessage;
    Gdiplus::RectF statusRect(26.0f, footerY, w - 170.0f, static_cast<float>(kFooterHeight));
    Gdiplus::SolidBrush statusTextBrush(Gdiplus::Color(200, 160, 170, 185));
    g.DrawString(statusStr.c_str(), -1, &smallFont, statusRect, &leftFormat, &statusTextBrush);

    // RAM del sistema en extremo derecho
    if (config.window.showSystemStats && ctx.ramUsedMB > 0) {
        std::wstring ramStr = L"RAM: " + std::to_wstring(ctx.ramUsedMB) + L" MB";
        Gdiplus::RectF ramRect(w - 140.0f, footerY, 126.0f, static_cast<float>(kFooterHeight));
        Gdiplus::StringFormat rightFormat;
        rightFormat.SetAlignment(Gdiplus::StringAlignmentFar);
        rightFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(ramStr.c_str(), -1, &smallFont, ramRect, &rightFormat, &statusTextBrush);
    }
}

} // namespace sd
