#include "FlipperOsMenu.h"

#include "core/display.h"
#include "core/utils.h"
#include "modules/flipper/flipper_menu.h"
#include "modules/achievements/achievements_list.h"

void FlipperOsMenu::optionsMenu() {
    options = {
        {"Reboot to Flipper", []() { achievementUnlock(ACH_FLIPPER_ZERO); flipperRebootToFlipper(); }},
        {"Status",            []() { flipperShowStatus(); }      },
        {"Browse /ext",       []() { achievementUnlock(ACH_FLIPPER_BROWSE); flipperBrowseExtSd(); }},
        {"Setup Guide",       []() { flipperShowSetupHelp(); }  },
    };
    addOptionToMainMenu();
    loopOptions(options, MENU_TYPE_SUBMENU, "Flipper Zero");
}

void FlipperOsMenu::drawIcon(float scale) {
    clearIconArea();

    int r = scale * 8;
    int w = 6 * r;
    int h = 4 * r;
    int x = iconCenterX - w / 2;
    int y = iconCenterY - h / 2;

    tft.fillRoundRect(x, y, w, h, r, bruceConfig.priColor);
    tft.fillRoundRect(x + r / 2, y + r / 2, w - r, h - 2 * r, r / 2, bruceConfig.bgColor);
    tft.fillCircle(x + w - r, y + h - r, r / 3, bruceConfig.priColor);
}
