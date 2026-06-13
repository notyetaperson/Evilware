#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int GW = 20;
constexpr int GH = 14;
constexpr int MAX_TRAIL = 320;

struct Point {
    int x, y;
};

uint8_t grid[GH][GW];
Point trailP[MAX_TRAIL];
Point trailA[MAX_TRAIL];
int lenP = 0, lenA = 0;
int px = 0, py = 0, pdx = 1, pdy = 0;
int ax = 0, ay = 0, adx = -1, ady = 0;
int score = 0;
int cell = 0, ox = 0, oy = 0;
unsigned long lastStep = 0;

enum { EMPTY = 0, PLAYER = 1, AI = 2 };

void resetRound() {
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) grid[y][x] = EMPTY;
    px = 2;
    py = GH / 2;
    pdx = 1;
    pdy = 0;
    ax = GW - 3;
    ay = GH / 2;
    adx = -1;
    ady = 0;
    lenP = 0;
    lenA = 0;
    grid[py][px] = PLAYER;
    grid[ay][ax] = AI;
}

bool blocked(int x, int y) {
    if (x < 0 || y < 0 || x >= GW || y >= GH) return true;
    return grid[y][x] != EMPTY;
}

void render() {
    tft.fillRect(ox, oy, GW * cell, GH * cell, bruceConfig.bgColor);
    tft.drawRect(ox - 1, oy - 1, GW * cell + 2, GH * cell + 2, TFT_DARKGREY);
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) {
            if (grid[y][x] == EMPTY) continue;
            uint16_t c = grid[y][x] == PLAYER ? TFT_CYAN : TFT_ORANGE;
            tft.fillRect(ox + x * cell + 1, oy + y * cell + 1, cell - 2, cell - 2, c);
        }
    drawHud("Tron", score);
}

int pickAiDir() {
    int dirs[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
    int order[4] = {0, 1, 2, 3};
    for (int i = 3; i > 0; i--) {
        int j = random(i + 1);
        int t = order[i];
        order[i] = order[j];
        order[j] = t;
    }
    for (int i = 0; i < 4; i++) {
        int nx = ax + dirs[order[i]][0];
        int ny = ay + dirs[order[i]][1];
        if (!blocked(nx, ny)) return order[i];
    }
    return -1;
}

} // namespace

void game_tron() {
    score = 0;
    cell = min((playW() - 8) / GW, (playH() - 24) / GH);
    if (cell < 4) cell = 4;
    ox = (playW() - GW * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - GH * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    resetRound();
    render();

    while (true) {
        if (exitRequested()) break;

        int ndx = pdx, ndy = pdy;
        if (pressedLeft() && pdx != 1) {
            ndx = -1;
            ndy = 0;
        } else if (pressedRight() && pdx != -1) {
            ndx = 1;
            ndy = 0;
        } else if (pressedUp() && pdy != 1) {
            ndx = 0;
            ndy = -1;
        } else if (pressedDown() && pdy != -1) {
            ndx = 0;
            ndy = 1;
        }
        if (ndx != pdx || ndy != pdy) {
            pdx = ndx;
            pdy = ndy;
            waitRelease();
        }

        if (millis() - lastStep > 120) {
            int npx = px + pdx;
            int npy = py + pdy;
            bool pCrash = blocked(npx, npy);

            int aiChoice = pickAiDir();
            int nax = ax, nay = ay;
            bool aCrash = true;
            if (aiChoice >= 0) {
                int dirs[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
                nax = ax + dirs[aiChoice][0];
                nay = ay + dirs[aiChoice][1];
                adx = dirs[aiChoice][0];
                ady = dirs[aiChoice][1];
                aCrash = blocked(nax, nay);
            }

            if (pCrash && aCrash) {
                displayError("Draw!", true);
                resetRound();
            } else if (pCrash) {
                displayError("Game Over", true);
                break;
            } else if (aCrash) {
                score += 50;
                resetRound();
            } else {
                grid[py][px] = PLAYER;
                px = npx;
                py = npy;
                grid[py][px] = PLAYER;

                grid[ay][ax] = AI;
                ax = nax;
                ay = nay;
                grid[ay][ax] = AI;
            }

            lastStep = millis();
        }

        render();
        delay(16);
    }
}
