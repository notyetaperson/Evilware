#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MW = 16;
constexpr int MH = 10;

uint8_t grid[MH][MW];
float px = 0, py = 0;
float vx = 0, vy = 0;
bool onGround = false;
int gold = 0;
int cell = 0, ox = 0, oy = 0;
unsigned long seed = 1;

uint8_t randTile() {
    seed = seed * 1103515245 + 12345;
    int r = (seed >> 16) % 100;
    if (r < 50) return 0;
    if (r < 70) return 1;
    if (r < 82) return 2;
    if (r < 90) return 3;
    return 4;
}

void genLevel() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            if (y == MH - 1) grid[y][x] = 1;
            else if (y == 0 && x == MW - 2) grid[y][x] = 5;
            else grid[y][x] = randTile();
        }
    grid[MH - 2][1] = 0;
    grid[MH - 2][2] = 0;
    px = 2 * cell;
    py = (MH - 2) * cell;
    vx = vy = 0;
    onGround = true;
}

bool solid(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= MW || ty >= MH) return ty >= MH;
    uint8_t t = grid[ty][tx];
    return t == 1 || t == 2;
}

void render() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            int sx = ox + x * cell, sy = oy + y * cell;
            switch (grid[y][x]) {
            case 1:
                tft.fillRect(sx, sy, cell, cell, TFT_BROWN);
                break;
            case 2:
                tft.fillRect(sx, sy, cell, cell, TFT_DARKGREY);
                tft.fillTriangle(sx, sy + cell, sx + cell / 2, sy + 2, sx + cell, sy + cell, TFT_RED);
                break;
            case 3:
                tft.fillRect(sx, sy, cell, cell, TFT_BLACK);
                tft.fillCircle(sx + cell / 2, sy + cell / 2, 3, TFT_YELLOW);
                break;
            case 4:
                tft.fillRect(sx, sy, cell, cell, TFT_BLACK);
                tft.fillCircle(sx + cell / 2, sy + cell / 2, 4, TFT_GREEN);
                break;
            case 5:
                tft.fillRect(sx, sy, cell, cell, TFT_YELLOW);
                break;
            default:
                tft.fillRect(sx, sy, cell, cell, TFT_BLACK);
                break;
            }
        }

    tft.fillRect(ox + (int)px + 2, oy + (int)py + 2, cell - 4, cell - 4, TFT_WHITE);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_ORANGE, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Spelunky G%d", gold);
    drawControlHint();
}

void die() {
    displayError("Permadeath!", true);
    seed = millis();
    gold = 0;
    genLevel();
}

} // namespace

void game_spelunky() {
    gold = 0;
    seed = millis();
    cell = min((playW() - 4) / MW, (playH() - 24) / MH);
    if (cell < 6) cell = 6;
    ox = (playW() - MW * cell) / 2;
    oy = topBar() + 22;

    genLevel();
    tft.fillScreen(TFT_BLACK);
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

        int tx = (int)(px + cell / 2) / cell, ty = (int)(py + cell / 2) / cell;
        if (ty >= 0 && ty < MH && tx >= 0 && tx < MW) {
            if (grid[ty][tx] == 2) die();
            if (grid[ty][tx] == 3) {
                grid[ty][tx] = 0;
                gold += 10;
            }
            if (grid[ty][tx] == 4) die();
            if (grid[ty][tx] == 5) {
                displaySuccess("Escaped!", true);
                seed = millis();
                genLevel();
            }
        }

        if (py > MH * cell) die();

        render();
        delay(16);
    }
}
