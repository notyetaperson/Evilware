#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MW = 15;
constexpr int MH = 10;

const char LEVEL[MH][MW + 1] = {
    "###############",
    "#G.....#.....G#",
    "#.###.#.#.###.#",
    "#.....#.#.....#",
    "###.#.###.#.###",
    "#.....#.#.....#",
    "#.###.#.#.###.#",
    "#G.....#.....G#",
    "#.............#",
    "###############",
};

enum { WALL = 1, GOLD = 2, HOLE = 3, LADDER = 4 };

uint8_t grid[MH][MW];
int px = 1, py = 8;
int goldLeft = 0;
int score = 0;
int cell = 0;
int ox = 0, oy = 0;
unsigned long holeTimer = 0;
int holeX = -1, holeY = -1;

void loadLevel() {
    goldLeft = 0;
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            char c = LEVEL[y][x];
            if (c == '#') grid[y][x] = WALL;
            else if (c == 'G') {
                grid[y][x] = GOLD;
                goldLeft++;
            } else if (c == '.') grid[y][x] = 0;
            else grid[y][x] = 0;
        }
    if (py >= MH - 1) grid[MH - 2][MW / 2] = LADDER;
    grid[MH - 2][MW / 2] = LADDER;
}

bool solid(int x, int y) {
    if (x < 0 || y < 0 || x >= MW || y >= MH) return true;
    return grid[y][x] == WALL;
}

bool walkable(int x, int y) {
    if (x < 0 || y < 0 || x >= MW || y >= MH) return false;
    if (grid[y][x] == HOLE) return false;
    return grid[y][x] != WALL;
}

void render() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            uint8_t v = grid[y][x];
            if (v == WALL) tft.fillRect(sx, sy, cell, cell, TFT_ORANGE);
            else if (v == HOLE) tft.fillRect(sx, sy, cell, cell, TFT_BLACK);
            else if (v == GOLD) {
                tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
                tft.fillRect(sx + cell / 3, sy + cell / 3, cell / 3, cell / 3, TFT_YELLOW);
            } else if (v == LADDER) {
                tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
                tft.drawFastVLine(sx + cell / 2, sy, cell, TFT_BROWN);
            } else tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
        }
    tft.fillRect(ox + px * cell + 2, oy + py * cell + 2, cell - 4, cell - 4, TFT_CYAN);
    drawHud("Lode Runner", score);
}

} // namespace

void game_lode_runner() {
    score = 0;
    px = 1;
    py = 8;
    holeX = holeY = -1;
    cell = min((playW() - 4) / MW, (playH() - 20) / MH);
    if (cell < 5) cell = 5;
    ox = (playW() - MW * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - MH * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    loadLevel();
    render();

    while (true) {
        if (exitRequested()) break;

        int nx = px, ny = py;
        if (pressedLeft()) nx--;
        else if (pressedRight()) nx++;
        else if (pressedUp()) ny--;
        else if (pressedDown()) ny++;

        if (pressedAction()) {
            int tx = px;
            int ty = py + 1;
            if (ty < MH && grid[ty][tx] == 0 && ty + 1 < MH && grid[ty + 1][tx] == WALL) {
                grid[ty][tx] = HOLE;
                holeX = tx;
                holeY = ty;
                holeTimer = millis();
            }
            waitRelease();
        }

        if (holeX >= 0 && millis() - holeTimer > 3000) {
            grid[holeY][holeX] = 0;
            holeX = holeY = -1;
        }

        if ((nx != px || ny != py) && walkable(nx, ny)) {
            px = nx;
            py = ny;
            if (grid[py][px] == GOLD) {
                grid[py][px] = 0;
                goldLeft--;
                score += 50;
            }
            if (grid[py][px] == LADDER && goldLeft == 0) {
                render();
                displaySuccess("You win!", true);
                break;
            }
            waitRelease();
        }

        render();
        delay(16);
    }
}
