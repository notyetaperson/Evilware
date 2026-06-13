#ifndef __LED_CONTROL_H__
#define __LED_CONTROL_H__
#include <globals.h>

#ifdef HAS_RGB_LED
#include <Arduino.h>
#include <FastLED.h>

#define LED_EFFECT_SOLID 0
#define LED_COLOR_BREATHE 1
#define LED_EFFECT_COLOR_CYCLE 2
#define LED_EFFECT_COLOR_WHEEL 3
#define LED_EFFECT_CHASE 4
#define LED_EFFECT_CHASE_TAIL 5
#define LED_EFFECT_RAINBOW_CHASE 6
#define LED_EFFECT_RAINBOW_BREATHE 7
#define LED_EFFECT_DISCO 8
#define LED_EFFECT_FIRE 9
#define LED_EFFECT_STROBE 10
#define LED_EFFECT_POLICE 11
#define LED_EFFECT_HEARTBEAT 12
#define LED_EFFECT_GLITTER 13
#define LED_EFFECT_AURORA 14
#define LED_EFFECT_LIGHTNING 15
#define LED_EFFECT_LAVA 16
#define LED_EFFECT_SNAKE 17
#define LED_EFFECT_COMET 18

#include "led_effects_extended.h"

inline int ledEffectTotalCount() { return LED_EFFECT_MAX + 1; }

CRGB hsvToRgb(uint16_t h, uint8_t s, uint8_t v);
uint32_t alterOneColorChannel(uint32_t color, uint16_t newR, uint16_t newG, uint16_t newB);

void beginLed();
void blinkLed(int blinkTime = 50);

void setLedColor(CRGB color);
void setLedEffect(int effect);
void setLedColorConfig();
void setCustomColorMenu();
void setCustomColorSettingMenuR();
void setCustomColorSettingMenuG();
void setCustomColorSettingMenuB();
void setLedEffectConfig();
void setLedEffectSpeedConfig();
void setLedEffectDirectionConfig();
void ledSetup();
void ledEffects(bool enable);
void ledPreviewMode(bool enable);
void setLedBrightness(int value);
void setLedBrightnessConfig();

#ifdef HAS_RGB_LED
extern CRGB leds[LED_COUNT];
void beginLedEntrainment();
void endLedEntrainment();
void setEntrainmentLed(uint8_t r, uint8_t g, uint8_t b);
void clearEntrainmentLed();
#endif

#else
inline void blinkLed(int blinkTime = 50) {};
#endif

#endif
