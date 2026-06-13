#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

struct Rock {
    float x, y;
    float dx, dy;
    int size;
    bool alive;
};

constexpr int MAX_ROCKS = 24;
Rock rocks[MAX_ROCKS];
int rockCount = 0;

float shipX = 0, shipY = 0;
float shipAngle = -PI / 2;
float bulletX = -1, bulletY = 0;
float bulletDX = 0, bulletDY = 0;
int score = 0;
int lives = 3;
int cx = 0, cy = 0;
unsigned long lastShot = 0;
unsigned long bulletStart = 0;

void spawnRock(float x, float y, int size, float dx, float dy) {
    if (rockCount >= MAX_ROCKS) return;
    rocks[rockCount++] = {x, y, dx, dy, size, true};
}

void initField() {
    rockCount = 0;
    spawnRock(cx, cy, 24, 1.2f, 0.8f);
    spawnRock(cx + 40, cy - 20, 18, -1.0f, 1.1f);
    spawnRock(cx - 50, cy + 10, 18, 0.9f, -1.0f);
}

void splitRock(int idx) {
    int s = rocks[idx].size;
    float x = rocks[idx].x;
    float y = rocks[idx].y;
    rocks[idx].alive = false;
    if (s <= 10) return;
    int ns = s * 2 / 3;
    spawnRock(x, y, ns, rocks[idx].dx + 0.6f, rocks[idx].dy - 0.5f);
    spawnRock(x, y, ns, rocks[idx].dx - 0.5f, rocks[idx].dy + 0.6f);
}

void wrap(float &v, int limit) {
    if (v < 0) v += limit;
    if (v >= limit) v -= limit;
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
    for (int i = 0; i < rockCount; i++) {
        if (!rocks[i].alive) continue;
        tft.drawCircle((int)rocks[i].x, (int)rocks[i].y, rocks[i].size / 2, TFT_LIGHTGREY);
    }
    int tx = shipX + cos(shipAngle) * 10;
    int ty = shipY + sin(shipAngle) * 10;
    tft.drawLine((int)shipX, (int)shipY, tx, ty, TFT_GREEN);
    tft.fillCircle((int)shipX, (int)shipY, 2, TFT_GREEN);
    if (bulletX >= 0) tft.fillCircle((int)bulletX, (int)bulletY, 2, TFT_WHITE);
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Asteroids %d L%d", score, lives);
    drawControlHint();
}

} // namespace

void game_asteroids() {
    score = 0;
    lives = 3;
    cx = playW() / 2;
    cy = topBar() + 20 + (playH() - 20) / 2;
    shipX = cx;
    shipY = cy;
    shipAngle = -PI / 2;
    bulletX = -1;
    bulletStart = 0;
    tft.fillScreen(bruceConfig.bgColor);
    initField();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) shipAngle -= 0.15f;
        if (pressedRight()) shipAngle += 0.15f;
        if (pressedUp()) {
            shipX += cos(shipAngle) * 2.5f;
            shipY += sin(shipAngle) * 2.5f;
        }
        if ((pressedAction() || pressedDown()) && bulletX < 0 && millis() - lastShot > 200) {
            bulletX = shipX;
            bulletY = shipY;
            bulletDX = cos(shipAngle) * 5.0f;
            bulletDY = sin(shipAngle) * 5.0f;
            lastShot = millis();
            bulletStart = millis();
        }

        wrap(shipX, playW());
        wrap(shipY, playH());

        for (int i = 0; i < rockCount; i++) {
            if (!rocks[i].alive) continue;
            rocks[i].x += rocks[i].dx;
            rocks[i].y += rocks[i].dy;
            wrap(rocks[i].x, playW());
            wrap(rocks[i].y, playH());
        }

        if (bulletX >= 0) {
            bulletX += bulletDX;
            bulletY += bulletDY;
            wrap(bulletX, playW());
            wrap(bulletY, playH());
            if (millis() - bulletStart > 900) bulletX = -1;
            else {
                for (int i = 0; i < rockCount; i++) {
                    if (!rocks[i].alive) continue;
                    float dx = bulletX - rocks[i].x;
                    float dy = bulletY - rocks[i].y;
                    if (dx * dx + dy * dy < (rocks[i].size / 2) * (rocks[i].size / 2)) {
                        score += rocks[i].size;
                        splitRock(i);
                        bulletX = -1;
                        break;
                    }
                }
            }
        }

        for (int i = 0; i < rockCount; i++) {
            if (!rocks[i].alive) continue;
            float dx = shipX - rocks[i].x;
            float dy = shipY - rocks[i].y;
            if (dx * dx + dy * dy < (rocks[i].size / 2 + 4) * (rocks[i].size / 2 + 4)) {
                lives--;
                shipX = cx;
                shipY = cy;
                if (lives <= 0) {
                    render();
                    displayError("Game Over", true);
                    return;
                }
            }
        }

        if (rockCount > 0) {
            bool any = false;
            for (int i = 0; i < rockCount; i++)
                if (rocks[i].alive) any = true;
            if (!any) initField();
        }

        render();
        delay(16);
    }
}
