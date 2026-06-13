#include "irdb_remotes.h"
#include "irdb_remotes_data.h"
#include "TV-B-Gone.h"
#include "core/display.h"
#include "core/mykeyboard.h"
#include "core/utils.h"
#include "ir_utils.h"
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <IRutils.h>
#include <globals.h>

template <typename Fn>
static void txRepeats(Fn sendOnce) {
    sendOnce();
    for (uint8_t i = 0; i < bruceConfigPins.irTxRepeats; i++) { sendOnce(); }
}

static bool sendNecFamily(int16_t device, int16_t subdevice, uint16_t function) {
    IRsend irsend(bruceConfigPins.irTx);
    irsend.begin();

    uint16_t address;
    if (subdevice >= 0) {
        address = (uint16_t)(((subdevice & 0xFF) << 8) | (device & 0xFF));
    } else {
        address = (uint16_t)(device & 0xFF);
    }

    uint32_t data = irsend.encodeNEC(address, function & 0xFF);
    txRepeats([&]() { irsend.sendNEC(data, 32); });
    digitalWrite(bruceConfigPins.irTx, LED_OFF);
    return true;
}

static bool sendSonyFamily(const char *protocol, int16_t device, uint16_t function) {
    IRsend irsend(bruceConfigPins.irTx);
    irsend.begin();

    uint16_t bits = 12;
    if (strstr(protocol, "15")) bits = 15;
    else if (strstr(protocol, "20")) bits = 20;

    uint32_t data = irsend.encodeSony(bits, function, device & 0x1FFF);
    txRepeats([&]() { irsend.sendSony(data, bits, 2); });
    digitalWrite(bruceConfigPins.irTx, LED_OFF);
    return true;
}

static bool sendRc5Family(int16_t device, uint16_t function) {
    IRsend irsend(bruceConfigPins.irTx, true);
    irsend.begin();

    uint16_t data = irsend.encodeRC5(device & 0x1F, function & 0x3F);
    txRepeats([&]() { irsend.sendRC5(data, 13); });
    digitalWrite(bruceConfigPins.irTx, LED_OFF);
    return true;
}

static bool sendPanasonicFamily(int16_t device, int16_t subdevice, uint16_t function) {
    IRsend irsend(bruceConfigPins.irTx);
    irsend.begin();

    uint16_t manufacturer = 0x4004;
    if (device > 0 && device != 128) { manufacturer = (uint16_t)device; }

    uint8_t dev = (subdevice >= 0) ? (uint8_t)(subdevice & 0xF) : 0;
    uint64_t data = irsend.encodePanasonic(manufacturer, dev, 0, function & 0xFF);
    txRepeats([&]() { irsend.sendPanasonic(manufacturer, (uint32_t)data, kPanasonicBits); });
    digitalWrite(bruceConfigPins.irTx, LED_OFF);
    return true;
}

static bool sendSharpFamily(int16_t device, uint16_t function) {
    IRsend irsend(bruceConfigPins.irTx);
    irsend.begin();

    uint32_t data = ((uint32_t)(function & 0xFF) << 8) | ((~function) & 0xFF);
    txRepeats([&]() { irsend.sendSharp(data, 15); });
    digitalWrite(bruceConfigPins.irTx, LED_OFF);
    return true;
}

static bool sendDecodedFamily(const char *protocol, int16_t device, int16_t subdevice, uint16_t function) {
    decode_type_t type = strToDecodeType(protocol);
    if (type == decode_type_t::UNKNOWN) {
        String guess = String(protocol);
        guess.toUpperCase();
        if (guess.indexOf("JVC") >= 0) type = decode_type_t::JVC;
        else if (guess.indexOf("PIONEER") >= 0) type = decode_type_t::PIONEER;
        else if (guess.indexOf("DENON") >= 0) type = decode_type_t::DENON;
    }
    if (type == decode_type_t::UNKNOWN) return false;

    IRsend irsend(bruceConfigPins.irTx);
    irsend.begin();

    uint64_t data = 0;
    uint16_t bits = 32;
    if (subdevice >= 0) {
        data = ((uint64_t)(device & 0xFF) << 24) | ((uint64_t)(subdevice & 0xFF) << 16) |
               ((uint64_t)(function & 0xFF) << 8) | (function & 0xFF);
    } else {
        data = ((uint64_t)(device & 0xFF) << 8) | (function & 0xFF);
    }

    txRepeats([&]() { irsend.send(type, data, bits); });
    digitalWrite(bruceConfigPins.irTx, LED_OFF);
    return true;
}

static bool sendIrdbButton(const IrdbButtonDef &btn) {
    String proto = String(btn.protocol);
    proto.toUpperCase();

    if (proto.startsWith("NEC")) { return sendNecFamily(btn.device, btn.subdevice, btn.function); }
    if (proto.indexOf("SONY") >= 0) { return sendSonyFamily(btn.protocol, btn.device, btn.function); }
    if (proto == "RC5" || proto == "RC5X") { return sendRc5Family(btn.device, btn.function); }
    if (proto == "PANASONIC") { return sendPanasonicFamily(btn.device, btn.subdevice, btn.function); }
    if (proto.startsWith("SHARP")) { return sendSharpFamily(btn.device, btn.function); }

    return sendDecodedFamily(btn.protocol, btn.device, btn.subdevice, btn.function);
}

static void remoteButtonMenu(const IrdbRemoteDef &remote) {
    while (true) {
        options.clear();
        for (uint8_t i = 0; i < remote.buttonCount; i++) {
            const IrdbButtonDef &btn = remote.buttons[i];
            options.emplace_back(
                btn.label,
                [&remote, i]() {
                    checkIrTxPin();
                    setup_ir_pin(bruceConfigPins.irTx, OUTPUT);
                    displayTextLine(String("TX ") + remote.buttons[i].label);
                    if (!sendIrdbButton(remote.buttons[i])) {
                        displayError("Unsupported protocol");
                        delay(800);
                    }
                }
            );
        }
        options.emplace_back("Back", []() {});

        int selected = loopOptions(options, MENU_TYPE_SUBMENU, remote.name);
        if (selected == -1 || selected == (int)options.size() - 1) return;
    }
}

static void categoryRemoteMenu(const char *category) {
    while (true) {
        options.clear();
        uint8_t count = 0;
        for (uint8_t i = 0; i < IRDB_REMOTE_COUNT; i++) {
            if (strcmp(kIrdbRemotes[i].category, category) != 0) continue;
            const IrdbRemoteDef &remote = kIrdbRemotes[i];
            options.emplace_back(remote.name, [&remote]() { remoteButtonMenu(remote); });
            count++;
        }
        options.emplace_back("Back", []() {});

        String title = String(category) + " (" + String(count) + ")";
        int selected = loopOptions(options, MENU_TYPE_SUBMENU, title.c_str());
        if (selected == -1 || selected == (int)options.size() - 1) return;
    }
}

void irdbRemotesMenu() {
    checkIrTxPin();

    while (true) {
        options.clear();
        for (uint8_t i = 0; i < IRDB_CATEGORY_COUNT; i++) {
            const char *category = kIrdbCategories[i];
            options.emplace_back(category, [category]() { categoryRemoteMenu(category); });
        }
        options.emplace_back("Back", []() {});

        String title = "Remotes (" + String(IRDB_REMOTE_COUNT) + ")";
        int selected = loopOptions(options, MENU_TYPE_SUBMENU, title.c_str());
        if (selected == -1 || selected == (int)options.size() - 1) return;
    }
}
