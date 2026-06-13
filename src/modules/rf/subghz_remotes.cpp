#include "subghz_remotes.h"
#include "subghz_remotes_data.h"
#include "core/display.h"
#include "core/mykeyboard.h"
#include "core/utils.h"
#include "rf_send.h"
#include <globals.h>

static void remoteSignalMenu(const SubGhzRemoteDef &remote) {
    while (true) {
        options.clear();
        for (uint8_t i = 0; i < remote.signalCount; i++) {
            const SubGhzSignalDef &sig = remote.signals[i];
            options.emplace_back(
                sig.label,
                [&remote, i]() {
                    RfCodes data{};
                    const SubGhzSignalDef &s = remote.signals[i];
                    displayTextLine(String("TX ") + s.label);
                    if (!readSubFromMemory(s.subContent, s.label, data)) {
                        displayError("Invalid signal");
                        delay(800);
                        return;
                    }
                    txSubFile(data);
                }
            );
        }
        options.emplace_back("Back", []() {});

        String title = String(remote.name) + " (" + String(remote.signalCount) + ")";
        int selected = loopOptions(options, MENU_TYPE_SUBMENU, title.c_str());
        if (selected == -1 || selected == (int)options.size() - 1) return;
    }
}

static void categoryRemoteMenu(const char *category) {
    while (true) {
        options.clear();
        uint8_t count = 0;
        for (uint8_t i = 0; i < SUBGHZ_REMOTE_COUNT; i++) {
            if (strcmp(kSubGhzRemotes[i].category, category) != 0) continue;
            const SubGhzRemoteDef &remote = kSubGhzRemotes[i];
            options.emplace_back(remote.name, [&remote]() { remoteSignalMenu(remote); });
            count++;
        }
        options.emplace_back("Back", []() {});

        String title = String(category) + " (" + String(count) + ")";
        int selected = loopOptions(options, MENU_TYPE_SUBMENU, title.c_str());
        if (selected == -1 || selected == (int)options.size() - 1) return;
    }
}

void subghzRemotesMenu() {
    while (true) {
        options.clear();
        for (uint8_t i = 0; i < SUBGHZ_CATEGORY_COUNT; i++) {
            const char *category = kSubGhzCategories[i];
            options.emplace_back(category, [category]() { categoryRemoteMenu(category); });
        }
        options.emplace_back("Back", []() {});

        String title = "Remotes (" + String(SUBGHZ_REMOTE_COUNT) + ")";
        int selected = loopOptions(options, MENU_TYPE_SUBMENU, title.c_str());
        if (selected == -1 || selected == (int)options.size() - 1) return;
    }
}
