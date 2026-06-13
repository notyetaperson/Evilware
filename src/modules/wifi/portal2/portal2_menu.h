#pragma once

#include <Arduino.h>

extern String portal2ActiveVendor;

void portal2LoadSettings();
void portal2SaveSettings();
void portal2SettingsMenu();
String portal2EnrichCsvLine(const String &csvLine);
void portal2OnCredential(const String &ssid, const String &vendor, const String &csvLine);
void EvilPortal2(String ssid = "", uint8_t channel = 6, bool deauth = false);
