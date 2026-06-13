#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MW = 24;
constexpr int MH = 9;

const char LEVEL[MH][MW + 1] = {
    "........................",
    "........................",
    "...........####.........",
    "......###.......###.....",
    "..@..#....^^....#..E....",
    "......#...........#.....",
    "......####.....####.....",
    "........................",
    "########################",
};

enum : uint8_t { T_EMPTY = 0, T_WALL, T_SPIKE, T_EXIT, T_SPIDER };

uint8_t grid[MH][MW];
float px = 0, py = 0, vx = 0, vy = 0;
bool onGround = false;
int cell = 0, ox = 0, oy = 0, camX = 0;
float spiderX = 0;
bool spiderActive = false;

void loadLevel() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            char c = LEVEL[y][x];
            if (c == '#') grid[y][x] = T_WALL;
            else if (c == '^') grid[y][x] = T_SPIKE;
            else if (c == 'E') grid[y][x] = T_EXIT;
            else if (c == '@') {
                grid[y][x] = T_EMPTY;
                px = x * cell;
                py = y * cell;
            } else grid[y][x] = T_EMPTY;
        }
    spiderX = 14 * cell;
    spiderActive = true;
}

bool solid(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= MW || ty >= MH) return ty >= MH;
    return grid[ty][tx] == T_WALL || grid[ty][tx] == T_SPIKE;
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, TFT_BLACK);

    int c0 = max(0, camX / cell - 1);
    int c1 = min(MW, c0 + playW() / cell + 3);
    for (int y = 0; y < MH; y++)
        for (int x = c0; x < c1; x++) {
            int sx = ox + x * cell - camX;
            int sy = oy + y * cell;
            if (grid[y][x] == T_WALL) tft.fillRect(sx, sy, cell, cell, 0x2104);
            else if (grid[y][x] == T_SPIKE)
                tft.fillTriangle(sx, sy + cell, sx + cell / 2, sy + 2, sx + cell, sy + cell, TFT_WHITE);
            else if (grid[y][x] == T_EXIT) tft.fillRect(sx + 3, sy + 3, cell - 6, cell - 6, TFT_WHITE);
        }

    if (spiderActive) {
        int sx = ox + (int)spiderX - camX;
        int sy = oy + 3 * cell;
        tft.fillCircle(sx, sy, 8, TFT_BLACK);
        tft.drawLine(sx - 10, sy - 4, sx + 10, sy + 4, TFT_BLACK);
        tft.drawLine(sx - 10, sy + 4, sx + 10, sy - 4, TFT_BLACK);
    }

    int psx = ox + (int)px - camX;
    int psy = oy + (int)py;
    tft.fillCircle(psx + cell / 2, psy + cell / 2, cell / 3, TFT_BLACK);
    tft.fillCircle(psx + cell / 2 + 2, psy + cell / 2 - 2, 2, TFT_WHITE);

    drawHud("Limbo", 0);
}

void die() {
    displayError("...", true);
    loadLevel();
    vx = vy = 0;
}

} // namespace

void game_limbo() {
    cell = min(playW() / 9, (playH() - 24) / MH);
    if (cell < 8) cell = 8;
    ox = 0;
    oy = topBar() + 20;

    loadLevel();
    tft.fillScreen(TFT_BLACK);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) vx = -2.0f;
        else if (pressedRight()) vx = 2.0f;
        else vx *= 0.7f;

        if (pressedAction() && onGround) {
            vy = -5.5f;
            onGround = false;
            waitRelease();
        }

        vy += 0.34f;
        float npx = px + vx, npy = py + vy;
        onGround = false;

        int ftX = (int)(npx + cell / 2) / cell, ftY = (int)(npy + cell) / cell;
        if (solid(ftX, ftY) && vy >= 0) {
            npy = ftY * cell - cell;
            vy = 0;
            onGround = true;
        }
        if (solid((int)(npx + cell / 2) / cell, (int)npy / cell)) {
            npy = ((int)npy / cell + 1) * cell;
            vy = 0;
        }
        if (vx > 0 && solid((int)(npx + cell) / cell, (int)(npy + cell / 2) / cell)) npx = px;
        if (vx < 0 && solid((int)npx / cell, (int)(npy + cell / 2) / cell)) npx = px;

        px = npx;
        py = npy;

        if (grid[(int)(py + cell / 2) / cell][(int)(px + cell / 2) / cell] == T_SPIKE) die();

        if (spiderActive) {
            spiderX += 1.2f;
            if (spiderX > 20 * cell) spiderActive = false;
            if (fabs(spiderX - px) < cell && py < 5 * cell) die();
        }

        int tx = (int)(px + cell / 2) / cell, ty = (int)(py + cell / 2) / cell;
        if (ty >= 0 && ty < MH && tx >= 0 && tx < MW && grid[ty][tx] == T_EXIT) {
            render();
            displaySuccess("Out...", true);
            break;
        }

        if (py > MH * cell) die();

        int target = (int)px - playW() / 3;
        if (target < 0) target = 0;
        camX += (target - camX) / 3;

        render();
        delay(16);
    }
}
