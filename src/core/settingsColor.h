#ifndef COLOR_STORAGE_H
#define COLOR_STORAGE_H

#include <globals.h>

struct UiTheme {
    const char *name;
    uint16_t priColor;
    uint16_t secColor;
    uint16_t bgColor;
};

// 10 built-in UI themes (RGB565)
static constexpr UiTheme UI_THEMES[] = {
    {"Evilware",      0x4DFF, 0xFB00, 0x0841}, // cyan + magenta on navy (default)
    {"Abyss",         0x2D9F, 0x780F, 0x0008}, // muted cyan on void black
    {"Blood Moon",    0xF800, 0xFA60, 0x2000}, // crimson alert
    {"Deep Reef",     0x07FF, 0x07E0, 0x0010}, // teal bioluminescence
    {"Terminal",      0x07E0, 0x3660, 0x0000}, // matrix green
    {"Violet Storm",  0x981F, 0xC618, 0x1808}, // purple lightning
    {"Solar Flare",   0xFD20, 0xFFE0, 0x2104}, // amber sunburst
    {"Arctic Ghost",  0xBDF7, 0xFFFF, 0x1082}, // pale ice on slate
    {"Toxic Waste",   0x5FE0, 0xFFE0, 0x0320}, // acid lime
    {"Phantom Pulse", 0xF81F, 0x901A, 0x0841}, // neon magenta pulse
};

static constexpr int UI_THEME_COUNT = sizeof(UI_THEMES) / sizeof(UI_THEMES[0]);

#endif // COLOR_STORAGE_H
