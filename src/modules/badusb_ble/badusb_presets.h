#pragma once

struct BadUsbPreset {
    const char *name;
    const char *script;
};

#define BADUSB_PRESET_COUNT 25

extern const BadUsbPreset BADUSB_PRESETS[BADUSB_PRESET_COUNT];
