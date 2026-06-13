#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

struct Enemy {
    float x, y;
    int inflate;
    bool alive;
};

constexpr int MAX_EN = 4;
Enemy enemies[MAX_EN];
float px = 0, py = 0;
int score = 0;
int cell = 0;
int ox = 0, oy = 0;
unsigned long lastSpawn = 0;

void spawnEnemy() {
    for (int i = 0; i < MAX_EN; i++) {
        if (enemies[i].alive) continue;
        enemies[i].x = random(playW() / cell) * cell + cell / 2;
        enemies[i].y = random(playH() / cell) * cell + oy;
        enemies[i].inflate = 0;
        enemies[i].alive = true;
        return;
    }
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, TFT_BROWN);
    tft.fillRect(ox + (int)px - 4, oy + (int)py - 4, 8, 8, TFT_CYAN);
    for (int i = 0; i < MAX_EN; i++) {
        if (!enemies[i].alive) continue;
        int r = 5 + enemies[i].inflate;
        tft.fillCircle((int)enemies[i].x, (int)enemies[i].y, r, TFT_RED);
    }
    drawHud("Dig Dug", score);
}

} // namespace

void game_dig_dug() {
    score = 0;
    cell = 16;
    ox = 0;
    oy = topBar() + 18;
    px = playW() / 2;
    py = oy + playH() / 2;

    for (int i = 0; i < MAX_EN; i++) enemies[i].alive = false;
    tft.fillScreen(bruceConfig.bgColor);
    spawnEnemy();
    spawnEnemy();
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) px = max(4.0f, px - 3);
        if (pressedRight()) px = min((float)playW() - 4, px + 3);
        if (pressedUp()) py = max((float)oy + 4, py - 3);
        if (pressedDown()) py = min((float)tftHeight - 4, py + 3);

        if (pressedAction()) {
            for (int i = 0; i < MAX_EN; i++) {
                if (!enemies[i].alive) continue;
                float dx = px - enemies[i].x;
                float dy = py - enemies[i].y;
                if (dx * dx + dy * dy < cell * cell) {
                    enemies[i].inflate += 2;
                    if (enemies[i].inflate >= 12) {
                        enemies[i].alive = false;
                        score += 100;
                    }
                }
            }
            waitRelease();
        }

        if (millis() - lastSpawn > 2500) {
            spawnEnemy();
            lastSpawn = millis();
        }

        for (int i = 0; i < MAX_EN; i++) {
            if (!enemies[i].alive) continue;
            if (enemies[i].inflate > 0) enemies[i].inflate--;
            else {
                if (enemies[i].x < px) enemies[i].x += 1;
                else if (enemies[i].x > px) enemies[i].x -= 1;
                if (enemies[i].y < py) enemies[i].y += 1;
                else if (enemies[i].y > py) enemies[i].y -= 1;
            }
            float dx = px - enemies[i].x;
            float dy = py - enemies[i].y;
            if (enemies[i].inflate == 0 && dx * dx + dy * dy < 64) {
                displayError("Game Over", true);
                return;
            }
        }

        render();
        delay(16);
    }
}
