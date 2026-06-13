#include "achievements.h"
#include "achievements_list.h"
#include "core/display.h"
#include "core/sd_functions.h"
#include "core/utils.h"
#include "evilware_paths.h"
#include <LittleFS.h>

static const char *ACHIEVEMENTS_PATH = EVILWARE_FS_ROOT "/achievements.txt";

static bool unlocked[ACHIEVEMENT_COUNT];
static bool loaded = false;

static int achievementIndex(const char *id) {
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        if (strcmp(ACHIEVEMENT_LIST[i].id, id) == 0) return i;
    }
    return -1;
}

static void achievementsSave() {
    FS *fs = nullptr;
    if (!getFsStorage(fs)) fs = &LittleFS;
    if (!fs) return;

    evilwareEnsureDir(*fs, EVILWARE_FS_ROOT);
    File f = fs->open(ACHIEVEMENTS_PATH, FILE_WRITE);
    if (!f) return;

    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        if (unlocked[i]) f.println(ACHIEVEMENT_LIST[i].id);
    }
    f.close();
}

static void achievementCheckMeta() {
    const int n = achievementsNonMetaUnlockedCount();
    if (n >= 10) achievementUnlock(ACH_DECATHLETE);
    if (n >= 50) achievementUnlock(ACH_HALF_CENTURY);
    if (n >= ACHIEVEMENT_NON_META_COUNT) achievementUnlock(ACH_COMPLETIONIST);
}

void achievementsLoad() {
    if (loaded) return;
    loaded = true;
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) unlocked[i] = false;

    FS *fs = nullptr;
    if (!getFsStorage(fs)) fs = &LittleFS;
    if (!fs || !fs->exists(ACHIEVEMENTS_PATH)) return;

    File f = fs->open(ACHIEVEMENTS_PATH, FILE_READ);
    if (!f) return;

    while (f.available()) {
        String line = f.readStringUntil('\n');
        line.trim();
        if (line.length() == 0) continue;
        const int idx = achievementIndex(line.c_str());
        if (idx >= 0) unlocked[idx] = true;
    }
    f.close();
}

bool achievementIsUnlocked(const char *id) {
    achievementsLoad();
    const int idx = achievementIndex(id);
    return idx >= 0 && unlocked[idx];
}

static void achievementNotify(const AchievementDef &def) {
    displaySuccess(String("Achievement Unlocked!\n\n") + def.title + "\n" + def.description, true);
}

bool achievementUnlock(const char *id) {
    achievementsLoad();
    const int idx = achievementIndex(id);
    if (idx < 0 || unlocked[idx]) return false;

    unlocked[idx] = true;
    achievementsSave();
    achievementNotify(ACHIEVEMENT_LIST[idx]);
    achievementCheckMeta();
    return true;
}

int achievementsUnlockedCount() {
    achievementsLoad();
    int n = 0;
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        if (unlocked[i]) n++;
    }
    return n;
}

int achievementsNonMetaUnlockedCount() {
    achievementsLoad();
    int n = 0;
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        if (!ACHIEVEMENT_LIST[i].meta && unlocked[i]) n++;
    }
    return n;
}

int achievementsTotalCount() { return ACHIEVEMENT_COUNT; }

const AchievementDef *achievementGetDef(int index) {
    if (index < 0 || index >= ACHIEVEMENT_COUNT) return nullptr;
    return &ACHIEVEMENT_LIST[index];
}

static void achievementsListMenu(int offset, int count, const char *title) {
    while (true) {
        std::vector<Option> opts;
        const int done = achievementsUnlockedCount();
        opts.push_back({String(done) + "/" + String(ACHIEVEMENT_COUNT) + " unlocked", []() {}});

        const int end = min(offset + count, ACHIEVEMENT_COUNT);
        for (int i = offset; i < end; i++) {
            const AchievementDef &def = ACHIEVEMENT_LIST[i];
            const bool got = unlocked[i];
            String row = String(got ? "[*] " : "[ ] ") + def.title;
            if (def.meta) row += " (Meta)";
            opts.push_back({row, [def, got]() {
                                displayInfo(
                                    String(def.title) + (def.meta ? " (Meta)" : "") + "\n\n" +
                                        def.description + (got ? "\n\n-- Unlocked --" : "\n\n-- Locked --"),
                                    true
                                );
                            }});
        }

        if (offset + count < ACHIEVEMENT_COUNT) {
            opts.push_back({"Next page...", [offset, count, title]() {
                                achievementsListMenu(offset + count, count, title);
                            }});
        }
        if (offset > 0) {
            opts.push_back({"Previous page...", [offset, count, title]() {
                                int prev = offset - count;
                                if (prev < 0) prev = 0;
                                achievementsListMenu(prev, count, title);
                            }});
        }
        opts.push_back({"Back", []() {}});

        const int sel = loopOptions(opts, MENU_TYPE_SUBMENU, title);
        if (sel == -1 || sel == (int)opts.size() - 1) return;
    }
}

void achievementsMenu() {
    achievementsLoad();
    achievementOnMenuOpen();

    while (true) {
        const int done = achievementsUnlockedCount();
        options = {
            {String(done) + "/" + String(ACHIEVEMENT_COUNT) + " unlocked", []() {}},
            {"WiFi & Portal (1-25)",    []() { achievementsListMenu(0, 25, "Achievements 1-25"); }},
            {"BLE & RF (26-50)",        []() { achievementsListMenu(25, 25, "Achievements 26-50"); }},
            {"RFID & Ops (51-75)",      []() { achievementsListMenu(50, 25, "Achievements 51-75"); }},
            {"Games & Meta (76-100)",   []() { achievementsListMenu(75, 26, "Achievements 76-100"); }},
            {"Back",                    []() {}},
        };
        const int sel = loopOptions(options, MENU_TYPE_SUBMENU, "Achievements");
        if (sel == -1 || sel == (int)options.size() - 1) return;
    }
}
