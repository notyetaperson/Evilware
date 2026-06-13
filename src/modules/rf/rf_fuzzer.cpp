#include "rf_fuzzer.h"
#include "modules/achievements/achievements_list.h"
#include "rf_bruteforce.h"
#include "rf_send.h"
#include "rf_utils.h"
#include "core/display.h"
#include "core/sd_functions.h"
#include "evilware_paths.h"
#include <globals.h>
#include <vector>

extern std::vector<int> bitList;
extern std::vector<int> bitRawList;
extern std::vector<uint64_t> keyList;
extern std::vector<String> rawDataList;

enum RfFuzzMode : uint8_t {
    RF_FUZZ_SUB_FILE = 0,
    RF_FUZZ_RCSWITCH = 1,
    RF_FUZZ_BRUTE = 2,
    RF_FUZZ_RAW_NOISE = 3,
};

static float fuzz_frequency = 433.92f;
static int fuzz_delay_ms = 50;
static RfFuzzMode fuzz_mode = RF_FUZZ_SUB_FILE;

static const char *fuzzModeLabel(RfFuzzMode mode) {
    switch (mode) {
        case RF_FUZZ_SUB_FILE: return "Sub File";
        case RF_FUZZ_RCSWITCH: return "RCSwitch";
        case RF_FUZZ_BRUTE: return "Brute Proto";
        case RF_FUZZ_RAW_NOISE: return "RAW Noise";
        default: return "?";
    }
}

static inline void fuzzSendPulse(int txpin, int duration) {
    if (duration > 0) {
        digitalWrite(txpin, HIGH);
        delayMicroseconds(duration);
    } else if (duration < 0) {
        digitalWrite(txpin, LOW);
        delayMicroseconds(-duration);
    }
}

static uint64_t fuzzMutateKey(uint64_t key, int bits) {
    if (bits <= 0) bits = 24;
    if (bits > 64) bits = 64;
    const uint64_t mask = bits >= 64 ? ~0ULL : ((1ULL << bits) - 1);
    key &= mask;
    key ^= (1ULL << random(0, bits));
    if (random(3) == 0) key = (key + random(1, 256)) & mask;
    return key;
}

static String fuzzMutateRaw(const String &raw) {
    String out;
    String remaining = raw;
    while (remaining.length() > 0) {
        int sp = remaining.indexOf(' ');
        String token = sp < 0 ? remaining : remaining.substring(0, sp);
        remaining = sp < 0 ? "" : remaining.substring(sp + 1);
        token.trim();
        if (token.length() == 0) continue;

        int val = token.toInt();
        if (val == 0 && token != "0") continue;

        const int delta = max(1, abs(val) / 5);
        val += random(-delta, delta + 1);
        if (val == 0) val = token.startsWith("-") ? -delta : delta;

        if (out.length() > 0) out += ' ';
        out += String(val);
    }
    return out.length() > 0 ? out : raw;
}

static void fuzzFrequencyMenu() {
    options = {};
    const int arraySize = sizeof(subghz_frequency_list) / sizeof(subghz_frequency_list[0]);
    int ind = 0;
    for (int i = 0; i < arraySize; i++) {
        String tmp = String(subghz_frequency_list[i], 2) + "MHz";
        options.push_back({tmp.c_str(), [=]() { fuzz_frequency = subghz_frequency_list[i]; }});
        if (int(fuzz_frequency * 100) == int(subghz_frequency_list[i] * 100)) ind = i;
    }
    loopOptions(options, ind);
}

static void fuzzDelayMenu() {
    options = {};
    const int delays[] = {10, 25, 50, 100, 200, 500};
    int ind = 2;
    for (int i = 0; i < 6; i++) {
        options.push_back({String(delays[i]) + "ms", [=]() { fuzz_delay_ms = delays[i]; }});
        if (fuzz_delay_ms == delays[i]) ind = i;
    }
    loopOptions(options, ind);
}

static void fuzzModeMenu() {
    options = {
        {"Sub File",    [=]() { fuzz_mode = RF_FUZZ_SUB_FILE; }},
        {"RCSwitch",    [=]() { fuzz_mode = RF_FUZZ_RCSWITCH; }},
        {"Brute Proto", [=]() { fuzz_mode = RF_FUZZ_BRUTE; }},
        {"RAW Noise",   [=]() { fuzz_mode = RF_FUZZ_RAW_NOISE; }},
    };
    loopOptions(options, (int)fuzz_mode);
}

static bool fuzzPickSubFile(FS *&fs, String &filepath) {
    fs = nullptr;
    options = {
        {"LittleFS", [&]() { fs = &LittleFS; }},
        {"Menu",     yield                                   },
    };
    if (setupSdCard()) options.insert(options.begin(), {"SD Card", [&]() { fs = &SD; }});
    loopOptions(options);
    if (!fs) return false;

    evilwareEnsureDir(*fs, EVILWARE_DIR_RF);
    filepath = loopSD(*fs, true, "SUB", EVILWARE_DIR_RF);
    return filepath.length() > 0;
}

static void fuzzRenderUI(const char *mode, uint32_t count, const char *last) {
    static uint32_t lastDraw = 0;
    if (millis() - lastDraw < 250 && count > 0) return;
    lastDraw = millis();

    drawMainBorderWithTitle("RF Fuzzer");
    tft.setTextSize(FP);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);

    tft.setCursor(10, 45);
    padprint("Mode: ");
    tft.println(mode);

    tft.setCursor(10, 62);
    padprint("Freq: ");
    tft.println(String(fuzz_frequency, 2) + " MHz");

    tft.setCursor(10, 80);
    padprint("Sent: ");
    tft.println(String(count));

    tft.setCursor(10, 98);
    padprint("Last: ");
    tft.println(last);

    const bool blink = (millis() % 600) < 300;
    tft.setCursor(10, 120);
    tft.setTextColor(blink ? TFT_RED : TFT_ORANGE, bruceConfig.bgColor);
    padprintln("FUZZING...");

    tft.setCursor(10, tftHeight - 35);
    tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
    padprintln("ESC to stop");
}

static bool fuzzSendBruteCode(int txpin, const BruteProtocol &proto, int code) {
    if (proto.pilot[0] || proto.pilot[1]) {
        fuzzSendPulse(txpin, proto.pilot[0]);
        fuzzSendPulse(txpin, proto.pilot[1]);
    }
    for (int j = proto.bits - 1; j >= 0; --j) {
        const int *timings = ((code >> j) & 1) ? proto.one : proto.zero;
        fuzzSendPulse(txpin, timings[0]);
        fuzzSendPulse(txpin, timings[1]);
    }
    if (proto.stop[0] || proto.stop[1]) {
        fuzzSendPulse(txpin, proto.stop[0]);
        fuzzSendPulse(txpin, proto.stop[1]);
    }
    return true;
}

static bool fuzzRunBrute(uint32_t &count, const char *&lastMutation) {
    int txpin;
    if (bruceConfigPins.rfModule == CC1101_SPI_MODULE) {
        txpin = bruceConfigPins.CC1101_bus.io0;
        if (!initRfModule("tx", fuzz_frequency)) return false;
    } else {
        txpin = bruceConfigPins.rfTx;
        if (!initRfModule("tx")) return false;
    }
    pinMode(txpin, OUTPUT);
    setMHZ(fuzz_frequency);

    const int protoIdx = random(0, BRUTE_PROTOCOL_COUNT);
    const BruteProtocol &proto = brute_protocols[protoIdx];
    const int code = random(0, 1 << proto.bits);
    fuzzSendBruteCode(txpin, proto, code);

    digitalWrite(txpin, LOW);
    deinitRfModule();

    lastMutation = proto.name;
    count++;
    return true;
}

static bool fuzzRunRcSwitch(uint32_t &count, const char *&lastMutation) {
    RfCodes code;
    code.frequency = (uint32_t)(fuzz_frequency * 1000000.0f);
    code.protocol = "RcSwitch";
    code.Bit = random(8, 25);
    code.te = random(250, 400);
    code.preset = String(random(1, 13));
    code.key = fuzzMutateKey(random(0, 0xFFFFFF), code.Bit);
    sendRfCommand(code, true);
    lastMutation = "RCSwitch";
    count++;
    return true;
}

static bool fuzzRunRawNoise(uint32_t &count, const char *&lastMutation) {
    RfCodes code;
    code.frequency = (uint32_t)(fuzz_frequency * 1000000.0f);
    code.protocol = "RAW";
    code.preset = "FuriHalSubGhzPresetOok650Async";

    String raw;
    const int pulses = random(16, 64);
    for (int i = 0; i < pulses; i++) {
        const int us = random(150, 2500);
        if (i > 0) raw += ' ';
        raw += String(random(2) ? us : -us);
    }
    code.data = raw;
    sendRfCommand(code, true);
    lastMutation = "RAW noise";
    count++;
    return true;
}

static bool fuzzRunFromSub(
    const RfCodes &base, const std::vector<uint64_t> &keys, const std::vector<String> &raws,
    const std::vector<int> &bits, uint32_t &count, const char *&lastMutation
) {
    RfCodes mutated = base;

    if (!raws.empty() && (base.protocol == "RAW" || random(2))) {
        mutated.protocol = "RAW";
        mutated.data = fuzzMutateRaw(raws[random(0, raws.size())]);
        lastMutation = "RAW jitter";
    } else if (!keys.empty()) {
        mutated.key = fuzzMutateKey(keys[random(0, keys.size())], base.Bit > 0 ? base.Bit : 24);
        if (!bits.empty()) mutated.Bit = bits[random(0, bits.size())];
        lastMutation = "key flip";
    } else {
        mutated.key = fuzzMutateKey(base.key, base.Bit > 0 ? base.Bit : 24);
        lastMutation = "key flip";
    }

    sendRfCommand(mutated, true);
    count++;
    return true;
}

static void fuzzRunLoop(RfFuzzMode mode, const RfCodes *base, const std::vector<uint64_t> *keys,
                        const std::vector<String> *raws, const std::vector<int> *bits, const String &label) {
    randomSeed(micros());
    uint32_t count = 0;
    const char *lastMutation = "starting";
    fuzzRenderUI(fuzzModeLabel(mode), count, lastMutation);

    while (!check(EscPress)) {
        bool ok = false;
        switch (mode) {
            case RF_FUZZ_SUB_FILE:
                if (base && keys && raws && bits) {
                    ok = fuzzRunFromSub(*base, *keys, *raws, *bits, count, lastMutation);
                }
                break;
            case RF_FUZZ_RCSWITCH: ok = fuzzRunRcSwitch(count, lastMutation); break;
            case RF_FUZZ_BRUTE: ok = fuzzRunBrute(count, lastMutation); break;
            case RF_FUZZ_RAW_NOISE: ok = fuzzRunRawNoise(count, lastMutation); break;
        }
        if (!ok) break;
        fuzzRenderUI(label.length() > 0 ? label.c_str() : fuzzModeLabel(mode), count, lastMutation);
        delay(fuzz_delay_ms);
    }

    displayRedStripe("RF Fuzzing Stopped");
    delay(600);
}

void rf_fuzzer() {
    fuzz_frequency = bruceConfigPins.rfFreq > 0 ? bruceConfigPins.rfFreq : 433.92f;

    while (true) {
        int option = 0;
        options = {
            {String("Mode: ") + fuzzModeLabel(fuzz_mode), [&]() { option = 1; }},
            {"Frequency: " + String(fuzz_frequency, 2) + " MHz", [&]() { option = 2; }},
            {"Delay: " + String(fuzz_delay_ms) + "ms", [&]() { option = 3; }},
            {"Start", [&]() { option = 4; }},
            {"Main Menu", [&]() { option = 5; }},
        };
        loopOptions(options);

        switch (option) {
            case 1: fuzzModeMenu(); break;
            case 2: fuzzFrequencyMenu(); break;
            case 3: fuzzDelayMenu(); break;
            case 4: {
                achievementUnlock(ACH_RF_FUZZER);
                if (fuzz_mode == RF_FUZZ_SUB_FILE) {
                    FS *fs = nullptr;
                    String filepath;
                    if (!fuzzPickSubFile(fs, filepath)) break;

                    RfCodes base;
                    if (!readSubFile(fs, filepath, base) || base.frequency == 0) {
                        displayError("Invalid .sub file", true);
                        break;
                    }

                    std::vector<uint64_t> keys = keyList;
                    std::vector<String> raws = rawDataList;
                    std::vector<int> bits = bitList;
                    if (keys.empty() && base.key != 0) keys.push_back(base.key);
                    if (bits.empty() && base.Bit > 0) bits.push_back(base.Bit);
                    if (base.frequency > 0) fuzz_frequency = base.frequency / 1000000.0f;

                    String label = filepath.substring(filepath.lastIndexOf('/') + 1);
                    fuzzRunLoop(RF_FUZZ_SUB_FILE, &base, &keys, &raws, &bits, label);
                } else {
                    fuzzRunLoop(fuzz_mode, nullptr, nullptr, nullptr, nullptr, fuzzModeLabel(fuzz_mode));
                }
                break;
            }
            case 5: return;
            default: return;
        }
    }
}
