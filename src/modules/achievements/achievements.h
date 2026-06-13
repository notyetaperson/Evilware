#pragma once

#include <Arduino.h>

struct AchievementDef {
    const char *id;
    const char *title;
    const char *description;
    bool meta;
};

void achievementsLoad();
bool achievementIsUnlocked(const char *id);
bool achievementUnlock(const char *id);
int achievementsUnlockedCount();
int achievementsNonMetaUnlockedCount();
int achievementsTotalCount();
const AchievementDef *achievementGetDef(int index);
void achievementsMenu();
