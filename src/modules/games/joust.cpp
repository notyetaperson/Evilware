#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

struct Rider {
    float x, y;
    float vy;
    bool alive;
    bool player;
};

constexpr int MAX = 6;
Rider riders[MAX];
int score = 0;
int lives = 3;
int groundY = 0;
unsigned long lastSpawn = 0;

void spawnEnemy() {
    for (int i = 1; i < MAX; i++) {
        if (riders[i].alive) continue;
        riders[i] = {(float)(playW() - 20), (float)(groundY - 40 - random(30)), 0, true, false};
        return;
    }
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
    tft.drawFastHLine(0, groundY, playW(), TFT_BROWN);
    for (int i = 0; i < MAX; i++) {
        if (!riders[i].alive) continue;
        uint16_t c = riders[i].player ? TFT_CYAN : TFT_RED;
        tft.fillEllipse((int)riders[i].x, (int)riders[i].y, 8, 5, c);
        tft.fillRect((int)riders[i].x - 2, (int)riders[i].y - 8, 4, 6, c);
    }
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Joust %d L%d", score, lives);
    drawControlHint();
}

} // namespace

void game_joust() {
    score = 0;
    lives = 3;
    groundY = tftHeight - 16;
    for (int i = 0; i < MAX; i++) riders[i].alive = false;
    riders[0] = {40, (float)groundY - 30, 0, true, true};

    tft.fillScreen(bruceConfig.bgColor);
    spawnEnemy();
    render();

    while (true) {
        if (exitRequested()) break;

        Rider *p = &riders[0];
        if (pressedAction() || pressedUp()) p->vy = -2.5f;
        p->vy += 0.15f;
        p->y += p->vy;
        if (p->y >= groundY - 8) {
            p->y = groundY - 8;
            p->vy = 0;
        }
        if (p->y < topBar() + 24) {
            p->y = topBar() + 24;
            p->vy = 0;
        }
        if (pressedLeft()) p->x = max(8.0f, p->x - 3);
        if (pressedRight()) p->x = min((float)playW() - 8, p->x + 3);

        if (millis() - lastSpawn > 2000) {
            spawnEnemy();
            lastSpawn = millis();
        }

        for (int i = 1; i < MAX; i++) {
            if (!riders[i].alive) continue;
            riders[i].vy += 0.12f;
            riders[i].y += riders[i].vy;
            if (riders[i].y >= groundY - 8) {
                riders[i].y = groundY - 8;
                riders[i].vy = -1.5f;
            }
            if (p->x < riders[i].x) riders[i].x -= 1.5f;
            else riders[i].x += 1.5f;

            if (abs(p->x - riders[i].x) < 12 && abs(p->y - riders[i].y) < 10) {
                if (p->y < riders[i].y - 2) {
                    riders[i].alive = false;
                    score += 250;
                } else {
                    lives--;
                    p->x = 40;
                    p->y = groundY - 30;
                    p->vy = 0;
                    if (lives <= 0) {
                        render();
                        displayError("Game Over", true);
                        return;
                    }
                }
            }
        }

        render();
        delay(16);
    }
}
