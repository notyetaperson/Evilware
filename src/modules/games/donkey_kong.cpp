#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int COLS = 11;
constexpr int ROWS = 9;

// # wall  L ladder  .=goal top row  B barrel spawn
const char LEVEL[ROWS][COLS + 1] = {
    ".....=.....",
    ".....L.....",
    "....LLL....",
    "#...LLL...#",
    "#..LLLLL..#",
    "#...LLL...#",
    "#### L ####",
    "     L     ",
    "BBBBBBBBBBB",
};

enum { WALL = 1, LADDER = 2, GOAL = 3 };

uint8_t grid[ROWS][COLS];
struct Barrel {
    int x, y;
    float dx;
    bool active;
};

Barrel barrels[6];
int px = 5, py = 7;
int score = 0;
int cell = 0;
int ox = 0;
int oy = 0;
unsigned long lastBarrel = 0;

bool onLadder(int x, int y) {
    if (x < 0 || y < 0 || x >= COLS || y >= ROWS) return false;
    return grid[y][x] == LADDER || grid[y][x] == GOAL;
}

bool walkable(int x, int y) {
    if (x < 0 || y < 0 || x >= COLS || y >= ROWS) return false;
    return grid[y][x] != WALL;
}

void loadLevel() {
    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLS; x++) {
            char c = LEVEL[y][x];
            if (c == '#') grid[y][x] = WALL;
            else if (c == 'L') grid[y][x] = LADDER;
            else if (c == '=') grid[y][x] = GOAL;
            else if (c == 'B') grid[y][x] = WALL;
            else grid[y][x] = 0;
        }
    for (int i = 0; i < 6; i++) barrels[i].active = false;
}

void spawnBarrel() {
    for (int i = 0; i < 6; i++) {
        if (barrels[i].active) continue;
        barrels[i] = {0, 1, 1.0f, true};
        return;
    }
}

void drawCell(int x, int y) {
    int sx = ox + x * cell;
    int sy = oy + y * cell;
    uint8_t v = grid[y][x];
    if (v == WALL) tft.fillRect(sx, sy, cell, cell, TFT_ORANGE);
    else tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
    if (v == LADDER) tft.drawFastVLine(sx + cell / 2, sy, cell, TFT_BROWN);
    if (v == GOAL) tft.fillRect(sx + 2, sy + 2, cell - 4, 4, TFT_PINK);
}

void render() {
    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLS; x++) drawCell(x, y);
    tft.fillRect(ox + px * cell + 2, oy + py * cell + 2, cell - 4, cell - 4, TFT_BLUE);
    for (int i = 0; i < 6; i++) {
        if (!barrels[i].active) continue;
        int bx = ox + (int)(barrels[i].x * cell);
        int by = oy + barrels[i].y * cell + cell / 3;
        tft.fillCircle(bx + cell / 2, by, cell / 3, TFT_BROWN);
    }
    drawHud("Donkey Kong", score);
}

} // namespace

void game_donkey_kong() {
    score = 0;
    px = 5;
    py = 7;
    loadLevel();
    cell = min((playW() - 4) / COLS, (playH() - 20) / ROWS);
    if (cell < 8) cell = 8;
    ox = (playW() - COLS * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - ROWS * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        int dx = 0, dy = 0;
        if (pressedLeft()) dx = -1;
        else if (pressedRight()) dx = 1;
        if (pressedUp() && onLadder(px, py)) dy = -1;
        else if (pressedDown() && onLadder(px, py)) dy = 1;
        if ((pressedAction() || pressedUp()) && !onLadder(px, py) && walkable(px, py - 1)) dy = -1;

        if (dx || dy) {
            int nx = px + dx;
            int ny = py + dy;
            if (walkable(nx, ny) || (dy && onLadder(px, py))) {
                px = nx;
                py = ny;
            }
            waitRelease();
        }

        if (millis() - lastBarrel > 1200) {
            spawnBarrel();
            lastBarrel = millis();
        }

        for (int i = 0; i < 6; i++) {
            if (!barrels[i].active) continue;
            barrels[i].x += barrels[i].dx * 0.08f;
            if (barrels[i].x >= COLS - 1) {
                barrels[i].y++;
                barrels[i].dx = -barrels[i].dx;
                barrels[i].x = COLS - 1;
            } else if (barrels[i].x <= 0) {
                barrels[i].y++;
                barrels[i].dx = -barrels[i].dx;
                barrels[i].x = 0;
            }
            if (barrels[i].y >= ROWS - 1) barrels[i].active = false;

            int bx = (int)(barrels[i].x + 0.5f);
            if (bx == px && barrels[i].y == py) {
                displayError("Bonk!", true);
                px = 5;
                py = 7;
                break;
            }
        }

        if (grid[py][px] == GOAL) {
            render();
            displaySuccess("Rescued!", true);
            break;
        }

        render();
        delay(16);
    }
}
