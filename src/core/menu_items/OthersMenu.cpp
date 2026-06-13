#include "OthersMenu.h"

#include "core/display.h"
#include "core/utils.h"
#include "modules/others/brain_freq.h"
#include "modules/bjs_interpreter/interpreter.h"
#include "modules/others/ibutton.h"
#include "modules/others/mic.h"
#include "modules/achievements/achievements_list.h"
#ifndef LITE_VERSION
#include "modules/playbooks/playbook_engine.h"
#endif
#include "modules/others/qrcode_menu.h"
#include "modules/others/yt_shorts.h"
// Removed: #include "modules/others/timer.h"

void OthersMenu::optionsMenu() {
    options = {
        {"Achievements",    achievementsMenu             },
#ifndef LITE_VERSION
        {"Operation Playbooks", playbooksMenu            },
#endif
        {"QRCodes",         []() { achievementUnlock(ACH_QRCODE); qrcode_menu(); }},
        {"Brain Frequencies", []() { achievementUnlock(ACH_BRAIN_WAVE); brain_freq_menu(); }},

#if !defined(LITE_VERSION) && defined(HAS_SCREEN)
        {"YT Shorts",      yt_shorts_menu               },
#endif

#if defined(MIC_SPM1423) || defined(MIC_INMP441)
        {"Microphone",   [this]() { achievementUnlock(ACH_MIC_DROP); micMenu(); }},
#endif

#ifndef LITE_VERSION
        {"iButton",      []() { achievementUnlock(ACH_IBUTTON); setup_ibutton(); }},
#endif

        // Timer removed - moved to another "Clock"
    };

    addOptionToMainMenu();
    loopOptions(options, MENU_TYPE_SUBMENU, "Others");
}

void OthersMenu::micMenu() {
    options = {
#if defined(MIC_SPM1423) || defined(MIC_INMP441)
        {"Spectrum", mic_test                   },
        {"Record",   mic_record_app             },
#endif
        {"Back",     [this]() { optionsMenu(); }},
    };

    loopOptions(options, MENU_TYPE_SUBMENU, "Microphone");
}

void OthersMenu::drawIcon(float scale) {
    clearIconArea();

    // Dynamic radius calculation based on scale for responsive rendering
    int radius = scale * 7;

    // Center circle
    tft.fillCircle(iconCenterX, iconCenterY, radius, bruceConfig.priColor);

    // Concentric arcs - dynamically scaled for different screen sizes
    tft.drawArc(
        iconCenterX, iconCenterY, 2.5 * radius, 2 * radius, 0, 340, bruceConfig.priColor, bruceConfig.bgColor
    );

    tft.drawArc(
        iconCenterX, iconCenterY, 3.5 * radius, 3 * radius, 20, 360, bruceConfig.priColor, bruceConfig.bgColor
    );

    tft.drawArc(
        iconCenterX, iconCenterY, 4.5 * radius, 4 * radius, 0, 200, bruceConfig.priColor, bruceConfig.bgColor
    );

    tft.drawArc(
        iconCenterX,
        iconCenterY,
        4.5 * radius,
        4 * radius,
        240,
        360,
        bruceConfig.priColor,
        bruceConfig.bgColor
    );
}
