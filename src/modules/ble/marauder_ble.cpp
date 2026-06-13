// ESP32Marauder BLE scan techniques — MIT License, Just Call Me Koko
// Adapted from esp32_marauder/WiFiScan.cpp for Evilware (NimBLE-Arduino 2.x)

#include "marauder_ble.h"
#include "ble_common.h"
#include "core/display.h"
#include "core/mykeyboard.h"
#include "core/utils.h"
#include "core/wifi/wifi_common.h"
#include <NimBLEDevice.h>
#include <algorithm>

#if __has_include(<NimBLEExtAdvertising.h>)
#define MARAUDER_NIMBLE_V2 1
#endif

namespace {

constexpr int kMaxDevices = 200;
constexpr int kDefaultScanSec = 12;
constexpr uint16_t kScanIntervalMs = 100;
constexpr uint16_t kScanWindowMs = 99;
constexpr uint16_t kDupCacheSize = 200;

struct DeviceSlot {
    String name;
    String address;
    int8_t rssi;
    uint16_t frames;
};

static DeviceSlot g_devices[kMaxDevices];
static int g_deviceCount = 0;
static bool g_prepared = false;

static int findDeviceIndex(const String &address) {
    for (int i = 0; i < g_deviceCount; i++) {
        if (g_devices[i].address == address) return i;
    }
    return -1;
}

static void upsertDevice(const NimBLEAdvertisedDevice *advertisedDevice) {
    if (!advertisedDevice || g_deviceCount >= kMaxDevices) return;

    String address = advertisedDevice->getAddress().toString().c_str();
    String name = advertisedDevice->getName().c_str();
    const int8_t rssi = advertisedDevice->getRSSI();

    int idx = findDeviceIndex(address);
    if (idx < 0) {
        idx = g_deviceCount++;
        g_devices[idx].address = address;
        g_devices[idx].name = name.length() ? name : String("<no name>");
        g_devices[idx].rssi = rssi;
        g_devices[idx].frames = 1;
        return;
    }

    g_devices[idx].frames++;
    if (rssi > g_devices[idx].rssi) g_devices[idx].rssi = rssi;
    if (name.length() && (g_devices[idx].name == "<no name>" || g_devices[idx].name.isEmpty())) {
        g_devices[idx].name = name;
    }
}

#ifdef MARAUDER_NIMBLE_V2
class MarauderScanCallbacks : public NimBLEScanCallbacks {
    void onResult(const NimBLEAdvertisedDevice *advertisedDevice) override { upsertDevice(advertisedDevice); }
};
static MarauderScanCallbacks g_scanCallbacks;
#else
class MarauderScanCallbacks : public NimBLEAdvertisedDeviceCallbacks {
    void onResult(NimBLEAdvertisedDevice *advertisedDevice) override { upsertDevice(advertisedDevice); }
};
static MarauderScanCallbacks g_scanCallbacks;
#endif

static void resetDeviceTable() {
    g_deviceCount = 0;
    for (int i = 0; i < kMaxDevices; i++) {
        g_devices[i] = {};
    }
}

static int compareByRssi(const void *a, const void *b) {
    const DeviceSlot *da = static_cast<const DeviceSlot *>(a);
    const DeviceSlot *db = static_cast<const DeviceSlot *>(b);
    return (int)db->rssi - (int)da->rssi;
}

static void sortDevicesByRssi() {
    if (g_deviceCount > 1) qsort(g_devices, g_deviceCount, sizeof(DeviceSlot), compareByRssi);
}

static void drawScanProgress(int seconds, uint32_t elapsedMs) {
    drawMainBorderWithTitle("Marauder BLE");
    tft.setTextSize(FP);
    tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
    tft.setCursor(10, 36);
    tft.printf("Scanning %ds...", seconds);
    tft.setCursor(10, 52);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.printf("Found: %d devices", g_deviceCount);
    tft.setCursor(10, 68);
    tft.setTextColor(TFT_DARKGREY, bruceConfig.bgColor);
    tft.printf("Elapsed: %lus", elapsedMs / 1000);
    tft.setCursor(10, tftHeight - 24);
    tft.println("Esc to finish early");
}

} // namespace

void marauder_ble_configure() {
    NimBLEDevice::setScanFilterMode(CONFIG_BTDM_SCAN_DUPL_TYPE_DEVICE);
    NimBLEDevice::setScanDuplicateCacheSize(kDupCacheSize);
}

bool marauder_ble_prepare() {
    if (FORCE_RADIO_TEARDOWN_ON_SWITCH) {
        if (WiFi.getMode() != WIFI_MODE_NULL || wifiConnected) {
            wifiDisconnect();
            delay(200);
        }
        stopBLEStack();
        delay(100);
    } else if (pBLEScan) {
        stopBLEStack();
        delay(50);
    }

    resetDeviceTable();
    NimBLEDevice::init("");
    marauder_ble_configure();

    pBLEScan = BLEDevice::getScan();
    if (!pBLEScan) return false;

    pBLEScan->setScanCallbacks(&g_scanCallbacks, true);
    pBLEScan->setActiveScan(true);
    pBLEScan->setInterval(kScanIntervalMs);
    pBLEScan->setWindow(kScanWindowMs);
    pBLEScan->setMaxResults(0);
    pBLEScan->setDuplicateFilter(0);

    g_prepared = true;
    return true;
}

int marauder_ble_run_scan(int seconds) {
    if (seconds <= 0) seconds = kDefaultScanSec;
    if (!g_prepared && !marauder_ble_prepare()) return 0;

    const uint32_t startMs = millis();
    const uint32_t endMs = startMs + (uint32_t)seconds * 1000U;

    pBLEScan->start(0, false, true);

    uint32_t lastUi = 0;
    while (millis() < endMs) {
        if (check(EscPress)) break;
        const uint32_t now = millis();
        if (now - lastUi > 200) {
            lastUi = now;
            drawScanProgress(seconds, now - startMs);
        }
        delay(20);
    }

    if (pBLEScan) pBLEScan->stop();
    sortDevicesByRssi();
    return g_deviceCount;
}

int marauder_ble_get_devices(MarauderBleDevice *out, int maxOut) {
    if (!out || maxOut <= 0) return 0;
    const int count = std::min(g_deviceCount, maxOut);
    for (int i = 0; i < count; i++) {
        out[i].name = g_devices[i].name;
        out[i].address = g_devices[i].address;
        out[i].rssi = g_devices[i].rssi;
        out[i].frames = g_devices[i].frames;
    }
    return count;
}

void marauder_ble_stop() {
    if (pBLEScan) {
        pBLEScan->stop();
        pBLEScan->clearResults();
    }
    g_prepared = false;
    stopBLEStack();
}

void marauder_ble_scan_menu(const char *title) {
    displayTextLine("Marauder scan...");
    marauder_ble_run_scan(kDefaultScanSec);

    options = {};
    static MarauderBleDevice list[kMaxDevices];
    const int count = marauder_ble_get_devices(list, kMaxDevices);

    for (int i = 0; i < count; i++) {
        if (options.size() >= 250) break;
        const MarauderBleDevice &d = list[i];
        String label = d.name;
        if (label == "<no name>" || label.isEmpty()) label = d.address;
        label += " (" + String(d.rssi) + "dBm)";
        const String name = d.name;
        const String address = d.address;
        const String signal = String(d.rssi);
        options.emplace_back(label.c_str(), [=]() { ble_info(name, address, signal); });
    }

    if (options.empty()) options.push_back({"No devices found", []() {}});

    addOptionToMainMenu();
    loopOptions(options, MENU_TYPE_SUBMENU, title);
    options.clear();
    marauder_ble_stop();
}

bool marauder_ble_pick_device(String &nameOut, const char *title) {
    nameOut = "";

    options = {
        {"Skip (WiFi only)",
         [&]() {
             nameOut = "Phone hotspot";
         }},
    };

    marauder_ble_run_scan(kDefaultScanSec);

    static MarauderBleDevice list[kMaxDevices];
    const int count = marauder_ble_get_devices(list, kMaxDevices);

    for (int i = 0; i < count; i++) {
        if (options.size() >= 250) break;
        const MarauderBleDevice &d = list[i];
        String label = d.name;
        if (label == "<no name>" || label.isEmpty()) label = d.address;
        label += " (" + String(d.rssi) + "dBm)";
        const String pickedName = d.name.length() ? d.name : d.address;
        options.emplace_back(label.c_str(), [&nameOut, pickedName]() { nameOut = pickedName; });
    }

    options.push_back({"Back", []() {}});
    addOptionToMainMenu();
    loopOptions(options, MENU_TYPE_SUBMENU, title);
    options.clear();
    marauder_ble_stop();

    return nameOut.length() > 0;
}
