#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

int hull = 30;
int fuel = 15;
int sector = 1;
int scrap = 0;
int sel = 0;
bool inFight = false;
int shipY = 0;

struct Shot {
    int x;
    bool active;
    bool enemy;
};

constexpr int MAX_SHOTS = 8;
Shot shots[MAX_SHOTS];
unsigned long lastEnemy = 0;

void renderMenu() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, TFT_BLACK);
    tft.setTextColor(TFT_CYAN, TFT_BLACK);
    tft.setTextSize(FP);
    tft.setCursor(4, topBar() + 24);
    tft.printf("Sector %d", sector);
    tft.setCursor(4, topBar() + 40);
    tft.printf("Hull %d Fuel %d", hull, fuel);
    tft.setCursor(4, topBar() + 56);
    tft.printf("Scrap %d", scrap);

    const char *opts[] = {"Jump (+sector)", "Repair hull", "Fight rebels"};
    for (int i = 0; i < 3; i++) {
        int y = topBar() + 80 + i * 18;
        uint16_t bg = i == sel ? TFT_CYAN : 0x2104;
        tft.fillRect(4, y, playW() - 8, 16, bg);
        tft.setTextColor(i == sel ? TFT_BLACK : TFT_WHITE, bg);
        tft.setCursor(8, y + 4);
        tft.print(opts[i]);
    }
    drawControlHint();
}

void renderFight() {
    shipY = topBar() + 50;
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, TFT_BLACK);
    tft.fillRect(20, shipY, 40, 20, TFT_CYAN);
    tft.fillRect(playW() - 60, topBar() + 30, 40, 20, TFT_RED);

    for (int i = 0; i < MAX_SHOTS; i++) {
        if (!shots[i].active) continue;
        int y = shots[i].enemy ? topBar() + 38 : shipY + 8;
        tft.fillRect(shots[i].x, y, 6, 2, shots[i].enemy ? TFT_RED : TFT_CYAN);
    }

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("FTL Hull %d", hull);
    drawControlHint();
}

void fire(bool enemy) {
    for (int i = 0; i < MAX_SHOTS; i++) {
        if (shots[i].active) continue;
        shots[i] = {enemy ? playW() - 60 : 20, true, enemy};
        return;
    }
}

} // namespace

void game_ftl() {
    hull = 30;
    fuel = 15;
    sector = 1;
    scrap = 0;
    sel = 0;
    inFight = false;

    tft.fillScreen(TFT_BLACK);
    renderMenu();

    while (true) {
        if (exitRequested()) break;

        if (!inFight) {
            if (pressedUp()) sel = max(0, sel - 1);
            if (pressedDown()) sel = min(2, sel + 1);
            if (pressedAction()) {
                if (sel == 0 && fuel > 0) {
                    fuel--;
                    sector++;
                    scrap += 5;
                } else if (sel == 1 && scrap >= 3) {
                    scrap -= 3;
                    hull = min(30, hull + 8);
                } else if (sel == 2) {
                    inFight = true;
                    for (int i = 0; i < MAX_SHOTS; i++) shots[i].active = false;
                }
                waitRelease();
            }
            if (sector >= 8) {
                displaySuccess("Escaped!", true);
                break;
            }
            if (hull <= 0) {
                displayError("Destroyed!", true);
                return;
            }
            renderMenu();
        } else {
            if (pressedAction()) {
                fire(false);
                waitRelease();
            }
            if (millis() - lastEnemy > 900) {
                fire(true);
                lastEnemy = millis();
            }

            for (int i = 0; i < MAX_SHOTS; i++) {
                if (!shots[i].active) continue;
                shots[i].x += shots[i].enemy ? -4 : 4;
                if (shots[i].x < 0 || shots[i].x > playW()) shots[i].active = false;
                if (!shots[i].enemy && shots[i].x > playW() - 60) {
                    shots[i].active = false;
                    scrap += 3;
                    if (random(100) < 40) inFight = false;
                }
                if (shots[i].enemy && shots[i].x < 60) {
                    shots[i].active = false;
                    hull -= 3;
                }
            }
            renderFight();
        }

        delay(16);
    }
}
