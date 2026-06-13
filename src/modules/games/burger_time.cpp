#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int COLS = 9;
constexpr int ROWS = 7;

// layer: 0=bottom bun, 1=patty, 2=cheese, 3=lettuce, 4=top bun
const char LEVEL[ROWS][COLS + 1] = {
    ".........",
    ".........",
    ".........",
    "..L.L.L..",
    ".#######.",
    ".........",
    "P.P.P.P.P",
};

enum { EMPTY = 0, PLAT = 1, BURGER = 2, ENEMY = 3, PEPPER = 4 };

uint8_t grid[ROWS][COLS];
struct Walker {
    int x, y;
    int dx;
    bool active;
};

Walker enemies[3];
int px = 4, py = 6;
int score = 0;
int cell = 0;
int ox = 0, oy = 0;
bool hasPepper = false;
unsigned long pepperTimer = 0;

void loadLevel() {
    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLS; x++) {
            char c = LEVEL[y][x];
            if (c == '#') grid[y][x] = PLAT;
            else if (c == 'L') grid[y][x] = BURGER;
            else if (c == 'P') grid[y][x] = PLAT;
            else grid[y][x] = EMPTY;
        }
    grid[6][px] = PLAT;
    enemies[0] = {1, 3, 1, true};
    enemies[1] = {7, 3, -1, true};
    enemies[2] = {4, 1, 1, true};
}

bool walkable(int x, int y) {
    if (x < 0 || y < 0 || x >= COLS || y >= ROWS) return false;
    return grid[y][x] == PLAT || grid[y][x] == BURGER;
}

void dropBurger(int x, int y) {
    if (grid[y][x] != BURGER) return;
    for (int yy = y + 1; yy < ROWS; yy++) {
        if (grid[yy][x] == PLAT) {
            grid[y][x] = EMPTY;
            grid[yy][x] = BURGER;
            score += 20;
            return;
        }
        if (grid[yy][x] == BURGER) return;
    }
    grid[y][x] = EMPTY;
    score += 50;
}

void render() {
    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLS; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            if (grid[y][x] == PLAT) tft.fillRect(sx, sy, cell, cell, TFT_BROWN);
            else if (grid[y][x] == BURGER) tft.fillRect(sx + 2, sy + 2, cell - 4, cell - 4, TFT_YELLOW);
            else tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
        }
    for (int i = 0; i < 3; i++) {
        if (!enemies[i].active) continue;
        tft.fillRect(ox + enemies[i].x * cell + 2, oy + enemies[i].y * cell + 2, cell - 4, cell - 4, TFT_RED);
    }
    tft.fillRect(ox + px * cell + 2, oy + py * cell + 2, cell - 4, cell - 4, hasPepper ? TFT_ORANGE : TFT_WHITE);
    drawHud("BurgerTime", score);
}

} // namespace

void game_burger_time() {
    score = 0;
    px = 4;
    py = 6;
    hasPepper = false;
    cell = min((playW() - 4) / COLS, (playH() - 20) / ROWS);
    if (cell < 8) cell = 8;
    ox = (playW() - COLS * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - ROWS * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    loadLevel();
    render();

    while (true) {
        if (exitRequested()) break;

        if (hasPepper && millis() - pepperTimer > 4000) hasPepper = false;

        int nx = px, ny = py;
        if (pressedLeft()) nx--;
        else if (pressedRight()) nx++;
        else if (pressedUp()) ny--;
        else if (pressedDown()) ny++;

        if ((nx != px || ny != py) && walkable(nx, ny)) {
            px = nx;
            py = ny;
            if (grid[py][px] == BURGER) dropBurger(px, py);
            waitRelease();
        }

        if (pressedAction() && !hasPepper) {
            hasPepper = true;
            pepperTimer = millis();
            for (int i = 0; i < 3; i++) enemies[i].active = false;
            waitRelease();
        }

        for (int i = 0; i < 3; i++) {
            if (!enemies[i].active) continue;
            int ex = enemies[i].x + enemies[i].dx;
            if (ex <= 0 || ex >= COLS - 1 || !walkable(ex, enemies[i].y)) enemies[i].dx = -enemies[i].dx;
            else enemies[i].x = ex;
            if (enemies[i].x == px && enemies[i].y == py && !hasPepper) {
                displayError("Squish!", true);
                px = 4;
                py = 6;
            }
        }

        bool burgers = false;
        for (int y = 0; y < ROWS; y++)
            for (int x = 0; x < COLS; x++)
                if (grid[y][x] == BURGER) burgers = true;
        if (!burgers) {
            render();
            displaySuccess("Order up!", true);
            break;
        }

        render();
        delay(16);
    }
}
