#include "attack_advisor.h"
#include "modules/achievements/achievements_list.h"

#include "core/display.h"
#include "core/utils.h"
#include <globals.h>
#include "core/scrollableTextArea.h"
#include "core/ui_style.h"
#include "core/wifi/wifi_common.h"
#include <WiFi.h>
#include <algorithm>

static AdvisorContext g_ctx;
static bool g_hasContext = false;

void advisorResetContext() {
    g_ctx = AdvisorContext{};
    g_hasContext = false;
}

static String authLabel(wifi_auth_mode_t auth) {
    switch (auth) {
        case WIFI_AUTH_OPEN: return "Open";
        case WIFI_AUTH_WEP: return "WEP";
        case WIFI_AUTH_WPA_PSK: return "WPA/PSK";
        case WIFI_AUTH_WPA2_PSK: return "WPA2/PSK";
        case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2";
        case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-ENT";
        default: return "Unknown";
    }
}

static bool looksLikeGuestPortal(const String &ssid) {
    String s = ssid;
    s.toLowerCase();
    return s.indexOf("guest") >= 0 || s.indexOf("free") >= 0 || s.indexOf("portal") >= 0 ||
           s.indexOf("public") >= 0 || s.indexOf("hotspot") >= 0;
}

void advisorCaptureWifiScan() {
    AdvisorContext ctx;
    ctx.kind = ADV_SCAN_WIFI;
    ctx.capturedMs = millis();

    const int nets = WiFi.scanComplete();
    if (nets <= 0) {
        g_ctx = ctx;
        g_hasContext = true;
        return;
    }

    ctx.wifiApCount = nets;
    std::vector<String> ssids;

    for (int i = 0; i < nets; i++) {
        const wifi_auth_mode_t auth = static_cast<wifi_auth_mode_t>(WiFi.encryptionType(i));
        const int32_t rssi = WiFi.RSSI(i);
        String ssid = WiFi.SSID(i);
        if (ssid.length() == 0) {
            ctx.wifiHiddenCount++;
            ssid = WiFi.BSSIDstr(i);
        }

        ssids.push_back(ssid);

        switch (auth) {
            case WIFI_AUTH_OPEN: ctx.wifiOpenCount++; break;
            case WIFI_AUTH_WEP: ctx.wifiWepCount++; break;
            case WIFI_AUTH_WPA2_PSK:
            case WIFI_AUTH_WPA_PSK:
            case WIFI_AUTH_WPA_WPA2_PSK: ctx.wifiWpa2Count++; break;
            case WIFI_AUTH_WPA2_ENTERPRISE: ctx.wifiEnterpriseCount++; break;
            default: break;
        }

        if (rssi > ctx.wifiBestRssi) {
            ctx.wifiBestRssi = rssi;
            ctx.wifiBestSsid = ssid;
            ctx.wifiBestAuth = authLabel(auth);
        }
    }

    std::sort(ssids.begin(), ssids.end());
    int dupGroups = 0;
    for (size_t i = 1; i < ssids.size(); i++) {
        if (ssids[i] == ssids[i - 1]) {
            dupGroups++;
            while (i + 1 < ssids.size() && ssids[i + 1] == ssids[i]) i++;
        }
    }
    ctx.wifiDuplicateSsidGroups = dupGroups;

    g_ctx = ctx;
    g_hasContext = true;
}

void advisorCaptureArpScan(int hostCount) {
    g_ctx.kind = ADV_SCAN_ARP;
    g_ctx.capturedMs = millis();
    g_ctx.arpHostCount = hostCount;
    g_hasContext = true;
}

void advisorCaptureBleScan(int deviceCount) {
    g_ctx.kind = ADV_SCAN_BLE;
    g_ctx.capturedMs = millis();
    g_ctx.bleDeviceCount = deviceCount;
    g_hasContext = true;
}

bool advisorHasContext() { return g_hasContext && g_ctx.kind != ADV_SCAN_NONE; }

const AdvisorContext &advisorGetContext() { return g_ctx; }

static void pushSuggestion(
    std::vector<AdvisorSuggestion> &out, uint8_t score, const String &title, const String &reasoning,
    const String &menuPath
) {
    AdvisorSuggestion s;
    s.score = score;
    s.title = title;
    s.reasoning = reasoning;
    s.menuPath = menuPath;
    out.push_back(s);
}

std::vector<AdvisorSuggestion> advisorInfer(const AdvisorContext &ctx) {
    std::vector<AdvisorSuggestion> out;

    if (ctx.kind == ADV_SCAN_WIFI) {
        if (ctx.wifiApCount == 0) {
            pushSuggestion(
                out, 70, "Rescan environment",
                "No APs in last scan. Move closer or enable hidden SSID scan.",
                "WiFi > Deauth Arsenal > Target AP Picker"
            );
            return out;
        }

        if (ctx.wifiOpenCount > 0) {
            pushSuggestion(
                out, 92, "Open network entry",
                "Found " + String(ctx.wifiOpenCount) + " open AP(s). Join and run ARP Host Scan or Sniffer.",
                "WiFi > WiFi Recon > ARP Host Scan"
            );
        }

        if (ctx.wifiWepCount > 0) {
            pushSuggestion(
                out, 88, "WEP deauth + capture",
                String(ctx.wifiWepCount) + " WEP network(s) detected. Legacy crypto — deauth then crack IVs.",
                "WiFi > Deauth Arsenal > Deauth Flood"
            );
        }

        if (ctx.wifiDuplicateSsidGroups > 0) {
            pushSuggestion(
                out, 86, "Karma / probe trap",
                "Duplicate SSIDs suggest roaming or mesh. Karma Probe Trap may harvest probe requests.",
                "WiFi > Deauth Arsenal > Karma Probe Trap"
            );
        }

        if (ctx.wifiBestRssi > -55 && ctx.wifiBestSsid.length() > 0 &&
            (ctx.wifiBestAuth.indexOf("WPA") >= 0 || ctx.wifiBestAuth.indexOf("PSK") >= 0)) {
            pushSuggestion(
                out, 84, "Handshake hunt on " + ctx.wifiBestSsid,
                "Strong signal (" + String(ctx.wifiBestRssi) + " dBm) on " + ctx.wifiBestAuth +
                    ". Deauth target AP then capture handshake.",
                "WiFi > WiFi Recon > Handshake Hunter"
            );
        }

        if (looksLikeGuestPortal(ctx.wifiBestSsid) || ctx.wifiOpenCount > 0) {
            pushSuggestion(
                out, 80, "Credential trap clone",
                "Guest/portal-style SSID nearby. Clone with Evil Portal for captive login harvest.",
                "WiFi > Credential Trap"
            );
        }

        if (ctx.wifiHiddenCount > 0) {
            pushSuggestion(
                out, 76, "Hidden SSID discovery",
                String(ctx.wifiHiddenCount) + " hidden network(s). Sniff beacons/probes to recover names.",
                "WiFi > WiFi Recon > Packet Sniffer"
            );
        }

        if (ctx.wifiEnterpriseCount > 0) {
            pushSuggestion(
                out, 72, "Enterprise bypass pivot",
                "WPA2-Enterprise present. Skip PSK attacks — try LLMNR/NBT-NS poison on LAN.",
                "WiFi > Harvest & Poison > LLMNR Poison"
            );
        }

        if (ctx.wifiWpa2Count >= 3) {
            pushSuggestion(
                out, 68, "Targeted AP attack",
                String(ctx.wifiWpa2Count) + " WPA networks. Pick strongest from Target AP Picker.",
                "WiFi > Deauth Arsenal > Target AP Picker"
            );
        }

        pushSuggestion(
            out, 55, "Passive wardriving log",
            "Log BSSIDs/channels for offline analysis and later targeted runs.",
            "GPS > Wardriving"
        );
    } else if (ctx.kind == ADV_SCAN_ARP) {
        if (ctx.arpHostCount == 0) {
            pushSuggestion(
                out, 65, "Rescan LAN",
                "No hosts in ARP table. Retry scan or verify you are on the target subnet.",
                "WiFi > WiFi Recon > ARP Host Scan"
            );
            return out;
        }

        if (ctx.arpHostCount >= 8) {
            pushSuggestion(
                out, 90, "Mass host disruption",
                String(ctx.arpHostCount) + " hosts live. Netcut can drop multiple stations at once.",
                "WiFi > Host Killer > Host Killer"
            );
        }

        pushSuggestion(
            out, 85, "ARP spoof / MITM",
            "Pick gateway + victim from host list. Spoof ARP to intercept traffic.",
            "WiFi > WiFi Recon > ARP Host Scan"
        );

        if (ctx.arpHostCount <= 4) {
            pushSuggestion(
                out, 78, "Station deauth",
                "Small LAN — isolate one host with targeted deauth then sniff.",
                "WiFi > Host Killer > ARP Host Scan"
            );
        }

        pushSuggestion(
            out, 70, "Credential harvest",
            "On-segment poisoners (LLMNR/NBT-NS) often yield hashes on busy LANs.",
            "WiFi > Harvest & Poison > LLMNR Poison"
        );
    } else if (ctx.kind == ADV_SCAN_BLE) {
        if (ctx.bleDeviceCount == 0) {
            pushSuggestion(out, 60, "BLE rescan", "No BLE devices cached. Run a fresh BLE scan.", "BLE > Scan");
        } else {
            pushSuggestion(
                out, 82, "BLE spam / pairing flood",
                String(ctx.bleDeviceCount) + " devices seen. Apple/Android spam may trigger popups.",
                "BLE > Spam Arsenal"
            );
            pushSuggestion(
                out, 74, "BLE wardriving",
                "Log BLE beacons alongside WiFi for correlation.",
                "GPS > Wardriving"
            );
        }
    }

    std::sort(out.begin(), out.end(), [](const AdvisorSuggestion &a, const AdvisorSuggestion &b) {
        return a.score > b.score;
    });

    if (out.size() > 6) out.resize(6);
    return out;
}

void advisorShowThinking(unsigned long ms) {
    drawMainBorder(true);
    const unsigned long start = millis();
    int frame = 0;
    while (millis() - start < ms) {
        tft.fillRect(10, tftHeight / 2 - 20, tftWidth - 20, 40, bruceConfig.bgColor);
        tft.setTextSize(FM);
        tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
        tft.drawCentreString(ADVISOR_MODEL_NAME, tftWidth / 2, tftHeight / 2 - 14, 1);
        tft.setTextSize(FP);
        tft.setTextColor(UI_MUTED_COLOR, bruceConfig.bgColor);
        String dots = "reasoning";
        for (int i = 0; i < (frame % 4); i++) dots += ".";
        tft.drawCentreString(dots, tftWidth / 2, tftHeight / 2 + 2, 1);
        frame++;
        delay(180);
        if (check(AnyKeyPress)) break;
    }
}

static String scanKindLabel(AdvisorScanKind kind) {
    switch (kind) {
        case ADV_SCAN_WIFI: return "WiFi";
        case ADV_SCAN_ARP: return "ARP/LAN";
        case ADV_SCAN_BLE: return "BLE";
        default: return "None";
    }
}

void advisorShowReport(const AdvisorContext &ctx, const std::vector<AdvisorSuggestion> &suggestions) {
    ScrollableTextArea area("Attack Advisor");
    area.addLine(String(ADVISOR_MODEL_NAME) + "  [on-device]");
    area.addLine("Scan: " + scanKindLabel(ctx.kind));
    area.addLine("");

    if (ctx.kind == ADV_SCAN_WIFI) {
        area.addLine("APs: " + String(ctx.wifiApCount) + "  open:" + String(ctx.wifiOpenCount) +
                     "  wep:" + String(ctx.wifiWepCount));
        if (ctx.wifiBestSsid.length() > 0) {
            area.addLine("Strongest: " + ctx.wifiBestSsid + " (" + String(ctx.wifiBestRssi) + " dBm)");
        }
    } else if (ctx.kind == ADV_SCAN_ARP) {
        area.addLine("Hosts: " + String(ctx.arpHostCount));
    } else if (ctx.kind == ADV_SCAN_BLE) {
        area.addLine("BLE devices: " + String(ctx.bleDeviceCount));
    }

    area.addLine("");
    if (suggestions.empty()) {
        area.addLine("No suggestions for this scan.");
        area.addLine("Try a different recon pass.");
    } else {
        area.addLine("NEXT STEPS:");
        area.addLine("");
        for (size_t i = 0; i < suggestions.size(); i++) {
            const auto &s = suggestions[i];
            area.addLine(String(i + 1) + ". [" + String(s.score) + "%] " + s.title);
            area.addLine("   " + s.reasoning);
            area.addLine("   -> " + s.menuPath);
            area.addLine("");
        }
    }
    area.show();
}

void advisorShowFromLastContext() {
    if (!advisorHasContext()) {
        displayError("No scan cached.\nRun WiFi/ARP scan first.", true);
        return;
    }
    advisorShowThinking();
    advisorShowReport(g_ctx, advisorInfer(g_ctx));
}

void advisorWifiScanAndAdvise() {
    displayTextLine("Scanning WiFi...");
    WiFi.scanDelete();
    const int nets = WiFi.scanNetworks(false, true);
    if (nets <= 0) {
        displayError("No networks found", true);
        return;
    }
    advisorCaptureWifiScan();
    advisorShowThinking();
    advisorShowReport(g_ctx, advisorInfer(g_ctx));
    achievementOnAdvisorUsed();
    WiFi.scanDelete();
}

void advisorMenu() {
    std::vector<Option> options = {
        {"WiFi Scan + Advise", advisorWifiScanAndAdvise},
        {"Analyze Last Scan",  []() {
             advisorShowFromLastContext();
             achievementOnAdvisorUsed();
         }},
        {"Clear Context",      advisorResetContext},
        {"About " ADVISOR_MODEL_NAME,
         []() {
             ScrollableTextArea area("predator-r1");
             area.addLine(ADVISOR_MODEL_NAME " — on-device attack advisor.");
             area.addLine("");
             area.addLine("Runs locally on the ESP32. No cloud.");
             area.addLine("Uses scan features + heuristics to");
             area.addLine("rank next steps after WiFi, ARP,");
             area.addLine("or BLE recon.");
             area.addLine("");
             area.addLine("Tip: run a scan first, then open");
             area.addLine("Analyze Last Scan from any menu.");
             area.show();
         }},
    };
    addOptionToMainMenu();
    loopOptions(options, MENU_TYPE_SUBMENU, "Attack Advisor");
}
