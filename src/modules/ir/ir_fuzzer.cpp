#include "ir_fuzzer.h"
#include "modules/achievements/achievements_list.h"
#include "TV-B-Gone.h"
#include "core/display.h"
#include "core/sd_functions.h"
#include "core/settings.h"
#include "custom_ir.h"
#include "ir_utils.h"
#include <globals.h>
#include <vector>

struct FuzzCode {
    IRCode code;
    uint16_t *rawTimings = nullptr;
    uint16_t rawCount = 0;
};

static bool fuzzStopRequested() {
    if (!(AnyKeyPress || SelPress || EscPress || PrevPress || NextPress)) return false;
    if (AnyKeyPress) check(AnyKeyPress);
    if (SelPress) check(SelPress);
    if (EscPress) check(EscPress);
    if (PrevPress) check(PrevPress);
    if (NextPress) check(NextPress);
    return true;
}

static void freeFuzzCodes(std::vector<FuzzCode> &codes) {
    for (auto &fc : codes) {
        if (fc.rawTimings) {
            free(fc.rawTimings);
            fc.rawTimings = nullptr;
        }
    }
    codes.clear();
}

static bool parseRawData(const String &rawData, uint16_t **outBuf, uint16_t *outCount) {
    uint16_t dataBufferSize = 1;
    for (unsigned i = 0; i < rawData.length(); i++) {
        if (rawData[i] == ' ') dataBufferSize += 1;
    }

    uint16_t *dataBuffer = (uint16_t *)malloc(dataBufferSize * sizeof(uint16_t));
    if (!dataBuffer) return false;

    String remaining = rawData;
    uint16_t count = 0;
    while (remaining.length() > 0 && count < dataBufferSize) {
        int delimiterIndex = remaining.indexOf(' ');
        if (delimiterIndex == -1) delimiterIndex = remaining.length();
        dataBuffer[count++] = remaining.substring(0, delimiterIndex).toInt();
        remaining.remove(0, delimiterIndex + 1);
    }

    *outBuf = dataBuffer;
    *outCount = count;
    return count > 0;
}

static bool loadIrCodesFromFile(FS *fs, const String &filepath, std::vector<FuzzCode> &out) {
    File databaseFile = fs->open(filepath, FILE_READ);
    if (!databaseFile) {
        displayError("Fail to open file");
        delay(1500);
        return false;
    }

    out.clear();
    FuzzCode current;
    String line;

    while (databaseFile.available()) {
        line = databaseFile.readStringUntil('\n');
        if (line.endsWith("\r")) line.remove(line.length() - 1);

        String txt = line.substring(line.indexOf(":") + 1);
        txt.trim();

        if (line.startsWith("name:")) {
            if (current.code.type.equalsIgnoreCase("raw") && current.code.data != "" &&
                current.code.frequency > 0 && !current.rawTimings) {
                parseRawData(current.code.data, &current.rawTimings, &current.rawCount);
            }
            if (current.code.type != "" || current.code.protocol != "" || current.rawTimings) {
                out.push_back(current);
                current = FuzzCode();
            }
            current.code.name = txt;
            current.code.filepath = filepath;
        } else if (line.startsWith("type:")) {
            current.code.type = txt;
        } else if (line.startsWith("protocol:")) {
            current.code.protocol = txt;
        } else if (line.startsWith("address:")) {
            current.code.address = txt;
        } else if (line.startsWith("command:")) {
            current.code.command = txt;
        } else if (line.startsWith("frequency:")) {
            current.code.frequency = txt.toInt();
        } else if (line.startsWith("bits:")) {
            current.code.bits = txt.toInt();
        } else if (line.startsWith("data:") || line.startsWith("value:") || line.startsWith("state:")) {
            current.code.data = txt;
        } else if (line.startsWith("#")) {
            if (current.code.type.equalsIgnoreCase("raw") && current.code.data != "" &&
                current.code.frequency > 0) {
                parseRawData(current.code.data, &current.rawTimings, &current.rawCount);
            }
            if (current.code.type != "" || current.code.protocol != "" || current.rawTimings) {
                out.push_back(current);
                current = FuzzCode();
            }
        }
    }

    if (current.code.type.equalsIgnoreCase("raw") && current.code.data != "" && current.code.frequency > 0 &&
        !current.rawTimings) {
        parseRawData(current.code.data, &current.rawTimings, &current.rawCount);
    }
    if (current.code.type != "" || current.code.protocol != "" || current.rawTimings) { out.push_back(current); }

    databaseFile.close();

    if (out.empty()) {
        displayError("No IR codes in file");
        delay(1500);
        return false;
    }
    return true;
}

static void mutateHexField(String &field) {
    String compact = field;
    compact.replace(" ", "");
    if (compact.length() == 0) return;

    uint64_t val = strtoull(compact.c_str(), nullptr, 16);
    uint8_t bitCount = min((uint8_t)(compact.length() * 4), (uint8_t)64);
    val ^= (1ULL << random(0, bitCount));
    if (random(3) == 0) {
        uint64_t mask = (bitCount >= 64) ? ~0ULL : ((1ULL << bitCount) - 1);
        val = (val + random(1, 256)) & mask;
    }

    char buf[32];
    snprintf(buf, sizeof(buf), "%0*llX", (int)compact.length(), (unsigned long long)val);

    if (field.indexOf(' ') >= 0) {
        String spaced;
        String hexStr = String(buf);
        for (unsigned i = 0; i + 1 < hexStr.length(); i += 2) {
            if (i > 0) spaced += ' ';
            spaced += hexStr.substring(i, i + 2);
        }
        field = spaced;
    } else {
        field = String(buf);
    }
}

static IRCode mutateParsedCode(const IRCode &base) {
    IRCode mutated(base);
    int choice = random(0, 4);
    switch (choice) {
        case 0:
            if (mutated.command != "") mutateHexField(mutated.command);
            else if (mutated.data != "") mutateHexField(mutated.data);
            break;
        case 1:
            if (mutated.address != "") mutateHexField(mutated.address);
            break;
        case 2:
            if (mutated.data != "") mutateHexField(mutated.data);
            else if (mutated.command != "") mutateHexField(mutated.command);
            break;
        default:
            if (mutated.command != "") mutateHexField(mutated.command);
            if (mutated.address != "" && random(2)) mutateHexField(mutated.address);
            break;
    }
    return mutated;
}

static bool sendMutatedRaw(FuzzCode &fc, IRsend &irsend) {
    if (!fc.rawTimings || fc.rawCount == 0) return false;

    uint16_t *buf = (uint16_t *)malloc(fc.rawCount * sizeof(uint16_t));
    if (!buf) return false;

    for (uint16_t i = 0; i < fc.rawCount; i++) {
        int delta = max(1, (int)(fc.rawTimings[i] * 0.2f));
        int mutated = (int)fc.rawTimings[i] + random(-delta, delta + 1);
        buf[i] = (uint16_t)max(1, mutated);
    }

    if (random(10) < 2 && fc.rawCount > 1) {
        uint16_t idx = random(0, fc.rawCount - 1);
        uint16_t tmp = buf[idx];
        buf[idx] = buf[idx + 1];
        buf[idx + 1] = tmp;
    }

    uint16_t freq = fc.code.frequency;
    if (freq == 0) freq = 38000;
    freq = constrain(freq + random(-2500, 2501), 30000, 56000);

    irsend.sendRaw(buf, fc.rawCount, freq);
    if (bruceConfigPins.irTxRepeats > 0) {
        for (uint8_t i = 0; i < bruceConfigPins.irTxRepeats; i++) { irsend.sendRaw(buf, fc.rawCount, freq); }
    }

    free(buf);
    return true;
}

static bool pickIrFile(FS *&fs, String &filepath) {
    fs = nullptr;
    options = {
        {"LittleFS", [&]() { fs = &LittleFS; }},
        {"Menu",     yield                                   },
    };
    if (setupSdCard()) options.insert(options.begin(), {"SD Card", [&]() { fs = &SD; }});

    loopOptions(options);
    if (fs == nullptr) return false;

    if (!fs->exists("/Evilware/IR")) fs->mkdir("/Evilware/IR");
    filepath = loopSD(*fs, true, "IR", "/Evilware/IR");
    return filepath != "";
}

static void renderFuzzerUI(const String &filename, uint32_t fuzzCount, const char *lastMutation) {
    static uint32_t lastDraw = 0;
    if (millis() - lastDraw < 250 && fuzzCount > 0) return;
    lastDraw = millis();

    drawMainBorderWithTitle("IR Fuzzer");
    tft.setTextSize(FP);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);

    tft.setCursor(10, 45);
    padprint("File:");
    tft.setCursor(10, 58);
    String shortName = filename;
    if (shortName.length() > 28) shortName = "..." + shortName.substring(shortName.length() - 25);
    tft.println(shortName);

    tft.setCursor(10, 80);
    padprint("Sent: ");
    tft.println(String(fuzzCount));

    tft.setCursor(10, 100);
    padprint("Last: ");
    tft.println(lastMutation);

    bool blink = (millis() % 600) < 300;
    tft.setCursor(10, 125);
    tft.setTextColor(blink ? TFT_RED : TFT_ORANGE, bruceConfig.bgColor);
    padprintln("FUZZING...");

    tft.setCursor(10, tftHeight - 35);
    tft.setTextSize(FP);
    tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
    padprintln("Any button to stop");
}

void startIrFuzzer() {
    achievementUnlock(ACH_IR_FUZZ);
    checkIrTxPin();

    FS *fs = nullptr;
    String filepath;
    if (!pickIrFile(fs, filepath)) return;

    std::vector<FuzzCode> codes;
    if (!loadIrCodesFromFile(fs, filepath, codes)) return;

    String filename = filepath.substring(1 + filepath.lastIndexOf('/'));

#ifdef USE_BOOST
    PPM.enableOTG();
#endif

    setup_ir_pin(bruceConfigPins.irTx, OUTPUT);
    IRsend irsend(bruceConfigPins.irTx);
    irsend.begin();

    AnyKeyPress = false;
    randomSeed(micros());

    uint32_t fuzzCount = 0;
    const char *lastMutation = "starting";

    renderFuzzerUI(filename, fuzzCount, lastMutation);

    while (!fuzzStopRequested()) {
        FuzzCode &base = codes[random(0, codes.size())];

        if (base.code.type.equalsIgnoreCase("raw") && base.rawTimings) {
            sendMutatedRaw(base, irsend);
            lastMutation = "raw jitter";
        } else {
            IRCode mutated = mutateParsedCode(base.code);
            sendIRCommand(&mutated, true);
            lastMutation = mutated.protocol != "" ? mutated.protocol.c_str() : "parsed";
        }

        fuzzCount++;
        renderFuzzerUI(filename, fuzzCount, lastMutation);
        delay(15);
    }

    digitalWrite(bruceConfigPins.irTx, LED_OFF);
#ifdef USE_BOOST
    PPM.disableOTG();
#endif

    freeFuzzCodes(codes);
    displayRedStripe("IR Fuzzing Stopped");
    delay(800);
}
