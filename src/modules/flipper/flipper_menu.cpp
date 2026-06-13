#include "flipper_menu.h"

#include "core/display.h"
#include "core/scrollableTextArea.h"
#include "core/sd_functions.h"
#include "core/utils.h"
#include "evilware_paths.h"
#include <globals.h>

#include <esp_ota_ops.h>
#include <esp_partition.h>

#define FLIPPER_OTA_SUBTYPE ESP_PARTITION_SUBTYPE_APP_OTA_0

static void showScrollText(const char *title, const String &body) {
    ScrollableTextArea area(title);
    area.fromString(body);
    area.show();
}

bool flipperMultibootReady() {
    return esp_partition_find_first(ESP_PARTITION_TYPE_APP, FLIPPER_OTA_SUBTYPE, NULL) != nullptr &&
           esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, NULL) != nullptr;
}

bool flipperOta0HasFirmware() {
    const esp_partition_t *ota0 =
        esp_partition_find_first(ESP_PARTITION_TYPE_APP, FLIPPER_OTA_SUBTYPE, NULL);
    if (!ota0) return false;

    esp_ota_img_states_t state;
    if (esp_ota_get_state_partition(ota0, &state) == ESP_OK) {
        return state == ESP_OTA_IMG_VALID || state == ESP_OTA_IMG_PENDING_VERIFY;
    }

    uint8_t blank[16];
    memset(blank, 0xFF, sizeof(blank));
    uint8_t head[16];
    if (esp_partition_read(ota0, 0, head, sizeof(head)) != ESP_OK) return false;
    return memcmp(head, blank, sizeof(blank)) != 0;
}

bool flipperSdExtReady() {
    if (!sdcardMounted) return false;
    return SD.exists(FLIPPER_SD_ROOT) && SD.exists(FLIPPER_SD_MANIFEST);
}

void flipperRebootToFlipper() {
    if (!flipperMultibootReady()) {
        displayError("No multi-boot layout.\nReflash with ota_0+ota_1.", true);
        return;
    }
    if (!flipperOta0HasFirmware()) {
        displayError("Flipper slot is empty.\nFlash Flipper to ota_0.", true);
        return;
    }

    const esp_partition_t *target =
        esp_partition_find_first(ESP_PARTITION_TYPE_APP, FLIPPER_OTA_SUBTYPE, NULL);
    if (esp_ota_set_boot_partition(target) != ESP_OK) {
        displayError("Could not select Flipper.", true);
        return;
    }

    displayInfo("Rebooting to Flipper Zero...");
    delay(200);
    ESP.restart();
}

void flipperShowSetupHelp() {
    showScrollText(
        "Flipper Setup",
        "Flipper Zero on T-Embed\n"
        "\n"
        "1. Flash multi-boot image:\n"
        "   - Flipper firmware -> ota_0\n"
        "   - Evilware -> ota_1\n"
        "\n"
        "2. SD card (FAT32):\n"
        "   /ext/     Flipper assets\n"
        "   /Evilware Evilware data\n"
        "\n"
        "3. Copy sdcard_flipper_50mb.zip\n"
        "   contents to SD root.\n"
        "\n"
        "4. Reboot to Flipper from this menu.\n"
        "   Flipper has an 'Other OS' entry\n"
        "   to return to Evilware.\n"
    );
}

void flipperBrowseExtSd() {
    if (!setupSdCard()) {
        displayError("SD card not found", true);
        return;
    }
    evilwareEnsureDir(SD, FLIPPER_SD_ROOT);
    loopSD(SD, false, "*", FLIPPER_SD_ROOT);
}

void flipperShowStatus() {
    String lines;
    lines += "Multi-boot: ";
    lines += flipperMultibootReady() ? "yes" : "no";
    lines += "\nFlipper flashed: ";
    lines += flipperOta0HasFirmware() ? "yes" : "no";
    lines += "\nSD mounted: ";
    lines += sdcardMounted ? "yes" : "no";
    lines += "\n/ext present: ";
    lines += (sdcardMounted && SD.exists(FLIPPER_SD_ROOT)) ? "yes" : "no";
    lines += "\nManifest: ";
    lines += flipperSdExtReady() ? "yes" : "no";
    lines += "\n\nBoot slot now: ";
    const esp_partition_t *running = esp_ota_get_running_partition();
    if (running) {
        lines += running->label;
        lines += " @ 0x";
        lines += String(running->address, HEX);
    } else {
        lines += "unknown";
    }
    showScrollText("Flipper Status", lines);
}
