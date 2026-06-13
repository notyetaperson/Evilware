#ifndef LITE_VERSION

#include "playbook_engine.h"
#include "playbook_campaigns.h"
#include "modules/achievements/achievements_list.h"
#include "core/display.h"
#include "core/mykeyboard.h"
#include "core/sd_functions.h"
#include "core/wifi/wifi_common.h"
#include "evilware_paths.h"
#include "modules/ai/attack_advisor.h"
#include <WiFi.h>
#include <globals.h>

extern const int PLAYBOOK_COUNT;
extern const PlaybookDef PLAYBOOKS[];

static String playbookTimestamp() {
    unsigned long s = millis() / 1000;
    unsigned long h = s / 3600;
    unsigned long m = (s % 3600) / 60;
    unsigned long sec = s % 60;
    return String(h) + "h" + String(m) + "m" + String(sec) + "s";
}

static String playbookSessionStamp() {
    char buf[20];
    snprintf(buf, sizeof(buf), "%lu", (unsigned long)millis());
    return String(buf);
}

bool playbookInitSession(PlaybookSession &session, const PlaybookDef &def) {
    FS *fs = nullptr;
    if (!getFsStorage(fs)) {
        displayError("No storage for evidence", true);
        return false;
    }

    session.fs = fs;
    session.playbookId = def.id;
    session.playbookTitle = def.title;
    session.sessionId = def.id + String("_") + playbookSessionStamp();
    session.evidenceDir = String(EVILWARE_DIR_PLAYBOOKS) + "/" + session.sessionId;
    session.startedMs = millis();
    session.stepIndex = 0;
    session.stepsCompleted = 0;
    session.aborted = false;

    evilwareEnsureDir(*fs, EVILWARE_FS_ROOT);
    evilwareEnsureDir(*fs, EVILWARE_DIR_PLAYBOOKS);
    evilwareEnsureDir(*fs, session.evidenceDir.c_str());

    File mf = fs->open(session.evidenceDir + "/manifest.txt", FILE_WRITE);
    if (mf) {
        mf.println("playbook=" + session.playbookId);
        mf.println("title=" + session.playbookTitle);
        mf.println("session=" + session.sessionId);
        mf.println("started_ms=" + String(session.startedMs));
        mf.close();
    }

    playbookLog(session, "SESSION_START", def.subtitle);
    return true;
}

void playbookLog(PlaybookSession &session, const char *event, const String &detail) {
    if (!session.fs) return;
    File log = session.fs->open(session.evidenceDir + "/evidence.log", FILE_APPEND);
    if (!log) return;
    log.print(String(millis() - session.startedMs));
    log.print("ms ");
    log.print(event);
    if (detail.length() > 0) {
        log.print(" | ");
        log.print(detail);
    }
    log.println();
    log.close();
}

static bool playbookAbortConfirm() {
    options = {
        {"Abort campaign", []() {}},
        {"Resume step",    []() {}},
    };
    const int sel = loopOptions(options, MENU_TYPE_SUBMENU, "Abort?");
    return sel == 0;
}

static PlaybookStepResult playbookPromptCheckpoint(
    const PlaybookStep &step, bool skippable, PlaybookSession &session
) {
    drawMainBorderWithTitle(step.title);
    tft.setTextSize(FP);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setCursor(10, 40);
    if (step.phase && step.phase[0]) {
        tft.setTextColor(bruceConfig.secColor, bruceConfig.bgColor);
        padprintln(String("[") + step.phase + "]");
        tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    }
    padprintln(step.detail);

    tft.setCursor(10, tftHeight - 50);
    tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
    padprintln("Sel=Continue  ESC=Abort");

    while (true) {
        if (check(EscPress)) {
            if (playbookAbortConfirm()) {
                session.aborted = true;
                playbookLog(session, "ABORT", step.id);
                return PB_STEP_ABORT;
            }
            continue;
        }
        if (check(SelPress)) {
            check(SelPress);
            return PB_STEP_OK;
        }
        if (skippable && check(NextPress)) {
            check(NextPress);
            playbookLog(session, "SKIP", step.id);
            return PB_STEP_SKIP;
        }
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
}

static bool playbookWifiScan(PlaybookSession &session) {
    displayTextLine("Playbook: scanning WiFi...");
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(100);
    WiFi.scanDelete();
    const int nets = WiFi.scanNetworks(false, true);

    String path = session.evidenceDir + "/wifi_scan.csv";
    File f = session.fs->open(path, FILE_WRITE);
    if (f) {
        f.println("SSID,BSSID,Channel,RSSI,Auth");
        for (int i = 0; i < nets; i++) {
            String ssid = WiFi.SSID(i);
            if (ssid.length() == 0) ssid = "<hidden>";
            String auth;
            switch (WiFi.encryptionType(i)) {
                case WIFI_AUTH_OPEN: auth = "Open"; break;
                case WIFI_AUTH_WEP: auth = "WEP"; break;
                case WIFI_AUTH_WPA_PSK: auth = "WPA"; break;
                case WIFI_AUTH_WPA2_PSK: auth = "WPA2"; break;
                case WIFI_AUTH_WPA_WPA2_PSK: auth = "WPA/WPA2"; break;
                case WIFI_AUTH_WPA2_ENTERPRISE: auth = "Enterprise"; break;
                default: auth = "Other"; break;
            }
            f.printf(
                "%s,%s,%d,%d,%s\n", ssid.c_str(), WiFi.BSSIDstr(i).c_str(), WiFi.channel(i), WiFi.RSSI(i),
                auth.c_str()
            );
        }
        f.close();
    }

    advisorCaptureWifiScan();
    playbookLog(session, "WIFI_SCAN", String(nets) + " APs -> wifi_scan.csv");
    WiFi.scanDelete();
    displayInfo(String("Logged ") + nets + " networks", true);
    return true;
}

static bool playbookAdvisorSave(PlaybookSession &session) {
    if (!advisorHasContext()) {
        playbookLog(session, "ADVISOR", "no context");
        return false;
    }

    const AdvisorContext &ctx = advisorGetContext();
    const auto suggestions = advisorInfer(ctx);
    String path = session.evidenceDir + "/advisor_report.txt";
    File f = session.fs->open(path, FILE_WRITE);
    if (!f) return false;

    f.println("model=" ADVISOR_MODEL_NAME);
    f.println("captured_ms=" + String(ctx.capturedMs));
    if (ctx.kind == ADV_SCAN_WIFI) {
        f.println("wifi_aps=" + String(ctx.wifiApCount));
        f.println("wifi_open=" + String(ctx.wifiOpenCount));
        f.println("wifi_wep=" + String(ctx.wifiWepCount));
        f.println("wifi_wpa2=" + String(ctx.wifiWpa2Count));
        f.println("wifi_enterprise=" + String(ctx.wifiEnterpriseCount));
        f.println("wifi_hidden=" + String(ctx.wifiHiddenCount));
        f.println("wifi_best_ssid=" + ctx.wifiBestSsid);
        f.println("wifi_best_rssi=" + String(ctx.wifiBestRssi));
    } else if (ctx.kind == ADV_SCAN_ARP) {
        f.println("arp_hosts=" + String(ctx.arpHostCount));
    } else if (ctx.kind == ADV_SCAN_BLE) {
        f.println("ble_devices=" + String(ctx.bleDeviceCount));
    }

    f.println("---suggestions---");
    for (const auto &s : suggestions) {
        f.printf("[%u] %s\n", s.score, s.title.c_str());
        f.println("  " + s.reasoning);
        f.println("  -> " + s.menuPath);
    }
    f.close();

    playbookLog(session, "ADVISOR_SAVE", String(suggestions.size()) + " suggestions");
    return true;
}

static bool playbookEvidenceSnapshot(PlaybookSession &session, const PlaybookStep &step) {
    String path = session.evidenceDir + "/checkpoints.txt";
    File f = session.fs->open(path, FILE_APPEND);
    if (f) {
        f.println(String(millis() - session.startedMs) + "ms CHECKPOINT " + step.id + " | " + step.title);
        f.close();
    }
    playbookLog(session, "SNAPSHOT", step.id);
    return true;
}

static PlaybookStepResult playbookRunModule(
    PlaybookSession &session, const PlaybookStep &step, void (*fn)()
) {
    drawMainBorderWithTitle(step.title);
    tft.setTextSize(FP);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setCursor(10, 40);
    padprintln(step.detail);
    tft.setCursor(10, tftHeight - 50);
    tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
    padprintln("Sel=Launch module");

    while (true) {
        if (check(EscPress)) {
            if (playbookAbortConfirm()) {
                session.aborted = true;
                playbookLog(session, "ABORT", step.id);
                return PB_STEP_ABORT;
            }
            continue;
        }
        if (step.skippable && check(NextPress)) {
            check(NextPress);
            playbookLog(session, "SKIP", step.id);
            return PB_STEP_SKIP;
        }
        if (check(SelPress)) {
            check(SelPress);
            break;
        }
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }

    playbookLog(session, "MODULE_START", step.id);
    returnToMenu = false;
    fn();
    playbookLog(session, "MODULE_END", step.id);

    options = {
        {"Step complete", []() {}},
        {"Retry module",  []() {}},
        {"Abort campaign", []() {}},
    };
    const int done = loopOptions(options, MENU_TYPE_SUBMENU, "Module finished");
    if (done == 2) {
        session.aborted = true;
        return PB_STEP_ABORT;
    }
    if (done == 1) return playbookRunModule(session, step, fn);
    return PB_STEP_OK;
}

void playbookExportManifest(PlaybookSession &session) {
    if (!session.fs) return;

    String path = session.evidenceDir + "/export_summary.txt";
    File f = session.fs->open(path, FILE_WRITE);
    if (!f) return;

    f.println("=== Operation Playbook Export ===");
    f.println("playbook=" + session.playbookId);
    f.println("title=" + session.playbookTitle);
    f.println("session=" + session.sessionId);
    f.println("duration=" + playbookTimestamp());
    f.println("steps_completed=" + String(session.stepsCompleted));
    f.println("aborted=" + String(session.aborted ? "true" : "false"));
    f.println("evidence_dir=" + session.evidenceDir);
    f.println("");
    f.println("Files:");
    f.println("  evidence.log");
    f.println("  manifest.txt");
    f.println("  wifi_scan.csv (if recon ran)");
    f.println("  advisor_report.txt (if advisor ran)");
    f.println("  checkpoints.txt");
    f.println("");
    f.println("Copy this folder from SD for reporting.");
    f.close();

    File mf = session.fs->open(session.evidenceDir + "/manifest.txt", FILE_APPEND);
    if (mf) {
        mf.println("ended_ms=" + String(millis()));
        mf.println("completed=" + String(session.stepsCompleted));
        mf.println("aborted=" + String(session.aborted ? "1" : "0"));
        mf.close();
    }

    playbookLog(session, "EXPORT", session.evidenceDir);
}

PlaybookStepResult playbookRunStep(PlaybookSession &session, const PlaybookStep &step) {
    drawMainBorderWithTitle("Operation Playbook");
    tft.setTextSize(FP);
    tft.setTextColor(bruceConfig.secColor, bruceConfig.bgColor);
    tft.setCursor(10, 28);
    padprint(session.playbookTitle);
    tft.setCursor(10, 42);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    padprint(String("Step ") + (session.stepIndex + 1) + ": ");
    tft.println(step.title);

    switch (step.kind) {
        case PB_BRIEF:
            return playbookPromptCheckpoint(step, false, session);

        case PB_CHECKPOINT:
            return playbookPromptCheckpoint(step, step.skippable, session);

        case PB_WIFI_SCAN:
            if (!playbookWifiScan(session)) displayError("WiFi scan failed", true);
            return PB_STEP_OK;

        case PB_ADVISOR_SAVE:
            if (!playbookAdvisorSave(session)) displayInfo("No advisor data yet", true);
            return PB_STEP_OK;

        case PB_MODULE:
            if (step.moduleFn) return playbookRunModule(session, step, step.moduleFn);
            return PB_STEP_OK;

        case PB_WARDRIVE_WIFI:
        case PB_WARDRIVE_BOTH: {
            PlaybookStepResult r = playbookPromptCheckpoint(step, step.skippable, session);
            if (r != PB_STEP_OK) return r;
            playbookLog(session, "WARDRIVE_START", step.id);
            returnToMenu = false;
            if (step.kind == PB_WARDRIVE_WIFI) playbookLaunchWardriveWifi();
            else playbookLaunchWardriveBoth();
            playbookLog(session, "WARDRIVE_END", step.id);
            return PB_STEP_OK;
        }

        case PB_EVIDENCE_SNAPSHOT:
            playbookEvidenceSnapshot(session, step);
            return PB_STEP_OK;

        case PB_EXPORT_MANIFEST:
            playbookExportManifest(session);
            displaySuccess("Evidence exported:\n" + session.evidenceDir, true);
            return PB_STEP_OK;

        default: return PB_STEP_OK;
    }
}

bool playbookRunCampaign(const PlaybookDef &def) {
    PlaybookSession session;
    if (!playbookInitSession(session, def)) return false;

    displayInfo(
        String(def.title) + "\n\n" + def.subtitle + "\nEst: " + def.estDuration + "\n\nSel to begin",
        true
    );

    for (int i = 0; i < def.stepCount; i++) {
        session.stepIndex = i;
        const PlaybookStep &step = def.steps[i];

        PlaybookStepResult result = playbookRunStep(session, step);
        if (result == PB_STEP_ABORT) {
            session.aborted = true;
            break;
        }
        if (result != PB_STEP_SKIP) session.stepsCompleted++;

        if (check(EscPress) && playbookAbortConfirm()) {
            session.aborted = true;
            break;
        }
    }

    if (!session.aborted) playbookExportManifest(session);

    achievementOnPlaybookEnd(def.id, !session.aborted, true);
    if (session.aborted) achievementUnlock(ACH_PLAYBOOK_ABORT);

    String msg = session.aborted ? "Campaign aborted" : "Campaign complete";
    msg += "\n" + String(session.stepsCompleted) + " steps";
    msg += "\n" + session.evidenceDir;
    displayInfo(msg, true);
    return !session.aborted;
}

void playbooksMenu() {
    while (true) {
        options = {};
        for (int i = 0; i < PLAYBOOK_COUNT; i++) {
            const PlaybookDef &p = PLAYBOOKS[i];
            String label = String(p.title) + " (" + p.estDuration + ")";
            options.push_back({label, [i]() { playbookRunCampaign(PLAYBOOKS[i]); }});
        }
        options.push_back({"Back", []() {}});

        const int sel = loopOptions(options, MENU_TYPE_SUBMENU, "Operation Playbooks");
        if (sel == -1 || sel == (int)options.size() - 1) return;
    }
}

#else

#include "playbook_engine.h"
#include "core/display.h"

void playbooksMenu() { displayError("Full build required", true); }

#endif
