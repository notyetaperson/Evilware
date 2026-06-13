#pragma once

#include <Arduino.h>
#include <vector>

#define ADVISOR_MODEL_NAME "predator-r1"

enum AdvisorScanKind : uint8_t {
    ADV_SCAN_NONE = 0,
    ADV_SCAN_WIFI,
    ADV_SCAN_ARP,
    ADV_SCAN_BLE,
};

struct AdvisorSuggestion {
    uint8_t score = 0;
    String title;
    String reasoning;
    String menuPath;
};

struct AdvisorContext {
    AdvisorScanKind kind = ADV_SCAN_NONE;
    unsigned long capturedMs = 0;
    int wifiApCount = 0;
    int wifiOpenCount = 0;
    int wifiWepCount = 0;
    int wifiWpa2Count = 0;
    int wifiEnterpriseCount = 0;
    int wifiHiddenCount = 0;
    int wifiBestRssi = -100;
    String wifiBestSsid;
    String wifiBestAuth;
    int wifiDuplicateSsidGroups = 0;
    int arpHostCount = 0;
    int bleDeviceCount = 0;
};

void advisorResetContext();
void advisorCaptureWifiScan();
void advisorCaptureArpScan(int hostCount);
void advisorCaptureBleScan(int deviceCount);

bool advisorHasContext();
const AdvisorContext &advisorGetContext();

std::vector<AdvisorSuggestion> advisorInfer(const AdvisorContext &ctx);
void advisorShowThinking(unsigned long ms = 900);
void advisorShowReport(const AdvisorContext &ctx, const std::vector<AdvisorSuggestion> &suggestions);

void advisorShowFromLastContext();
void advisorWifiScanAndAdvise();
void advisorMenu();
