#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

float px = 30, py = 0;
float ex = 0, ey = 0;
float angle = 45.0f;
float velocity = 50.0f;
float wind = 0.0f;
int pHp = 100;
int eHp = 100;
bool playerTurn = true;
int playTop = 0;
int buildingH = 0;
int bHeights[5];

struct Banana {
    float x, y, vx, vy;
    bool active;
};

Banana shot = {0, 0, 0, 0, false};

void layout() {
    buildingH = playH() / 3;
    py = playTop + buildingH - 10;
    ey = playTop + buildingH - 10;
    px = playW() / 4;
    ex = playW() * 3 / 4;
    wind = random(-15, 16) / 10.0f;
    for (int i = 0; i < 5; i++) bHeights[i] = buildingH - random(20, 50);
}

void drawBuildings() {
    tft.fillRect(0, playTop + buildingH, playW(), playH() - buildingH - (playTop - topBar()), TFT_BLACK);
    for (int i = 0; i < 5; i++) {
        int bw = playW() / 5 - 4;
        int bx = i * (playW() / 5) + 2;
        int bh = bHeights[i];
        tft.fillRect(bx, playTop + buildingH - bh, bw, bh, TFT_DARKGREY);
        for (int w = 0; w < 3; w++)
            tft.fillRect(bx + 4 + w * (bw / 3), playTop + buildingH - bh + 8, 6, 8, TFT_YELLOW);
    }
    tft.fillCircle((int)px, (int)py - 8, 8, TFT_BROWN);
    tft.fillCircle((int)ex, (int)ey - 8, 8, TFT_MAROON);
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), TFT_SKYBLUE);
    drawBuildings();
    if (shot.active) tft.fillCircle((int)shot.x, (int)shot.y, 4, TFT_YELLOW);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Gorillas %d:%d", pHp, eHp);
    tft.setCursor(2, playTop + 2);
    tft.printf("A:%d V:%d W:%.1f", (int)angle, (int)velocity, wind);
    drawControlHint();
}

void launch(float ox, float oy, float ang, float vel, bool fromPlayer) {
    float rad = ang * PI / 180.0f;
    shot.x = ox;
    shot.y = oy - 10;
    shot.vx = cos(rad) * vel * 0.12f;
    shot.vy = -sin(rad) * vel * 0.12f;
    shot.active = true;

    while (shot.active) {
        shot.x += shot.vx;
        shot.vy += 0.18f;
        shot.y += shot.vy;
        shot.vx += wind * 0.003f;

        float targetX = fromPlayer ? ex : px;
        float targetY = fromPlayer ? ey : py;
        if (sqrt((shot.x - targetX) * (shot.x - targetX) + (shot.y - targetY) * (shot.y - targetY)) < 14) {
            if (fromPlayer) eHp = max(0, eHp - 45);
            else pHp = max(0, pHp - 45);
            shot.active = false;
        }
        if (shot.y > playTop + buildingH + 20 || shot.x < 0 || shot.x > playW()) shot.active = false;

        render();
        delay(12);
        if (exitRequested()) return;
    }
}

} // namespace

void game_gorillas() {
    pHp = 100;
    eHp = 100;
    playerTurn = true;
    angle = 45;
    velocity = 50;
    playTop = topBar() + 18;
    shot.active = false;

    tft.fillScreen(bruceConfig.bgColor);
    layout();
    render();

    while (true) {
        if (exitRequested()) break;

        if (playerTurn) {
            if (pressedUp()) angle = min(85.0f, angle + 2);
            if (pressedDown()) angle = max(10.0f, angle - 2);
            if (pressedLeft()) velocity = max(20.0f, velocity - 2);
            if (pressedRight()) velocity = min(100.0f, velocity + 2);
            if (pressedAction()) {
                launch(px, py, angle, velocity, true);
                waitRelease();
                playerTurn = false;
            }
        } else {
            angle = 120 + random(-20, 21);
            velocity = 35 + random(45);
            launch(ex, ey, angle, velocity, false);
            playerTurn = true;
            wind = random(-15, 16) / 10.0f;
        }

        if (pHp <= 0) {
            render();
            displayError("Defeat!", true);
            break;
        }
        if (eHp <= 0) {
            render();
            displaySuccess("Victory!", true);
            break;
        }

        render();
        delay(16);
    }
}
