#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

struct Foe {
    float angle;
    int lane;
    bool alive;
};

constexpr int LANES = 8;
constexpr int MAX_FOES = 12;
Foe foes[MAX_FOES];
float playerAngle = 0;
int score = 0;
int lives = 3;
int cx = 0, cy = 0;
int radius = 0;
unsigned long lastSpawn = 0;
unsigned long lastAdvance = 0;

void spawnFoe() {
    for (int i = 0; i < MAX_FOES; i++) {
        if (foes[i].alive) continue;
        foes[i] = {(float)random(0, 628) / 100.0f, LANES - 1, true};
        return;
    }
}

void foePos(const Foe &f, int &x, int &y) {
    float r = radius - f.lane * (radius / LANES);
    x = cx + (int)(cos(f.angle) * r);
    y = cy + (int)(sin(f.angle) * r);
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
    for (int i = 0; i < LANES; i++) {
        int r = radius - i * (radius / LANES);
        tft.drawCircle(cx, cy, r, TFT_DARKGREY);
    }
    for (int i = 0; i < MAX_FOES; i++) {
        if (!foes[i].alive) continue;
        int x, y;
        foePos(foes[i], x, y);
        tft.fillRect(x - 3, y - 3, 6, 6, TFT_RED);
    }
    int px = cx + (int)(cos(playerAngle) * (radius - 4));
    int py = cy + (int)(sin(playerAngle) * (radius - 4));
    tft.fillCircle(px, py, 4, TFT_GREEN);
    drawHud("Tempest", score);
}

} // namespace

void game_tempest() {
    score = 0;
    lives = 3;
    cx = playW() / 2;
    cy = topBar() + 20 + playH() / 2;
    radius = min(playW() / 2 - 8, playH() / 2 - 12);
    playerAngle = -PI / 2;

    for (int i = 0; i < MAX_FOES; i++) foes[i].alive = false;
    tft.fillScreen(bruceConfig.bgColor);

    float shotAngle = -999;
    int shotLane = 0;
    bool shooting = false;

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) playerAngle -= 0.12f;
        if (pressedRight()) playerAngle += 0.12f;
        if ((pressedAction() || pressedUp()) && !shooting) {
            shotAngle = playerAngle;
            shotLane = 0;
            shooting = true;
        }

        if (millis() - lastSpawn > 1200) {
            spawnFoe();
            lastSpawn = millis();
        }

        for (int i = 0; i < MAX_FOES; i++) {
            if (!foes[i].alive) continue;
            foes[i].angle += 0.02f;
        }

        if (millis() - lastAdvance > 600) {
            for (int i = 0; i < MAX_FOES; i++)
                if (foes[i].alive && foes[i].lane > 0) foes[i].lane--;
            lastAdvance = millis();
        }

        if (shooting) {
            shotLane++;
            if (shotLane >= LANES) shooting = false;
            else {
                for (int i = 0; i < MAX_FOES; i++) {
                    if (!foes[i].alive) continue;
                    float da = foes[i].angle - shotAngle;
                    while (da > PI) da -= 2 * PI;
                    while (da < -PI) da += 2 * PI;
                    if (abs(da) < 0.25f && foes[i].lane == shotLane) {
                        foes[i].alive = false;
                        score += 100;
                        shooting = false;
                        break;
                    }
                }
            }
        }

        for (int i = 0; i < MAX_FOES; i++) {
            if (!foes[i].alive) continue;
            float da = foes[i].angle - playerAngle;
            while (da > PI) da -= 2 * PI;
            while (da < -PI) da += 2 * PI;
            if (foes[i].lane <= 1 && abs(da) < 0.25f) {
                lives--;
                foes[i].alive = false;
                if (lives <= 0) {
                    render();
                    displayError("Game Over", true);
                    return;
                }
            }
        }

        render();
        delay(16);
    }
}
