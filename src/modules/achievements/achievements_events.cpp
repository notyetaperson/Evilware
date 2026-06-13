#include "achievements_list.h"

static uint8_t g_advisorUses = 0;
static uint8_t g_gamesPlayedMask = 0;
static uint8_t g_gamesPlayedCount = 0;

void achievementOnMenuOpen() {
    achievementUnlock(ACH_TROPHY_ROOM);
    achievementUnlock(ACH_VOID_PREDATOR);
}

void achievementOnAdvisorUsed() {
    achievementUnlock(ACH_WIFI_ADVISOR);
    if (++g_advisorUses >= 5) achievementUnlock(ACH_PREDATOR_ELITE);
}

void achievementOnPortalCapture(int totalCreds, bool portal2, bool geo, bool exfil) {
    if (totalCreds == 1) achievementUnlock(ACH_FIRST_BLOOD);
    if (totalCreds >= 10) achievementUnlock(ACH_CRED_TEN);
    if (portal2) achievementUnlock(ACH_PORTAL_MASTER);
    if (geo) achievementUnlock(ACH_PORTAL_GEO);
    if (exfil) achievementUnlock(ACH_EXFIL_PHONE);
}

void achievementOnBleSpam(int bleChoice, uint32_t count, bool stoppedSamsung) {
    if (stoppedSamsung) achievementUnlock(ACH_GUARDIANS_GALAXY);
    if (count >= 10) achievementUnlock(ACH_SPAM_STOPPER);
    if (count >= 100) achievementUnlock(ACH_BLE_HYDRA);

    switch (bleChoice) {
        case 2: achievementUnlock(ACH_WINDOWS_SPAM); break;
        case 3: achievementUnlock(ACH_SAMSUNG_FLOOD); break;
        case 4: achievementUnlock(ACH_ANDROID_FLOOD); break;
        case 5: achievementUnlock(ACH_SPAM_ALL_BLE); break;
        case 6: achievementUnlock(ACH_BLE_CUSTOM); break;
        case 8: achievementUnlock(ACH_APPLE_JUICE); break;
        default: break;
    }
}

void achievementOnBeaconSpam(int mode) {
    if (mode < 0) return;
    achievementUnlock(ACH_BEACON_BARON);
    switch (mode) {
        case 0: achievementUnlock(ACH_FUNNY_SSID); break;
        case 1: achievementUnlock(ACH_RICKROLLER); break;
        case 2: achievementUnlock(ACH_RANDOM_BEACON); break;
        case 3: achievementUnlock(ACH_CUSTOM_BEACON); break;
        case 4: achievementUnlock(ACH_SINGLE_BEACON); break;
        default: break;
    }
}

void achievementOnPlaybookEnd(const char *playbookId, bool completed, bool exported) {
    achievementUnlock(ACH_PLAYBOOK_START);
    if (exported) achievementUnlock(ACH_EVIDENCE_EXPORT);
    if (completed) achievementUnlock(ACH_OPERATION_DONE);
    if (playbookId) {
        if (strcmp(playbookId, "parking_garage") == 0) achievementUnlock(ACH_PLAYBOOK_PARKING);
        else if (strcmp(playbookId, "hotel_wifi") == 0) achievementUnlock(ACH_PLAYBOOK_HOTEL);
        else if (strcmp(playbookId, "office_badge") == 0) achievementUnlock(ACH_PLAYBOOK_BADGE);
    }
}

void achievementOnGamePlayed(const char *gameId) {
    achievementUnlock(ACH_GAME_ON);
    if (!gameId) return;
    uint8_t slot = 0;
    if (strcmp(gameId, "snake") == 0) {
        achievementUnlock(ACH_SNAKE_CHARMER);
        slot = 1;
    } else if (strcmp(gameId, "pacman") == 0) {
        achievementUnlock(ACH_PAC_PREDATOR);
        slot = 2;
    } else {
        slot = 3;
    }
    if (slot && !(g_gamesPlayedMask & (1 << slot))) {
        g_gamesPlayedMask |= (1 << slot);
        g_gamesPlayedCount++;
        if (g_gamesPlayedCount >= 5) achievementUnlock(ACH_ARCADE_FAN);
    }
}

void achievementOnGameHighScore() { achievementUnlock(ACH_HIGH_SCORE); }
