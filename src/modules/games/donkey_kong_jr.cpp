#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int COLS = 11;
constexpr int ROWS = 10;

const char LEVEL[ROWS][COLS + 1] = {
    "..M..=..M..",
    "..V..K..V..",
    ".VVVVVVVVV.",
    "...........",
    ".#########.",
    "...........",
    ".VVVVVVVVV.",
    "...........",
    ".#########.",
    ".....J.....",
};

enum { WALL = 1, VINE = 2, KEY = 3, MARIO = 4 };

uint8_t grid[ROWS][COLS];
int px = 5, py = 9;
int mx = 2, my = 0;
bool hasKey = false;
int score = 0;
int cell = 0;
int ox = 0, oy = 0;
int marioDir = 1;
unsigned long lastMario = 0;

bool onVine(int x, int y) {
    if (x < 0 || y < 0 || x >= COLS || y >= ROWS) return false;
    return grid[y][x] == VINE || grid[y][x] == KEY;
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
            else if (c == 'V') grid[y][x] = VINE;
            else if (c == 'K') grid[y][x] = KEY;
            else if (c == 'M') grid[y][x] = MARIO;
            else grid[y][x] = 0;
        }
    hasKey = false;
}

void render() {
    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLS; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            if (grid[y][x] == WALL) tft.fillRect(sx, sy, cell, cell, TFT_ORANGE);
            else tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
            if (grid[y][x] == VINE) tft.drawFastVLine(sx + cell / 2, sy, cell, TFT_GREEN);
            if (grid[y][x] == KEY && !hasKey) tft.fillRect(sx + 3, sy + 3, cell - 6, cell - 6, TFT_YELLOW);
            if (grid[y][x] == MARIO) tft.fillRect(sx + 2, sy + 2, cell - 4, cell - 4, TFT_RED);
        }
    tft.fillRect(ox + px * cell + 2, oy + py * cell + 2, cell - 4, cell - 4, TFT_BLUE);
    if (my >= 0) tft.fillRect(ox + mx * cell + 2, oy + my * cell + 2, cell - 4, cell - 4, TFT_WHITE);
    drawHud("DK Jr", score);
}

} // namespace

void game_donkey_kong_jr() {
    score = 0;
    px = 5;
    py = 9;
    mx = 2;
    my = 0;
    cell = min((playW() - 4) / COLS, (playH() - 20) / ROWS);
    if (cell < 7) cell = 7;
    ox = (playW() - COLS * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - ROWS * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    loadLevel();
    render();

    while (true) {
        if (exitRequested()) break;

        int dx = 0, dy = 0;
        if (pressedLeft()) dx = -1;
        else if (pressedRight()) dx = 1;
        if (pressedUp() && onVine(px, py)) dy = -1;
        else if (pressedDown() && onVine(px, py)) dy = 1;
        if ((pressedAction() || pressedUp()) && !onVine(px, py) && walkable(px, py - 1)) dy = -1;

        if (dx || dy) {
            int nx = px + dx;
            int ny = py + dy;
            if (walkable(nx, ny) || (dy && onVine(px, py))) {
                px = nx;
                py = ny;
            }
            if (grid[py][px] == KEY) {
                hasKey = true;
                grid[py][px] = VINE;
                score += 100;
            }
            waitRelease();
        }

        if (millis() - lastMario > 400) {
            for (int y = 0; y < ROWS; y++)
                for (int x = 0; x < COLS; x++)
                    if (grid[y][x] == MARIO) {
                        mx = x;
                        my = y;
                    }
            mx += marioDir;
            if (mx <= 1 || mx >= COLS - 2) marioDir = -marioDir;
            lastMario = millis();
        }

        if (px == mx && py == my) {
            displayError("Caught!", true);
            px = 5;
            py = 9;
        }

        if (hasKey && py == 0) {
            render();
            displaySuccess("Papa saved!", true);
            break;
        }

        render();
        delay(16);
    }
}
