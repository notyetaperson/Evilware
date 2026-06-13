#pragma once

#include <Arduino.h>
#include <FastLED.h>

#define LED_EFFECT_EXTENDED_FIRST 19
#define LED_EFFECT_MAX 78

struct LedEffectRenderCtx {
    CRGB baseColor;
    int ledEffectSpeed;
    int ledEffectDirection;
    int *frame;
    int *currentLED;
    short *offset;
    bool *policeSwap;
};

void applyExtendedLedEffect(int effect, CRGB *leds, int ledCount, LedEffectRenderCtx &ctx);
const char *extendedLedEffectName(int effect);
int extendedLedEffectCount();
