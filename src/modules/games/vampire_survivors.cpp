#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

float px = 0, py = 0;
int level = 1;
int xp = 0;
int xpNext = 15;
int timeSec = 0;
int kills = 0;
unsigned long lastSec = 0;
unsigned long lastAtk = 0;
unsigned long lastSpawn = 0;
unsigned long lastBoss = 0;
int playTop = 0;
float orbitAng = 0;
bool pickingUpgrade = false;
int pickIdx = 0;

enum Weapon : uint8_t { W_WHIP = 0, W_ORBIT, W_AURA, W_COUNT };
int wLevel[W_COUNT] = {1, 0, 0};

struct Mob {
    float x, y;
    float spd;
    uint8_t kind;
    bool active;
};

struct Gem {
    float x, y;
    uint8_t val;
    bool active;
};

struct Whip {
    float angle;
    int life;
    bool active;
};

constexpr int MAX_MOB = 28;
constexpr int MAX_GEM = 24;
constexpr int MAX_WHIP = 6;

Mob mobs[MAX_MOB];
Gem gems[MAX_GEM];
Whip whips[MAX_WHIP];

const char *UPGRADE_NAME[] = {"Whip +", "Orbit", "Aura", "Max HP"};

void resetWeapons() {
    for (int i = 0; i < W_COUNT; i++) wLevel[i] = 0;
    wLevel[W_WHIP] = 1;
}

void spawnMob(uint8_t kind = 0) {
    for (int i = 0; i < MAX_MOB; i++) {
        if (mobs[i].active) continue;
        float ang = random(628) / 100.0f;
        float dist = playW() / 2.0f + 15 + random(20);
        float spd = 0.7f + timeSec * 0.015f + kind * 0.4f;
        mobs[i] = {px + cos(ang) * dist, py + sin(ang) * dist * 0.6f, spd, kind, true};
        return;
    }
}

void spawnGem(float x, float y, uint8_t val) {
    for (int i = 0; i < MAX_GEM; i++) {
        if (gems[i].active) continue;
        gems[i] = {x, y, val, true};
        return;
    }
}

void fireWhip() {
    if (wLevel[W_WHIP] <= 0) return;
    int n = min(wLevel[W_WHIP], MAX_WHIP);
    for (int i = 0; i < n; i++) {
        for (int w = 0; w < MAX_WHIP; w++) {
            if (whips[w].active) continue;
            whips[w] = {orbitAng + i * 6.28f / n, 8, true};
            break;
        }
    }
}

void damageMob(int mi) {
    if (!mobs[mi].active) return;
    float gx = mobs[mi].x, gy = mobs[mi].y;
    uint8_t kind = mobs[mi].kind;
    mobs[mi].active = false;
    kills++;
    spawnGem(gx, gy, kind == 2 ? 5 : kind == 1 ? 3 : 2);
}

void applyUpgrades() {
    int choice = pickIdx;
    if (choice == 0) wLevel[W_WHIP]++;
    else if (choice == 1) {
        if (wLevel[W_ORBIT] == 0) wLevel[W_ORBIT] = 1;
        else wLevel[W_ORBIT]++;
    } else if (choice == 2) {
        if (wLevel[W_AURA] == 0) wLevel[W_AURA] = 1;
        else wLevel[W_AURA]++;
    } else {
        wLevel[W_WHIP]++;
        wLevel[W_ORBIT] = max(wLevel[W_ORBIT], 1);
    }
    xpNext = 12 + level * 8;
    pickingUpgrade = false;
}

void levelUpOverlay() {
    pickingUpgrade = true;
    pickIdx = 0;
    tft.fillRect(10, playTop + 30, playW() - 20, 70, 0x2104);
    tft.drawRect(10, playTop + 30, playW() - 20, 70, TFT_CYAN);
    tft.setTextColor(TFT_YELLOW, 0x2104);
    tft.setTextSize(FP);
    tft.setCursor(20, playTop + 38);
    tft.print("LEVEL UP!");
    tft.setTextColor(TFT_WHITE, 0x2104);
    tft.setCursor(20, playTop + 54);
    tft.print("Enc: pick  Sel: take");

    while (pickingUpgrade) {
        if (exitRequested()) {
            pickingUpgrade = false;
            return;
        }
        if (pressedLeft() || pressedUp()) pickIdx = (pickIdx + 3) % 4;
        if (pressedRight() || pressedDown()) pickIdx = (pickIdx + 1) % 4;
        if (pressedAction()) {
            applyUpgrades();
            waitRelease();
            break;
        }

        for (int i = 0; i < 4; i++) {
            int y = playTop + 68 + i * 10;
            tft.fillRect(18, y, playW() - 36, 9, i == pickIdx ? TFT_NAVY : 0x2104);
            tft.setCursor(22, y + 1);
            tft.setTextColor(i == pickIdx ? TFT_YELLOW : TFT_WHITE, i == pickIdx ? TFT_NAVY : 0x2104);
            tft.print(UPGRADE_NAME[i]);
            if (i < W_COUNT && wLevel[i] > 0) {
                tft.print(" Lv");
                tft.print(wLevel[i] + (i == pickIdx && i < 3 ? 1 : 0));
            }
        }
        delay(30);
    }
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), 0x0841);

    for (int i = 0; i < 6; i++) {
        int tx = ((int)(timeSec * 3 + i * 40)) % (playW() + 20) - 10;
        tft.drawPixel(tx, playTop + 8 + (i % 3) * 4, 0x4208);
    }

    for (int i = 0; i < MAX_GEM; i++) {
        if (!gems[i].active) continue;
        uint16_t c = gems[i].val >= 5 ? TFT_YELLOW : TFT_BLUE;
        tft.fillRect((int)gems[i].x - 1, (int)gems[i].y - 1, gems[i].val >= 5 ? 5 : 3, gems[i].val >= 5 ? 5 : 3, c);
    }

    for (int i = 0; i < MAX_MOB; i++) {
        if (!mobs[i].active) continue;
        int mx = (int)mobs[i].x, my = (int)mobs[i].y;
        if (mobs[i].kind == 2) {
            tft.fillCircle(mx, my, 8, 0x780F);
            tft.fillCircle(mx, my, 5, TFT_RED);
        } else if (mobs[i].kind == 1) {
            tft.fillTriangle(mx, my - 5, mx - 4, my + 3, mx + 4, my + 3, 0xF800);
        } else {
            tft.fillCircle(mx, my, 4, TFT_RED);
        }
    }

    if (wLevel[W_ORBIT] > 0) {
        int orbs = min(wLevel[W_ORBIT], 4);
        float r = 18 + wLevel[W_ORBIT] * 3;
        for (int i = 0; i < orbs; i++) {
            float a = orbitAng + i * 6.28f / orbs;
            tft.fillCircle((int)(px + cos(a) * r), (int)(py + sin(a) * r), 4, TFT_WHITE);
        }
    }

    if (wLevel[W_AURA] > 0) {
        int ar = 14 + wLevel[W_AURA] * 4;
        tft.drawCircle((int)px, (int)py, ar, 0x07E0);
    }

    for (int i = 0; i < MAX_WHIP; i++) {
        if (!whips[i].active) continue;
        int len = 22 + wLevel[W_WHIP] * 4;
        int ex = (int)(px + cos(whips[i].angle) * len);
        int ey = (int)(py + sin(whips[i].angle) * len);
        tft.drawLine((int)px, (int)py, ex, ey, TFT_WHITE);
        tft.drawLine((int)px, (int)py, (int)(px + cos(whips[i].angle + 0.3f) * len * 0.7f),
                     (int)(py + sin(whips[i].angle + 0.3f) * len * 0.7f), 0xC618);
    }

    tft.fillCircle((int)px, (int)py, 7, TFT_GREEN);
    tft.fillCircle((int)px - 2, (int)py - 2, 2, TFT_BLACK);
    tft.fillCircle((int)px + 2, (int)py - 2, 2, TFT_BLACK);

    int barW = playW() - 8;
    tft.fillRect(4, playTop + 2, barW, 5, 0x2104);
    tft.fillRect(4, playTop + 2, min(barW, barW * xp / xpNext), 5, TFT_CYAN);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("VS L%d %ds K%d", level, timeSec, kills);
    drawControlHint();
}

void combatTick() {
    if (wLevel[W_ORBIT] > 0) {
        int orbs = min(wLevel[W_ORBIT], 4);
        float r = 18 + wLevel[W_ORBIT] * 3;
        for (int i = 0; i < MAX_MOB; i++) {
            if (!mobs[i].active) continue;
            for (int o = 0; o < orbs; o++) {
                float a = orbitAng + o * 6.28f / orbs;
                float ox = px + cos(a) * r, oy = py + sin(a) * r;
                if (hypot(mobs[i].x - ox, mobs[i].y - oy) < 10) {
                    damageMob(i);
                    break;
                }
            }
        }
    }

    if (wLevel[W_AURA] > 0) {
        int ar = 14 + wLevel[W_AURA] * 4;
        for (int i = 0; i < MAX_MOB; i++) {
            if (!mobs[i].active) continue;
            if (hypot(mobs[i].x - px, mobs[i].y - py) < ar + 4) damageMob(i);
        }
    }

    for (int i = 0; i < MAX_WHIP; i++) {
        if (!whips[i].active) continue;
        int len = 22 + wLevel[W_WHIP] * 4;
        int ex = (int)(px + cos(whips[i].angle) * len);
        int ey = (int)(py + sin(whips[i].angle) * len);
        for (int m = 0; m < MAX_MOB; m++) {
            if (!mobs[m].active) continue;
            if (hypot(mobs[m].x - ex, mobs[m].y - ey) < 12) damageMob(m);
        }
        if (--whips[i].life <= 0) whips[i].active = false;
    }
}

} // namespace

void game_vampire_survivors() {
    level = 1;
    xp = 0;
    xpNext = 15;
    timeSec = 0;
    kills = 0;
    orbitAng = 0;
    playTop = topBar() + 18;
    px = playW() / 2;
    py = playTop + playH() / 2;
    resetWeapons();

    for (int i = 0; i < MAX_MOB; i++) mobs[i].active = false;
    for (int i = 0; i < MAX_GEM; i++) gems[i].active = false;
    for (int i = 0; i < MAX_WHIP; i++) whips[i].active = false;

    lastSec = lastAtk = lastSpawn = lastBoss = millis();

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;
        if (pickingUpgrade) {
            levelUpOverlay();
            continue;
        }

        if (pressedLeft()) px -= 2.8f;
        if (pressedRight()) px += 2.8f;
        if (pressedUp()) py -= 2.8f;
        if (pressedDown()) py += 2.8f;
        px = max(8.0f, min((float)playW() - 8, px));
        py = max(playTop + 8.0f, min((float)(playTop + playH() - 18), py));

        orbitAng += 0.07f + wLevel[W_ORBIT] * 0.015f;

        unsigned long now = millis();
        if (now - lastAtk > max(250UL, 550UL - level * 25UL)) {
            fireWhip();
            lastAtk = now;
        }

        unsigned long spawnDelay = max(120UL, 650UL - timeSec * 6UL - level * 8UL);
        if (now - lastSpawn > spawnDelay) {
            uint8_t kind = 0;
            if (timeSec > 20 && random(4) == 0) kind = 1;
            if (timeSec > 45 && random(6) == 0) kind = 2;
            spawnMob(kind);
            if (timeSec > 30 && random(3) == 0) spawnMob(0);
            lastSpawn = now;
        }

        if (now - lastBoss > 30000 && timeSec < 85) {
            spawnMob(2);
            spawnMob(2);
            lastBoss = now;
        }

        if (now - lastSec > 1000) {
            timeSec++;
            lastSec = now;
        }

        combatTick();

        float magnet = 10 + level * 2;
        for (int i = 0; i < MAX_MOB; i++) {
            if (!mobs[i].active) continue;
            float dx = px - mobs[i].x, dy = py - mobs[i].y;
            float d = hypot(dx, dy);
            if (d > 1) {
                mobs[i].x += dx / d * mobs[i].spd;
                mobs[i].y += dy / d * mobs[i].spd;
            }
            if (d < 11) {
                reportBest("vampire_survivors", kills + level * 50 + timeSec);
                displayError("Overrun!", true);
                return;
            }
        }

        for (int i = 0; i < MAX_GEM; i++) {
            if (!gems[i].active) continue;
            float dx = px - gems[i].x, dy = py - gems[i].y;
            float d = hypot(dx, dy);
            if (d < magnet && d > 1) {
                gems[i].x += dx / d * 3.5f;
                gems[i].y += dy / d * 3.5f;
            }
            if (d < 14) {
                gems[i].active = false;
                xp += gems[i].val;
                if (xp >= xpNext) {
                    xp -= xpNext;
                    level++;
                    render();
                    levelUpOverlay();
                }
            }
        }

        if (timeSec >= 90) {
            render();
            reportBest("vampire_survivors", kills + level * 50 + timeSec);
            displaySuccess("Survived!", true);
            break;
        }

        render();
        delay(14);
    }
}
