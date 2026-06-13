#include "ui_style.h"
#include "display.h"
#include <evilware_brand.h>
#include <math.h>

uint16_t uiBlend(uint16_t fg, uint16_t bg, uint8_t alpha) {
    if (alpha >= 255) return fg;
    if (alpha == 0) return bg;
    const uint8_t fr = (fg >> 11) & 0x1F;
    const uint8_t fg_g = (fg >> 5) & 0x3F;
    const uint8_t fb = fg & 0x1F;
    const uint8_t br = (bg >> 11) & 0x1F;
    const uint8_t bg_g = (bg >> 5) & 0x3F;
    const uint8_t bb = bg & 0x1F;
    const uint8_t r = (fr * alpha + br * (255 - alpha)) / 255;
    const uint8_t g = (fg_g * alpha + bg_g * (255 - alpha)) / 255;
    const uint8_t b = (fb * alpha + bb * (255 - alpha)) / 255;
    return (r << 11) | (g << 5) | b;
}

void drawCornerBrackets(int x, int y, int w, int h, int arm, uint16_t color) {
    tft.drawLine(x, y, x + arm, y, color);
    tft.drawLine(x, y, x, y + arm, color);
    tft.drawLine(x + w - 1, y, x + w - 1 - arm, y, color);
    tft.drawLine(x + w - 1, y, x + w - 1, y + arm, color);
    tft.drawLine(x, y + h - 1, x + arm, y + h - 1, color);
    tft.drawLine(x, y + h - 1, x, y + h - 1 - arm, color);
    tft.drawLine(x + w - 1, y + h - 1, x + w - 1 - arm, y + h - 1, color);
    tft.drawLine(x + w - 1, y + h - 1, x + w - 1, y + h - 1 - arm, color);
}

void drawShardFrame(int x, int y, int w, int h, uint16_t color) {
    const int cut = min(w, h) / 8;
    tft.drawLine(x + cut, y, x + w - cut, y, color);
    tft.drawLine(x + w, y + cut, x + w, y + h - cut, color);
    tft.drawLine(x + w - cut, y + h, x + cut, y + h, color);
    tft.drawLine(x, y + h - cut, x, y + cut, color);
    tft.drawLine(x, y + cut, x + cut, y, color);
    tft.drawLine(x + w - cut, y, x + w, y + cut, color);
    tft.drawLine(x + w, y + h - cut, x + w - cut, y + h, color);
    tft.drawLine(x + cut, y + h, x, y + h - cut, color);
}

void drawEvilwareDialogPanel(int x, int y, int w, int h, uint16_t accent) {
    tft.fillRect(x, y, w, h, UI_PANEL_DEEP);
    drawShardFrame(x, y, w, h, accent);
    tft.drawFastHLine(x + 2, y + 2, w - 4, uiBlend(accent, UI_PANEL_DEEP, 120));
    tft.fillRect(x + 3, y + 3, 4, h - 6, accent);
}

void drawEvilwareStatusChrome(unsigned long phaseMs) {
    const int topH = UI_STATUS_H;
    const int pad = 4;

    tft.fillRect(0, 0, tftWidth, topH + 2, UI_VOID_BLACK);
    tft.fillRect(pad, pad, tftWidth - pad * 2, topH - pad, UI_PANEL_DEEP);

    const int pulse = (int)(sinf(phaseMs * 0.004f) * 2.0f);
    tft.drawFastHLine(pad, topH + 1 + pulse, tftWidth - pad * 2, bruceConfig.priColor);
    tft.drawFastHLine(pad, topH + 2 + pulse, tftWidth - pad * 2, uiBlend(bruceConfig.secColor, UI_VOID_BLACK, 160));

    tft.fillRect(pad, pad + 2, 3, topH - pad - 4, bruceConfig.secColor);
    tft.fillRect(tftWidth - pad - 3, pad + 2, 3, topH - pad - 4, bruceConfig.priColor);

    const int notch = (phaseMs / 16) % (tftWidth - 40);
    tft.drawFastHLine(pad + 8 + notch, pad + topH / 2, 12, UI_GLOW_COLOR);

    drawShardFrame(pad, pad, tftWidth - pad * 2, topH - pad, UI_PANEL_EDGE);
}

void drawEvilwareMainBackdrop(unsigned long phaseMs, int cx, int cy) {
    const int top = UI_STATUS_H + 6;
    const int contentH = tftHeight - top;

    tft.fillRect(0, top, tftWidth, contentH, bruceConfig.bgColor);

    for (int y = top; y < tftHeight; y += 3) {
        const uint16_t band = uiBlend(UI_PANEL_DEEP, bruceConfig.bgColor, 28 + ((y / 3) & 1) * 12);
        tft.drawFastHLine(0, y, tftWidth, band);
    }

    const float t = phaseMs * 0.0008f;
    for (int i = 0; i < 5; i++) {
        const int r = (int)(min((int)tftWidth, contentH) * (0.15f + i * 0.12f) + sinf(t + i) * 3.0f);
        if (r < 10) continue;
        uint16_t col = uiBlend(UI_PANEL_EDGE, bruceConfig.bgColor, 50 + i * 15);
        if (i == 2) col = uiBlend(bruceConfig.priColor, bruceConfig.bgColor, 40);
        for (int deg = 0; deg < 360; deg += 18) {
            const float rad = deg * 0.017453292f;
            const int px = cx + (int)(cosf(rad) * r);
            const int py = cy + (int)(sinf(rad) * r);
            if (py >= top && py < tftHeight - 2) tft.drawPixel(px, py, col);
        }
    }

  // Corner shards
    drawShardFrame(6, top + 2, tftWidth - 12, contentH - 4, uiBlend(bruceConfig.secColor, bruceConfig.bgColor, 100));
    drawShardFrame(10, top + 6, tftWidth - 20, contentH - 12, uiBlend(bruceConfig.priColor, bruceConfig.bgColor, 70));
}

void drawEvilwareMainScanline(unsigned long phaseMs) {
    const int top = UI_STATUS_H + 6;
    const int y = top + (int)((phaseMs / 18) % max(1, (int)tftHeight - top - 4));
    tft.drawFastHLine(10, y, tftWidth - 20, uiBlend(UI_GLOW_COLOR, bruceConfig.bgColor, 90));
}

void drawEvilwareIconFrame(int cx, int cy, int radius, float scale, unsigned long phaseMs) {
    const float spin = phaseMs * 0.0015f;
    const int r = radius;
    const int outer = r + max(4, (int)(6 * scale));

    for (int i = 0; i < 8; i++) {
        const float a = spin + i * 0.785398f;
        const int x1 = cx + (int)(cosf(a) * outer);
        const int y1 = cy + (int)(sinf(a) * outer);
        const int x2 = cx + (int)(cosf(a) * (outer - max(5, (int)(7 * scale))));
        const int y2 = cy + (int)(sinf(a) * (outer - max(5, (int)(7 * scale))));
        tft.drawLine(x1, y1, x2, y2, (i & 1) ? bruceConfig.secColor : UI_GLOW_COLOR);
    }

    tft.drawCircle(cx, cy, r, bruceConfig.priColor);
    tft.drawCircle(cx, cy, r - 1, uiBlend(UI_GLOW_COLOR, bruceConfig.bgColor, 180));
    tft.drawCircle(cx, cy, r - max(3, (int)(4 * scale)), UI_PANEL_EDGE);

    const int plate = r - max(6, (int)(8 * scale));
    for (int i = 0; i < 6; i++) {
        const float a = spin * 0.5f + i * 1.047198f;
        const int x = cx + (int)(cosf(a) * plate);
        const int y = cy + (int)(sinf(a) * plate);
        tft.fillCircle(x, y, 2, (i % 3 == 0) ? bruceConfig.secColor : UI_PANEL_EDGE);
    }

    drawShardFrame(cx - r, cy - r, r * 2, r * 2, uiBlend(bruceConfig.secColor, bruceConfig.bgColor, 140));
}

void drawEvilwareCarouselArrow(int x, int y, bool right, float scale, unsigned long phaseMs) {
    const int h = max(28, (int)(22 * scale));
    const int w = max(14, (int)(10 * scale));
    const int bx = right ? x - w : x;
    const int by = y - h / 2;
    const int pulse = (int)(sinf(phaseMs * 0.006f + (right ? 1.0f : 0.0f)) * 2.0f);

    tft.fillTriangle(
        right ? bx + w + pulse : bx - pulse,
        by,
        right ? bx - pulse : bx + w + pulse,
        by + h / 2,
        right ? bx + w + pulse : bx - pulse,
        by + h,
        uiBlend(bruceConfig.priColor, bruceConfig.bgColor, 200)
    );
    tft.drawLine(
        right ? bx + w + pulse : bx - pulse,
        by,
        right ? bx - pulse : bx + w + pulse,
        by + h / 2,
        UI_GLOW_COLOR
    );
}

void drawEvilwareMenuPanel(int x, int y, int w, int h) {
    tft.fillRect(x, y, w, h, UI_PANEL_DEEP);
    drawShardFrame(x, y, w, h, bruceConfig.priColor);
    tft.fillRect(x + 2, y + 2, 3, h - 4, bruceConfig.secColor);
    tft.drawFastHLine(x + 6, y + 1, w - 8, uiBlend(UI_GLOW_COLOR, UI_PANEL_DEEP, 80));
}

void drawEvilwareSelectionBar(int y, int h) {
    const int x = (int)(tftWidth * 0.06f);
    const int w = (int)(tftWidth * 0.88f);
    tft.fillRect(x, y, w, h, uiBlend(bruceConfig.priColor, UI_PANEL_DEEP, 48));
    drawShardFrame(x, y, w, h, bruceConfig.priColor);
    tft.fillRect(x, y, 4, h, bruceConfig.secColor);
    tft.drawFastVLine(x + w - 2, y + 1, h - 2, UI_GLOW_COLOR);
}

void drawEvilwareListRow(int y, int h, bool selected, int index) {
    const int x = (int)(tftWidth * 0.06f);
    const int w = (int)(tftWidth * 0.88f);
    if (selected) {
        drawEvilwareSelectionBar(y, h);
    } else {
        tft.drawFastHLine(x + 8, y + h - 1, w - 16, UI_PANEL_EDGE);
    }
    if (index >= 0) {
        tft.setTextSize(FP);
        tft.setTextColor(selected ? bruceConfig.secColor : UI_MUTED_COLOR, selected ? UI_PANEL_EDGE : bruceConfig.bgColor);
        char num[4];
        snprintf(num, sizeof(num), "%02d", (index % 99) + 1);
        tft.drawString(num, x + 8, y + 2, 1);
    }
}

void drawEvilwareTitleBar(const String &text, int y, unsigned long phaseMs) {
  (void)phaseMs;
    const int pad = BORDER_PAD_X;
    const int w = tftWidth - pad * 2;
    const int barH = UI_TITLE_CHIP_H;

    tft.fillRect(pad, y, w, barH, UI_PANEL_DEEP);
    drawShardFrame(pad, y, w, barH, bruceConfig.secColor);
    tft.fillRect(pad + 2, y + 2, w - 4, 2, bruceConfig.priColor);

    tft.setTextColor(bruceConfig.priColor, UI_PANEL_DEEP);
    tft.setTextSize(FM);
    const int nchars = w / (LW * FM);
    tft.drawCentreString(text.substring(0, nchars), tftWidth / 2, y + 4, 1);
}

static void drawHexRing(int cx, int cy, int r, uint16_t color, int stepDeg = 60) {
    int px = 0, py = 0;
    for (int deg = 0; deg <= 360; deg += stepDeg) {
        const float rad = (deg - 90) * 0.017453292f;
        const int x = cx + (int)(cosf(rad) * r);
        const int y = cy + (int)(sinf(rad) * r);
        if (deg > 0) tft.drawLine(px, py, x, y, color);
        px = x;
        py = y;
    }
}

static void drawSharkFin(int cx, int baseY, int size, uint16_t color) {
    tft.fillTriangle(cx, baseY - size, cx - size, baseY, cx + size, baseY, color);
    tft.drawLine(cx - size, baseY, cx + size, baseY, bruceConfig.secColor);
    tft.drawLine(cx, baseY - size, cx, baseY - size / 2, UI_GLOW_COLOR);
}

static void drawPredatorWave(int y, int phase, int width) {
    const int cx = tftWidth / 2;
    const int half = width / 2;
    for (int x = cx - half; x < cx + half; x++) {
        const int ripple = (int)(sinf((x + phase) * 0.14f) * 2.0f);
        tft.drawPixel(x, y + ripple, UI_PANEL_EDGE);
    }
    tft.drawFastHLine(cx - half, y, width, uiBlend(bruceConfig.secColor, bruceConfig.bgColor, 140));
}

void drawEvilwareLogoMark(int cx, int cy, int size, unsigned long phaseMs) {
    const float spin = phaseMs * 0.0012f;
    const int r = size;

    drawHexRing(cx, cy, r - 2, bruceConfig.priColor, 60);
    drawHexRing(cx, cy, r + 4, uiBlend(bruceConfig.secColor, bruceConfig.bgColor, 100), 60);

    for (int i = 0; i < 6; i++) {
        const float a = spin + i * 1.047198f;
        tft.drawLine(
            cx + (int)(cosf(a) * (r - 2)),
            cy + (int)(sinf(a) * (r - 2)),
            cx + (int)(cosf(a) * (r - 8)),
            cy + (int)(sinf(a) * (r - 8)),
            (i & 1) ? UI_GLOW_COLOR : bruceConfig.secColor
        );
    }

    const int finSize = max(10, r * 2 / 5);
    drawSharkFin(cx, cy + finSize / 3, finSize, bruceConfig.priColor);
    tft.fillCircle(cx - finSize / 3, cy - finSize / 5, 2, bruceConfig.secColor);
    tft.fillCircle(cx + finSize / 3, cy - finSize / 5, 2, bruceConfig.secColor);
    drawPredatorWave(cy + finSize / 2 + 2, (int)phaseMs / 8, r * 2);
}

static void drawGlitchTitle(const char *text, int cx, int y, unsigned long phaseMs) {
    const int glitch = (int)(phaseMs / 100) % 6;
    tft.setTextSize(FG);
    if (glitch == 1 || glitch == 4) {
        tft.setTextColor(bruceConfig.secColor, bruceConfig.bgColor);
        tft.drawCentreString(text, cx - 2, y, 1);
    }
    if (glitch == 2) {
        tft.setTextColor(UI_GLOW_COLOR, bruceConfig.bgColor);
        tft.drawCentreString(text, cx + 2, y + 1, 1);
    }
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.drawCentreString(text, cx, y, 1);
}

void drawEvilwareBootAnim(unsigned long elapsedMs) {
    tft.fillScreen(UI_VOID_BLACK);

    const int cx = tftWidth / 2;
    const int cy = tftHeight / 2 - 8;

    for (int i = 0; i < tftHeight; i += 2) {
        tft.drawFastHLine(0, i, tftWidth, uiBlend(UI_PANEL_DEEP, UI_VOID_BLACK, 20 + (i & 3) * 8));
    }

    const int scanY = (int)((elapsedMs / 10) % (tftHeight + 16));
    tft.drawFastHLine(0, scanY, tftWidth, uiBlend(UI_GLOW_COLOR, UI_VOID_BLACK, 70));

    if (elapsedMs > 150) {
        const int logoSize = min((int)tftWidth / 5, 36);
        const int rise = map(min(elapsedMs, 1100UL), 150, 1100, (int)tftHeight - 40, cy);
        drawEvilwareLogoMark(cx, rise, logoSize, elapsedMs);
    }

    if (elapsedMs > 900) {
        drawGlitchTitle(EVILWARE_NAME, cx, cy + 30, elapsedMs);
        tft.drawFastHLine(cx - 50, cy + 48, 100, bruceConfig.secColor);
    }

    if (elapsedMs > 1400) {
        tft.setTextSize(FP);
        tft.setTextColor(UI_ACCENT_WARM, UI_VOID_BLACK);
        tft.drawCentreString(EVILWARE_TAGLINE, cx, cy + 56, 1);
    }

    if (elapsedMs > 2000) {
        tft.setTextColor(UI_MUTED_COLOR, UI_VOID_BLACK);
        tft.drawCentreString(BRUCE_VERSION, cx, tftHeight - 28, 1);
        tft.setTextColor(UI_GLOW_COLOR, UI_VOID_BLACK);
        tft.drawCentreString("PRESS ANY KEY", cx, tftHeight - 14, 1);
    }

    drawShardFrame(8, 8, tftWidth - 16, tftHeight - 16, bruceConfig.priColor);
    drawShardFrame(14, 14, tftWidth - 28, tftHeight - 28, uiBlend(bruceConfig.secColor, UI_VOID_BLACK, 120));
}
