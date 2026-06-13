#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int SIZE = 7;

enum { TARGET = 1, DONE = 2 };

uint8_t pyramid[SIZE][SIZE];
int px = 0, py = SIZE - 1;
int ex = SIZE - 1, ey = 0;
int score = 0;
int cell = 0;
int ox = 0, oy = 0;
unsigned long lastEnemy = 0;

int mapX(int r, int c) { return ox + c * cell + r * cell / 2; }
int mapY(int r) { return oy + r * cell; }

void initPyramid() {
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c <= r; c++) pyramid[r][c] = TARGET;
    px = 0;
    py = SIZE - 1;
    ex = SIZE - 1;
    ey = 0;
}

bool onPyramid(int r, int c) { return r >= 0 && r < SIZE && c >= 0 && c <= r; }

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c <= r; c++) {
            int sx = mapX(r, c);
            int sy = mapY(r);
            uint16_t top = pyramid[r][c] == DONE ? TFT_BLUE : TFT_ORANGE;
            tft.fillTriangle(sx, sy + cell, sx + cell, sy + cell, sx + cell / 2, sy, top);
        }
    int sx = mapX(py, px);
    int sy = mapY(py);
    tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 3, TFT_GREEN);
    sx = mapX(ey, ex);
    sy = mapY(ey);
    tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 3, TFT_RED);
    drawHud("Q*bert", score);
}

bool allDone() {
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c <= r; c++)
            if (pyramid[r][c] == TARGET) return false;
    return true;
}

} // namespace

void game_qbert() {
    score = 0;
    cell = min((playW() - 8) / (SIZE + 2), (playH() - 24) / (SIZE + 2));
    if (cell < 10) cell = 10;
    ox = (playW() - SIZE * cell) / 2;
    oy = topBar() + 22 + (playH() - 24 - SIZE * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    initPyramid();
    render();

    while (true) {
        if (exitRequested()) break;

        int nx = px, ny = py;
        if (pressedLeft() && px > 0) {
            nx--;
            ny++;
        } else if (pressedRight() && px < ny) {
            nx++;
            ny++;
        } else if (pressedUp() && ny > 0) {
            if (px > 0) nx--;
            ny--;
        } else if (pressedDown() && ny < SIZE - 1) {
            if (px < ny) nx++;
            ny++;
        }

        if (nx != px || ny != py) {
            if (onPyramid(ny, nx)) {
                px = nx;
                py = ny;
                if (pyramid[py][px] == TARGET) {
                    pyramid[py][px] = DONE;
                    score += 25;
                }
            }
            waitRelease();
        }

        if (millis() - lastEnemy > 350) {
            int dirs = random(4);
            if (dirs == 0 && ex > 0) {
                ex--;
                ey++;
            } else if (dirs == 1 && ex < ey) {
                ex++;
                ey++;
            } else if (dirs == 2 && ey > 0) {
                if (ex > 0) ex--;
                ey--;
            } else if (ex < ey) {
                ex++;
                ey--;
            }
            if (ex == px && ey == py) {
                displayError("Bonk!", true);
                px = 0;
                py = SIZE - 1;
            }
            lastEnemy = millis();
        }

        if (allDone()) {
            render();
            displaySuccess("You win!", true);
            break;
        }

        render();
        delay(16);
    }
}
