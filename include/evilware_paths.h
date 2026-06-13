#pragma once

#include "evilware_brand.h"
#include <FS.h>

// All Evilware data lives under EVILWARE_FS_ROOT (/Evilware) on SD or LittleFS.

#define EVILWARE_DIR_PCAP              EVILWARE_FS_ROOT "/PCAP"
#define EVILWARE_DIR_PCAP_HANDSHAKES   EVILWARE_DIR_PCAP "/handshakes"
#define EVILWARE_DIR_RFID              EVILWARE_FS_ROOT "/RFID"
#define EVILWARE_DIR_RFID_SCANS        EVILWARE_DIR_RFID "/Scans"
#define EVILWARE_DIR_RFID_SRIX         EVILWARE_DIR_RFID "/SRIX"
#define EVILWARE_DIR_RFID_HF           EVILWARE_DIR_RFID "/hf"
#define EVILWARE_DIR_RF                  EVILWARE_FS_ROOT "/RF"
#define EVILWARE_DIR_IR                  EVILWARE_FS_ROOT "/IR"
#define EVILWARE_DIR_GPS                 EVILWARE_FS_ROOT "/GPS"
#define EVILWARE_DIR_WARDRIVING          EVILWARE_FS_ROOT "/Wardriving"
#define EVILWARE_DIR_JS                  EVILWARE_FS_ROOT "/JS"
#define EVILWARE_DIR_JS_TOOLS            EVILWARE_DIR_JS "/Tools"
#define EVILWARE_DIR_WEBUI               EVILWARE_FS_ROOT "/WebUI"
#define EVILWARE_DIR_EVILCREDS           EVILWARE_FS_ROOT "/EvilCreds"
#define EVILWARE_DIR_MIC                 EVILWARE_FS_ROOT "/MIC"
#define EVILWARE_DIR_IBUTTON             EVILWARE_FS_ROOT "/IButton"
#define EVILWARE_DIR_GAMES               EVILWARE_FS_ROOT "/Games"
#define EVILWARE_DIR_SCRIPTS             EVILWARE_FS_ROOT "/Scripts"
#define EVILWARE_DIR_TERMINAL            EVILWARE_FS_ROOT "/Terminal"
#define EVILWARE_DIR_PORTAL_CREDS        EVILWARE_FS_ROOT "/PortalCreds"
#define EVILWARE_DIR_PORTAL_TEMPLATES    EVILWARE_FS_ROOT "/PortalTemplates"
#define EVILWARE_DIR_PROBE_DATA          EVILWARE_FS_ROOT "/ProbeData"
#define EVILWARE_DIR_WORDLISTS           EVILWARE_FS_ROOT "/Wordlists"
#define EVILWARE_DIR_BADUSB              EVILWARE_FS_ROOT "/BadUSB"
#define EVILWARE_DIR_PLAYBOOKS           EVILWARE_FS_ROOT "/Playbooks"

// Flipper Zero ESP32 port uses /ext on SD (separate from /Evilware).
#define FLIPPER_SD_ROOT                  "/ext"
#define FLIPPER_SD_MANIFEST              FLIPPER_SD_ROOT "/Manifest"

#define EVILWARE_CONFIG_PATH             EVILWARE_FS_ROOT "/evilware.conf"
#define EVILWARE_PINS_CONFIG_PATH        EVILWARE_FS_ROOT "/EvilwarePins.conf"
#define EVILWARE_SHORTCUTS_PATH          EVILWARE_FS_ROOT "/shortcuts.json"
#define EVILWARE_WG_CONFIG_PATH          EVILWARE_FS_ROOT "/wg.conf"

bool evilwareEnsureDir(fs::FS &fs, const char *path);
void evilwareMigrateLegacyPaths(fs::FS &fs);
void evilwareEnsureSdRoot();
