#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int GW = 5;
constexpr int GH = 7;

enum Cell : uint8_t { C_EMPTY = 0, C_FLOOR, C_WALL, C_GOAL, C_BRIDGE };

uint8_t grid[GH][GW];
uint8_t bridgeRot[GH][GW];
int px = 0, py = 0;
int level = 1;
int moves = 0;
int cell = 0, ox = 0, oy = 0;
int selX = 0, selY = 0;

const char *L1[GH] = {
    "..#..",
    "..#..",
    ".#.#.",
    "..@..",
    ".###.",
    "..#G.",
    ".....",
};

const char *L2[GH] = {
    "#####",
    "#...#",
    "#.@.#",
    "#.+.#",
    "#...#",
    "#..G#",
    "#####",
};

const char *L3[GH] = {
    "..#..",
    ".#.#.",
    "..@..",
    ".+.+.",
    "..#..",
    "..G..",
    ".....",
};

const char **levels[] = {L1, L2, L3};
constexpr int NUM_LEVELS = 3;

bool isBridge(int x, int y) { return grid[y][x] == C_BRIDGE; }

void loadLevel(int idx) {
    const char **lv = levels[idx];
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) {
            char c = lv[y][x];
            bridgeRot[y][x] = 0;
            if (c == '#') grid[y][x] = C_WALL;
            else if (c == '.') grid[y][x] = C_FLOOR;
            else if (c == 'G') grid[y][x] = C_GOAL;
            else if (c == '+') {
                grid[y][x] = C_BRIDGE;
                bridgeRot[y][x] = 0;
            } else if (c == '@') {
                grid[y][x] = C_FLOOR;
                px = x;
                py = y;
            } else grid[y][x] = C_FLOOR;
        }
    selX = px;
    selY = py;
}

bool connected(int x1, int y1, int x2, int y2) {
    if (grid[y2][x2] == C_WALL || grid[y2][x2] == C_EMPTY) return false;
    int dx = x2 - x1, dy = y2 - y1;
    if (abs(dx) + abs(dy) != 1) return false;

    if (isBridge(x1, y1)) {
        int r = bridgeRot[y1][x1] & 1;
        if (r == 0 && dy != 0) return false;
        if (r == 1 && dx != 0) return false;
    }
    if (isBridge(x2, y2)) {
        int r = bridgeRot[y2][x2] & 1;
        if (r == 0 && dy != 0) return false;
        if (r == 1 && dx != 0) return false;
    }
    return true;
}

void isoPt(int gx, int gy, int &sx, int &sy) {
    sx = ox + (gx - gy) * cell / 2;
    sy = oy + (gx + gy) * cell / 4;
}

void drawIsoTile(int gx, int gy, uint16_t top, uint16_t side) {
    int x0, y0, x1, y1, x2, y2, x3, y3;
    isoPt(gx, gy, x0, y0);
    isoPt(gx + 1, gy, x1, y1);
    isoPt(gx + 1, gy + 1, x2, y2);
    isoPt(gx, gy + 1, x3, y3);
    tft.fillTriangle(x0, y0, x1, y1, x2, y2, top);
    tft.fillTriangle(x0, y0, x2, y2, x3, y3, top);
    tft.drawLine(x0, y0, x1, y1, side);
    tft.drawLine(x1, y1, x2, y2, side);
    tft.drawLine(x2, y2, x3, y3, side);
    tft.drawLine(x3, y3, x0, y0, side);
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, 0x6B6D);

    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) {
            if (grid[y][x] == C_EMPTY) continue;
            uint16_t top = grid[y][x] == C_WALL ? 0xC618 : 0xE71C;
            if (grid[y][x] == C_GOAL) top = 0x07FF;
            if (isBridge(x, y)) top = bridgeRot[y][x] & 1 ? 0xFD20 : 0xFE60;
            drawIsoTile(x, y, top, 0x8410);
        }

    int sx, sy;
    isoPt(px, py, sx, sy);
    tft.fillCircle(sx, sy - cell / 4, cell / 4, TFT_WHITE);
    tft.fillTriangle(sx, sy - cell / 2, sx - cell / 5, sy, sx + cell / 5, sy, 0xF81F);

    isoPt(selX, selY, sx, sy);
    tft.drawCircle(sx, sy - cell / 6, cell / 3, TFT_YELLOW);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Monument L%d", level);
    drawControlHint();
}

bool tryMove(int dx, int dy) {
    int nx = px + dx, ny = py + dy;
    if (nx < 0 || ny < 0 || nx >= GW || ny >= GH) return false;
    if (!connected(px, py, nx, ny)) return false;
    px = nx;
    py = ny;
    selX = px;
    selY = py;
    moves++;
    return true;
}

void rotateBridge(int x, int y) {
    if (!isBridge(x, y)) return;
    bridgeRot[y][x] ^= 1;
}

} // namespace

void game_monument_valley() {
    level = 1;
    moves = 0;
    cell = min((playW() - 20) / (GW + GH), (playH() - 40) / GH);
    if (cell < 12) cell = 12;
    ox = (playW() - (GW + GH) * cell / 2) / 2;
    oy = topBar() + 24;

    loadLevel(0);
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) selX = max(0, selX - 1);
        if (pressedRight()) selX = min(GW - 1, selX + 1);
        if (pressedUp()) selY = max(0, selY - 1);
        if (pressedDown()) selY = min(GH - 1, selY + 1);

        if (pressedAction()) {
            if (selX == px && selY == py) {
                if (tryMove(0, -1)) {}
                else if (tryMove(1, 0)) {}
                else if (tryMove(0, 1)) {}
                else if (tryMove(-1, 0)) {}
            } else {
                rotateBridge(selX, selY);
            }
            waitRelease();
        }

        if (grid[py][px] == C_GOAL) {
            if (level >= NUM_LEVELS) {
                render();
                displaySuccess("Complete!", true);
                break;
            }
            level++;
            moves = 0;
            loadLevel(level - 1);
            displaySuccess("Level clear!", true);
        }

        render();
        delay(16);
    }
}
