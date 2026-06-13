#ifndef __UI_STYLE_H__
#define __UI_STYLE_H__

#include <Arduino.h>
#include <globals.h>

// Void Predator palette (RGB565)
#define UI_VOID_BLACK   0x0000
#define UI_PANEL_COLOR  0x1084
#define UI_PANEL_DEEP   0x0842
#define UI_PANEL_EDGE   0x39E7
#define UI_MUTED_COLOR  0x5ACB
#define UI_ALERT_COLOR  0xF800
#define UI_GLOW_COLOR   0x07FF
#define UI_ACCENT_WARM  0xFD20

#define UI_STATUS_H     22
#define UI_TITLE_CHIP_H (LH * FM + 8)

uint16_t uiBlend(uint16_t fg, uint16_t bg, uint8_t alpha);

void drawCornerBrackets(int x, int y, int w, int h, int arm, uint16_t color);
void drawShardFrame(int x, int y, int w, int h, uint16_t color);
void drawEvilwareStatusChrome(unsigned long phaseMs = 0);
void drawEvilwareMainBackdrop(unsigned long phaseMs, int cx, int cy);
void drawEvilwareMainScanline(unsigned long phaseMs);
void drawEvilwareIconFrame(int cx, int cy, int radius, float scale, unsigned long phaseMs = 0);
void drawEvilwareCarouselArrow(int x, int y, bool right, float scale, unsigned long phaseMs = 0);
void drawEvilwareMenuPanel(int x, int y, int w, int h);
void drawEvilwareSelectionBar(int y, int h);
void drawEvilwareListRow(int y, int h, bool selected, int index);
void drawEvilwareBootAnim(unsigned long elapsedMs);
void drawEvilwareLogoMark(int cx, int cy, int size, unsigned long phaseMs = 0);
void drawEvilwareTitleBar(const String &text, int y, unsigned long phaseMs = 0);
void drawEvilwareDialogPanel(int x, int y, int w, int h, uint16_t accent);

#endif
