#pragma once

#include <Arduino.h>

#define PORTAL2_MODEL_NAME "Evil Portal 2.0"

enum Portal2ExfilMode : uint8_t {
    PORTAL2_EXFIL_OFF = 0,
    PORTAL2_EXFIL_HTTP = 1,
    PORTAL2_EXFIL_MQTT = 2,
    PORTAL2_EXFIL_WS = 3,
};

struct Portal2GeoFix {
    double lat = 0.0;
    double lng = 0.0;
    float alt = 0.0f;
    bool valid = false;
};

struct Portal2LaunchContext {
    bool active = false;
    String targetSsid;
    String vendorId;
    String vendorLabel;
    String htmlPage;
    String wardriveSession;
    uint8_t channel = 6;
    bool deauth = false;
};

struct EvilPortal2Settings {
    bool enabled = true;
    bool autoTemplate = true;
    bool geoTag = true;
    bool exfilEnabled = false;
    Portal2ExfilMode exfilMode = PORTAL2_EXFIL_HTTP;
    String exfilHost = "192.168.43.1";
    uint16_t exfilPort = 8080;
    String exfilTopic = "evilware/portal";
    String exfilPath = "/capture";
    String wardriveSession = "";
};

extern EvilPortal2Settings portal2Settings;
extern Portal2LaunchContext portal2Launch;
