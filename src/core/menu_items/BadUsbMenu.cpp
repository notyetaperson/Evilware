#include "BadUsbMenu.h"

#include "core/display.h"
#include "core/ui_style.h"
#include <math.h>
#include "core/sd_functions.h"
#include "core/settings.h"
#include "core/utils.h"
#include "evilware_paths.h"
#include "modules/badusb_ble/badusb_ios_pranks.h"
#include "modules/badusb_ble/badusb_presets.h"
#include "modules/badusb_ble/ducky_typer.h"
#include "modules/others/clicker.h"
#include "modules/others/u2f.h"
#include "modules/achievements/achievements_list.h"

#if defined(USB_as_HID) && !defined(LITE_VERSION)

static bool confirmUsbReady(const char *label) {
    tft.fillScreen(bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.drawCentreString("USB BadUSB", tftWidth / 2, 18, 2);
    tft.drawCentreString("Plug USB into the PC", tftWidth / 2, 46, 1);
    tft.drawCentreString(label, tftWidth / 2, 64, 1);
    tft.setTextColor(bruceConfig.secColor, bruceConfig.bgColor);
    tft.drawCentreString(String("Press ") + BTN_ALIAS + " to run", tftWidth / 2, tftHeight - 28, 1);
    tft.drawCentreString("Back to cancel", tftWidth / 2, tftHeight - 14, 1);

    while (true) {
        if (check(EscPress)) return false;
        if (check(SelPress)) return true;
        delay(50);
    }
}

static void runUsbPayload(const char *label, const char *script) {
    if (!confirmUsbReady(label)) return;
    achievementUnlock(ACH_BADUSB);

    ducky_startKb(hid_usb, false);
    if (returnToMenu) return;

    hid_usb->press(KEY_LEFT_ALT);
    hid_usb->releaseAll();
    delay(2000);

    key_input_content(label, script, hid_usb);

    printStatusBadUSBBLE("Finished");
    displayInfo("Payload sent.\nUnplug USB when done.", true);

    delete hid_usb;
    hid_usb = nullptr;
}

void BadUsbMenu::presetsMenu() {
    while (true) {
        returnToMenu = false;
        options.clear();
        for (int i = 0; i < BADUSB_PRESET_COUNT; i++) {
            int idx = i;
            options.push_back({BADUSB_PRESETS[idx].name, [=]() {
                                   runUsbPayload(BADUSB_PRESETS[idx].name, BADUSB_PRESETS[idx].script);
                               }});
        }
        options.push_back({"Back", []() {}});
        int picked = loopOptions(options, MENU_TYPE_SUBMENU, "Presets");
        if (picked < 0 || picked == (int)options.size() - 1) return;
    }
}

void BadUsbMenu::iosPranksMenu() {
    while (true) {
        returnToMenu = false;
        options.clear();
        for (int i = 0; i < BADUSB_IOS_PRANK_COUNT; i++) {
            int idx = i;
            options.push_back({BADUSB_IOS_PRANKS[idx].name, [=]() {
                                   runUsbPayload(BADUSB_IOS_PRANKS[idx].name, BADUSB_IOS_PRANKS[idx].script);
                               }});
        }
        options.push_back({"Back", []() {}});
        int picked = loopOptions(options, MENU_TYPE_SUBMENU, "iOS Pranks");
        if (picked < 0 || picked == (int)options.size() - 1) return;
    }
}

void BadUsbMenu::runSdScript() {
    if (!setupSdCard()) {
        displayError("SD card not found", true);
        return;
    }
    evilwareEnsureDir(SD, EVILWARE_DIR_BADUSB);
    String path = loopSD(SD, true, "txt|duck", EVILWARE_DIR_BADUSB);
    if (path.isEmpty()) return;

    if (!confirmUsbReady(path.substring(path.lastIndexOf('/') + 1).c_str())) return;

    ducky_startKb(hid_usb, false);
    if (returnToMenu) return;

    hid_usb->press(KEY_LEFT_ALT);
    hid_usb->releaseAll();
    delay(2000);

    if (!waitForButtonPress()) {
        delete hid_usb;
        hid_usb = nullptr;
        return;
    }

    key_input(SD, path, hid_usb);
    printStatusBadUSBBLE("Finished");
    displayInfo("Script finished.", true);

    delete hid_usb;
    hid_usb = nullptr;
}

void BadUsbMenu::optionsMenu() {
    options = {
        {"Presets",       [this]() { presetsMenu(); }              },
        {"iOS Pranks",    [this]() { iosPranksMenu(); }            },
        {"SD Script",     [this]() { runSdScript(); }              },
        {"Live Keyboard", [=]() { ducky_keyboard(hid_usb, false); }},
        {"USB Clicker",   [=]() { clicker_setup(); }                },
        {"USB U2F",       [=]() { u2f_setup(); }                   },
        {"HID Settings",  [=]() { setBadUSBBLEMenu(); }            },
    };
    addOptionToMainMenu();
    loopOptions(options, MENU_TYPE_SUBMENU, "BadUSB");
}

void BadUsbMenu::drawIcon(float scale) {
    clearIconArea();

    const int cx = iconCenterX;
    const int cy = iconCenterY;
    const int s = max(2, (int)(scale * 3));

    // Data stream arcs behind the plug
    for (int arc = 0; arc < 3; arc++) {
        const int r = (int)(scale * (18 + arc * 5));
        const uint16_t col = (arc == 0) ? UI_GLOW_COLOR : (arc == 1) ? bruceConfig.priColor : UI_PANEL_EDGE;
        for (int deg = 210; deg <= 330; deg += 8) {
            const float rad = deg * 0.017453292f;
            tft.drawPixel(cx + (int)(cosf(rad) * r), cy + (int)(sinf(rad) * r) + scale * 4, col);
        }
    }

    // USB plug body
    const int bodyW = scale * 30;
    const int bodyH = scale * 16;
    const int bx = cx - bodyW / 2;
    const int by = cy - bodyH / 2 + scale * 2;
    tft.fillRoundRect(bx, by, bodyW, bodyH, scale * 3, UI_PANEL_DEEP);
    tft.drawRoundRect(bx, by, bodyW, bodyH, scale * 3, bruceConfig.priColor);
    tft.drawRoundRect(bx + 1, by + 1, bodyW - 2, bodyH - 2, scale * 3, UI_GLOW_COLOR);

    // Connector tongue
    const int tongueW = scale * 12;
    const int tongueH = scale * 10;
    const int tx = cx - tongueW / 2;
    const int ty = by - tongueH + scale * 2;
    tft.fillRoundRect(tx, ty, tongueW, tongueH, scale * 2, bruceConfig.priColor);
    tft.fillRoundRect(tx + scale, ty + scale, tongueW - scale * 2, tongueH - scale, scale, UI_PANEL_EDGE);

    // Pins + power traces
    for (int i = 0; i < 4; i++) {
        const int px = tx + scale * 2 + i * scale * 3;
        const int ph = scale * (3 + (i & 1));
        tft.fillRect(px, ty + scale * 2, scale * 2, ph, (i == 1) ? bruceConfig.secColor : bruceConfig.bgColor);
    }
    tft.drawFastHLine(tx, ty + tongueH - scale, tongueW, bruceConfig.secColor);

    // Lightning bolt (payload strike)
    const int boltTop = cy - scale * 14;
    const int boltBot = cy + scale * 10;
    tft.fillTriangle(cx, boltTop, cx - scale * 5, cy - scale * 2, cx + scale * 2, cy - scale * 2, bruceConfig.secColor);
    tft.fillTriangle(cx, boltBot, cx - scale * 2, cy + scale * 2, cx + scale * 5, cy + scale * 2, bruceConfig.secColor);
    tft.drawLine(cx, boltTop, cx + scale, cy, UI_GLOW_COLOR);
    tft.drawLine(cx + scale, cy, cx - scale * 3, cy + scale * 4, UI_GLOW_COLOR);

    // Keyboard keys under plug
    const int keyY = by + bodyH + scale * 3;
    const int keyW = scale * 7;
    const int keyH = scale * 5;
    for (int k = 0; k < 3; k++) {
        const int kx = cx - keyW - scale * 2 + k * (keyW + scale * 2);
        tft.fillRoundRect(kx, keyY, keyW, keyH, scale, UI_PANEL_DEEP);
        tft.drawRoundRect(kx, keyY, keyW, keyH, scale, bruceConfig.priColor);
        tft.drawPixel(kx + keyW / 2, keyY + keyH / 2, UI_GLOW_COLOR);
    }

    // Corner brackets on the emblem
    const int frameW = bodyW + scale * 8;
    const int frameH = (keyY + keyH) - ty + scale * 4;
    drawCornerBrackets(cx - frameW / 2, ty - scale * 2, frameW, frameH, scale * 4, bruceConfig.secColor);
}

#else

void BadUsbMenu::presetsMenu() {}
void BadUsbMenu::iosPranksMenu() {}
void BadUsbMenu::runSdScript() {}

void BadUsbMenu::optionsMenu() {
    displayError("USB HID not supported\non this build", true);
}

void BadUsbMenu::drawIcon(float scale) {
    clearIconArea();
    tft.setTextColor(UI_MUTED_COLOR, bruceConfig.bgColor);
    tft.drawCentreString("N/A", iconCenterX, iconCenterY, 2);
}

#endif
