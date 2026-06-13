#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

struct Missile {
    float x, y;
    float tx, ty;
    bool active;
    bool enemy;
};

struct City {
    int x;
    bool alive;
};

constexpr int MAX_MISSILES = 16;
constexpr int CITIES = 6;

Missile missiles[MAX_MISSILES];
City cities[CITIES];
int cursorX = 0;
int score = 0;
int groundY = 0;
unsigned long lastEnemy = 0;

void initCities() {
    for (int i = 0; i < CITIES; i++) {
        cities[i].x = 20 + i * ((playW() - 40) / CITIES);
        cities[i].alive = true;
    }
    for (int i = 0; i < MAX_MISSILES; i++) missiles[i].active = false;
}

void launchEnemy() {
    int target = random(CITIES);
    if (!cities[target].alive) return;
    for (int i = 0; i < MAX_MISSILES; i++) {
        if (missiles[i].active) continue;
        missiles[i].x = random(playW());
        missiles[i].y = topBar() + 16;
        missiles[i].tx = cities[target].x;
        missiles[i].ty = groundY - 4;
        missiles[i].active = true;
        missiles[i].enemy = true;
        return;
    }
}

void launchPlayer(int tx) {
    for (int i = 0; i < MAX_MISSILES; i++) {
        if (missiles[i].active) continue;
        missiles[i].x = tx;
        missiles[i].y = groundY - 4;
        missiles[i].tx = tx;
        missiles[i].ty = topBar() + 20;
        missiles[i].active = true;
        missiles[i].enemy = false;
        return;
    }
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), groundY - topBar() - 14, bruceConfig.bgColor);
    tft.drawFastHLine(0, groundY, playW(), TFT_GREEN);
    for (int i = 0; i < CITIES; i++) {
        if (!cities[i].alive) continue;
        tft.fillRect(cities[i].x - 6, groundY - 10, 12, 10, TFT_CYAN);
    }
    for (int i = 0; i < MAX_MISSILES; i++) {
        if (!missiles[i].active) continue;
        uint16_t c = missiles[i].enemy ? TFT_RED : TFT_YELLOW;
        tft.drawLine((int)missiles[i].x, (int)missiles[i].y, (int)missiles[i].tx, (int)missiles[i].ty, c);
        tft.fillCircle((int)missiles[i].x, (int)missiles[i].y, 2, c);
    }
    tft.drawFastVLine(cursorX, groundY - 14, 10, TFT_WHITE);
    drawHud("Missile Cmd", score);
}

} // namespace

void game_missile_command() {
    score = 0;
    groundY = tftHeight - 14;
    cursorX = playW() / 2;
    tft.fillScreen(bruceConfig.bgColor);
    initCities();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) cursorX = max(8, cursorX - 6);
        if (pressedRight()) cursorX = min(playW() - 8, cursorX + 6);
        if (pressedAction()) {
            launchPlayer(cursorX);
            waitRelease();
        }

        if (millis() - lastEnemy > 1500) {
            launchEnemy();
            lastEnemy = millis();
        }

        for (int i = 0; i < MAX_MISSILES; i++) {
            if (!missiles[i].active) continue;
            float dx = missiles[i].tx - missiles[i].x;
            float dy = missiles[i].ty - missiles[i].y;
            float len = sqrt(dx * dx + dy * dy);
            if (len < 4) {
                if (missiles[i].enemy) {
                    for (int c = 0; c < CITIES; c++)
                        if (cities[c].alive && abs(cities[c].x - (int)missiles[i].x) < 12) cities[c].alive = false;
                } else {
                    score += 25;
                    for (int j = 0; j < MAX_MISSILES; j++)
                        if (missiles[j].active && missiles[j].enemy &&
                            abs(missiles[j].x - missiles[i].x) < 20 && abs(missiles[j].y - missiles[i].y) < 20)
                            missiles[j].active = false;
                }
                missiles[i].active = false;
            } else {
                missiles[i].x += dx / len * 3;
                missiles[i].y += dy / len * 3;
            }
        }

        bool any = false;
        for (int i = 0; i < CITIES; i++)
            if (cities[i].alive) any = true;
        if (!any) {
            render();
            displayError("Game Over", true);
            break;
        }

        render();
        delay(16);
    }
}
