#pragma once

#include <Arduino.h>

// ESP32Marauder BLE scan engine (MIT) — adapted for Evilware.
// Source: https://github.com/justcallmekoko/ESP32Marauder

struct MarauderBleDevice {
    String name;
    String address;
    int8_t rssi;
    uint16_t frames;
};

void marauder_ble_configure();
bool marauder_ble_prepare();
int marauder_ble_run_scan(int seconds);
int marauder_ble_get_devices(MarauderBleDevice *out, int maxOut);
void marauder_ble_stop();

void marauder_ble_scan_menu(const char *title = "BLE Scan");
bool marauder_ble_pick_device(String &nameOut, const char *title = "Pick BT Device");
