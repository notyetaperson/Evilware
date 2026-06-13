#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MW = 11;
constexpr int MH = 8;

const char LEVEL[MH][MW + 1] = {
    "###########",
    "#...#.....#",
    "#.$.#.$...#",
    "#..@..*...#",
    "#...#.$.*.#",
    "#...#..*..#",
    "#...####..#",
    "###########",
};

enum { FLOOR = 0, WALL = 1, BOX = 2, GOAL = 3, BOX_ON_GOAL = 4 };

uint8_t grid[MH][MW];
int px = 0, py = 0;
int moves = 0;
int cell = 0, ox = 0, oy = 0;

void loadLevel() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            char c = LEVEL[y][x];
            if (c == '#') grid[y][x] = WALL;
            else if (c == '.') grid[y][x] = FLOOR;
            else if (c == '$') grid[y][x] = BOX;
            else if (c == '@') {
                grid[y][x] = FLOOR;
                px = x;
                py = y;
            }             else if (c == '*') grid[y][x] = GOAL;
            else grid[y][x] = FLOOR;
        }
}

bool isGoal(int x, int y) {
    return grid[y][x] == GOAL || grid[y][x] == BOX_ON_GOAL;
}

bool isBox(int x, int y) {
    return grid[y][x] == BOX || grid[y][x] == BOX_ON_GOAL;
}

bool won() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++)
            if (grid[y][x] == GOAL) return false;
    return true;
}

void render() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            uint8_t v = grid[y][x];
            if (v == WALL) tft.fillRect(sx, sy, cell, cell, TFT_DARKGREY);
            else {
                uint16_t bg = isGoal(x, y) || v == BOX_ON_GOAL ? TFT_NAVY : bruceConfig.bgColor;
                tft.fillRect(sx, sy, cell, cell, bg);
                if (isGoal(x, y) && v != BOX_ON_GOAL)
                    tft.drawRect(sx + 2, sy + 2, cell - 4, cell - 4, TFT_YELLOW);
                if (isBox(x, y))
                    tft.fillRect(sx + 2, sy + 2, cell - 4, cell - 4, TFT_ORANGE);
            }
        }
    tft.fillCircle(ox + px * cell + cell / 2, oy + py * cell + cell / 2, cell / 3, TFT_CYAN);
    drawHud("Sokoban", moves);
}

bool tryMove(int dx, int dy) {
    int nx = px + dx;
    int ny = py + dy;
    if (grid[ny][nx] == WALL) return false;

    if (isBox(nx, ny)) {
        int bx = nx + dx;
        int by = ny + dy;
        if (grid[by][bx] == WALL || isBox(bx, by)) return false;
        bool onGoal = isGoal(bx, by);
        grid[by][bx] = onGoal ? BOX_ON_GOAL : BOX;
        grid[ny][nx] = isGoal(nx, ny) ? GOAL : FLOOR;
    }

    px = nx;
    py = ny;
    moves++;
    return true;
}

} // namespace

void game_sokoban() {
    moves = 0;
    cell = min((playW() - 4) / MW, (playH() - 20) / MH);
    if (cell < 6) cell = 6;
    ox = (playW() - MW * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - MH * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    loadLevel();
    render();

    while (true) {
        if (exitRequested()) break;

        bool moved = false;
        if (pressedLeft()) moved = tryMove(-1, 0);
        else if (pressedRight()) moved = tryMove(1, 0);
        else if (pressedUp()) moved = tryMove(0, -1);
        else if (pressedDown()) moved = tryMove(0, 1);

        if (moved) {
            waitRelease();
            if (won()) {
                render();
                displayError("You Win!", true);
                moves = 0;
                loadLevel();
            }
        }

        render();
        delay(16);
    }
}
