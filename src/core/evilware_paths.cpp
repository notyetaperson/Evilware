#include "evilware_paths.h"
#include "sd_functions.h"
#include <globals.h>

bool evilwareEnsureDir(fs::FS &fs, const char *path) {
    if (!path || !path[0]) return false;
    if (fs.exists(path)) return true;

    String p(path);
    int start = (p[0] == '/') ? 1 : 0;
    String built;
    if (p[0] == '/') built = "/";

    int i = start;
    while (i <= (int)p.length()) {
        if (i == (int)p.length() || p[i] == '/') {
            if (built.length() > 1 && !fs.exists(built)) {
                if (!fs.mkdir(built)) return false;
            }
            if (i < (int)p.length()) built += p[i];
        } else {
            built += p[i];
        }
        i++;
    }
    return fs.exists(path);
}

static void migrateIfNeeded(fs::FS &fs, const char *oldPath, const char *newPath) {
    if (!fs.exists(oldPath) || fs.exists(newPath)) return;

    String np(newPath);
    int slash = np.lastIndexOf('/');
    if (slash > 0) evilwareEnsureDir(fs, np.substring(0, slash).c_str());

    if (fs.rename(oldPath, newPath)) {
        Serial.printf("[Evilware] Migrated %s -> %s\n", oldPath, newPath);
    }
}

void evilwareMigrateLegacyPaths(fs::FS &fs) {
    static const char *legacyDirs[][2] = {
        {"/EvilwarePCAP", EVILWARE_DIR_PCAP},
        {"/EvilwareRFID", EVILWARE_DIR_RFID},
        {"/EvilwareRF", EVILWARE_DIR_RF},
        {"/EvilwareIR", EVILWARE_DIR_IR},
        {"/EvilwareGPS", EVILWARE_DIR_GPS},
        {"/EvilwareWardriving", EVILWARE_DIR_WARDRIVING},
        {"/EvilwareJS", EVILWARE_DIR_JS},
        {"/EvilwareWebUI", EVILWARE_DIR_WEBUI},
        {"/EvilwareEvilCreds", EVILWARE_DIR_EVILCREDS},
        {"/EvilwareMIC", EVILWARE_DIR_MIC},
        {"/EvilwareIButton", EVILWARE_DIR_IBUTTON},
        {"/EvilwareGames", EVILWARE_DIR_GAMES},
        {"/EvilwareScripts", EVILWARE_DIR_SCRIPTS},
        {"/PortalCreds", EVILWARE_DIR_PORTAL_CREDS},
        {"/PortalTemplates", EVILWARE_DIR_PORTAL_TEMPLATES},
        {"/ProbeData", EVILWARE_DIR_PROBE_DATA},
        {"/wordlists", EVILWARE_DIR_WORDLISTS},
        {"/rfid", EVILWARE_DIR_RFID},
    };

    for (const auto &entry : legacyDirs) { migrateIfNeeded(fs, entry[0], entry[1]); }

    evilwareEnsureDir(fs, EVILWARE_FS_ROOT);
    migrateIfNeeded(fs, "/evilware.conf", EVILWARE_CONFIG_PATH);
    migrateIfNeeded(fs, "/EvilwarePins.conf", EVILWARE_PINS_CONFIG_PATH);
    migrateIfNeeded(fs, "/shortcuts.json", EVILWARE_SHORTCUTS_PATH);
    migrateIfNeeded(fs, "/wg.conf", EVILWARE_WG_CONFIG_PATH);
}

void evilwareEnsureSdRoot() {
    if (!sdcardMounted) return;

    evilwareEnsureDir(SD, EVILWARE_FS_ROOT);
    evilwareMigrateLegacyPaths(SD);

    static const char *dirs[] = {
        EVILWARE_DIR_PCAP,
        EVILWARE_DIR_PCAP_HANDSHAKES,
        EVILWARE_DIR_RFID,
        EVILWARE_DIR_RFID_SCANS,
        EVILWARE_DIR_RFID_SRIX,
        EVILWARE_DIR_RFID_HF,
        EVILWARE_DIR_RF,
        EVILWARE_DIR_IR,
        EVILWARE_DIR_GPS,
        EVILWARE_DIR_WARDRIVING,
        EVILWARE_DIR_JS,
        EVILWARE_DIR_JS_TOOLS,
        EVILWARE_DIR_WEBUI,
        EVILWARE_DIR_EVILCREDS,
        EVILWARE_DIR_MIC,
        EVILWARE_DIR_IBUTTON,
        EVILWARE_DIR_GAMES,
        EVILWARE_DIR_SCRIPTS,
        EVILWARE_DIR_TERMINAL,
        EVILWARE_DIR_PORTAL_CREDS,
        EVILWARE_DIR_PORTAL_TEMPLATES,
        EVILWARE_DIR_PROBE_DATA,
        EVILWARE_DIR_WORDLISTS,
        EVILWARE_DIR_BADUSB,
        FLIPPER_SD_ROOT,
    };

    for (const char *dir : dirs) { evilwareEnsureDir(SD, dir); }
}
