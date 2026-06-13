#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MAX_LEN = 64;
struct Point {
    int x, y;
};

Point snake[MAX_LEN];
int length = 3;
int dirX = 1, dirY = 0;
int foodX = 0, foodY = 0;
int score = 0;
int GW = 0, GH = 0;
int cell = 0;
int ox = 0, oy = 0;
unsigned long lastStep = 0;
unsigned long stepDelay = 180;

void spawnFood() {
    for (;;) {
        foodX = random(GW);
        foodY = random(GH);
        bool onSnake = false;
        for (int i = 0; i < length; i++)
            if (snake[i].x == foodX && snake[i].y == foodY) onSnake = true;
        if (!onSnake) return;
    }
}

void render() {
    tft.fillRect(ox, oy, GW * cell, GH * cell, bruceConfig.bgColor);
    tft.drawRect(ox - 1, oy - 1, GW * cell + 2, GH * cell + 2, TFT_DARKGREY);
    tft.fillRect(ox + foodX * cell + 2, oy + foodY * cell + 2, cell - 4, cell - 4, TFT_RED);
    for (int i = 0; i < length; i++) {
        uint16_t c = i == 0 ? TFT_GREEN : TFT_DARKGREEN;
        tft.fillRect(ox + snake[i].x * cell + 1, oy + snake[i].y * cell + 1, cell - 2, cell - 2, c);
    }
    drawHud("Snake", score);
}

} // namespace

void game_snake() {
    score = 0;
    length = 3;
    dirX = 1;
    dirY = 0;
    cell = min((playW() - 8) / 24, (playH() - 24) / 18);
    if (cell < 5) cell = 5;
    GW = (playW() - 8) / cell;
    GH = (playH() - 24) / cell;
    ox = (playW() - GW * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - GH * cell) / 2;

    for (int i = 0; i < length; i++) {
        snake[i].x = GW / 2 - i;
        snake[i].y = GH / 2;
    }

    tft.fillScreen(bruceConfig.bgColor);
    spawnFood();
    render();

    while (true) {
        if (exitRequested()) break;

        int ndx = dirX, ndy = dirY;
        if (pressedLeft() && dirX != 1) {
            ndx = -1;
            ndy = 0;
        } else if (pressedRight() && dirX != -1) {
            ndx = 1;
            ndy = 0;
        } else if (pressedUp() && dirY != 1) {
            ndx = 0;
            ndy = -1;
        } else if (pressedDown() && dirY != -1) {
            ndx = 0;
            ndy = 1;
        }
        if (ndx != dirX || ndy != dirY) {
            dirX = ndx;
            dirY = ndy;
            waitRelease();
        }

        if (millis() - lastStep > stepDelay) {
            Point head = {snake[0].x + dirX, snake[0].y + dirY};

            if (head.x < 0 || head.y < 0 || head.x >= GW || head.y >= GH) {
                displayError("Game Over", true);
                break;
            }
            for (int i = 0; i < length; i++)
                if (snake[i].x == head.x && snake[i].y == head.y) {
                    displayError("Game Over", true);
                    goto done;
                }

            for (int i = length; i > 0; i--) snake[i] = snake[i - 1];
            snake[0] = head;

            if (head.x == foodX && head.y == foodY) {
                length++;
                score += 10;
                spawnFood();
                stepDelay = max(80UL, stepDelay - 5);
            }

            lastStep = millis();
        }

        render();
        delay(16);
    }
done:;
}
