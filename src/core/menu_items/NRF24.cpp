#include "NRF24.h"
#include "core/display.h"
#include "core/utils.h"
#include "modules/NRF24/nrf_common.h"
#include "modules/NRF24/nrf_jammer.h"
#include "modules/NRF24/nrf_mousejack.h"
#include "modules/achievements/achievements_list.h"
#include "modules/NRF24/nrf_spectrum.h"
#if !defined(LITE_VERSION)
#include "modules/NRF24/nrf_jammer_api.h"
#endif

void NRF24Menu::jamArsenalMenu() {
    options = {
        {"Jammer Menu (All)", nrf_jammer},
        {"Full Spectrum",     [=]() { nrf_jammer_mode(NRF_JAM_FULL); }},
        {"WiFi 2.4GHz",       [=]() { nrf_jammer_mode(NRF_JAM_WIFI); }},
        {"BLE Data Ch",       [=]() { nrf_jammer_mode(NRF_JAM_BLE); }},
        {"BLE Advertising",   [=]() { nrf_jammer_mode(NRF_JAM_BLE_ADV); }},
        {"BT Classic FHSS",   [=]() { nrf_jammer_mode(NRF_JAM_BLUETOOTH); }},
        {"USB Dongles",       [=]() { nrf_jammer_mode(NRF_JAM_USB); }},
        {"Video / FPV",       [=]() { nrf_jammer_mode(NRF_JAM_VIDEO); }},
        {"RC Controllers",    [=]() { nrf_jammer_mode(NRF_JAM_RC); }},
        {"Zigbee",            [=]() { nrf_jammer_mode(NRF_JAM_ZIGBEE); }},
        {"Drone FHSS",        [=]() { nrf_jammer_mode(NRF_JAM_DRONE); }},
        {"Single CH Jam",     nrf_channel_jammer},
        {"CH Hopper",         nrf_channel_hopper},
        {"Back",              [this]() { optionsMenu(); }},
    };
    loopOptions(options, MENU_TYPE_SUBMENU, "Noise Flood");
}

void NRF24Menu::bleBandJamMenu() {
#if !defined(LITE_VERSION)
    nrfBleJamMenu();
#else
    displayError("Full build required");
#endif
}

void NRF24Menu::optionsMenu() {
    options.clear();
    options.push_back({"Noise Flood",    [this]() { jamArsenalMenu(); }});
#if !defined(LITE_VERSION)
    options.push_back({"BLE Band Jam",   [this]() { bleBandJamMenu(); }});
    options.push_back({"MouseJack",      [=]() { achievementUnlock(ACH_NRF_MOUSE); nrf_mousejack(); }});
#endif
    options.push_back({"2.4GHz Spectrum", nrf_spectrum});
    options.push_back({"Hardware Info",  nrf_info});
    options.push_back({"Config Pins",    [this]() { configMenu(); }});

    addOptionToMainMenu();
    loopOptions(options, MENU_TYPE_SUBMENU, "NRF24 2.4GHz");
}

void NRF24Menu::configMenu() {
    uint8_t opt = 0;
    int idx = 0;
    if (bruceConfigPins.NRF24_bus.mosi == (gpio_num_t)SDCARD_MOSI) idx = 1;
    options = {
        {"NRF24 (legacy)",     [&]() { opt = 1; }         },
        {"NRF24 (shared SPI)", [&]() { opt = 2; }         },
        {"Back",               [this]() { optionsMenu(); }},
    };

    loopOptions(options, MENU_TYPE_SUBMENU, "NRF24 Config", idx);
    if (opt == 1) {
        bruceConfigPins.setNrf24Pins(
            {(gpio_num_t)NRF24_SCK_PIN,
             (gpio_num_t)NRF24_MISO_PIN,
             (gpio_num_t)NRF24_MOSI_PIN,
             (gpio_num_t)NRF24_SS_PIN,
             (gpio_num_t)NRF24_CE_PIN,
             GPIO_NUM_NC}
        );
        bruceConfigPins.setCC1101Pins(
            {(gpio_num_t)NRF24_SCK_PIN,
             (gpio_num_t)NRF24_MISO_PIN,
             (gpio_num_t)NRF24_MOSI_PIN,
             (gpio_num_t)NRF24_SS_PIN,
             (gpio_num_t)NRF24_CE_PIN,
             GPIO_NUM_NC}
        );
    }
#if CONFIG_SOC_GPIO_OUT_RANGE_MAX > 30
    if (opt == 2) {
        bruceConfigPins.setNrf24Pins(
            {(gpio_num_t)SDCARD_SCK,
             (gpio_num_t)SDCARD_MISO,
             (gpio_num_t)SDCARD_MOSI,
             GPIO_NUM_33,
             GPIO_NUM_32,
             GPIO_NUM_NC}
        );
        bruceConfigPins.setCC1101Pins(
            {(gpio_num_t)SDCARD_SCK,
             (gpio_num_t)SDCARD_MISO,
             (gpio_num_t)SDCARD_MOSI,
             GPIO_NUM_33,
             GPIO_NUM_32,
             GPIO_NUM_NC}
        );
    }
#endif
}

void NRF24Menu::drawIcon(float scale) {
    clearIconArea();
    int iconW = scale * 80;
    int iconH = scale * 60;

    if (iconW % 2 != 0) iconW++;
    if (iconH % 2 != 0) iconH++;

    int caseW = 3 * iconW / 4;
    int caseH = 2 * iconH / 3;
    int caseX = iconCenterX - iconW / 2;
    int caseY = iconCenterY - iconH / 6;

    int antW = iconW / 8;
    int connR = iconH / 20;

    tft.drawRect(caseX, caseY, caseW, caseH, bruceConfig.priColor);

    tft.fillRect(caseX + caseW, caseY + caseH / 2 - antW / 2, antW, antW, bruceConfig.priColor);
    tft.fillRoundRect(
        caseX + caseW + antW,
        caseY + caseH - iconH,
        antW,
        iconH - caseH / 2 + antW / 2,
        antW / 2,
        bruceConfig.priColor
    );

    tft.fillCircle(caseX + caseW / 6, caseY + 1 * caseH / 5, connR, bruceConfig.priColor);
    tft.fillCircle(caseX + caseW / 6, caseY + 2 * caseH / 5, connR, bruceConfig.priColor);
    tft.fillCircle(caseX + caseW / 6, caseY + 3 * caseH / 5, connR, bruceConfig.priColor);
    tft.fillCircle(caseX + caseW / 6, caseY + 4 * caseH / 5, connR, bruceConfig.priColor);

    tft.fillCircle(caseX + caseW / 3, caseY + 1 * caseH / 5, connR, bruceConfig.priColor);
    tft.fillCircle(caseX + caseW / 3, caseY + 2 * caseH / 5, connR, bruceConfig.priColor);
    tft.fillCircle(caseX + caseW / 3, caseY + 3 * caseH / 5, connR, bruceConfig.priColor);
    tft.fillCircle(caseX + caseW / 3, caseY + 4 * caseH / 5, connR, bruceConfig.priColor);

    tft.fillRect(
        caseX + caseW - 2 * antW - connR, caseY + caseH / 2 - antW / 2, antW, antW, bruceConfig.priColor
    );
}
