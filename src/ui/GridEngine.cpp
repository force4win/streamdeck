#include "ui/GridEngine.h"
#include "utils/StringUtils.h"
#include <gdiplus.h>
#include <algorithm>
#include <vector>

namespace sd {

namespace {

// Paleta completa de un tema visual. Todos los colores de la interfaz salen de aquí,
// salvo los semánticos (ejecutando = verde, error = rojo, acentos de botón).
struct ThemePalette {
    Gdiplus::Color bgTop, bgBottom, winBorder;
    Gdiplus::Color headerBg, divider;
    Gdiplus::Color pillFill, pillStroke, brandText, brandLed;
    Gdiplus::Color primary;                       // pestaña activa, destino de arrastre
    Gdiplus::Color tabActive, tabHover, tabIdle;
    Gdiplus::Color tabBorderHover, tabBorderIdle;
    Gdiplus::Color tabTextActive, tabTextHover, tabTextIdle;
    Gdiplus::Color chromeFill, chromeFillHover;   // botones pin / cerrar
    Gdiplus::Color btnTop, btnBottom, btnBorder;
    Gdiplus::Color btnHoverTop, btnHoverBottom;
    Gdiplus::Color btnPressTop, btnPressBottom;
    Gdiplus::Color bevel;
    Gdiplus::Color emptyFill, emptyStroke;
    Gdiplus::Color badgeFill, badgeStroke, badgeText;
    Gdiplus::Color labelText, subLabelText, mutedText;
    Gdiplus::Color footerBg;
    Gdiplus::Color ghostTop, ghostBottom;
    float radius;      // radio de esquina de los botones
    float winBorderW;  // grosor del borde de la ventana
    bool isLight = false; // true en temas claros (ajusta estados dinámicos)
};

ThemePalette MakeObsidian() {
    ThemePalette p;
    p.bgTop = Gdiplus::Color(250, 16, 19, 26);
    p.bgBottom = Gdiplus::Color(250, 10, 12, 17);
    p.winBorder = Gdiplus::Color(200, 48, 54, 70);
    p.headerBg = Gdiplus::Color(160, 24, 28, 38);
    p.divider = Gdiplus::Color(45, 255, 255, 255);
    p.pillFill = Gdiplus::Color(180, 18, 21, 30);
    p.pillStroke = Gdiplus::Color(80, 255, 255, 255);
    p.brandText = Gdiplus::Color(255, 230, 235, 245);
    p.brandLed = Gdiplus::Color(255, 52, 211, 153);
    p.primary = Gdiplus::Color(255, 99, 102, 241);
    p.tabActive = Gdiplus::Color(240, 48, 56, 76);
    p.tabHover = Gdiplus::Color(160, 34, 40, 56);
    p.tabIdle = Gdiplus::Color(100, 20, 24, 34);
    p.tabBorderHover = Gdiplus::Color(120, 255, 255, 255);
    p.tabBorderIdle = Gdiplus::Color(40, 255, 255, 255);
    p.tabTextActive = Gdiplus::Color(255, 255, 255, 255);
    p.tabTextHover = Gdiplus::Color(240, 220, 225, 235);
    p.tabTextIdle = Gdiplus::Color(180, 160, 170, 185);
    p.chromeFill = Gdiplus::Color(120, 24, 28, 38);
    p.chromeFillHover = Gdiplus::Color(160, 48, 54, 72);
    p.btnTop = Gdiplus::Color(255, 34, 40, 52);
    p.btnBottom = Gdiplus::Color(255, 20, 24, 32);
    p.btnBorder = Gdiplus::Color(100, 255, 255, 255);
    p.btnHoverTop = Gdiplus::Color(255, 46, 54, 72);
    p.btnHoverBottom = Gdiplus::Color(255, 28, 34, 46);
    p.btnPressTop = Gdiplus::Color(255, 18, 22, 28);
    p.btnPressBottom = Gdiplus::Color(255, 14, 16, 22);
    p.bevel = Gdiplus::Color(65, 255, 255, 255);
    p.emptyFill = Gdiplus::Color(80, 20, 24, 32);
    p.emptyStroke = Gdiplus::Color(35, 255, 255, 255);
    p.badgeFill = Gdiplus::Color(190, 10, 12, 18);
    p.badgeStroke = Gdiplus::Color(80, 255, 255, 255);
    p.badgeText = Gdiplus::Color(240, 210, 220, 235);
    p.labelText = Gdiplus::Color(255, 240, 244, 252);
    p.subLabelText = Gdiplus::Color(190, 150, 160, 175);
    p.mutedText = Gdiplus::Color(200, 160, 170, 185);
    p.footerBg = Gdiplus::Color(140, 14, 17, 24);
    p.ghostTop = Gdiplus::Color(220, 48, 58, 78);
    p.ghostBottom = Gdiplus::Color(220, 24, 30, 42);
    p.radius = 14.0f;
    p.winBorderW = 1.2f;
    return p;
}

// Cyber Neon: negro azulado profundo, todo el cromado en cian neón con detalles magenta
// y esquinas más rectas.
ThemePalette MakeCyber() {
    ThemePalette p;
    p.bgTop = Gdiplus::Color(255, 4, 8, 20);
    p.bgBottom = Gdiplus::Color(255, 10, 2, 24);
    p.winBorder = Gdiplus::Color(255, 0, 229, 255);
    p.headerBg = Gdiplus::Color(220, 0, 30, 48);
    p.divider = Gdiplus::Color(160, 0, 229, 255);
    p.pillFill = Gdiplus::Color(230, 2, 12, 24);
    p.pillStroke = Gdiplus::Color(220, 0, 229, 255);
    p.brandText = Gdiplus::Color(255, 0, 240, 255);
    p.brandLed = Gdiplus::Color(255, 255, 0, 170);
    p.primary = Gdiplus::Color(255, 255, 0, 170);
    p.tabActive = Gdiplus::Color(240, 60, 0, 70);
    p.tabHover = Gdiplus::Color(200, 0, 50, 70);
    p.tabIdle = Gdiplus::Color(160, 2, 16, 30);
    p.tabBorderHover = Gdiplus::Color(255, 0, 229, 255);
    p.tabBorderIdle = Gdiplus::Color(110, 0, 229, 255);
    p.tabTextActive = Gdiplus::Color(255, 255, 120, 220);
    p.tabTextHover = Gdiplus::Color(255, 120, 245, 255);
    p.tabTextIdle = Gdiplus::Color(220, 0, 190, 220);
    p.chromeFill = Gdiplus::Color(200, 2, 16, 30);
    p.chromeFillHover = Gdiplus::Color(230, 0, 60, 80);
    p.btnTop = Gdiplus::Color(255, 6, 22, 40);
    p.btnBottom = Gdiplus::Color(255, 4, 8, 20);
    p.btnBorder = Gdiplus::Color(150, 0, 229, 255);
    p.btnHoverTop = Gdiplus::Color(255, 0, 44, 66);
    p.btnHoverBottom = Gdiplus::Color(255, 4, 16, 34);
    p.btnPressTop = Gdiplus::Color(255, 2, 6, 14);
    p.btnPressBottom = Gdiplus::Color(255, 0, 4, 10);
    p.bevel = Gdiplus::Color(150, 0, 229, 255);
    p.emptyFill = Gdiplus::Color(120, 2, 10, 20);
    p.emptyStroke = Gdiplus::Color(70, 0, 229, 255);
    p.badgeFill = Gdiplus::Color(230, 40, 0, 50);
    p.badgeStroke = Gdiplus::Color(255, 255, 0, 170);
    p.badgeText = Gdiplus::Color(255, 255, 150, 230);
    p.labelText = Gdiplus::Color(255, 200, 250, 255);
    p.subLabelText = Gdiplus::Color(230, 0, 200, 230);
    p.mutedText = Gdiplus::Color(230, 0, 210, 240);
    p.footerBg = Gdiplus::Color(220, 0, 22, 38);
    p.ghostTop = Gdiplus::Color(230, 0, 50, 76);
    p.ghostBottom = Gdiplus::Color(230, 10, 4, 30);
    p.radius = 5.0f;
    p.winBorderW = 1.6f;
    return p;
}

// Titanium Dark: gris metálico claro con reflejos plateados y acento acero.
ThemePalette MakeTitanium() {
    ThemePalette p;
    p.bgTop = Gdiplus::Color(255, 74, 79, 88);
    p.bgBottom = Gdiplus::Color(255, 44, 47, 54);
    p.winBorder = Gdiplus::Color(255, 160, 168, 180);
    p.headerBg = Gdiplus::Color(235, 96, 102, 113);
    p.divider = Gdiplus::Color(150, 200, 206, 216);
    p.pillFill = Gdiplus::Color(230, 62, 66, 74);
    p.pillStroke = Gdiplus::Color(200, 190, 198, 210);
    p.brandText = Gdiplus::Color(255, 245, 247, 250);
    p.brandLed = Gdiplus::Color(255, 96, 165, 250);
    p.primary = Gdiplus::Color(255, 147, 197, 253);
    p.tabActive = Gdiplus::Color(255, 140, 148, 160);
    p.tabHover = Gdiplus::Color(230, 112, 119, 131);
    p.tabIdle = Gdiplus::Color(200, 70, 75, 84);
    p.tabBorderHover = Gdiplus::Color(220, 220, 226, 234);
    p.tabBorderIdle = Gdiplus::Color(120, 170, 178, 190);
    p.tabTextActive = Gdiplus::Color(255, 20, 24, 30);
    p.tabTextHover = Gdiplus::Color(255, 250, 251, 253);
    p.tabTextIdle = Gdiplus::Color(255, 215, 220, 228);
    p.chromeFill = Gdiplus::Color(220, 70, 75, 84);
    p.chromeFillHover = Gdiplus::Color(240, 120, 127, 139);
    p.btnTop = Gdiplus::Color(255, 120, 127, 139);
    p.btnBottom = Gdiplus::Color(255, 72, 77, 87);
    p.btnBorder = Gdiplus::Color(200, 196, 203, 214);
    p.btnHoverTop = Gdiplus::Color(255, 144, 151, 163);
    p.btnHoverBottom = Gdiplus::Color(255, 90, 96, 107);
    p.btnPressTop = Gdiplus::Color(255, 60, 64, 72);
    p.btnPressBottom = Gdiplus::Color(255, 48, 51, 58);
    p.bevel = Gdiplus::Color(170, 255, 255, 255);
    p.emptyFill = Gdiplus::Color(140, 58, 62, 70);
    p.emptyStroke = Gdiplus::Color(110, 170, 178, 190);
    p.badgeFill = Gdiplus::Color(230, 38, 41, 47);
    p.badgeStroke = Gdiplus::Color(200, 200, 206, 216);
    p.badgeText = Gdiplus::Color(255, 240, 243, 247);
    p.labelText = Gdiplus::Color(255, 255, 255, 255);
    p.subLabelText = Gdiplus::Color(255, 222, 227, 234);
    p.mutedText = Gdiplus::Color(255, 220, 225, 232);
    p.footerBg = Gdiplus::Color(235, 58, 62, 70);
    p.ghostTop = Gdiplus::Color(235, 150, 157, 169);
    p.ghostBottom = Gdiplus::Color(235, 90, 96, 107);
    p.radius = 10.0f;
    p.winBorderW = 1.4f;
    return p;
}

// Arctic Nord: pizarra ártica suave inspirada en Nord con acentos hielo y verde aurora.
ThemePalette MakeNord() {
    ThemePalette p;
    p.bgTop = Gdiplus::Color(252, 46, 52, 64);
    p.bgBottom = Gdiplus::Color(252, 34, 39, 49);
    p.winBorder = Gdiplus::Color(220, 136, 192, 208);
    p.headerBg = Gdiplus::Color(210, 59, 66, 82);
    p.divider = Gdiplus::Color(110, 136, 192, 208);
    p.pillFill = Gdiplus::Color(215, 40, 45, 56);
    p.pillStroke = Gdiplus::Color(150, 136, 192, 208);
    p.brandText = Gdiplus::Color(255, 236, 239, 244);
    p.brandLed = Gdiplus::Color(255, 163, 190, 140);
    p.primary = Gdiplus::Color(255, 136, 192, 208);
    p.tabActive = Gdiplus::Color(245, 76, 86, 106);
    p.tabHover = Gdiplus::Color(210, 67, 76, 94);
    p.tabIdle = Gdiplus::Color(150, 46, 52, 64);
    p.tabBorderHover = Gdiplus::Color(200, 136, 192, 208);
    p.tabBorderIdle = Gdiplus::Color(80, 216, 222, 233);
    p.tabTextActive = Gdiplus::Color(255, 236, 239, 244);
    p.tabTextHover = Gdiplus::Color(255, 229, 233, 240);
    p.tabTextIdle = Gdiplus::Color(215, 185, 196, 212);
    p.chromeFill = Gdiplus::Color(170, 50, 57, 71);
    p.chromeFillHover = Gdiplus::Color(220, 76, 86, 106);
    p.btnTop = Gdiplus::Color(255, 67, 76, 94);
    p.btnBottom = Gdiplus::Color(255, 49, 56, 70);
    p.btnBorder = Gdiplus::Color(140, 136, 192, 208);
    p.btnHoverTop = Gdiplus::Color(255, 84, 95, 118);
    p.btnHoverBottom = Gdiplus::Color(255, 62, 70, 88);
    p.btnPressTop = Gdiplus::Color(255, 42, 48, 60);
    p.btnPressBottom = Gdiplus::Color(255, 35, 40, 50);
    p.bevel = Gdiplus::Color(95, 236, 239, 244);
    p.emptyFill = Gdiplus::Color(110, 40, 45, 56);
    p.emptyStroke = Gdiplus::Color(60, 136, 192, 208);
    p.badgeFill = Gdiplus::Color(225, 36, 41, 52);
    p.badgeStroke = Gdiplus::Color(170, 136, 192, 208);
    p.badgeText = Gdiplus::Color(255, 229, 233, 240);
    p.labelText = Gdiplus::Color(255, 236, 239, 244);
    p.subLabelText = Gdiplus::Color(225, 180, 192, 208);
    p.mutedText = Gdiplus::Color(225, 190, 200, 216);
    p.footerBg = Gdiplus::Color(200, 38, 43, 54);
    p.ghostTop = Gdiplus::Color(230, 84, 95, 118);
    p.ghostBottom = Gdiplus::Color(230, 52, 60, 75);
    p.radius = 12.0f;
    p.winBorderW = 1.3f;
    return p;
}

// Matrix Emerald: negro bosque profundo con cristal verde fosforescente y estética terminal.
ThemePalette MakeEmerald() {
    ThemePalette p;
    p.bgTop = Gdiplus::Color(254, 5, 19, 13);
    p.bgBottom = Gdiplus::Color(254, 2, 10, 6);
    p.winBorder = Gdiplus::Color(240, 16, 185, 129);
    p.headerBg = Gdiplus::Color(215, 7, 34, 23);
    p.divider = Gdiplus::Color(140, 16, 185, 129);
    p.pillFill = Gdiplus::Color(225, 4, 20, 13);
    p.pillStroke = Gdiplus::Color(190, 52, 211, 153);
    p.brandText = Gdiplus::Color(255, 167, 243, 208);
    p.brandLed = Gdiplus::Color(255, 163, 230, 53);
    p.primary = Gdiplus::Color(255, 52, 211, 153);
    p.tabActive = Gdiplus::Color(240, 14, 62, 42);
    p.tabHover = Gdiplus::Color(205, 10, 46, 31);
    p.tabIdle = Gdiplus::Color(150, 5, 24, 16);
    p.tabBorderHover = Gdiplus::Color(230, 52, 211, 153);
    p.tabBorderIdle = Gdiplus::Color(95, 16, 185, 129);
    p.tabTextActive = Gdiplus::Color(255, 220, 252, 231);
    p.tabTextHover = Gdiplus::Color(255, 167, 243, 208);
    p.tabTextIdle = Gdiplus::Color(210, 110, 200, 160);
    p.chromeFill = Gdiplus::Color(190, 6, 26, 18);
    p.chromeFillHover = Gdiplus::Color(225, 14, 58, 40);
    p.btnTop = Gdiplus::Color(255, 11, 43, 30);
    p.btnBottom = Gdiplus::Color(255, 5, 23, 16);
    p.btnBorder = Gdiplus::Color(145, 16, 185, 129);
    p.btnHoverTop = Gdiplus::Color(255, 18, 64, 45);
    p.btnHoverBottom = Gdiplus::Color(255, 9, 34, 24);
    p.btnPressTop = Gdiplus::Color(255, 4, 18, 12);
    p.btnPressBottom = Gdiplus::Color(255, 2, 10, 7);
    p.bevel = Gdiplus::Color(130, 52, 211, 153);
    p.emptyFill = Gdiplus::Color(115, 4, 18, 12);
    p.emptyStroke = Gdiplus::Color(65, 16, 185, 129);
    p.badgeFill = Gdiplus::Color(230, 4, 28, 18);
    p.badgeStroke = Gdiplus::Color(210, 52, 211, 153);
    p.badgeText = Gdiplus::Color(255, 187, 247, 208);
    p.labelText = Gdiplus::Color(255, 225, 252, 238);
    p.subLabelText = Gdiplus::Color(220, 110, 215, 170);
    p.mutedText = Gdiplus::Color(220, 110, 215, 170);
    p.footerBg = Gdiplus::Color(210, 4, 22, 15);
    p.ghostTop = Gdiplus::Color(230, 18, 68, 48);
    p.ghostBottom = Gdiplus::Color(230, 6, 26, 18);
    p.radius = 6.0f;
    p.winBorderW = 1.5f;
    return p;
}

// Crimson Gaming: carbón obsidiana con energía rubí/escarlata y bordes marcados.
ThemePalette MakeCrimson() {
    ThemePalette p;
    p.bgTop = Gdiplus::Color(254, 22, 10, 14);
    p.bgBottom = Gdiplus::Color(254, 11, 5, 8);
    p.winBorder = Gdiplus::Color(240, 244, 63, 94);
    p.headerBg = Gdiplus::Color(215, 36, 14, 20);
    p.divider = Gdiplus::Color(140, 244, 63, 94);
    p.pillFill = Gdiplus::Color(225, 24, 9, 14);
    p.pillStroke = Gdiplus::Color(190, 251, 113, 133);
    p.brandText = Gdiplus::Color(255, 255, 228, 230);
    p.brandLed = Gdiplus::Color(255, 251, 113, 133);
    p.primary = Gdiplus::Color(255, 244, 63, 94);
    p.tabActive = Gdiplus::Color(240, 88, 22, 38);
    p.tabHover = Gdiplus::Color(205, 58, 18, 28);
    p.tabIdle = Gdiplus::Color(150, 28, 10, 16);
    p.tabBorderHover = Gdiplus::Color(230, 251, 113, 133);
    p.tabBorderIdle = Gdiplus::Color(95, 244, 63, 94);
    p.tabTextActive = Gdiplus::Color(255, 255, 241, 242);
    p.tabTextHover = Gdiplus::Color(255, 254, 205, 211);
    p.tabTextIdle = Gdiplus::Color(210, 215, 160, 172);
    p.chromeFill = Gdiplus::Color(190, 32, 12, 18);
    p.chromeFillHover = Gdiplus::Color(225, 76, 22, 36);
    p.btnTop = Gdiplus::Color(255, 44, 18, 26);
    p.btnBottom = Gdiplus::Color(255, 24, 9, 14);
    p.btnBorder = Gdiplus::Color(140, 244, 63, 94);
    p.btnHoverTop = Gdiplus::Color(255, 68, 24, 38);
    p.btnHoverBottom = Gdiplus::Color(255, 36, 14, 22);
    p.btnPressTop = Gdiplus::Color(255, 20, 8, 12);
    p.btnPressBottom = Gdiplus::Color(255, 12, 4, 7);
    p.bevel = Gdiplus::Color(120, 251, 113, 133);
    p.emptyFill = Gdiplus::Color(110, 22, 9, 13);
    p.emptyStroke = Gdiplus::Color(65, 244, 63, 94);
    p.badgeFill = Gdiplus::Color(230, 48, 10, 20);
    p.badgeStroke = Gdiplus::Color(215, 251, 113, 133);
    p.badgeText = Gdiplus::Color(255, 255, 228, 230);
    p.labelText = Gdiplus::Color(255, 255, 241, 242);
    p.subLabelText = Gdiplus::Color(220, 225, 165, 178);
    p.mutedText = Gdiplus::Color(220, 225, 165, 178);
    p.footerBg = Gdiplus::Color(210, 26, 10, 15);
    p.ghostTop = Gdiplus::Color(230, 74, 26, 40);
    p.ghostBottom = Gdiplus::Color(230, 32, 12, 18);
    p.radius = 7.0f;
    p.winBorderW = 1.5f;
    return p;
}

// Synthwave Sunset: violeta cósmico profundo con calidez ámbar-oro y rosa atardecer.
ThemePalette MakeSunset() {
    ThemePalette p;
    p.bgTop = Gdiplus::Color(253, 30, 11, 48);
    p.bgBottom = Gdiplus::Color(253, 16, 5, 28);
    p.winBorder = Gdiplus::Color(235, 236, 72, 153);
    p.headerBg = Gdiplus::Color(215, 45, 16, 71);
    p.divider = Gdiplus::Color(135, 244, 114, 182);
    p.pillFill = Gdiplus::Color(225, 28, 9, 46);
    p.pillStroke = Gdiplus::Color(195, 245, 158, 11);
    p.brandText = Gdiplus::Color(255, 254, 243, 199);
    p.brandLed = Gdiplus::Color(255, 251, 191, 36);
    p.primary = Gdiplus::Color(255, 245, 158, 11);
    p.tabActive = Gdiplus::Color(240, 88, 28, 105);
    p.tabHover = Gdiplus::Color(205, 64, 22, 88);
    p.tabIdle = Gdiplus::Color(150, 34, 12, 54);
    p.tabBorderHover = Gdiplus::Color(230, 251, 191, 36);
    p.tabBorderIdle = Gdiplus::Color(95, 236, 72, 153);
    p.tabTextActive = Gdiplus::Color(255, 254, 243, 199);
    p.tabTextHover = Gdiplus::Color(255, 252, 231, 243);
    p.tabTextIdle = Gdiplus::Color(215, 216, 170, 225);
    p.chromeFill = Gdiplus::Color(190, 38, 14, 60);
    p.chromeFillHover = Gdiplus::Color(225, 78, 26, 98);
    p.btnTop = Gdiplus::Color(255, 54, 20, 84);
    p.btnBottom = Gdiplus::Color(255, 30, 10, 50);
    p.btnBorder = Gdiplus::Color(145, 236, 72, 153);
    p.btnHoverTop = Gdiplus::Color(255, 78, 28, 112);
    p.btnHoverBottom = Gdiplus::Color(255, 44, 16, 70);
    p.btnPressTop = Gdiplus::Color(255, 24, 8, 40);
    p.btnPressBottom = Gdiplus::Color(255, 16, 5, 28);
    p.bevel = Gdiplus::Color(125, 251, 191, 36);
    p.emptyFill = Gdiplus::Color(110, 26, 9, 44);
    p.emptyStroke = Gdiplus::Color(65, 236, 72, 153);
    p.badgeFill = Gdiplus::Color(230, 52, 14, 62);
    p.badgeStroke = Gdiplus::Color(220, 251, 191, 36);
    p.badgeText = Gdiplus::Color(255, 254, 240, 138);
    p.labelText = Gdiplus::Color(255, 253, 242, 248);
    p.subLabelText = Gdiplus::Color(220, 244, 180, 212);
    p.mutedText = Gdiplus::Color(220, 232, 175, 215);
    p.footerBg = Gdiplus::Color(210, 28, 10, 46);
    p.ghostTop = Gdiplus::Color(230, 84, 30, 118);
    p.ghostBottom = Gdiplus::Color(230, 38, 14, 62);
    p.radius = 12.0f;
    p.winBorderW = 1.5f;
    return p;
}

// Royal Amethyst: terciopelo púrpura oscuro estilo Catppuccin/Dracula con cristal lavanda.
ThemePalette MakeAmethyst() {
    ThemePalette p;
    p.bgTop = Gdiplus::Color(252, 26, 20, 38);
    p.bgBottom = Gdiplus::Color(252, 16, 12, 26);
    p.winBorder = Gdiplus::Color(215, 168, 85, 247);
    p.headerBg = Gdiplus::Color(205, 36, 28, 53);
    p.divider = Gdiplus::Color(105, 192, 132, 252);
    p.pillFill = Gdiplus::Color(215, 24, 18, 36);
    p.pillStroke = Gdiplus::Color(150, 192, 132, 252);
    p.brandText = Gdiplus::Color(255, 243, 232, 255);
    p.brandLed = Gdiplus::Color(255, 94, 234, 212);
    p.primary = Gdiplus::Color(255, 192, 132, 252);
    p.tabActive = Gdiplus::Color(240, 68, 48, 102);
    p.tabHover = Gdiplus::Color(200, 50, 36, 76);
    p.tabIdle = Gdiplus::Color(140, 28, 22, 44);
    p.tabBorderHover = Gdiplus::Color(210, 192, 132, 252);
    p.tabBorderIdle = Gdiplus::Color(80, 192, 132, 252);
    p.tabTextActive = Gdiplus::Color(255, 250, 245, 255);
    p.tabTextHover = Gdiplus::Color(255, 233, 213, 255);
    p.tabTextIdle = Gdiplus::Color(205, 185, 168, 212);
    p.chromeFill = Gdiplus::Color(175, 32, 24, 48);
    p.chromeFillHover = Gdiplus::Color(220, 62, 46, 92);
    p.btnTop = Gdiplus::Color(255, 44, 34, 64);
    p.btnBottom = Gdiplus::Color(255, 26, 20, 40);
    p.btnBorder = Gdiplus::Color(130, 192, 132, 252);
    p.btnHoverTop = Gdiplus::Color(255, 62, 48, 90);
    p.btnHoverBottom = Gdiplus::Color(255, 38, 28, 58);
    p.btnPressTop = Gdiplus::Color(255, 22, 16, 34);
    p.btnPressBottom = Gdiplus::Color(255, 15, 11, 24);
    p.bevel = Gdiplus::Color(100, 233, 213, 255);
    p.emptyFill = Gdiplus::Color(105, 24, 18, 36);
    p.emptyStroke = Gdiplus::Color(55, 192, 132, 252);
    p.badgeFill = Gdiplus::Color(225, 22, 16, 36);
    p.badgeStroke = Gdiplus::Color(180, 192, 132, 252);
    p.badgeText = Gdiplus::Color(255, 233, 213, 255);
    p.labelText = Gdiplus::Color(255, 245, 240, 255);
    p.subLabelText = Gdiplus::Color(215, 192, 175, 220);
    p.mutedText = Gdiplus::Color(215, 192, 175, 220);
    p.footerBg = Gdiplus::Color(195, 22, 17, 34);
    p.ghostTop = Gdiplus::Color(230, 68, 52, 98);
    p.ghostBottom = Gdiplus::Color(230, 34, 26, 52);
    p.radius = 15.0f;
    p.winBorderW = 1.3f;
    return p;
}

// Carbon Gold: fibra de carbono mate con acabados en oro champán y texto marfil.
ThemePalette MakeGold() {
    ThemePalette p;
    p.bgTop = Gdiplus::Color(254, 23, 21, 18);
    p.bgBottom = Gdiplus::Color(254, 13, 12, 10);
    p.winBorder = Gdiplus::Color(225, 202, 138, 4);
    p.headerBg = Gdiplus::Color(215, 34, 31, 26);
    p.divider = Gdiplus::Color(120, 234, 179, 8);
    p.pillFill = Gdiplus::Color(225, 22, 20, 16);
    p.pillStroke = Gdiplus::Color(185, 234, 179, 8);
    p.brandText = Gdiplus::Color(255, 254, 249, 195);
    p.brandLed = Gdiplus::Color(255, 250, 204, 21);
    p.primary = Gdiplus::Color(255, 234, 179, 8);
    p.tabActive = Gdiplus::Color(240, 68, 58, 34);
    p.tabHover = Gdiplus::Color(205, 50, 44, 28);
    p.tabIdle = Gdiplus::Color(150, 28, 25, 20);
    p.tabBorderHover = Gdiplus::Color(225, 250, 204, 21);
    p.tabBorderIdle = Gdiplus::Color(85, 202, 138, 4);
    p.tabTextActive = Gdiplus::Color(255, 254, 252, 232);
    p.tabTextHover = Gdiplus::Color(255, 254, 240, 138);
    p.tabTextIdle = Gdiplus::Color(210, 198, 186, 158);
    p.chromeFill = Gdiplus::Color(185, 30, 27, 22);
    p.chromeFillHover = Gdiplus::Color(225, 62, 54, 34);
    p.btnTop = Gdiplus::Color(255, 42, 38, 30);
    p.btnBottom = Gdiplus::Color(255, 23, 21, 17);
    p.btnBorder = Gdiplus::Color(140, 202, 138, 4);
    p.btnHoverTop = Gdiplus::Color(255, 60, 53, 38);
    p.btnHoverBottom = Gdiplus::Color(255, 34, 30, 22);
    p.btnPressTop = Gdiplus::Color(255, 19, 17, 14);
    p.btnPressBottom = Gdiplus::Color(255, 12, 11, 9);
    p.bevel = Gdiplus::Color(115, 250, 204, 21);
    p.emptyFill = Gdiplus::Color(110, 20, 18, 15);
    p.emptyStroke = Gdiplus::Color(60, 202, 138, 4);
    p.badgeFill = Gdiplus::Color(230, 28, 24, 14);
    p.badgeStroke = Gdiplus::Color(210, 234, 179, 8);
    p.badgeText = Gdiplus::Color(255, 254, 240, 138);
    p.labelText = Gdiplus::Color(255, 254, 252, 232);
    p.subLabelText = Gdiplus::Color(220, 208, 195, 162);
    p.mutedText = Gdiplus::Color(220, 208, 195, 162);
    p.footerBg = Gdiplus::Color(210, 22, 20, 16);
    p.ghostTop = Gdiplus::Color(230, 66, 58, 40);
    p.ghostBottom = Gdiplus::Color(230, 32, 28, 20);
    p.radius = 9.0f;
    p.winBorderW = 1.4f;
    return p;
}

// Pearl Light: tema claro minimalista estilo cristal blanco / aluminio anodizado con alto contraste.
ThemePalette MakePearl() {
    ThemePalette p;
    p.bgTop = Gdiplus::Color(252, 248, 250, 252);
    p.bgBottom = Gdiplus::Color(252, 226, 232, 240);
    p.winBorder = Gdiplus::Color(235, 148, 163, 184);
    p.headerBg = Gdiplus::Color(230, 255, 255, 255);
    p.divider = Gdiplus::Color(150, 203, 213, 225);
    p.pillFill = Gdiplus::Color(235, 241, 245, 249);
    p.pillStroke = Gdiplus::Color(190, 148, 163, 184);
    p.brandText = Gdiplus::Color(255, 15, 23, 42);
    p.brandLed = Gdiplus::Color(255, 16, 185, 129);
    p.primary = Gdiplus::Color(255, 37, 99, 235);
    p.tabActive = Gdiplus::Color(255, 219, 234, 254);
    p.tabHover = Gdiplus::Color(240, 239, 246, 255);
    p.tabIdle = Gdiplus::Color(190, 241, 245, 249);
    p.tabBorderHover = Gdiplus::Color(220, 59, 130, 246);
    p.tabBorderIdle = Gdiplus::Color(150, 203, 213, 225);
    p.tabTextActive = Gdiplus::Color(255, 30, 58, 138);
    p.tabTextHover = Gdiplus::Color(255, 15, 23, 42);
    p.tabTextIdle = Gdiplus::Color(235, 71, 85, 105);
    p.chromeFill = Gdiplus::Color(210, 241, 245, 249);
    p.chromeFillHover = Gdiplus::Color(245, 226, 232, 240);
    p.btnTop = Gdiplus::Color(255, 255, 255, 255);
    p.btnBottom = Gdiplus::Color(255, 241, 245, 249);
    p.btnBorder = Gdiplus::Color(210, 180, 192, 208);
    p.btnHoverTop = Gdiplus::Color(255, 239, 246, 255);
    p.btnHoverBottom = Gdiplus::Color(255, 219, 234, 254);
    p.btnPressTop = Gdiplus::Color(255, 226, 232, 240);
    p.btnPressBottom = Gdiplus::Color(255, 203, 213, 225);
    p.bevel = Gdiplus::Color(220, 255, 255, 255);
    p.emptyFill = Gdiplus::Color(150, 226, 232, 240);
    p.emptyStroke = Gdiplus::Color(140, 180, 192, 208);
    p.badgeFill = Gdiplus::Color(230, 30, 41, 59);
    p.badgeStroke = Gdiplus::Color(180, 15, 23, 42);
    p.badgeText = Gdiplus::Color(255, 248, 250, 252);
    p.labelText = Gdiplus::Color(255, 15, 23, 42);
    p.subLabelText = Gdiplus::Color(235, 71, 85, 105);
    p.mutedText = Gdiplus::Color(235, 71, 85, 105);
    p.footerBg = Gdiplus::Color(230, 241, 245, 249);
    p.ghostTop = Gdiplus::Color(240, 255, 255, 255);
    p.ghostBottom = Gdiplus::Color(240, 226, 232, 240);
    p.radius = 13.0f;
    p.winBorderW = 1.2f;
    p.isLight = true;
    return p;
}

const ThemePalette& GetTheme(const std::string& name) {
    static const ThemePalette obsidian = MakeObsidian();
    static const ThemePalette cyber = MakeCyber();
    static const ThemePalette titanium = MakeTitanium();
    static const ThemePalette nord = MakeNord();
    static const ThemePalette emerald = MakeEmerald();
    static const ThemePalette crimson = MakeCrimson();
    static const ThemePalette sunset = MakeSunset();
    static const ThemePalette amethyst = MakeAmethyst();
    static const ThemePalette gold = MakeGold();
    static const ThemePalette pearl = MakePearl();
    if (name == "cyber") return cyber;
    if (name == "titanium") return titanium;
    if (name == "nord") return nord;
    if (name == "emerald") return emerald;
    if (name == "crimson") return crimson;
    if (name == "sunset") return sunset;
    if (name == "amethyst") return amethyst;
    if (name == "gold") return gold;
    if (name == "pearl") return pearl;
    return obsidian;
}

// Bisel superior iluminado de 1px adaptado al radio de esquina del tema
void DrawTopBevel(Gdiplus::Graphics& g, const Gdiplus::RectF& r, float radius, const Gdiplus::Color& color) {
    Gdiplus::Pen pen(color, 1.0f);
    float d = std::max(4.0f, (radius - 3.0f) * 2.0f);
    g.DrawArc(&pen, r.X + 3.0f, r.Y + 1.0f, d, d, 180.0f, 90.0f);
    g.DrawLine(&pen, r.X + 3.0f + d * 0.5f, r.Y + 1.0f, r.X + r.Width - 3.0f - d * 0.5f, r.Y + 1.0f);
    g.DrawArc(&pen, r.X + r.Width - 3.0f - d, r.Y + 1.0f, d, d, 270.0f, 90.0f);
}

// ==========================================
// M-09: Layout de pestañas de perfil
// ==========================================
constexpr float kTabFontPx = 8.0f * 96.0f / 72.0f; // M-14: 8 pt a 96 DPI, en píxeles lógicos
constexpr int kTabMinW = 48;
constexpr int kTabMaxW = 160;
constexpr int kTabPadX = 8;      // margen interior a cada lado
constexpr int kTabIconGap = 4;   // separación icono - nombre
constexpr int kTabSpacing = 5;
constexpr int kBrandFullRight = 128;    // borde derecho de la píldora "STREAM DECK"
constexpr int kBrandCompactRight = 50;  // borde derecho de la píldora compacta "SD"

// true si el texto contiene caracteres que Segoe UI no dibuja (emojis / pictogramas)
bool NeedsEmojiFont(const std::wstring& text) {
    for (wchar_t c : text) {
        if ((c >= 0xD800 && c <= 0xDFFF) || (c >= 0x2190 && c <= 0x2BFF) || c == 0xFE0F) return true;
    }
    return false;
}

struct TabMetrics {
    float iconW = 0.0f;
    float nameW = 0.0f;
};

struct TabLayoutCache {
    std::wstring key;
    std::vector<RECT> rects;
    std::vector<TabMetrics> metrics;
    bool compactBrand = false;
};

float MeasureText(Gdiplus::Graphics& g, const std::wstring& text, const Gdiplus::Font& font) {
    if (text.empty()) return 0.0f;
    Gdiplus::RectF box;
    Gdiplus::StringFormat fmt(Gdiplus::StringFormat::GenericTypographic());
    fmt.SetFormatFlags(fmt.GetFormatFlags() | Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
    g.MeasureString(text.c_str(), -1, &font, Gdiplus::PointF(0.0f, 0.0f), &fmt, &box);
    return box.Width;
}

const TabLayoutCache& ComputeTabLayout(const AppConfig& config, int windowWidth, int headerHeight) {
    static TabLayoutCache cache;

    std::wstring key = std::to_wstring(windowWidth) + L"|" + (config.window.showSystemStats ? L"S" : L"-");
    for (const auto& p : config.profiles) key += L"|" + p.icon + L"\x1f" + p.name;
    if (key == cache.key) return cache;

    cache.key = key;
    cache.rects.assign(config.profiles.size(), RECT{ 0, 0, 0, 0 });
    cache.metrics.assign(config.profiles.size(), TabMetrics{});
    cache.compactBrand = false;
    if (config.profiles.empty()) return cache;

    // Medir con un contexto de pantalla (mismas fuentes que el renderizado)
    HDC screenDC = GetDC(nullptr);
    {
        Gdiplus::Graphics g(screenDC);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
        Gdiplus::FontFamily textFamily(L"Segoe UI");
        Gdiplus::FontFamily emojiFamily(L"Segoe UI Emoji");
        Gdiplus::Font textFont(&textFamily, kTabFontPx, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::Font emojiFont(&emojiFamily, kTabFontPx, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        for (size_t i = 0; i < config.profiles.size(); ++i) {
            const auto& prof = config.profiles[i];
            if (!prof.icon.empty()) {
                cache.metrics[i].iconW = MeasureText(g, prof.icon, NeedsEmojiFont(prof.icon) ? emojiFont : textFont) + 1.0f;
            }
            cache.metrics[i].nameW = MeasureText(g, prof.name, textFont) + 1.0f;
        }
    }
    ReleaseDC(nullptr, screenDC);

    const int n = static_cast<int>(config.profiles.size());
    std::vector<int> natural(n);
    int naturalTotal = 0;
    for (int i = 0; i < n; ++i) {
        const auto& m = cache.metrics[i];
        float content = m.iconW + m.nameW + ((m.iconW > 0.0f && m.nameW > 0.0f) ? kTabIconGap : 0);
        natural[i] = std::clamp(static_cast<int>(content + 0.99f) + kTabPadX * 2, kTabMinW, kTabMaxW);
        naturalTotal += natural[i];
    }
    naturalTotal += (n - 1) * kTabSpacing;

    // Zona disponible: tras la marca y antes del widget CPU (o del pin si no hay telemetría)
    const int right = windowWidth - (config.window.showSystemStats ? 144 : 66);
    int left = kBrandFullRight + 10;
    if (naturalTotal > right - left) {
        cache.compactBrand = true;
        left = kBrandCompactRight + 8;
    }
    const int avail = std::max(0, right - left - (n - 1) * kTabSpacing);

    // Reparto "water-filling": las pestañas cortas conservan su ancho natural,
    // el resto se reparte a partes iguales entre las largas.
    std::vector<int> widths = natural;
    int sumNatural = naturalTotal - (n - 1) * kTabSpacing;
    if (sumNatural > avail) {
        std::vector<bool> fixed(n, false);
        int remaining = avail;
        int open = n;
        bool changed = true;
        while (changed && open > 0) {
            changed = false;
            int share = remaining / open;
            for (int i = 0; i < n; ++i) {
                if (!fixed[i] && natural[i] <= share) {
                    fixed[i] = true;
                    widths[i] = natural[i];
                    remaining -= natural[i];
                    --open;
                    changed = true;
                }
            }
        }
        if (open > 0) {
            int share = std::max(kTabMinW / 2, remaining / open);
            for (int i = 0; i < n; ++i) {
                if (!fixed[i]) widths[i] = share;
            }
        }
    }

    const int tabH = 24;
    const int tabY = (headerHeight - tabH) / 2;
    int x = left;
    for (int i = 0; i < n; ++i) {
        cache.rects[i] = RECT{ x, tabY, x + widths[i], tabY + tabH };
        x += widths[i] + kTabSpacing;
    }
    return cache;
}

int GridWidth(const WindowConfig& cfg) {
    return (GridEngine::kPadding * 2) + (cfg.columns * cfg.buttonSize) + ((cfg.columns - 1) * cfg.spacing);
}

void BuildRoundedRectPath(Gdiplus::GraphicsPath& path, Gdiplus::RectF rect, float radius) {
    float r = std::max(0.5f, std::min(radius, std::min(rect.Width, rect.Height) * 0.5f));
    float d = r * 2.0f;
    path.AddArc(rect.X, rect.Y, d, d, 180.0f, 90.0f);
    path.AddArc(rect.X + rect.Width - d, rect.Y, d, d, 270.0f, 90.0f);
    path.AddArc(rect.X + rect.Width - d, rect.Y + rect.Height - d, d, d, 0.0f, 90.0f);
    path.AddArc(rect.X, rect.Y + rect.Height - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

// Calcula el rectángulo del ícono en proporción directa al botón (iconScale: 25..100 %).
// Al 100 % ocupa el 92 % del botón (casi su totalidad, dejando un margen mínimo de 4 % por lado)
// sin alterar el tamaño del botón.
Gdiplus::RectF ComputeIconRect(const Gdiplus::RectF& btnRect, int iconScale, bool hasLabel, bool hasSubLabel) {
    const float side = std::min(btnRect.Width, btnRect.Height);
    const float pct = std::clamp(iconScale, 25, 100) / 100.0f;
    const float iconSize = side * (pct * 0.92f);
    const float iconX = btnRect.X + (btnRect.Width - iconSize) * 0.5f;
    const float centerY = btnRect.Y + (btnRect.Height - iconSize) * 0.5f;

    float iconY = centerY;
    if (hasLabel || hasSubLabel) {
        const float iconAreaHeight = btnRect.Height * (hasSubLabel ? 0.54f : 0.60f);
        const float topY = btnRect.Y + (iconAreaHeight - iconSize) * 0.55f + 4.0f;
        const float minY = btnRect.Y + btnRect.Height * 0.04f;
        iconY = std::clamp(topY, minY, centerY);
    }
    return Gdiplus::RectF(iconX, iconY, iconSize, iconSize);
}

// Dibuja un ícono vectorial nítido de chincheta (vertical y relleno si está fijado, inclinado si está libre)
void DrawPinIcon(Gdiplus::Graphics& g, const Gdiplus::RectF& rect, Gdiplus::Color color, bool pinned) {
    Gdiplus::GraphicsState state = g.Save();
    const float cx = rect.X + rect.Width * 0.5f;
    const float cy = rect.Y + rect.Height * 0.5f;
    g.TranslateTransform(cx, cy);
    if (!pinned) {
        g.RotateTransform(40.0f);
    }

    Gdiplus::SolidBrush fill(color);
    Gdiplus::Pen pen(color, 1.4f);
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    pen.SetLineJoin(Gdiplus::LineJoinRound);

    // Cabeza superior
    g.DrawLine(&pen, -3.0f, -5.0f, 3.0f, -5.0f);

    // Cuerpo de la chincheta
    Gdiplus::PointF body[4] = {
        { -2.0f, -4.6f },
        {  2.0f, -4.6f },
        {  2.6f,  0.4f },
        { -2.6f,  0.4f }
    };
    if (pinned) {
        g.FillPolygon(&fill, body, 4);
    } else {
        g.DrawPolygon(&pen, body, 4);
    }

    // Reborde inferior de la cabeza
    g.DrawLine(&pen, -4.0f, 0.6f, 4.0f, 0.6f);

    // Aguja
    g.DrawLine(&pen, 0.0f, 0.8f, 0.0f, 5.4f);

    g.Restore(state);
}

} // namespace

// ==========================================
// M-28: Modo compacto
// ==========================================
bool GridEngine::IsCompact(const WindowConfig& cfg) {
    return GridWidth(cfg) < kCompactThreshold;
}

int GridEngine::HeaderHeight(const WindowConfig& cfg) {
    return kHeaderHeight + (IsCompact(cfg) ? kSwitcherHeight : 0);
}

RECT GridEngine::GetProfileSwitchRect(const WindowConfig& cfg, int part) {
    if (!IsCompact(cfg)) return RECT{ 0, 0, 0, 0 };
    const int w = CalculateWindowSize(cfg).cx;
    const int top = kHeaderHeight - 2;
    const int bottom = top + 24;
    const int left = 8;
    const int right = w - 8;
    constexpr int kArrowW = 17;
    switch (part) {
        case SwitchPrev:  return RECT{ left, top, left + kArrowW, bottom };
        case SwitchNext:  return RECT{ right - kArrowW, top, right, bottom };
        case SwitchLabel: return RECT{ left + kArrowW, top, right - kArrowW, bottom };
        default:          return RECT{ left, top, right, bottom }; // selector completo
    }
}

int GridEngine::HitTestProfileSwitch(const AppConfig& config, POINT pt) {
    if (!IsCompact(config.window) || config.profiles.empty()) return SwitchNone;
    for (int part : { SwitchPrev, SwitchNext, SwitchLabel }) {
        RECT r = GetProfileSwitchRect(config.window, part);
        if (PtInRect(&r, pt)) return part;
    }
    return SwitchNone;
}

SIZE GridEngine::CalculateWindowSize(const WindowConfig& cfg) {
    int gridW = GridWidth(cfg);
    int gridH = HeaderHeight(cfg) + kPadding + (cfg.rows * cfg.buttonSize) + ((cfg.rows - 1) * cfg.spacing) + kPadding + kFooterHeight;
    // Asegurar ancho suficiente para la cabecera: el diseño normal necesita sitio para marca,
    // pestañas y telemetría; el compacto (M-28) solo para el LED, el pin y el botón cerrar.
    int minW = IsCompact(cfg) ? kCompactMinWidth : kFullMinWidth;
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
    int y = HeaderHeight(cfg) + kPadding + row * (cfg.buttonSize + cfg.spacing);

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
    if (config.profiles.empty() || profileIndex < 0 || profileIndex >= static_cast<int>(config.profiles.size()) ||
        IsCompact(config.window)) { // M-28: en modo compacto no hay pestañas, hay selector
        return RECT{ 0, 0, 0, 0 };
    }
    // M-09: ancho según el texto real de cada pestaña (ver ComputeTabLayout)
    return ComputeTabLayout(config, windowWidth, kHeaderHeight).rects[profileIndex];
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

RECT GridEngine::GetPagePrevRect(const WindowConfig& cfg) {
    SIZE s = CalculateWindowSize(cfg);
    int y = s.cy - kFooterHeight;
    if (IsCompact(cfg)) return RECT{ s.cx / 2 - 34, y + 2, s.cx / 2 - 16, y + kFooterHeight - 2 }; // M-28: centrado
    return RECT{ s.cx - 214, y + 2, s.cx - 196, y + kFooterHeight - 2 };
}

RECT GridEngine::GetPageNextRect(const WindowConfig& cfg) {
    SIZE s = CalculateWindowSize(cfg);
    int y = s.cy - kFooterHeight;
    if (IsCompact(cfg)) return RECT{ s.cx / 2 + 16, y + 2, s.cx / 2 + 34, y + kFooterHeight - 2 }; // M-28
    return RECT{ s.cx - 162, y + 2, s.cx - 144, y + kFooterHeight - 2 };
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
    if (pt.y >= HeaderHeight(config.window) || pt.y < 0) return false;

    // Si coincide con alguna pestaña interactiva o botones, no es arrastre
    if (HitTestProfileTab(config, windowWidth, pt) >= 0) return false;
    if (HitTestProfileSwitch(config, pt) != SwitchNone) return false; // M-28

    RECT rPin = GetPinButtonRect(windowWidth);
    if (PtInRect(&rPin, pt)) return false;

    RECT rClose = GetCloseButtonRect(windowWidth);
    if (PtInRect(&rClose, pt)) return false;

    return true;
}

void GridEngine::DrawRoundedRect(Gdiplus::Graphics& g, Gdiplus::RectF rect, float radius,
                                 const Gdiplus::Brush* fill, const Gdiplus::Pen* stroke) {
    Gdiplus::GraphicsPath path;
    BuildRoundedRectPath(path, rect, radius);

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
    if (actionType == ActionType::Keys) return Gdiplus::Color(255, 249, 115, 22);   // Orange (M-15)
    if (actionType == ActionType::Multi) return Gdiplus::Color(255, 168, 85, 247);  // Purple (M-16)
    if (actionType == ActionType::Audio) return Gdiplus::Color(255, 6, 182, 212);   // Cyan (M-21)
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
    } else if (type == ActionType::Audio) {
        // M-21: altavoz con ondas
        Gdiplus::SolidBrush body(color);
        Gdiplus::PointF spk[6] = {
            { cx - r, cy - r * 0.3f }, { cx - r * 0.55f, cy - r * 0.3f }, { cx - r * 0.05f, cy - r * 0.75f },
            { cx - r * 0.05f, cy + r * 0.75f }, { cx - r * 0.55f, cy + r * 0.3f }, { cx - r, cy + r * 0.3f } };
        g.FillPolygon(&body, spk, 6);
        g.DrawArc(&pen, cx - r * 0.35f, cy - r * 0.45f, r * 0.9f, r * 0.9f, -50.0f, 100.0f);
        g.DrawArc(&pen, cx - r * 0.55f, cy - r * 0.8f, r * 1.6f, r * 1.6f, -50.0f, 100.0f);
    } else if (type == ActionType::Multi) {
        // M-16: lista de pasos (tres viñetas con líneas)
        Gdiplus::SolidBrush dot(color);
        for (int i = 0; i < 3; ++i) {
            float y = cy - r * 0.6f + i * r * 0.6f;
            g.FillEllipse(&dot, cx - r, y - r * 0.12f, r * 0.24f, r * 0.24f);
            g.DrawLine(&pen, cx - r * 0.55f, y, cx + r, y);
        }
    } else if (type == ActionType::Keys) {
        // M-15: teclado (cuerpo + teclas)
        Gdiplus::RectF body(cx - r, cy - r * 0.6f, r * 2.0f, r * 1.2f);
        DrawRoundedRect(g, body, r * 0.18f, nullptr, &pen);
        Gdiplus::SolidBrush keyBrush(color);
        float k = r * 0.22f;
        for (int row = 0; row < 2; ++row) {
            for (int col = 0; col < 4; ++col) {
                g.FillRectangle(&keyBrush, cx - r * 0.72f + col * r * 0.4f, cy - r * 0.36f + row * r * 0.34f, k, k);
            }
        }
        g.FillRectangle(&keyBrush, cx - r * 0.45f, cy + r * 0.3f, r * 0.9f, k * 0.8f);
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

    // M-14: todo se dibuja en coordenadas lógicas (96 DPI) y se escala al tamaño físico real
    const SIZE logical = CalculateWindowSize(config.window);
    const float physW = static_cast<float>(clientRect.right - clientRect.left);
    const float physH = static_cast<float>(clientRect.bottom - clientRect.top);
    float w = static_cast<float>(logical.cx);
    float h = static_cast<float>(logical.cy);
    if (physW > 0.0f && physH > 0.0f) {
        g.ScaleTransform(physW / w, physH / h);
    }

    // ==========================================
    // 1. Fondo de Ventana Fluent Glass
    // ==========================================
    const ThemePalette& th = GetTheme(config.window.theme);

    Gdiplus::LinearGradientBrush bgBrush(
        Gdiplus::PointF(0.0f, 0.0f),
        Gdiplus::PointF(0.0f, h),
        th.bgTop, th.bgBottom
    );
    g.FillRectangle(&bgBrush, 0.0f, 0.0f, w, h);

    Gdiplus::Pen winBorderPen(th.winBorder, th.winBorderW);
    g.DrawRectangle(&winBorderPen, 0.5f, 0.5f, w - 1.0f, h - 1.0f);

    Gdiplus::FontFamily fontFamily(L"Segoe UI");
    // M-14: tamaños en píxeles lógicos (pt × 96/72); la ScaleTransform los adapta al DPI real
    constexpr float kPt = 96.0f / 72.0f;
    Gdiplus::Font headerFont(&fontFamily, 8.0f * kPt, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font regularFont(&fontFamily, 8.0f * kPt, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font smallFont(&fontFamily, 7.0f * kPt, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font badgeFont(&fontFamily, 6.5f * kPt, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

    Gdiplus::StringFormat centerFormat;
    centerFormat.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    Gdiplus::StringFormat leftFormat;
    leftFormat.SetAlignment(Gdiplus::StringAlignmentNear);
    leftFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    // M-09: pestañas en una sola línea, recortadas con "…"
    Gdiplus::StringFormat tabFormat(Gdiplus::StringFormat::GenericTypographic());
    tabFormat.SetAlignment(Gdiplus::StringAlignmentNear);
    tabFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    tabFormat.SetFormatFlags(tabFormat.GetFormatFlags() | Gdiplus::StringFormatFlagsNoWrap);
    tabFormat.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    Gdiplus::FontFamily emojiTabFamily(L"Segoe UI Emoji");
    Gdiplus::Font tabEmojiFont(&emojiTabFamily, kTabFontPx, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

    // ==========================================
    // 2. Header Bar (36px de altura; M-28: 64px en modo compacto, con el selector de perfil)
    // ==========================================
    const bool compact = IsCompact(config.window);
    const float headerH = static_cast<float>(HeaderHeight(config.window));
    Gdiplus::SolidBrush headerBg(th.headerBg);
    g.FillRectangle(&headerBg, 1.0f, 1.0f, w - 2.0f, headerH - 1.0f);

    Gdiplus::Pen dividerPen(th.divider, 1.0f);
    g.DrawLine(&dividerPen, 0.0f, headerH, w, headerH);

    // 2.1 Logo / Marca STREAM DECK (M-09: versión "SD" si las pestañas no caben;
    // M-28: en modo compacto "SD", o solo el LED si el panel es muy estrecho)
    Gdiplus::SolidBrush brandPillFill(th.pillFill);
    Gdiplus::Pen brandPillStroke(th.pillStroke, 1.0f);
    Gdiplus::SolidBrush ledBrush(th.brandLed);
    Gdiplus::SolidBrush brandTextBrush(th.brandText);
    if (compact) {
        const bool showText = w >= 140.0f;
        Gdiplus::RectF brandRect(10.0f, 6.0f, showText ? 40.0f : 24.0f, 24.0f);
        DrawRoundedRect(g, brandRect, 6.0f, &brandPillFill, &brandPillStroke);
        g.FillEllipse(&ledBrush, showText ? 17.0f : 19.0f, 15.0f, 6.0f, 6.0f);
        if (showText) {
            Gdiplus::RectF brandTextRect(27.0f, 6.0f, 22.0f, 24.0f);
            g.DrawString(L"SD", -1, &headerFont, brandTextRect, &leftFormat, &brandTextBrush);
        }
    } else {
        const TabLayoutCache& tabLayout = ComputeTabLayout(config, static_cast<int>(w), kHeaderHeight);
        const float brandRight = static_cast<float>(tabLayout.compactBrand ? kBrandCompactRight : kBrandFullRight);
        Gdiplus::RectF brandRect(10.0f, 6.0f, brandRight - 10.0f, 24.0f);
        DrawRoundedRect(g, brandRect, 6.0f, &brandPillFill, &brandPillStroke);

        // Punto LED verde vivo
        g.FillEllipse(&ledBrush, 17.0f, 15.0f, 6.0f, 6.0f);

        Gdiplus::RectF brandTextRect(27.0f, 6.0f, brandRight - 29.0f, 24.0f);
        g.DrawString(tabLayout.compactBrand ? L"SD" : L"STREAM DECK", -1, &headerFont, brandTextRect, &leftFormat, &brandTextBrush);
    }

    // 2.2 Pestañas de Perfiles (si hay perfiles configurados; en modo compacto, ver 2.2b)
    for (size_t i = 0; i < config.profiles.size() && !compact; ++i) {
        RECT tabR = GetProfileTabRect(config, static_cast<int>(i), static_cast<int>(w));
        if (tabR.right <= tabR.left) continue;

        Gdiplus::RectF rTab(static_cast<float>(tabR.left), static_cast<float>(tabR.top),
                            static_cast<float>(tabR.right - tabR.left), static_cast<float>(tabR.bottom - tabR.top));

        bool isActive = (static_cast<int>(i) == config.activeProfileIndex);
        bool isHover = (static_cast<int>(i) == ctx.hoveredProfileIndex);

        Gdiplus::Color tabFill = isActive ? th.tabActive : (isHover ? th.tabHover : th.tabIdle);
        Gdiplus::Color tabBorder = isActive ? th.primary : (isHover ? th.tabBorderHover : th.tabBorderIdle);

        Gdiplus::SolidBrush fBrush(tabFill);
        Gdiplus::Pen sPen(tabBorder, isActive ? 1.5f : 1.0f);
        DrawRoundedRect(g, rTab, std::min(6.0f, th.radius), &fBrush, &sPen);

        // M-09: icono con fuente de emojis + nombre en una sola línea con "…" si no cabe
        const auto& prof = config.profiles[i];
        const TabMetrics& tm = ComputeTabLayout(config, static_cast<int>(w), kHeaderHeight).metrics[i];
        Gdiplus::SolidBrush tBrush(isActive ? th.tabTextActive : (isHover ? th.tabTextHover : th.tabTextIdle));

        const float innerW = rTab.Width - kTabPadX * 2.0f;
        const float gap = (tm.iconW > 0.0f && tm.nameW > 0.0f) ? static_cast<float>(kTabIconGap) : 0.0f;
        const float contentW = tm.iconW + gap + tm.nameW;
        float cx = rTab.X + kTabPadX + std::max(0.0f, (innerW - contentW) * 0.5f);

        if (!prof.icon.empty()) {
            const Gdiplus::Font& iconFont = NeedsEmojiFont(prof.icon) ? tabEmojiFont : regularFont;
            Gdiplus::RectF iconRect(cx, rTab.Y, tm.iconW + 2.0f, rTab.Height);
            g.DrawString(prof.icon.c_str(), -1, &iconFont, iconRect, &tabFormat, &tBrush);
            cx += tm.iconW + gap;
        }
        float nameW = std::max(0.0f, rTab.X + rTab.Width - kTabPadX - cx);
        if (nameW > 4.0f && !prof.name.empty()) {
            Gdiplus::RectF nameRect(cx, rTab.Y, nameW + 2.0f, rTab.Height);
            g.DrawString(prof.name.c_str(), -1, &regularFont, nameRect, &tabFormat, &tBrush);
        }
    }

    // 2.2b M-28: selector de perfil "‹ icono Nombre ›" en una segunda fila (modo compacto)
    if (compact && !config.profiles.empty()) {
        const int n = static_cast<int>(config.profiles.size());
        const int active = std::clamp(config.activeProfileIndex, 0, n - 1);
        auto toRectF = [](const RECT& r) {
            return Gdiplus::RectF(static_cast<float>(r.left), static_cast<float>(r.top),
                                  static_cast<float>(r.right - r.left), static_cast<float>(r.bottom - r.top));
        };
        const Gdiplus::RectF rAll = toRectF(GetProfileSwitchRect(config.window, SwitchNone));
        const Gdiplus::RectF rPrev = toRectF(GetProfileSwitchRect(config.window, SwitchPrev));
        const Gdiplus::RectF rNext = toRectF(GetProfileSwitchRect(config.window, SwitchNext));
        const Gdiplus::RectF rLabel = toRectF(GetProfileSwitchRect(config.window, SwitchLabel));

        const bool labelHover = ctx.hoveredProfileSwitch == SwitchLabel;
        Gdiplus::SolidBrush swFill(labelHover ? th.tabHover : th.tabActive);
        Gdiplus::Pen swStroke(th.primary, 1.5f);
        DrawRoundedRect(g, rAll, std::min(6.0f, th.radius), &swFill, &swStroke);

        // Flechas (atenuadas si solo hay un perfil)
        const bool canCycle = n > 1;
        Gdiplus::Color arrowIdle = canCycle ? th.tabTextIdle
                                            : Gdiplus::Color(70, th.tabTextIdle.GetR(), th.tabTextIdle.GetG(), th.tabTextIdle.GetB());
        Gdiplus::SolidBrush prevBrush(canCycle && ctx.hoveredProfileSwitch == SwitchPrev ? th.primary : arrowIdle);
        Gdiplus::SolidBrush nextBrush(canCycle && ctx.hoveredProfileSwitch == SwitchNext ? th.primary : arrowIdle);
        g.DrawString(L"\u2039", -1, &headerFont, rPrev, &centerFormat, &prevBrush);
        g.DrawString(L"\u203A", -1, &headerFont, rNext, &centerFormat, &nextBrush);

        // Icono + nombre del perfil activo, centrados y recortados con "…"
        const auto& prof = config.profiles[active];
        Gdiplus::SolidBrush swText(labelHover ? th.tabTextHover : th.tabTextActive);
        const Gdiplus::Font& iconFont = NeedsEmojiFont(prof.icon) ? tabEmojiFont : regularFont;
        const float iconW = prof.icon.empty() ? 0.0f : MeasureText(g, prof.icon, iconFont) + 1.0f;
        const float nameW = prof.name.empty() ? 0.0f : MeasureText(g, prof.name, regularFont) + 1.0f;
        const float gap = (iconW > 0.0f && nameW > 0.0f) ? static_cast<float>(kTabIconGap) : 0.0f;
        const float innerW = rLabel.Width - 4.0f;
        float cx = rLabel.X + 2.0f + std::max(0.0f, (innerW - (iconW + gap + nameW)) * 0.5f);
        const float textY = rLabel.Y - 1.5f; // un poco más arriba para dejar sitio a los puntos
        if (!prof.icon.empty()) {
            Gdiplus::RectF iconRect(cx, textY, iconW + 2.0f, rLabel.Height);
            g.DrawString(prof.icon.c_str(), -1, &iconFont, iconRect, &tabFormat, &swText);
            cx += iconW + gap;
        }
        const float nameAvail = rLabel.X + rLabel.Width - 2.0f - cx;
        if (nameAvail > 4.0f && !prof.name.empty()) {
            Gdiplus::RectF nameRect(cx, textY, nameAvail + 1.0f, rLabel.Height);
            g.DrawString(prof.name.c_str(), -1, &regularFont, nameRect, &tabFormat, &swText);
        }

        // Puntos de posición bajo el nombre (hasta 8 perfiles)
        if (n > 1 && n <= 8) {
            const float dot = 3.0f, dotGap = 4.0f;
            const float total = n * dot + (n - 1) * dotGap;
            float dx = rAll.X + (rAll.Width - total) * 0.5f;
            const float dy = rAll.Y + rAll.Height - 5.0f;
            Gdiplus::SolidBrush dotOn(th.primary);
            Gdiplus::SolidBrush dotOff(Gdiplus::Color(110, th.tabTextIdle.GetR(), th.tabTextIdle.GetG(), th.tabTextIdle.GetB()));
            for (int i = 0; i < n; ++i, dx += dot + dotGap) {
                g.FillEllipse(i == active ? &dotOn : &dotOff, dx, dy, dot, dot);
            }
        }
    }

    // 2.3 Telemetría en Header: Widget CPU (M-28: no cabe en modo compacto)
    if (config.window.showSystemStats && !compact) {
        int cpuX = static_cast<int>(w) - 138;
        Gdiplus::RectF cpuRect(static_cast<float>(cpuX), 6.0f, 72.0f, 24.0f);
        Gdiplus::SolidBrush cpuFill(th.pillFill);
        Gdiplus::Pen cpuStroke(th.tabBorderIdle, 1.0f);
        DrawRoundedRect(g, cpuRect, 6.0f, &cpuFill, &cpuStroke);

        Gdiplus::Color cpuColor = (ctx.cpuPercent > 75) ? Gdiplus::Color(255, 244, 63, 94)
                                                        : ((ctx.cpuPercent > 40) ? Gdiplus::Color(255, 245, 158, 11)
                                                                                 : Gdiplus::Color(255, 6, 182, 212));
        Gdiplus::SolidBrush cpuDotBrush(cpuColor);
        g.FillEllipse(&cpuDotBrush, cpuRect.X + 8.0f, cpuRect.Y + 9.0f, 6.0f, 6.0f);

        std::wstring cpuText = L"CPU " + std::to_wstring(ctx.cpuPercent) + L"%";
        Gdiplus::RectF cpuTextRect(cpuRect.X + 18.0f, cpuRect.Y, 50.0f, 24.0f);
        Gdiplus::SolidBrush cpuTextBrush(th.mutedText);
        g.DrawString(cpuText.c_str(), -1, &smallFont, cpuTextRect, &leftFormat, &cpuTextBrush);
    }

    // 2.4 Botón Pin Always on Top
    RECT pinR = GetPinButtonRect(static_cast<int>(w));
    Gdiplus::RectF rPin(static_cast<float>(pinR.left), static_cast<float>(pinR.top),
                        static_cast<float>(pinR.right - pinR.left), static_cast<float>(pinR.bottom - pinR.top));
    Gdiplus::SolidBrush pinFill(ctx.hoveredPin ? th.chromeFillHover : th.chromeFill);
    Gdiplus::Color pinActiveColor = th.isLight ? Gdiplus::Color(255, 217, 119, 6) : Gdiplus::Color(255, 245, 158, 11);
    Gdiplus::Color pinBorderColor = ctx.isPinned ? Gdiplus::Color(180, pinActiveColor.GetR(), pinActiveColor.GetG(), pinActiveColor.GetB())
                                                 : th.tabBorderIdle;
    Gdiplus::Pen pinStroke(pinBorderColor, 1.0f);
    DrawRoundedRect(g, rPin, 5.0f, &pinFill, &pinStroke);

    Gdiplus::Color pinIconColor = ctx.isPinned ? pinActiveColor
                                               : (ctx.hoveredPin ? th.tabTextHover : th.tabTextIdle);
    DrawPinIcon(g, rPin, pinIconColor, ctx.isPinned);

    // 2.5 Botón Cerrar (✕)
    RECT closeR = GetCloseButtonRect(static_cast<int>(w));
    Gdiplus::RectF rClose(static_cast<float>(closeR.left), static_cast<float>(closeR.top),
                          static_cast<float>(closeR.right - closeR.left), static_cast<float>(closeR.bottom - closeR.top));
    Gdiplus::SolidBrush closeFill(ctx.hoveredClose ? Gdiplus::Color(220, 220, 38, 38) : th.chromeFill);
    Gdiplus::Pen closeStroke(th.tabBorderIdle, 1.0f);
    DrawRoundedRect(g, rClose, 5.0f, &closeFill, &closeStroke);

    Gdiplus::SolidBrush closeTextBrush(ctx.hoveredClose ? Gdiplus::Color(255, 255, 255, 255) : th.tabTextIdle);
    g.DrawString(L"✕", -1, &smallFont, rClose, &centerFormat, &closeTextBrush);

    // ==========================================
    // 3. Rejilla de Botones Táctiles
    // ==========================================
    const auto& currentButtons = config.CurrentButtons();
    int totalSlots = config.window.columns * config.window.rows;
    const int pageOffset = config.PageOffset(); // M-24

    for (int i = 0; i < totalSlots; ++i) {
        RECT r = GetButtonRect(config.window, i);
        const int bi = pageOffset + i; // M-24: índice real del botón en el perfil
        Gdiplus::RectF btnRect(
            static_cast<float>(r.left),
            static_cast<float>(r.top),
            static_cast<float>(r.right - r.left),
            static_cast<float>(r.bottom - r.top)
        );

        if (bi >= static_cast<int>(currentButtons.size())) {
            // Slot vacío con borde sutil
            Gdiplus::SolidBrush emptyFill(th.emptyFill);
            Gdiplus::Pen emptyStroke(th.emptyStroke, 1.0f);
            DrawRoundedRect(g, btnRect, th.radius, &emptyFill, &emptyStroke);
            continue;
        }

        const auto& btn = currentButtons[bi];

        // Colores base con iluminación cenital (neumorfismo oscuro)
        Gdiplus::Color colTop = th.btnTop;
        Gdiplus::Color colBottom = th.btnBottom;
        Gdiplus::Color borderColor = th.btnBorder;
        float borderWidth = 1.0f;
        float offsetY = 0.0f;

        Gdiplus::Color accent = GetAccentColor(btn.accentColor, btn.action.type);

        switch (btn.state) {
            case ButtonState::Hover:
                colTop = th.btnHoverTop;
                colBottom = th.btnHoverBottom;
                borderColor = accent;
                borderWidth = 1.8f;
                offsetY = -1.5f; // Elevación en hover
                break;
            case ButtonState::Pressed:
                colTop = th.btnPressTop;
                colBottom = th.btnPressBottom;
                borderColor = accent;
                borderWidth = 2.0f;
                offsetY = 1.5f; // Presión física
                break;
            case ButtonState::Executing:
                colTop = th.isLight ? Gdiplus::Color(255, 209, 250, 229) : Gdiplus::Color(255, 24, 52, 42);
                colBottom = th.isLight ? Gdiplus::Color(255, 167, 243, 208) : Gdiplus::Color(255, 14, 34, 26);
                borderColor = th.isLight ? Gdiplus::Color(255, 16, 185, 129) : Gdiplus::Color(255, 52, 211, 153);
                borderWidth = 2.4f;
                break;
            case ButtonState::Error:
                colTop = th.isLight ? Gdiplus::Color(255, 255, 228, 230) : Gdiplus::Color(255, 58, 26, 32);
                colBottom = th.isLight ? Gdiplus::Color(255, 254, 205, 211) : Gdiplus::Color(255, 34, 16, 20);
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
                const float factor = th.isLight ? 0.93f : 0.72f;
                auto dim = [factor](const Gdiplus::Color& c) {
                    return Gdiplus::Color(c.GetA(), static_cast<BYTE>(c.GetR() * factor),
                                          static_cast<BYTE>(c.GetG() * factor), static_cast<BYTE>(c.GetB() * factor));
                };
                colTop = dim(colTop);
                colBottom = dim(colBottom);
            }
        }

        // M-02: Efectos visuales de arrastre
        bool isDragSource = (ctx.isDragging && bi == ctx.dragSourceIndex);
        bool isDragTarget = (ctx.isDragging && bi == ctx.dragTargetIndex && bi != ctx.dragSourceIndex);

        if (isDragSource) {
            // Opacidad reducida / fantasma en posición de origen
            colTop = Gdiplus::Color(60, th.btnTop.GetR(), th.btnTop.GetG(), th.btnTop.GetB());
            colBottom = Gdiplus::Color(60, th.btnBottom.GetR(), th.btnBottom.GetG(), th.btnBottom.GetB());
            borderColor = Gdiplus::Color(60, 100, 110, 130);
            borderWidth = 1.0f;
            offsetY = 0.0f;
        } else if (isDragTarget) {
            // Indicador de destino
            colTop = th.btnHoverTop;
            colBottom = th.btnHoverBottom;
            borderColor = th.primary;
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
            DrawRoundedRect(g, glowRect, th.radius + 1.5f, nullptr, &glowPen);
        }

        DrawRoundedRect(g, shiftedRect, th.radius, &btnGradient, &btnPen);

        // Bisel superior iluminado de 1px (efecto tecla táctil)
        if (btn.state != ButtonState::Pressed) {
            DrawTopBevel(g, shiftedRect, th.radius, th.bevel);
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
            DrawRoundedRect(g, shiftedRect, th.radius, &shimmerBrush, nullptr);
        }

        // 3.1 Icono (escalado según config.window.iconScale y recortado al interior del botón)
        const float iconAreaHeight = shiftedRect.Height * (btn.subLabel.empty() ? 0.60f : 0.54f);
        const Gdiplus::RectF iconRect = ComputeIconRect(shiftedRect, config.window.iconScale,
                                                        !btn.label.empty(), !btn.subLabel.empty());
        const float iconSize = iconRect.Width;

        // Comprobar si el icono especificado es un Emoji directo (longitud <= 4 y sin barras/puntos)
        bool isEmoji = false;
        if (!btn.iconPath.empty() && btn.iconPath.length() <= 4) {
            if (btn.iconPath.find(L'.') == std::wstring::npos &&
                btn.iconPath.find(L'\\') == std::wstring::npos &&
                btn.iconPath.find(L'/') == std::wstring::npos) {
                isEmoji = true;
            }
        }

        {
            Gdiplus::GraphicsState savedState = g.Save();
            Gdiplus::RectF clipRect = shiftedRect;
            clipRect.Inflate(-1.5f, -1.5f);
            Gdiplus::GraphicsPath clipPath;
            BuildRoundedRectPath(clipPath, clipRect, std::max(1.0f, th.radius - 1.5f));
            g.SetClip(&clipPath, Gdiplus::CombineModeIntersect);

            if (isEmoji) {
                Gdiplus::FontFamily emojiFamily(L"Segoe UI Emoji");
                Gdiplus::Font emojiFont(&emojiFamily, iconSize * 0.60f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
                Gdiplus::SolidBrush emojiBrush(th.labelText);
                g.DrawString(btn.iconPath.c_str(), -1, &emojiFont, iconRect, &centerFormat, &emojiBrush);
            } else {
                std::wstring resolvedIcon = utils::ResolvePath(baseDir, btn.iconPath);
                Gdiplus::Bitmap* bmp = iconCache.GetIcon(resolvedIcon);

                // Si no se encuentra icono por ruta y la accion es exec, intentar extraer icono del ejecutable
                // (en conmutadores se usa el ejecutable de onAction)
                const ButtonAction& iconAction = isToggle ? btn.toggleAction.onAction
                                               : ((btn.action.type == ActionType::Multi && !btn.steps.empty()) ? btn.steps[0].action : btn.action);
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
            g.Restore(savedState);
        }

        // 3.2 Etiquetas de texto (encima del icono para mantener legibilidad)
        if (!btn.subLabel.empty()) {
            // Título
            Gdiplus::RectF labelRect(shiftedRect.X + 4.0f, shiftedRect.Y + iconAreaHeight, shiftedRect.Width - 8.0f, 15.0f);
            Gdiplus::SolidBrush textBrush(th.labelText);
            g.DrawString(btn.label.c_str(), -1, &headerFont, labelRect, &centerFormat, &textBrush);

            // Sub-título
            Gdiplus::RectF subRect(shiftedRect.X + 4.0f, shiftedRect.Y + iconAreaHeight + 14.0f, shiftedRect.Width - 8.0f, 13.0f);
            Gdiplus::SolidBrush subBrush(th.subLabelText);
            g.DrawString(btn.subLabel.c_str(), -1, &smallFont, subRect, &centerFormat, &subBrush);
        } else if (!btn.label.empty()) {
            // Solo etiqueta principal centrada
            Gdiplus::RectF labelRect(shiftedRect.X + 4.0f, shiftedRect.Y + iconAreaHeight + 2.0f, shiftedRect.Width - 8.0f, shiftedRect.Height - iconAreaHeight - 6.0f);
            Gdiplus::SolidBrush textBrush(th.labelText);
            g.DrawString(btn.label.c_str(), -1, &regularFont, labelRect, &centerFormat, &textBrush);
        }

        // 3.3 Badge en esquina superior derecha y LED indicador (siempre por encima del icono)
        // M-03: si el hotkey no pudo registrarse se muestra un badge de aviso "⚠"
        // M-05: los conmutadores muestran automáticamente ON / OFF
        // M-21: estado real del audio
        const bool isAudio = (btn.action.type == ActionType::Audio);
        const bool audioMuteCmd = isAudio && btn.action.audioCommand == L"mute";
        const bool audioMicCmd = isAudio && btn.action.audioCommand == L"micMute";
        std::wstring audioBadge;
        bool audioLed = false, audioLedOn = false;
        if (audioMicCmd && ctx.micKnown) {
            audioBadge = ctx.micMuted ? L"MIC OFF" : L"MIC";
            audioLed = true; audioLedOn = !ctx.micMuted;
        } else if (isAudio && !audioMicCmd && ctx.audioKnown) {
            audioBadge = (audioMuteCmd && ctx.audioMuted) ? std::wstring(L"MUTE") : std::to_wstring(ctx.audioVolume) + L"%";
            if (audioMuteCmd) { audioLed = true; audioLedOn = !ctx.audioMuted; }
        }

        // M-05: LED indicador en la esquina inferior izquierda (M-21: también silencio de audio)
        if (isToggle || audioLed) {
            float ledSize = 7.0f;
            float ledX = shiftedRect.X + 9.0f;
            float ledY = shiftedRect.Y + shiftedRect.Height - ledSize - 8.0f;
            if (isToggle ? btn.toggleState : audioLedOn) {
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

        std::wstring badgeStr = btn.hotkeyFailed ? std::wstring(L"⚠ HK")
                              : (isAudio && btn.badge.empty() && !audioBadge.empty()) ? audioBadge // M-21
                              : (isToggle ? std::wstring(btn.toggleState ? L"ON" : L"OFF")
                              : ((btn.badge.empty() && btn.action.type == ActionType::Multi)
                                    ? L"×" + std::to_wstring(btn.steps.size())                   // M-16
                                    : ((btn.badge.empty() && btn.confirm) ? std::wstring(L"⚠") : btn.badge))); // M-23
        if (!badgeStr.empty()) {
            float badgeW = std::min(45.0f, static_cast<float>(badgeStr.length() * 7 + 10));
            Gdiplus::RectF badgeRect(shiftedRect.X + shiftedRect.Width - badgeW - 6.0f, shiftedRect.Y + 6.0f, badgeW, 14.0f);
            Gdiplus::SolidBrush badgeFill(btn.hotkeyFailed ? Gdiplus::Color(220, 120, 70, 10) : th.badgeFill);
            Gdiplus::Pen badgeStroke(btn.hotkeyFailed ? Gdiplus::Color(255, 245, 158, 11) : th.badgeStroke, 0.8f);
            DrawRoundedRect(g, badgeRect, std::min(4.0f, th.radius), &badgeFill, &badgeStroke);

            Gdiplus::SolidBrush badgeText(btn.hotkeyFailed ? Gdiplus::Color(255, 255, 240, 210) : th.badgeText);
            g.DrawString(badgeStr.c_str(), -1, &badgeFont, badgeRect, &centerFormat, &badgeText);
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
        DrawRoundedRect(g, shadowRect, th.radius + 2.0f, &shadowBrush, nullptr);

        // Cuerpo flotante semitransparente con iluminación
        Gdiplus::Color ghostTop = th.ghostTop;
        Gdiplus::Color ghostBottom = th.ghostBottom;
        Gdiplus::LinearGradientBrush ghostGradient(
            Gdiplus::PointF(ghostRect.X, ghostRect.Y),
            Gdiplus::PointF(ghostRect.X, ghostRect.Y + ghostRect.Height),
            ghostTop, ghostBottom
        );
        Gdiplus::Color ghostAccent = GetAccentColor(dragBtn.accentColor, dragBtn.action.type);
        Gdiplus::Pen ghostPen(ghostAccent, 2.5f);
        DrawRoundedRect(g, ghostRect, th.radius, &ghostGradient, &ghostPen);

        // Bisel superior de tecla
        DrawTopBevel(g, ghostRect, th.radius, th.bevel);

        // Icono en botón fantasma (escalado y recortado al interior del botón)
        const float gIconArea = ghostRect.Height * (dragBtn.subLabel.empty() ? 0.60f : 0.54f);
        const Gdiplus::RectF gIconRect = ComputeIconRect(ghostRect, config.window.iconScale,
                                                         !dragBtn.label.empty(), !dragBtn.subLabel.empty());
        const float gIconSize = gIconRect.Width;

        bool isEmoji = false;
        if (!dragBtn.iconPath.empty() && dragBtn.iconPath.length() <= 4) {
            if (dragBtn.iconPath.find(L'.') == std::wstring::npos &&
                dragBtn.iconPath.find(L'\\') == std::wstring::npos &&
                dragBtn.iconPath.find(L'/') == std::wstring::npos) {
                isEmoji = true;
            }
        }

        {
            Gdiplus::GraphicsState savedState = g.Save();
            Gdiplus::RectF clipRect = ghostRect;
            clipRect.Inflate(-1.5f, -1.5f);
            Gdiplus::GraphicsPath clipPath;
            BuildRoundedRectPath(clipPath, clipRect, std::max(1.0f, th.radius - 1.5f));
            g.SetClip(&clipPath, Gdiplus::CombineModeIntersect);

            if (isEmoji) {
                Gdiplus::FontFamily emojiFamily(L"Segoe UI Emoji");
                Gdiplus::Font emojiFont(&emojiFamily, gIconSize * 0.60f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
                Gdiplus::SolidBrush emojiBrush(th.labelText);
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
            g.Restore(savedState);
        }

        // Texto en botón fantasma
        if (!dragBtn.subLabel.empty()) {
            Gdiplus::RectF gLabelRect(ghostRect.X + 4.0f, ghostRect.Y + gIconArea, ghostRect.Width - 8.0f, 15.0f);
            Gdiplus::SolidBrush gTextBrush(th.labelText);
            g.DrawString(dragBtn.label.c_str(), -1, &headerFont, gLabelRect, &centerFormat, &gTextBrush);

            Gdiplus::RectF gSubRect(ghostRect.X + 4.0f, ghostRect.Y + gIconArea + 14.0f, ghostRect.Width - 8.0f, 13.0f);
            Gdiplus::SolidBrush gSubBrush(th.subLabelText);
            g.DrawString(dragBtn.subLabel.c_str(), -1, &smallFont, gSubRect, &centerFormat, &gSubBrush);
        } else if (!dragBtn.label.empty()) {
            Gdiplus::RectF gLabelRect(ghostRect.X + 4.0f, ghostRect.Y + gIconArea + 2.0f, ghostRect.Width - 8.0f, ghostRect.Height - gIconArea - 6.0f);
            Gdiplus::SolidBrush gTextBrush(th.labelText);
            g.DrawString(dragBtn.label.c_str(), -1, &regularFont, gLabelRect, &centerFormat, &gTextBrush);
        }

        // Badge en botón fantasma (siempre por encima del icono)
        if (!dragBtn.badge.empty()) {
            float bW = std::min(45.0f, static_cast<float>(dragBtn.badge.length() * 7 + 10));
            Gdiplus::RectF bRect(ghostRect.X + ghostRect.Width - bW - 6.0f, ghostRect.Y + 6.0f, bW, 14.0f);
            Gdiplus::SolidBrush bFill(th.badgeFill);
            Gdiplus::Pen bStroke(th.badgeStroke, 0.8f);
            DrawRoundedRect(g, bRect, 4.0f, &bFill, &bStroke);
            Gdiplus::SolidBrush bText(th.badgeText);
            g.DrawString(dragBtn.badge.c_str(), -1, &badgeFont, bRect, &centerFormat, &bText);
        }
    }

    // ==========================================
    // 4. Micro-Dock Inferior / Barra de Estado (24px)
    // ==========================================
    float footerY = h - static_cast<float>(kFooterHeight);
    Gdiplus::SolidBrush footerBg(th.footerBg);
    g.FillRectangle(&footerBg, 1.0f, footerY, w - 2.0f, static_cast<float>(kFooterHeight - 1));

    g.DrawLine(&dividerPen, 0.0f, footerY, w, footerY);

    // LED de Estado
    Gdiplus::Color ledColor = ctx.statusMessage.find(L"Ejecutando") != std::wstring::npos
        ? Gdiplus::Color(255, 245, 158, 11)   // Ámbar en ejecución
        : Gdiplus::Color(255, 52, 211, 153);  // Esmeralda en listo
    Gdiplus::SolidBrush statusLedBrush(ledColor);
    const int pageCount = config.PageCount();
    g.FillEllipse(&statusLedBrush, compact ? 10.0f : 14.0f, footerY + 8.5f, 6.0f, 6.0f);

    std::wstring statusStr = ctx.statusMessage.empty() ? (compact ? L"Listo" : L"Listo • Stream Deck Virtual activo") : ctx.statusMessage;
    // M-28: en modo compacto el texto ocupa todo el ancho, o se oculta si hay indicador de página
    const float statusW = compact ? (pageCount > 1 ? 0.0f : w - 28.0f)
                                  : w - (pageCount > 1 ? 244.0f : 170.0f);
    Gdiplus::RectF statusRect(compact ? 20.0f : 26.0f, footerY, std::max(0.0f, statusW), static_cast<float>(kFooterHeight));
    Gdiplus::SolidBrush statusTextBrush(th.mutedText);
    // Siempre en una línea: los mensajes largos se recortan con "…" (M-18)
    Gdiplus::StringFormat statusFormat;
    statusFormat.SetAlignment(Gdiplus::StringAlignmentNear);
    statusFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    statusFormat.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    statusFormat.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    if (statusW > 0.0f) {
        g.DrawString(statusStr.c_str(), -1, &smallFont, statusRect, &statusFormat, &statusTextBrush);
    }

    // M-24: indicador de página "◀ 1/3 ▶"
    if (pageCount > 1) {
        RECT prevR = GetPagePrevRect(config.window);
        RECT nextR = GetPageNextRect(config.window);
        const bool canPrev = config.activePage > 0;
        const bool canNext = config.activePage < pageCount - 1;
        Gdiplus::SolidBrush arrowOn(th.primary);
        Gdiplus::SolidBrush arrowOff(Gdiplus::Color(70, th.mutedText.GetR(), th.mutedText.GetG(), th.mutedText.GetB()));
        Gdiplus::RectF rPrev(static_cast<float>(prevR.left), static_cast<float>(prevR.top),
                             static_cast<float>(prevR.right - prevR.left), static_cast<float>(prevR.bottom - prevR.top));
        Gdiplus::RectF rNext(static_cast<float>(nextR.left), static_cast<float>(nextR.top),
                             static_cast<float>(nextR.right - nextR.left), static_cast<float>(nextR.bottom - nextR.top));
        g.DrawString(L"◀", -1, &smallFont, rPrev, &centerFormat, canPrev ? &arrowOn : &arrowOff);
        g.DrawString(L"▶", -1, &smallFont, rNext, &centerFormat, canNext ? &arrowOn : &arrowOff);
        std::wstring pageStr = std::to_wstring(config.activePage + 1) + L"/" + std::to_wstring(pageCount);
        Gdiplus::RectF rLabel(rPrev.X + rPrev.Width, footerY, rNext.X - (rPrev.X + rPrev.Width), static_cast<float>(kFooterHeight));
        g.DrawString(pageStr.c_str(), -1, &smallFont, rLabel, &centerFormat, &statusTextBrush);
    }

    // RAM del sistema en extremo derecho
    if (config.window.showSystemStats && ctx.ramUsedMB > 0 && !compact) {
        std::wstring ramStr = L"RAM: " + std::to_wstring(ctx.ramUsedMB) + L" MB";
        Gdiplus::RectF ramRect(w - 140.0f, footerY, 126.0f, static_cast<float>(kFooterHeight));
        Gdiplus::StringFormat rightFormat;
        rightFormat.SetAlignment(Gdiplus::StringAlignmentFar);
        rightFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(ramStr.c_str(), -1, &smallFont, ramRect, &rightFormat, &statusTextBrush);
    }
}

} // namespace sd
