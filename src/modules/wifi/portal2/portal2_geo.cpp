#include "portal2_geo.h"
#include "core/sd_functions.h"
#include "evilware_paths.h"
#include <globals.h>

Portal2GeoFix portal2PollGeo() {
    (void)gpsConnected;
    return Portal2GeoFix{};
}

static int portal2FieldIndex(const String &line, int wantIdx, String &out) {
    int idx = 0;
    int start = 0;
    bool inQuotes = false;
    for (size_t i = 0; i <= line.length(); i++) {
        const bool end = i == line.length();
        const char c = end ? ',' : line[i];
        if (c == '"') inQuotes = !inQuotes;
        if ((c == ',' && !inQuotes) || end) {
            if (idx == wantIdx) {
                out = line.substring(start, end);
                out.trim();
                if (out.startsWith("\"") && out.endsWith("\"")) {
                    out = out.substring(1, out.length() - 1);
                }
                return 1;
            }
            idx++;
            start = (int)i + 1;
        }
    }
    return -1;
}

bool portal2PickWardriveTarget(
    const String &sessionFile, String &outSsid, int &outChannel, int &outRssi, Portal2GeoFix &outGeo
) {
    FS *fs;
    if (!getFsStorage(fs)) return false;

    String path = sessionFile;
    if (!path.startsWith("/")) path = String(EVILWARE_DIR_WARDRIVING) + "/" + sessionFile;
    if (!fs->exists(path)) return false;

    File f = fs->open(path, FILE_READ);
    if (!f) return false;

    String bestSsid;
    int bestRssi = -200;
    int bestChannel = 6;
    Portal2GeoFix bestGeo;
    bool headerDone = false;

    while (f.available()) {
        String line = f.readStringUntil('\n');
        line.trim();
        if (!headerDone) {
            if (line.startsWith("MAC,")) headerDone = true;
            continue;
        }
        if (line.length() < 10) continue;

        String ssid, auth, chStr, rssiStr, latStr, lngStr;
        if (portal2FieldIndex(line, 1, ssid) < 0) continue;
        if (ssid.length() == 0) continue;
        portal2FieldIndex(line, 4, chStr);
        portal2FieldIndex(line, 6, rssiStr);
        portal2FieldIndex(line, 7, latStr);
        portal2FieldIndex(line, 8, lngStr);

        const int rssi = rssiStr.toInt();
        int channel = chStr.toInt();
        if (channel < 1 || channel > 14) channel = 6;

        if (rssi > bestRssi) {
            bestRssi = rssi;
            bestSsid = ssid;
            bestChannel = channel;
            bestGeo.lat = latStr.toFloat();
            bestGeo.lng = lngStr.toFloat();
            bestGeo.valid = latStr.length() > 0 && lngStr.length() > 0;
        }
    }
    f.close();

    if (bestSsid.length() == 0) return false;
    outSsid = bestSsid;
    outChannel = bestChannel;
    outRssi = bestRssi;
    outGeo = bestGeo;
    return true;
}
