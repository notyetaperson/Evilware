#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

constexpr int TERRAIN_W = 80;

float terrain[TERRAIN_W];
float px = 20, py = 0;
float ex = 0, ey = 0;
float angle = 45.0f;
float power = 50.0f;
float wind = 0.0f;
int playerHp = 100;
int enemyHp = 100;
int turn = 0;
int playTop = 0;
int groundBase = 0;
int scaleX = 0;

float groundY(float x) {
    int i = constrain((int)x, 0, TERRAIN_W - 1);
    return groundBase - terrain[i];
}

void genTerrain() {
    for (int i = 0; i < TERRAIN_W; i++)
        terrain[i] = 20 + 15 * sin(i * 0.15f) + 8 * sin(i * 0.4f);
    px = 12;
    py = groundY(px);
    ex = TERRAIN_W - 15;
    ey = groundY(ex);
    wind = random(-30, 31) / 10.0f;
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), TFT_SKYBLUE);

    for (int x = 0; x < TERRAIN_W - 1; x++) {
        int x0 = x * scaleX;
        int x1 = (x + 1) * scaleX;
        int y0 = (int)groundY(x);
        int y1 = (int)groundY(x + 1);
        tft.fillTriangle(x0, groundBase + 40, x1, groundBase + 40, x0, y0, TFT_BROWN);
        tft.fillTriangle(x1, groundBase + 40, x1, y1, x0, y0, TFT_BROWN);
    }

    tft.fillCircle(px * scaleX, (int)py - 4, 5, TFT_CYAN);
    tft.fillCircle(ex * scaleX, (int)ey - 4, 5, TFT_ORANGE);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Worms %d:%d W%.1f", playerHp, enemyHp, wind);
    tft.setCursor(2, playTop + 2);
    tft.printf("A:%d P:%d", (int)angle, (int)power);
    drawControlHint();
}

bool fire(float ox, float oy, float ang, float pwr, bool fromPlayer) {
    float rad = ang * PI / 180.0f;
    float vx = cos(rad) * pwr * 0.08f;
    float vy = -sin(rad) * pwr * 0.08f;
    float x = ox, y = oy;
    for (int step = 0; step < 200; step++) {
        x += vx;
        vy += 0.15f;
        y += vy;
        vx += wind * 0.002f;
        if (x < 0 || x >= TERRAIN_W || y > groundBase + 40) return false;
        if (y >= groundY(x)) {
            int idx = constrain((int)x, 0, TERRAIN_W - 1);
            for (int d = -3; d <= 3; d++) {
                int j = idx + d;
                if (j >= 0 && j < TERRAIN_W) terrain[j] = max(0.0f, terrain[j] - 8.0f);
            }
            py = groundY(px);
            ey = groundY(ex);
            float tx = fromPlayer ? ex : px;
            float ty = fromPlayer ? ey : py;
            float dist = sqrt((x - tx) * (x - tx) + (y - ty) * (y - ty));
            if (dist < 8) {
                if (fromPlayer) enemyHp = max(0, enemyHp - 35);
                else playerHp = max(0, playerHp - 35);
            }
            return true;
        }
        delay(8);
        render();
        tft.fillCircle((int)(x * scaleX), (int)y, 2, TFT_YELLOW);
    }
    return false;
}

} // namespace

void game_worms() {
    playerHp = 100;
    enemyHp = 100;
    turn = 0;
    angle = 45;
    power = 50;
    playTop = topBar() + 18;
    groundBase = tftHeight - 20;
    scaleX = max(1, playW() / TERRAIN_W);

    tft.fillScreen(bruceConfig.bgColor);
    genTerrain();
    render();

    while (true) {
        if (exitRequested()) break;

        if (turn == 0) {
            if (pressedUp()) angle = min(85.0f, angle + 2);
            if (pressedDown()) angle = max(5.0f, angle - 2);
            if (pressedLeft()) power = max(20.0f, power - 2);
            if (pressedRight()) power = min(100.0f, power + 2);

            if (pressedAction()) {
                fire(px, py, angle, power, true);
                waitRelease();
                turn = 1;
                angle = 135;
                power = 45 + random(30);
            }
        } else {
            angle += random(-3, 4);
            power += random(-5, 6);
            angle = constrain(angle, 90.0f, 170.0f);
            power = constrain(power, 25.0f, 90.0f);
            fire(ex, ey, angle, power, false);
            turn = 0;
            wind = random(-30, 31) / 10.0f;
        }

        if (playerHp <= 0) {
            render();
            displayError("Defeat!", true);
            break;
        }
        if (enemyHp <= 0) {
            render();
            displaySuccess("Victory!", true);
            break;
        }

        render();
        delay(16);
    }
}
