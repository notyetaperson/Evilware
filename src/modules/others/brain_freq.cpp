#include "brain_freq.h"
#include "brain_freq_data.h"
#include "audio.h"
#include "core/display.h"
#include "core/led_control.h"
#include "core/mykeyboard.h"
#include "core/utils.h"
#include <globals.h>

static float carrierForPreset(const BrainFreqPreset &preset) {
    if (preset.carrierHz > 0.0f) return preset.carrierHz;
    if (preset.hz >= 30.0f) return 440.0f;
    if (preset.hz < 4.0f) return 320.0f;
    if (preset.hz < 10.0f) return 360.0f;
    if (preset.hz < 20.0f) return 400.0f;
    return 300.0f;
}

static void playPreset(const BrainFreqPreset &preset) {
    const float carrier = carrierForPreset(preset);

    drawMainBorderWithTitle(preset.label);
    tft.setTextSize(FP);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setCursor(10, 38);
    tft.printf("Pulse: %.2f Hz", preset.hz);
    if (preset.carrierHz > 0.0f) {
        tft.setCursor(10, 52);
        tft.printf("Tone: %.0f Hz", preset.carrierHz);
        tft.setCursor(10, 66);
    } else {
        tft.setCursor(10, 52);
    }
    tft.setTextColor(TFT_ORANGE, bruceConfig.bgColor);
    tft.println(preset.note);
    tft.setCursor(10, preset.carrierHz > 0.0f ? 86 : 72);
    tft.setTextColor(TFT_YELLOW, bruceConfig.bgColor);
    tft.println("Loud isochronic + beat-tone bypass");
    tft.setCursor(10, preset.carrierHz > 0.0f ? 100 : 86);
    tft.println("(speaker cannot play <20 Hz directly)");
    tft.setCursor(10, preset.carrierHz > 0.0f ? 114 : 100);
    tft.println("+ RGB LED sync.");
    tft.setCursor(10, preset.carrierHz > 0.0f ? 132 : 118);
    tft.setTextColor(TFT_DARKGREY, bruceConfig.bgColor);
    tft.println("Any button to stop.");
    delay(900);

#if defined(HAS_NS4168_SPKR)
    if (bruceConfig.soundEnabled) {
        playBrainEntrainment(preset.hz, carrier, true);
        return;
    }
#endif

#ifdef HAS_RGB_LED
    beginLedEntrainment();
#endif

    unsigned long start = millis();
    unsigned long lastUi = 0;
    bool firstUi = true;
    while (true) {
#if defined(HAS_NS4168_SPKR)
        if (brainEntrainmentStopRequested()) break;
#else
        if (AnyKeyPress || EscPress || SelPress || PrevPress || NextPress || UpPress || DownPress) {
            if (AnyKeyPress) check(AnyKeyPress);
            if (EscPress) check(EscPress);
            if (SelPress) check(SelPress);
            if (PrevPress) check(PrevPress);
            if (NextPress) check(NextPress);
            if (UpPress) check(UpPress);
            if (DownPress) check(DownPress);
            break;
        }
#endif

        unsigned long now = millis();
        float t = (now - start) / 1000.0f;
        float phase = fmodf(preset.hz * t, 1.0f);
        uint8_t ledB = phase < 0.5f ? 200 : 15;
#ifdef HAS_RGB_LED
        setEntrainmentLed(ledB / 4, ledB / 3, ledB);
#endif

        if (now - lastUi > 500) {
            lastUi = now;
            drawMainBorderWithTitle(preset.label, firstUi);
            firstUi = false;
            tft.setTextSize(FP);
            tft.setCursor(10, 40);
            tft.printf("%.2f Hz  (LED only)", preset.hz);
            tft.setCursor(10, 55);
            tft.setTextColor(TFT_ORANGE, bruceConfig.bgColor);
            tft.println(preset.note);
            tft.setCursor(10, tftHeight - 28);
            tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
            tft.println("Any button to stop");
        }
        delay(20);
    }
#ifdef HAS_RGB_LED
    endLedEntrainment();
#endif
}

static void categoryMenu(BrainFreqCategory cat) {
    const BrainFreqCatalog &catalog = kCatalog[cat];

    options = {};
    options.reserve(catalog.count + 1);
    for (uint16_t i = 0; i < catalog.count; i++) {
        const BrainFreqPreset preset = catalog.presets[i];
        String label = String(preset.label) + " [" + String(preset.hz, 2) + "Hz" +
                       (preset.carrierHz > 0.0f ? "/" + String((int)preset.carrierHz) : "") + "]";
        options.push_back({label, [preset]() { playPreset(preset); }});
    }
    options.push_back({"Back", []() { brain_freq_menu(); }});

    String title = String(kCategoryNames[cat]) + " (";
    title += catalog.count;
    title += ")";
    loopOptions(options, MENU_TYPE_SUBMENU, title.c_str());
}

void brain_freq_menu() {
    String title = "Brain Freq (" + String(brainFreqTotalPresets()) + ")";
    options = {
        {"Symptoms",      [&]() { categoryMenu(CAT_SYMPTOMS); }    },
        {"Emotions",      [&]() { categoryMenu(CAT_EMOTIONS); }    },
        {"Sensory",       [&]() { categoryMenu(CAT_SENSORY); }     },
        {"Mind",          [&]() { categoryMenu(CAT_MIND); }        },
        {"More Symptoms", [&]() { categoryMenu(CAT_EXT_SYMPTOMS); }},
        {"More Emotions", [&]() { categoryMenu(CAT_EXT_EMOTIONS); }},
        {"Solfeggio",     [&]() { categoryMenu(CAT_SOLFEGGIO); }   },
        {"Rife",          [&]() { categoryMenu(CAT_RIFE); }        },
        {"Chakras",       [&]() { categoryMenu(CAT_CHAKRA); }      },
        {"EEG Waves",     [&]() { categoryMenu(CAT_EEG); }         },
        {"Body",          [&]() { categoryMenu(CAT_BODY); }        },
        {"Trance",        [&]() { categoryMenu(CAT_TRANCE); }      },
        {"Back",          []() {}                                  },
    };

    loopOptions(options, MENU_TYPE_SUBMENU, title.c_str());
}
