#!/usr/bin/env python3
"""Generate extended LED effect catalog and renderer."""

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT_H = ROOT / "src/core/led_effects_extended.h"
OUT_CPP = ROOT / "src/core/led_effects_extended.cpp"

FIRST = 19
NAMES = [
    "Ocean Wave", "Sunset Wave", "Forest Wave", "Arctic Wave", "Volcanic Wave",
    "Neon Pulse", "Candy Pulse", "Ice Pulse", "Ember Pulse", "Toxic Pulse",
    "Plasma", "Vortex", "Ripple", "Pulse Wave", "Sine Glow",
    "Twinkle", "Starfield", "Candle", "Campfire", "Volcano",
    "Rain", "Snow", "Fog", "Sunrise", "Sunset",
    "Matrix", "Cyberpunk", "Las Vegas", "Rave", "Carnival",
    "Siren", "Ambulance", "Hazard", "Construction", "Traffic",
    "Cylon", "Scanner", "Radar", "Sonar", "Ping Pong",
    "Bounce", "Wave Chase", "Color Wipe", "Theater", "Running",
    "Fade Cycle", "Crossfade", "Split", "Merge", "Alternating",
    "Checker", "Gradient", "Spectrum", "Prism", "Mood Ring",
    "Rainbow Breathe+", "Slow Fade", "Fast Blink", "Breath Fire", "Deep Ocean",
]

assert len(NAMES) >= 55, len(NAMES)
MAX_ID = FIRST + len(NAMES) - 1

# Each entry: (hue_base, hue_amp, sat, style)
# style drives the renderer branch
STYLES = []
for i, name in enumerate(NAMES):
    style = i % 11
    hue = (i * 23 + 40) % 360
    STYLES.append((hue, 50 + (i % 5) * 20, 200 + (i % 3) * 20, style, name))

h_content = f"""#pragma once

#include <Arduino.h>
#include <FastLED.h>

#define LED_EFFECT_EXTENDED_FIRST {FIRST}
#define LED_EFFECT_MAX {MAX_ID}

struct LedEffectRenderCtx {{
    CRGB baseColor;
    int ledEffectSpeed;
    int ledEffectDirection;
    int *frame;
    int *currentLED;
    short *offset;
    bool *policeSwap;
}};

void applyExtendedLedEffect(int effect, CRGB *leds, int ledCount, LedEffectRenderCtx &ctx);
const char *extendedLedEffectName(int effect);
int extendedLedEffectCount();
"""

cpp_head = f"""#include "led_effects_extended.h"
#include <math.h>

static const char *kExtendedNames[] = {{
"""

for n in NAMES:
    cpp_head += f'    "{n}",\n'
cpp_head += "};\n\n"

cpp_body = """
static float effSpeed(int s) { return 0.08f + s * 0.04f; }
static float effTime() { return millis() / 1000.0f; }
static uint8_t cycleFrames(int s) { uint8_t c = 11 - s; return c > 0 ? c : 1; }

static CRGB hsvLed(short h, uint8_t s, uint8_t v) {
    uint8_t f = (h % 60) * 255 / 60;
    uint8_t p = (255 - s) * (uint16_t)v / 255;
    uint8_t q = (255 - f * (uint16_t)s / 255) * (uint16_t)v / 255;
    uint8_t t = (255 - (255 - f) * (uint16_t)s / 255) * (uint16_t)v / 255;
    uint8_t r = 0, g = 0, b = 0;
    switch ((h / 60) % 6) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
    }
    return CRGB(r, g, b);
}

const char *extendedLedEffectName(int effect) {
    int idx = effect - LED_EFFECT_EXTENDED_FIRST;
    if (idx < 0 || idx >= (int)(sizeof(kExtendedNames) / sizeof(kExtendedNames[0]))) return "Unknown";
    return kExtendedNames[idx];
}

int extendedLedEffectCount() { return sizeof(kExtendedNames) / sizeof(kExtendedNames[0]); }

void applyExtendedLedEffect(int effect, CRGB *leds, int ledCount, LedEffectRenderCtx &ctx) {
    int idx = effect - LED_EFFECT_EXTENDED_FIRST;
    if (idx < 0 || idx >= extendedLedEffectCount()) {
        fill_solid(leds, ledCount, CRGB::Black);
        return;
    }

    float time = effTime();
    float speed = effSpeed(ctx.ledEffectSpeed);
    int dir = ctx.ledEffectDirection;
    CRGB base = ctx.baseColor;
    int &frame = *ctx.frame;
    int &currentLED = *ctx.currentLED;
    short &offset = *ctx.offset;

    int hueBase = (idx * 23 + 40) % 360;
    int style = idx % 11;

    switch (style) {
    case 0: { // sin wave per LED
        for (int i = 0; i < ledCount; i++) {
            float w = sinf(time * speed + i * 0.55f * dir);
            short h = (short)((hueBase + w * 55.0f + 360) % 360);
            uint8_t v = (uint8_t)(90 + w * 80.0f);
            leds[i] = hsvLed(h, 220, v);
        }
        break;
    }
    case 1: { // global pulse
        float p = (sinf(time * speed * PI) + 1.0f) * 0.5f;
        CRGB c = hsvLed((hueBase + (short)(offset)) % 360, 255, (uint8_t)(40 + p * 215));
        fill_solid(leds, ledCount, c);
        offset = (offset + (short)(speed * 40.0f)) % 360;
        break;
    }
    case 2: { // sparkle
        if (frame % cycleFrames(ctx.ledEffectSpeed) == 0) {
            fadeToBlackBy(leds, ledCount, 55 + (idx % 4) * 10);
            int sparks = 1 + random(0, max(2, ledCount / 2));
            for (int s = 0; s < sparks; s++) {
                leds[random(0, ledCount)] += hsvLed(random(0, 360), 255, 255);
            }
        }
        frame++;
        break;
    }
    case 3: { // heat / fire tint
        if (frame % cycleFrames(ctx.ledEffectSpeed) == 0) {
            for (int i = 0; i < ledCount; i++) {
                uint8_t heat = random(130, 255);
                if ((idx % 3) == 0) leds[i] = CRGB(heat, random(0, heat / 4), 0);
                else if ((idx % 3) == 1) leds[i] = CRGB(random(0, 40), random(heat / 2, heat), heat);
                else leds[i] = CRGB(heat, heat, random(heat / 2, heat));
            }
        }
        frame++;
        break;
    }
    case 4: { // dual color alternate
        bool swap = ((int)(time * speed * 6.0f) & 1) != 0;
        CRGB a = hsvLed(hueBase, 255, 255);
        CRGB b = hsvLed((hueBase + 120) % 360, 255, 255);
        for (int i = 0; i < ledCount; i++) leds[i] = ((i & 1) ^ swap) ? a : b;
        break;
    }
    case 5: { // chase dot
        if (frame % cycleFrames(ctx.ledEffectSpeed) == 0) {
            currentLED = (currentLED + dir + ledCount) % ledCount;
        }
        frame++;
        fill_solid(leds, ledCount, CRGB::Black);
        leds[currentLED] = hsvLed((hueBase + offset) % 360, 255, 255);
        offset = (offset + 8) % 360;
        break;
    }
    case 6: { // theater marquee
        if (frame % cycleFrames(ctx.ledEffectSpeed) == 0) {
            currentLED = (currentLED + dir + ledCount) % ledCount;
        }
        frame++;
        fill_solid(leds, ledCount, CRGB::Black);
        for (int i = 0; i < ledCount; i++) {
            if ((i + currentLED) % 3 == 0) {
                leds[i] = hsvLed((hueBase + i * 15) % 360, 255, 200);
            }
        }
        break;
    }
    case 7: { // wipe
        int pos = (int)(fmodf(time * speed * ledCount * 0.5f, ledCount));
        fill_solid(leds, ledCount, CRGB::Black);
        for (int i = 0; i <= pos && i < ledCount; i++) {
            leds[(i * dir + ledCount) % ledCount] = hsvLed((hueBase + i * 8) % 360, 255, 255);
        }
        break;
    }
    case 8: { // strobe tint
        bool on = ((int)(time * speed * (8.0f + (idx % 5))) & 1) == 0;
        leds[0] = on ? hsvLed(hueBase, 255, 255) : CRGB::Black;
        for (int i = 1; i < ledCount; i++) leds[i] = leds[0];
        break;
    }
    case 9: { // gradient scroll
        for (int i = 0; i < ledCount; i++) {
            short h = (short)((hueBase + offset + i * (360 / max(1, ledCount)) * dir + 360) % 360);
            leds[i] = hsvLed(h, 255, 220);
        }
        offset = (offset + (short)(speed * 30.0f * dir)) % 360;
        break;
    }
    default: { // breathe base color + hue shift
        float p = (sinf(time * speed * PI * 0.8f) + 1.0f) * 0.5f;
        short h = (short)((hueBase + offset) % 360);
        CRGB c = hsvLed(h, 200, (uint8_t)(60 + p * 195));
        for (int i = 0; i < ledCount; i++) {
            leds[i].r = (base.r * (1.0f - p) + c.r * p) / 2;
            leds[i].g = (base.g * (1.0f - p) + c.g * p) / 2;
            leds[i].b = (base.b * (1.0f - p) + c.b * p) / 2;
        }
        offset = (offset + 2) % 360;
        break;
    }
    }

    // Per-effect tint offset so adjacent menu items look distinct
    if (idx % 7 == 3) {
        for (int i = 0; i < ledCount; i++) leds[i].nscale8_video(220);
    } else if (idx % 7 == 5) {
        for (int i = 0; i < ledCount; i++) leds[i] = leds[i].fadeLightBy(30);
    }
}
"""

OUT_H.write_text(h_content, encoding="utf-8")
OUT_CPP.write_text(cpp_head + cpp_body, encoding="utf-8")
print(f"Generated {len(NAMES)} extended LED effects (IDs {FIRST}-{MAX_ID})")
