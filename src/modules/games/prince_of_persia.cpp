#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MW = 20;
constexpr int MH = 10;

const char LEVEL[MH][MW + 1] = {
    "....................",
    "....................",
    "..........####......",
    "........##....##....",
    "......##........##..",
    "....##....^^....##..",
    "....##..##..##..##..",
    "....##..........##..",
    "....####......D###..",
    "####################",
};

enum { EMPTY = 0, WALL = 1, SPIKE = 2, DOOR = 3 };

uint8_t grid[MH][MW];
float px = 0, py = 0;
float vx = 0, vy = 0;
bool onGround = false;
int score = 0;
int cell = 0, ox = 0, oy = 0;
unsigned long startTime = 0;

bool solid(int x, int y) {
    if (x < 0 || y < 0 || x >= MW || y >= MH) return true;
    uint8_t v = grid[y][x];
    return v == WALL || v == SPIKE;
}

void loadLevel() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            char c = LEVEL[y][x];
            if (c == '#') grid[y][x] = WALL;
            else if (c == '^') grid[y][x] = SPIKE;
            else if (c == 'D') grid[y][x] = DOOR;
            else grid[y][x] = EMPTY;
        }
    px = 2 * cell;
    py = 7 * cell;
    vx = 0;
    vy = 0;
    onGround = false;
}

void render() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            switch (grid[y][x]) {
            case WALL:
                tft.fillRect(sx, sy, cell, cell, TFT_DARKGREY);
                break;
            case SPIKE:
                tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
                tft.fillTriangle(sx, sy + cell, sx + cell / 2, sy, sx + cell, sy + cell, TFT_RED);
                break;
            case DOOR:
                tft.fillRect(sx, sy, cell, cell, TFT_GREEN);
                break;
            default:
                tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
                break;
            }
        }
    tft.fillRect(ox + (int)px + 2, oy + (int)py + 2, cell - 4, cell - 2, TFT_CYAN);
    tft.fillRect(ox + (int)px + 4, oy + (int)py - 4, cell - 8, 6, TFT_WHITE);
    int secs = (millis() - startTime) / 1000;
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("PoP %d T%ds", score, secs);
    drawControlHint();
}

int tileAt(float x, float y) {
    int tx = (int)(x / cell);
    int ty = (int)(y / cell);
    if (tx < 0 || ty < 0 || tx >= MW || ty >= MH) return WALL;
    return grid[ty][tx];
}

} // namespace

void game_prince_of_persia() {
    score = 0;
    cell = min((playW() - 4) / MW, (playH() - 20) / MH);
    if (cell < 5) cell = 5;
    ox = (playW() - MW * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - MH * cell) / 2;
    startTime = millis();

    tft.fillScreen(bruceConfig.bgColor);
    loadLevel();
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) vx = -2.2f;
        else if (pressedRight()) vx = 2.2f;
        else vx *= 0.7f;

        if (pressedAction() && onGround) {
            vy = -5.5f;
            onGround = false;
            waitRelease();
        }

        vy += 0.35f;
        float npx = px + vx;
        float npy = py + vy;

        int feetX = (int)(npx + cell / 2) / cell;
        int feetY = (int)(npy + cell) / cell;
        if (solid(feetX, feetY) && vy >= 0) {
            npy = feetY * cell - cell;
            vy = 0;
            onGround = true;
        } else onGround = false;

        int headX = (int)(npx + cell / 2) / cell;
        int headY = (int)npy / cell;
        if (solid(headX, headY)) {
            npy = (headY + 1) * cell;
            vy = 0;
        }

        if (vx > 0 && solid((int)(npx + cell) / cell, (int)(npy + cell / 2) / cell)) npx = px;
        if (vx < 0 && solid((int)npx / cell, (int)(npy + cell / 2) / cell)) npx = px;

        px = npx;
        py = npy;

        int tx = (int)(px + cell / 2) / cell;
        int ty = (int)(py + cell / 2) / cell;
        if (grid[ty][tx] == SPIKE) {
            displayError("Game Over", true);
            loadLevel();
        }
        if (grid[ty][tx] == DOOR) {
            score += 100;
            render();
            displaySuccess("Princess saved!", true);
            loadLevel();
            startTime = millis();
        }

        if (py > MH * cell) {
            displayError("Fell!", true);
            loadLevel();
        }

        render();
        delay(16);
    }
}
