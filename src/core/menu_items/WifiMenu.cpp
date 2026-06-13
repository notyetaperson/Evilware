#include "WifiMenu.h"
#include "core/display.h"
#include "core/settings.h"
#include "core/utils.h"
#include "core/wifi/webInterface.h"
#include "core/wifi/wg.h"
#include "core/wifi/wifi_common.h"
#include "core/wifi/wifi_mac.h"
#include "modules/ethernet/ARPScanner.h"
#include "modules/wifi/ap_info.h"
#include "modules/wifi/clients.h"
#include "modules/wifi/evil_portal.h"
#include "modules/wifi/portal2/portal2_menu.h"
#include "modules/wifi/portal2/portal2_types.h"
#include "modules/wifi/karma_attack.h"
#include "modules/wifi/netcut.h"
#include "modules/wifi/responder.h"
#include "modules/wifi/scan_hosts.h"
#include "modules/wifi/sniffer.h"
#include "modules/ai/attack_advisor.h"
#include "modules/wifi/wifi_atks.h"
#include "modules/achievements/achievements_list.h"

#ifndef LITE_VERSION
#include "modules/pwnagotchi/pwnagotchi.h"
#include "modules/wifi/wifi_recover.h"
#include "modules/wifi/socks4_proxy.h"
#include "modules/wifi/tcp_utils.h"
#endif

extern bool showHiddenNetworks;

static void arpHostScan() {
    bool doScan = true;
    if (!wifiConnected) doScan = wifiConnectMenu();
    if (!doScan) return;

    esp_netif_t *esp_netinterface = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (esp_netinterface == nullptr) {
        Serial.println("Failed to get netif handle");
        displayError("No netif");
        return;
    }
    ARPScanner{esp_netinterface};
}

void WifiMenu::connectionMenu() {
    options.clear();
    if (WiFi.status() != WL_CONNECTED) {
        options.push_back({"Connect STA", [=]() {
                               if (wifiConnectMenu(WIFI_STA)) achievementUnlock(ACH_WIFI_WARRIOR);
                           }});
        options.push_back({"Start Evil AP", [=]() {
                               wifiConnectMenu(WIFI_AP);
                               achievementUnlock(ACH_EVIL_AP);
                               displayInfo("pwd: " + bruceConfig.wifiAp.pwd, true);
                           }});
    }
    if (WiFi.getMode() != WIFI_MODE_NULL) { options.push_back({"Kill WiFi Radio", wifiDisconnect}); }
    if (WiFi.getMode() == WIFI_MODE_STA || WiFi.getMode() == WIFI_MODE_APSTA) {
        options.push_back({"AP Info", displayAPInfo});
    }
    options.push_back({"Back", [this]() { optionsMenu(); }});
    loopOptions(options, MENU_TYPE_SUBMENU, "Connection");
}

void WifiMenu::deauthArsenalMenu() {
    options = {
        {"Full Attack Menu", wifi_atk_menu},
        {"Target AP Picker", wifi_target_atk_scan},
#ifndef LITE_VERSION
        {"Karma Probe Trap", karma_setup},
#endif
        {"Beacon Flood",     beaconAttack},
        {"Deauth Flood",     deauthFloodAttack},
        {"Back",             [this]() { optionsMenu(); }},
    };
    loopOptions(options, MENU_TYPE_SUBMENU, "Deauth Arsenal");
}

void WifiMenu::credentialTrapMenu() {
    options = {
        {"Credential Trap", [=]() { achievementUnlock(ACH_EVIL_PORTAL); EvilPortal(); }},
        {PORTAL2_MODEL_NAME,  [=]() { EvilPortal2(); }},
#ifndef LITE_VERSION
        {"Karma Probe Trap", karma_setup},
#endif
        {"Back", [this]() { optionsMenu(); }},
    };
    loopOptions(options, MENU_TYPE_SUBMENU, "Credential Trap");
}

void WifiMenu::hostKillerMenu() {
    options = {
        {"Host Killer", [=]() { netcutMenu(); }},
        {"ARP Host Scan", arpHostScan},
        {"Back",          [this]() { optionsMenu(); }},
    };
    loopOptions(options, MENU_TYPE_SUBMENU, "Host Killer");
}

void WifiMenu::reconMenu() {
    options = {
        {"AI Advisor",      advisorWifiScanAndAdvise},
#ifndef LITE_VERSION
        {"Packet Sniffer",  sniffer_setup},
        {"Handshake Hunter", sniffer_setup},
#endif
        {"ARP Host Scan",   arpHostScan},
        {"AP Info",         displayAPInfo},
        {"Back",            [this]() { optionsMenu(); }},
    };
    loopOptions(options, MENU_TYPE_SUBMENU, "WiFi Recon");
}

void WifiMenu::harvestMenu() {
#ifndef LITE_VERSION
    options = {
        {"LLMNR Poison",   responder},
        {"Pwn Harvest",    []() { achievementUnlock(ACH_PWN_GRID); brucegotchi_start(); }},
        {"Pass Graveyard", []() { achievementUnlock(ACH_RECOVER_WIFI); wifi_recover_menu(); }},
        {"Back",           [this]() { optionsMenu(); }},
    };
    loopOptions(options, MENU_TYPE_SUBMENU, "Harvest & Poison");
#else
    displayError("Full build required");
#endif
}

void WifiMenu::tunnelMenu() {
#ifndef LITE_VERSION
    options = {
        {"SSH Shell",      lambdaHelper(ssh_setup, String(""))},
        {"Telnet Shell",   telnet_setup},
        {"TCP Listen",     listenTcpPort},
        {"TCP Client",     clientTCP},
        {"SOCKS4 Proxy",   []() { socks4Proxy(1080); }},
        {"WireGuard VPN",  []() { achievementUnlock(ACH_WIRE_GUARD); wg_setup(); }},
        {"Back",           [this]() { optionsMenu(); }},
    };
    loopOptions(options, MENU_TYPE_SUBMENU, "Tunnel & Shell");
#else
    displayError("Full build required");
#endif
}

void WifiMenu::webPanelMenu() {
#ifndef LITE_VERSION
    options = {
        {"Web Panel Menu", []() { achievementUnlock(ACH_WEB_SPY); loopOptionsWebUi(); }},
        {"Web UI (STA)",   [=]() { startWebUi(false); }},
        {"Web UI (AP)",    [=]() { startWebUi(true); }},
        {"Back",           [this]() { optionsMenu(); }},
    };
    loopOptions(options, MENU_TYPE_SUBMENU, "Web Panel");
#else
    displayError("Full build required");
#endif
}

void WifiMenu::optionsMenu() {
    returnToMenu = false;
    options.clear();

    options.push_back({"Connection",      [this]() { connectionMenu(); }});
    options.push_back({"Deauth Arsenal",  [this]() { deauthArsenalMenu(); }});
    options.push_back({"Credential Trap", [this]() { credentialTrapMenu(); }});
    options.push_back({"Host Killer",     [this]() { hostKillerMenu(); }});
    options.push_back({"WiFi Recon",      [this]() { reconMenu(); }});
#ifndef LITE_VERSION
    options.push_back({"Harvest & Poison", [this]() { harvestMenu(); }});
    options.push_back({"Tunnel & Shell",   [this]() { tunnelMenu(); }});
    options.push_back({"Web Panel",        [this]() { webPanelMenu(); }});
#endif
    options.push_back({"Config",          [this]() { configMenu(); }});

    addOptionToMainMenu();
    loopOptions(options, MENU_TYPE_SUBMENU, "WiFi Warfare");
    options.clear();
}

void WifiMenu::configMenu() {
    std::vector<Option> wifiOptions;

    wifiOptions.push_back({"Change MAC", wifiMACMenu});
    wifiOptions.push_back({"Add Evil Wifi", addEvilWifiMenu});
    wifiOptions.push_back({"Remove Evil Wifi", removeEvilWifiMenu});
    wifiOptions.push_back({bruceConfig.TerminalLog ? "SSH/Telnet Log OFF" : "SSH/Telnet Log ON", [this]() {
                               bruceConfig.setTerminalLog(!bruceConfig.TerminalLog);
                               configMenu();
                           }});

    wifiOptions.push_back({"Evil Wifi Settings", [this]() {
                               std::vector<Option> evilOptions;

                               evilOptions.push_back({"Set Gateway IP", setEvilGatewayIp});
                               evilOptions.push_back({"Password Mode", setEvilPasswordMode});
                               evilOptions.push_back({"Rename /creds", setEvilEndpointCreds});
                               evilOptions.push_back({"Allow /creds access", setEvilAllowGetCreds});
                               evilOptions.push_back({"Rename /ssid", setEvilEndpointSsid});
                               evilOptions.push_back({"Allow /ssid access", setEvilAllowSetSsid});
                               evilOptions.push_back({"Display endpoints", setEvilAllowEndpointDisplay});
                               evilOptions.push_back({"Back", [this]() { configMenu(); }});
                               loopOptions(evilOptions, MENU_TYPE_SUBMENU, "Evil Wifi Settings");
                           }});

    {
        String hidden__wifi_option = String("Hidden Networks:") + (showHiddenNetworks ? "ON" : "OFF");
        Option opt(hidden__wifi_option.c_str(), [this]() {
            showHiddenNetworks = !showHiddenNetworks;
            if (showHiddenNetworks) achievementUnlock(ACH_HIDDEN_HUNTER);
            displayInfo(String("Hidden Networks:") + (showHiddenNetworks ? "ON" : "OFF"), true);
            configMenu();
        });
        wifiOptions.push_back(opt);
    }
    wifiOptions.push_back({"Back", [this]() { optionsMenu(); }});
    loopOptions(wifiOptions, MENU_TYPE_SUBMENU, "WiFi Config");
}

void WifiMenu::drawIcon(float scale) {
    clearIconArea();
    int deltaY = scale * 20;
    int radius = scale * 6;

    tft.fillCircle(iconCenterX, iconCenterY + deltaY, radius, bruceConfig.priColor);
    tft.drawArc(
        iconCenterX,
        iconCenterY + deltaY,
        deltaY + radius,
        deltaY,
        130,
        230,
        bruceConfig.priColor,
        bruceConfig.bgColor
    );
    tft.drawArc(
        iconCenterX,
        iconCenterY + deltaY,
        2 * deltaY + radius,
        2 * deltaY,
        130,
        230,
        bruceConfig.priColor,
        bruceConfig.bgColor
    );
}
