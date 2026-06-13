#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int BUCKETS = 3;
constexpr int MAX_BOMBS = 12;

struct Bomb {
    float x, y;
    bool alive;
};

Bomb bombs[MAX_BOMBS];
int bucketX[BUCKETS];
int bucketW = 0;
int score = 0;
int lives = 3;
int playTop = 0;
int groundY = 0;
unsigned long lastSpawn = 0;
unsigned long spawnDelay = 900;

void spawnBomb() {
    for (int i = 0; i < MAX_BOMBS; i++) {
        if (bombs[i].alive) continue;
        bombs[i].x = random(playW() - 10) + 5;
        bombs[i].y = playTop + 4;
        bombs[i].alive = true;
        return;
    }
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), bruceConfig.bgColor);

    tft.setTextColor(TFT_ORANGE, bruceConfig.bgColor);
    tft.setCursor(playW() / 2 - 20, playTop + 2);
    tft.print("Mad Bomber");

    for (int i = 0; i < MAX_BOMBS; i++) {
        if (!bombs[i].alive) continue;
        tft.fillCircle((int)bombs[i].x, (int)bombs[i].y, 4, TFT_RED);
        tft.drawLine((int)bombs[i].x - 3, (int)bombs[i].y - 6, (int)bombs[i].x + 3, (int)bombs[i].y - 6, TFT_YELLOW);
    }

    for (int i = 0; i < BUCKETS; i++)
        tft.fillRect(bucketX[i], groundY, bucketW, 10, TFT_CYAN);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Kaboom %d L%d", score, lives);
    drawControlHint();
}

} // namespace

void game_kaboom() {
    score = 0;
    lives = 3;
    playTop = topBar() + 18;
    groundY = tftHeight - 18;
    bucketW = max(20, playW() / (BUCKETS + 2));
    spawnDelay = 900;

    for (int i = 0; i < BUCKETS; i++)
        bucketX[i] = i * (playW() / BUCKETS) + 4;
    for (int i = 0; i < MAX_BOMBS; i++) bombs[i].alive = false;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        int move = 0;
        if (pressedLeft()) move = -7;
        if (pressedRight()) move = 7;
        if (move) {
            int minX = bucketX[0] + move;
            int maxX = bucketX[BUCKETS - 1] + bucketW + move;
            if (minX >= 0 && maxX <= playW())
                for (int i = 0; i < BUCKETS; i++) bucketX[i] += move;
        }

        if (millis() - lastSpawn > spawnDelay) {
            spawnBomb();
            lastSpawn = millis();
            if (spawnDelay > 250) spawnDelay -= 8;
        }

        float fallSpeed = 2.0f + score / 80.0f;

        for (int i = 0; i < MAX_BOMBS; i++) {
            if (!bombs[i].alive) continue;
            bombs[i].y += fallSpeed;

            for (int b = 0; b < BUCKETS; b++) {
                if (bombs[i].y >= groundY - 2 && bombs[i].x >= bucketX[b] && bombs[i].x <= bucketX[b] + bucketW) {
                    bombs[i].alive = false;
                    score += 10;
                }
            }

            if (bombs[i].y > tftHeight) {
                bombs[i].alive = false;
                lives--;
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
