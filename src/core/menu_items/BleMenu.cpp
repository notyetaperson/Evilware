#include "BleMenu.h"
#include "core/display.h"
#include "core/mykeyboard.h"
#include "core/utils.h"
#include "modules/badusb_ble/ducky_typer.h"
#include "modules/ble/ble_common.h"
#include "modules/ble/marauder_ble.h"
#include "modules/ble/ble_ninebot.h"
#include "modules/ble/ble_spam.h"
#include "modules/achievements/achievements_list.h"
#include "modules/ble/marauder_sour_apple.h"
#if !defined(LITE_VERSION)
#include "modules/ble/BLE_Suite.h"
#include "modules/ble/apple_spam.h"
#include "modules/NRF24/nrf_jammer_api.h"
#include "modules/others/clicker.h"
#endif
#include <globals.h>

#if !defined(LITE_VERSION)
static void disconnectBle() {
    if (!BLEConnected) return;
#if defined(CONFIG_IDF_TARGET_ESP32C5)
    esp_bt_controller_deinit();
#else
    BLEDevice::deinit();
#endif
    BLEConnected = false;
    delete hid_ble;
    hid_ble = nullptr;
    if (_Ask_for_restart == 1) _Ask_for_restart = 2;
}
#endif

void BleMenu::spamArsenalMenu() {
    options = {
        {"Spam Flood Menu", [=]() { spamMenu(); }},
#if !defined(LITE_VERSION)
        {"Apple Popup Menu", [this]() { applePopupMenu(); }},
#endif
        {"Windows SwiftPair", lambdaHelper(aj_adv, 2)},
        {"Samsung Flood",     lambdaHelper(aj_adv, 3)},
        {"Android Flood",     lambdaHelper(aj_adv, 4)},
        {"Spam All Platforms", lambdaHelper(aj_adv, 5)},
        {"Custom Name Spam",  lambdaHelper(aj_adv, 6)},
        {"Sour Apple",        []() { startMarauderSourApple(); }},
        {"Apple Juice",       lambdaHelper(aj_adv, 8)},
        {"Back",              [this]() { optionsMenu(); }},
    };
    loopOptions(options, MENU_TYPE_SUBMENU, "Spam Arsenal");
}

void BleMenu::applePopupMenu() {
#if !defined(LITE_VERSION)
    options = {
        {"Spam All Apple", []() { startAppleSpamAll(); }},
    };
    for (int i = 0; i < getApplePayloadCount(); i++) {
        int idx = i;
        options.emplace_back(getApplePayloadName(i), [idx]() { startAppleSpam(idx); });
    }
    options.emplace_back("Back", [this]() { spamArsenalMenu(); });
    loopOptions(options, MENU_TYPE_SUBMENU, "Apple Popups");
#else
    displayError("Full build required");
#endif
}

void BleMenu::attackSuiteMenu() {
#if !defined(LITE_VERSION)
    options = {
        {"BLE Suite (Full)",  [=]() { BleSuiteMenu(); }},
        {"Vuln Quick Scan",   [=]() { executeAttackWithTargetScan(0); }},
        {"Deep Profiling",    [=]() { executeAttackWithTargetScan(1); }},
        {"FastPair Suite",    [=]() { executeAttackWithTargetScan(2); }},
        {"HFP Hands-Free",    [=]() { executeAttackWithTargetScan(3); }},
        {"Audio Suite",       [=]() { executeAttackWithTargetScan(4); }},
        {"HID Attack Suite",  [=]() { executeAttackWithTargetScan(5); }},
        {"Memory Corruption", [=]() { executeAttackWithTargetScan(6); }},
        {"DoS Attacks",       [=]() { executeAttackWithTargetScan(7); }},
        {"Payload Delivery",  [=]() { executeAttackWithTargetScan(8); }},
        {"Testing Tools",     [=]() { executeAttackWithTargetScan(9); }},
        {"Universal Chain",   [=]() { executeAttackWithTargetScan(10); }},
        {"Multi-Target",      [=]() { runMultiTargetAttack(); }},
        {"Back",              [this]() { optionsMenu(); }},
    };
    loopOptions(options, MENU_TYPE_SUBMENU, "Attack Suite");
#else
    displayError("Full build required");
#endif
}

void BleMenu::hidInjectMenu() {
    options = {
#if !defined(LITE_VERSION)
        {"BLE Payload",       [=]() { ducky_setup(hid_ble, true); }},
        {"BLE Keyboard",      [=]() { ducky_keyboard(hid_ble, true); }},
        {"Media Hijack",      [=]() { achievementUnlock(ACH_MEDIA_HIJACK); MediaCommands(hid_ble, true); }},
        {"Presenter Hijack",  [=]() { PresenterMode(hid_ble, true); }},
        {"BLE Clicker",       [=]() { bleClickerSetup(); }},
#endif
        {"Back",              [this]() { optionsMenu(); }},
    };
    loopOptions(options, MENU_TYPE_SUBMENU, "HID Inject");
}

void BleMenu::reconMenu() {
    options = {
#if !defined(LITE_VERSION)
        {"Marauder Scan",     [=]() { achievementUnlock(ACH_BLE_SCANNER); ble_scan(); }},
        {"Ghost Beacon",      [=]() {
            ibeacon("Evilware", "e4c159a0-8c82-11e6-bdf4-0800200c9a66", 0x004C);
        }},
        {"Evil Beacon",       [=]() {
            ibeacon("Evilware Ghost", "8ec76ea3-6668-48da-9866-75be8bc86f4d", 0x4C00);
        }},
        {"Phantom Beacon",    [=]() {
            ibeacon("Phantom", "deadbeef-cafe-babe-dead-beefcafebabe", 0x004C);
        }},
#endif
        {"Back",              [this]() { optionsMenu(); }},
    };
    loopOptions(options, MENU_TYPE_SUBMENU, "BLE Recon");
}

void BleMenu::optionsMenu() {
    options.clear();
#if !defined(LITE_VERSION)
    if (BLEConnected) { options.push_back({"Disconnect", disconnectBle}); }
#endif

    options.push_back({"Spam Arsenal", [this]() { spamArsenalMenu(); }});
#if !defined(LITE_VERSION)
    options.push_back({"Bad Spam",     [=]() { startBadSpam(); }});
    options.push_back({"Attack Suite", [this]() { attackSuiteMenu(); }});
    options.push_back({"HID Inject",   [this]() { hidInjectMenu(); }});
    options.push_back({"BLE Recon",    [this]() { reconMenu(); }});
    options.push_back({"NRF24 BLE Jam", [=]() { nrfBleJamMenu(); }});
    options.push_back({"Ninebot Hijack", [=]() { BLENinebot(); }});
    options.push_back({"Config",         [this]() { configMenu(); }});
#endif

    addOptionToMainMenu();
    loopOptions(options, MENU_TYPE_SUBMENU, "Bluetooth LE", 0, false);
}

void BleMenu::configMenu() {
    options = {
        {"Set BLE Name", [this]() { setBleNameMenu(); }},
        {"Back",         [this]() { optionsMenu(); }},
    };
    loopOptions(options, MENU_TYPE_SUBMENU, "BLE Config");
}

void BleMenu::setBleNameMenu() {
    String name = keyboard("BLE device name", 32, "Evilware");
    if (name.length() > 0) { bruceConfigPins.setBleName(name); }
}

void BleMenu::drawIcon(float scale) {
    clearIconArea();

    int lineWidth = scale * 5;
    int iconW = scale * 36;
    int iconH = scale * 60;
    int radius = scale * 5;
    int deltaRadius = scale * 10;

    if (iconW % 2 != 0) iconW++;
    if (iconH % 4 != 0) iconH += 4 - (iconH % 4);

    tft.drawWideLine(
        iconCenterX,
        iconCenterY + iconH / 4,
        iconCenterX - iconW,
        iconCenterY - iconH / 4,
        lineWidth,
        bruceConfig.priColor,
        bruceConfig.priColor
    );
    tft.drawWideLine(
        iconCenterX,
        iconCenterY - iconH / 4,
        iconCenterX - iconW,
        iconCenterY + iconH / 4,
        lineWidth,
        bruceConfig.priColor,
        bruceConfig.priColor
    );
    tft.drawWideLine(
        iconCenterX,
        iconCenterY + iconH / 4,
        iconCenterX - iconW / 2,
        iconCenterY + iconH / 2,
        lineWidth,
        bruceConfig.priColor,
        bruceConfig.priColor
    );
    tft.drawWideLine(
        iconCenterX,
        iconCenterY - iconH / 4,
        iconCenterX - iconW / 2,
        iconCenterY - iconH / 2,
        lineWidth,
        bruceConfig.priColor,
        bruceConfig.priColor
    );

    tft.drawWideLine(
        iconCenterX - iconW / 2,
        iconCenterY - iconH / 2,
        iconCenterX - iconW / 2,
        iconCenterY + iconH / 2,
        lineWidth,
        bruceConfig.priColor,
        bruceConfig.priColor
    );

    tft.drawArc(
        iconCenterX,
        iconCenterY,
        2.5 * radius,
        2 * radius,
        210,
        330,
        bruceConfig.priColor,
        bruceConfig.bgColor
    );
    tft.drawArc(
        iconCenterX,
        iconCenterY,
        2.5 * radius + deltaRadius,
        2 * radius + deltaRadius,
        210,
        330,
        bruceConfig.priColor,
        bruceConfig.bgColor
    );
    tft.drawArc(
        iconCenterX,
        iconCenterY,
        2.5 * radius + 2 * deltaRadius,
        2 * radius + 2 * deltaRadius,
        210,
        330,
        bruceConfig.priColor,
        bruceConfig.bgColor
    );
}
