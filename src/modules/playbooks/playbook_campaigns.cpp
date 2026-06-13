#ifndef LITE_VERSION

#include "playbook_campaigns.h"
#include <esp_netif.h>
#include "modules/gps/wardriving.h"
#include "modules/rf/rf_scan.h"
#include "modules/rfid/chameleon.h"
#include "modules/rfid/tag_o_matic.h"
#include "modules/wifi/evil_portal.h"
#include "modules/wifi/karma_attack.h"
#include "modules/wifi/portal2/portal2_menu.h"
#include "modules/wifi/responder.h"
#include "modules/wifi/sniffer.h"
#include "modules/wifi/wifi_atks.h"
#include "modules/ai/attack_advisor.h"
#include "modules/ethernet/ARPScanner.h"
#include "core/wifi/wifi_common.h"
#include <globals.h>

extern bool showHiddenNetworks;

static void pbModRfScan() { RFScan(); }
static void pbModTagRead() { TagOMatic(); }
static void pbModTagScan() { TagOMatic(TagOMatic::SCAN_MODE); }
static void pbModChameleon() { Chameleon(); }
static void pbModPortal2() { EvilPortal2(); }
static void pbModEvilPortal() { EvilPortal(); }
static void pbModKarma() { karma_setup(); }
static void pbModResponder() { responder(); }
static void pbModSniffer() { sniffer_setup(); }
static void pbModTargetScan() { wifi_target_atk_scan(); }
static void pbModDeauthFlood() { deauthFloodAttack(); }
static void pbModAdvisor() { advisorWifiScanAndAdvise(); }

static void pbModArpScan() {
    if (!wifiConnected && !wifiConnectMenu()) return;
    esp_netif_t *netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (netif) ARPScanner{netif};
}

void playbookLaunchWardriveWifi() { Wardriving(true, false); }
void playbookLaunchWardriveBoth() { Wardriving(true, true); }

// --- Parking Garage Assessment (18 steps) ---
static const PlaybookStep kParkingSteps[] = {
    {"brief", "Phase 0", "Mission Brief",
     "Parking garage wireless + RF assessment.\nMap APs, remotes, BLE beacons.\nDocument captive portals and gate systems.\nAuthorized testing only.",
     PB_BRIEF, nullptr, false},
    {"auth", "Phase 0", "Authorization Checkpoint",
     "Confirm written authorization for this facility.\nNote garage ID, time window, and scope.",
     PB_CHECKPOINT, nullptr, false},
    {"wifi_recon", "Phase 1", "Passive WiFi Recon",
     "Automated scan of all visible APs.\nResults saved to evidence/wifi_scan.csv",
     PB_WIFI_SCAN, nullptr, false},
    {"advisor_recon", "Phase 1", "AI Recon Analysis",
     "predator-r1 analyzes scan results.\nReport saved to advisor_report.txt",
     PB_ADVISOR_SAVE, nullptr, false},
    {"cp_recon", "Phase 1", "Recon Review Checkpoint",
     "Review wifi_scan.csv and advisor report.\nIdentify guest portals, open APs, and WPA targets.",
     PB_CHECKPOINT, nullptr, false},
    {"wardrive", "Phase 2", "Geotagged Wardrive",
     "Drive/walk all garage levels.\nGPS + WiFi logging to /Evilware/Wardriving.\nESC when coverage complete.",
     PB_WARDRIVE_BOTH, nullptr, false},
    {"snap_wardrive", "Phase 2", "Wardrive Evidence",
     "Checkpoint logged. Link wardrive CSV in final export.",
     PB_EVIDENCE_SNAPSHOT, nullptr, false},
    {"rf_scan", "Phase 2", "Sub-GHz Remote Scan",
     "Capture gate/garage remote signals.\nSave any hits from RF Scan/copy menu.",
     PB_MODULE, pbModRfScan, true},
    {"cp_rf", "Phase 2", "RF Review Checkpoint",
     "Any rolling-code remotes captured?\nNote frequency and protocol for reporting.",
     PB_CHECKPOINT, nullptr, true},
    {"sniff", "Phase 3", "Passive Packet Sniffer",
     "Capture probes and handshakes near entry points.\nRun 5-15 min or until ESC.",
     PB_MODULE, pbModSniffer, true},
    {"target_scan", "Phase 3", "Target AP Survey",
     "Pick strongest WPA targets for follow-up.\nDocument channel and RSSI.",
     PB_MODULE, pbModTargetScan, true},
    {"portal2", "Phase 4", "Evil Portal 2.0 Trap",
     "Clone guest/portal SSID from wardrive.\nEnable geo-tag + exfil in Portal 2 settings.",
     PB_MODULE, pbModPortal2, true},
    {"cp_portal", "Phase 4", "Portal Checkpoint",
     "Any credentials captured?\nVerify geo tags on exfil payload.",
     PB_CHECKPOINT, nullptr, true},
    {"karma", "Phase 4", "Karma Probe Trap",
     "Harvest probe requests from roaming devices.\nOptional if time permits.",
     PB_MODULE, pbModKarma, true},
    {"deauth", "Phase 5", "Deauth Flood Sample",
     "Brief deauth sampling for handshake capture prep.\nESC quickly — avoid disruption.",
     PB_MODULE, pbModDeauthFlood, true},
    {"advisor_final", "Phase 5", "Final AI Assessment",
     "Refresh predator-r1 with latest context.",
     PB_MODULE, pbModAdvisor, true},
    {"export", "Phase 5", "Export Evidence Pack",
     "Finalize manifest + evidence.log.\nCopy /Evilware/Playbooks/<session> from SD.",
     PB_EXPORT_MANIFEST, nullptr, false},
    {"debrief", "Phase 5", "Debrief Checkpoint",
     "Campaign complete. Transfer evidence folder.\nDocument findings and remediation.",
     PB_CHECKPOINT, nullptr, false},
};

// --- Hotel WiFi Audit (16 steps) ---
static const PlaybookStep kHotelSteps[] = {
    {"brief", "Phase 0", "Mission Brief",
     "Hotel guest WiFi security audit.\nMap SSIDs, portals, VLAN leakage, and poison vectors.\nAuthorized assessment only.",
     PB_BRIEF, nullptr, false},
    {"auth", "Phase 0", "Authorization Checkpoint",
     "Confirm property owner authorization.\nRecord property name and test window.",
     PB_CHECKPOINT, nullptr, false},
    {"wifi_scan", "Phase 1", "Lobby WiFi Survey",
     "Scan all hotel SSIDs from lobby.\nAuto-export to evidence.",
     PB_WIFI_SCAN, nullptr, false},
    {"advisor", "Phase 1", "Guest Portal Analysis",
     "AI flags guest/captive/portal SSIDs.\nSaved to advisor_report.txt",
     PB_ADVISOR_SAVE, nullptr, false},
    {"cp_target", "Phase 1", "Target Selection Checkpoint",
     "Identify guest WiFi, conference SSID, and staff VLAN names.\nPick primary portal clone target.",
     PB_CHECKPOINT, nullptr, false},
    {"wardrive", "Phase 2", "Property Wardrive",
     "Walk floors, pool, conference areas.\nWiFi-only wardrive for SSID map.",
     PB_WARDRIVE_WIFI, nullptr, false},
    {"sniffer", "Phase 2", "Probe & Beacon Sniffer",
     "Passive capture near elevators and lobby.\nLook for hidden staff SSIDs.",
     PB_MODULE, pbModSniffer, true},
    {"responder", "Phase 3", "LLMNR/NBT-NS Responder",
     "If on guest LAN, run responder for hash capture.\nRequires network association.",
     PB_MODULE, pbModResponder, true},
    {"portal2", "Phase 3", "Captive Portal Clone",
     "Evil Portal 2.0 with auto-template.\nUse wardrive session for SSID pick.",
     PB_MODULE, pbModPortal2, false},
    {"cp_mid", "Phase 3", "Mid-Campaign Checkpoint",
     "Pause for battery/heat check.\nReview cred captures so far.",
     PB_CHECKPOINT, nullptr, false},
    {"arp", "Phase 4", "LAN Host Discovery",
     "ARP scan if connected to guest WiFi.\nMaps stations for MITM follow-up.",
     PB_MODULE, pbModArpScan, true},
    {"evil_portal", "Phase 4", "Legacy Portal Trap",
     "Secondary credential trap with custom HTML.\nOptional A/B test vs Portal 2.",
     PB_MODULE, pbModEvilPortal, true},
    {"snap", "Phase 4", "Harvest Evidence Snapshot",
     "Log checkpoint before final export.",
     PB_EVIDENCE_SNAPSHOT, nullptr, false},
    {"advisor_final", "Phase 5", "Final AI Report",
     "predator-r1 post-campaign recommendations.",
     PB_MODULE, pbModAdvisor, true},
    {"export", "Phase 5", "Export Evidence Pack",
     "Package all session artifacts for reporting.",
     PB_EXPORT_MANIFEST, nullptr, false},
    {"debrief", "Phase 5", "Debrief Checkpoint",
     "Transfer evidence. Summarize guest WiFi risks.",
     PB_CHECKPOINT, nullptr, false},
};

// --- Office Badge Clone + Test (18 steps) ---
static const PlaybookStep kBadgeSteps[] = {
    {"brief", "Phase 0", "Mission Brief",
     "Office badge clone and physical access test.\nRead HF/LF badge, emulate, verify reader.\nThen test adjacent wireless attack surface.\nAuthorized red-team only.",
     PB_BRIEF, nullptr, false},
    {"auth", "Phase 0", "Physical Auth Checkpoint",
     "Confirm written authorization for badge cloning.\nDocument facility and badge owner consent.",
     PB_CHECKPOINT, nullptr, false},
    {"read_badge", "Phase 1", "Read Access Badge",
     "Present badge to RFID reader.\nSteal Tag / Read mode — save dump to /Evilware/RFID.",
     PB_MODULE, pbModTagRead, false},
    {"snap_read", "Phase 1", "Badge Dump Evidence",
     "Evidence snapshot after read.",
     PB_EVIDENCE_SNAPSHOT, nullptr, false},
    {"cp_clone", "Phase 1", "Clone Approval Checkpoint",
     "Verify dump is complete.\nConfirm clone to emulator is authorized.",
     PB_CHECKPOINT, nullptr, false},
    {"chameleon", "Phase 2", "Emulator Setup",
     "Load dump to Chameleon Ultra.\nConfigure HF or LF slot for target reader.",
     PB_MODULE, pbModChameleon, false},
    {"tag_scan", "Phase 2", "Verify Clone",
     "Scan tags mode — confirm UID and sectors match.",
     PB_MODULE, pbModTagScan, true},
    {"cp_reader", "Phase 2", "Reader Test Checkpoint",
     "Test emulated badge on physical reader.\nLog pass/fail in evidence notes.",
     PB_CHECKPOINT, nullptr, false},
    {"wifi_base", "Phase 3", "Office WiFi Baseline",
     "Scan corporate/guest SSIDs near lobby.",
     PB_WIFI_SCAN, nullptr, false},
    {"advisor_wifi", "Phase 3", "Wireless Risk Analysis",
     "AI assessment of office wireless exposure.",
     PB_ADVISOR_SAVE, nullptr, false},
    {"arp", "Phase 3", "Corp LAN ARP Scan",
     "If on guest/corp WiFi, enumerate hosts.",
     PB_MODULE, pbModArpScan, true},
    {"portal", "Phase 4", "Guest Portal Test",
     "Evil Portal 2.0 on office guest SSID.\nTests captive portal weakness.",
     PB_MODULE, pbModPortal2, true},
    {"wardrive_ble", "Phase 4", "BLE Wardrive",
     "Log BLE beacons near access points.\nWiFi+BLE wardrive pass.",
     PB_WARDRIVE_BOTH, nullptr, true},
    {"rf_scan", "Phase 4", "Door Remote Scan",
     "Capture RF remotes near door controllers.",
     PB_MODULE, pbModRfScan, true},
    {"karma", "Phase 5", "Probe Harvest",
     "Karma trap for employee device probes.",
     PB_MODULE, pbModKarma, true},
    {"advisor_final", "Phase 5", "Final AI Assessment",
     "predator-r1 full-surface report.",
     PB_MODULE, pbModAdvisor, true},
    {"export", "Phase 5", "Export Evidence Pack",
     "Badge dumps, wireless logs, and session manifest.",
     PB_EXPORT_MANIFEST, nullptr, false},
    {"debrief", "Phase 5", "Remediation Checkpoint",
     "Document badge clone result and wireless findings.\nRecommend fixes to client.",
     PB_CHECKPOINT, nullptr, false},
};

const PlaybookDef PLAYBOOKS[] = {
    {"parking_garage",
     "Parking Garage Assessment",
     "Multi-floor garage wireless + RF + portal assessment",
     "2-4 hours",
     kParkingSteps,
     sizeof(kParkingSteps) / sizeof(kParkingSteps[0])},
    {"hotel_wifi",
     "Hotel WiFi Audit",
     "Guest portal, LAN poison, and captive portal campaign",
     "3-5 hours",
     kHotelSteps,
     sizeof(kHotelSteps) / sizeof(kHotelSteps[0])},
    {"office_badge",
     "Office Badge Clone + Test",
     "RFID clone, reader test, and office wireless surface",
     "2-4 hours",
     kBadgeSteps,
     sizeof(kBadgeSteps) / sizeof(kBadgeSteps[0])},
};

const int PLAYBOOK_COUNT = sizeof(PLAYBOOKS) / sizeof(PLAYBOOKS[0]);

#endif
