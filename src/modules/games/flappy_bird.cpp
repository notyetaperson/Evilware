#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

struct Pipe {
    float x;
    int gapY;
    bool scored;
    bool active;
};

constexpr int MAX_PIPES = 6;
constexpr int PIPE_W = 22;
constexpr int GAP_H = 52;

Pipe pipes[MAX_PIPES];
float birdY = 0;
float birdVY = 0;
int score = 0;
int playTop = 0;
int groundY = 0;
unsigned long lastSpawn = 0;

void spawnPipe() {
    for (int i = 0; i < MAX_PIPES; i++) {
        if (pipes[i].active) continue;
        pipes[i].x = playW() + 10;
        pipes[i].gapY = playTop + 40 + random(playH() - 120);
        pipes[i].scored = false;
        pipes[i].active = true;
        return;
    }
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), TFT_SKYBLUE);

    for (int i = 0; i < MAX_PIPES; i++) {
        if (!pipes[i].active) continue;
        int x = (int)pipes[i].x;
        int gapTop = pipes[i].gapY;
        int gapBot = gapTop + GAP_H;
        tft.fillRect(x, playTop, PIPE_W, gapTop - playTop, TFT_GREEN);
        tft.fillRect(x, gapTop - 4, PIPE_W, 4, TFT_DARKGREEN);
        tft.fillRect(x, gapBot, PIPE_W, groundY - gapBot, TFT_GREEN);
        tft.fillRect(x, gapBot, PIPE_W, 4, TFT_DARKGREEN);
    }

    tft.fillRect(0, groundY, playW(), tftHeight - groundY, TFT_DARKGREEN);
    int bx = playW() / 4;
    tft.fillCircle(bx, (int)birdY, 8, TFT_YELLOW);
    tft.fillCircle(bx + 5, (int)birdY - 2, 3, TFT_WHITE);
    tft.fillCircle(bx + 6, (int)birdY - 3, 1, TFT_BLACK);

    drawHud("Flappy", score);
}

} // namespace

void game_flappy_bird() {
    score = 0;
    playTop = topBar() + 18;
    groundY = topBar() + playH() - 8;
    birdY = playTop + playH() / 2;
    birdVY = 0;

    for (int i = 0; i < MAX_PIPES; i++) pipes[i].active = false;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedAction()) {
            birdVY = -4.8f;
            waitRelease();
        }

        birdVY += 0.28f;
        birdY += birdVY;

        if (birdY < playTop + 8) {
            birdY = playTop + 8;
            birdVY = 0;
        }
        if (birdY > groundY - 8) {
            displayError("Game Over", true);
            break;
        }

        if (millis() - lastSpawn > max(900UL, 1800UL - score * 15)) {
            spawnPipe();
            lastSpawn = millis();
        }

        int bx = playW() / 4;
        float speed = 2.2f + score * 0.05f;

        for (int i = 0; i < MAX_PIPES; i++) {
            if (!pipes[i].active) continue;
            pipes[i].x -= speed;
            if (pipes[i].x < -PIPE_W) {
                pipes[i].active = false;
                continue;
            }

            int gapTop = pipes[i].gapY;
            int gapBot = gapTop + GAP_H;
            if (bx + 6 > pipes[i].x && bx - 6 < pipes[i].x + PIPE_W) {
                if (birdY - 6 < gapTop || birdY + 6 > gapBot) {
                    render();
                    displayError("Game Over", true);
                    return;
                }
            }

            if (!pipes[i].scored && pipes[i].x + PIPE_W < bx) {
                pipes[i].scored = true;
                score++;
            }
        }

        render();
        delay(16);
    }
}
