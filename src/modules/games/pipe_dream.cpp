#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int GW = 10;
constexpr int GH = 12;

enum PipeTile : uint8_t {
    TILE_EMPTY = 0,
    TILE_H = 1,
    TILE_V = 2,
    TILE_TL = 3,
    TILE_TR = 4,
    TILE_BL = 5,
    TILE_BR = 6,
    TILE_FLOW = 7,
};

uint8_t grid[GH][GW];
uint8_t nextPiece = 0;
int cursorX = 0, cursorY = 0;
int flowLen = 0;
int score = 0;
int level = 1;
int cell = 0, ox = 0, oy = 0;
unsigned long lastFlow = 0;
unsigned long flowDelay = 800;

int connOut(int type, int dir) {
    switch (type) {
    case TILE_H: return dir == 0 || dir == 2;
    case TILE_V: return dir == 1 || dir == 3;
    case TILE_TL: return dir == 1 || dir == 2;
    case TILE_TR: return dir == 1 || dir == 3;
    case TILE_BL: return dir == 0 || dir == 2;
    case TILE_BR: return dir == 0 || dir == 3;
    case TILE_FLOW: return true;
    default: return false;
    }
}

void randomPiece() { nextPiece = random(1, 7); }

bool extendFlow() {
    if (flowLen == 0) {
        grid[0][0] = TILE_FLOW;
        flowLen = 1;
        return true;
    }
    int x = 0, y = 0;
    int steps = flowLen - 1;
    int prevDir = 2;
    for (int i = 0; i < steps; i++) {
        bool moved = false;
        for (int d = 0; d < 4 && !moved; d++) {
            int nx = x, ny = y;
            if (d == 0) ny--;
            else if (d == 1) nx++;
            else if (d == 2) ny++;
            else nx--;
            if (nx < 0 || ny < 0 || nx >= GW || ny >= GH) continue;
            uint8_t t = grid[ny][nx];
            if (t == TILE_FLOW && connOut(grid[y][x], d) && connOut(t, (d + 2) % 4)) {
                x = nx;
                y = ny;
                prevDir = d;
                moved = true;
            }
        }
        if (!moved) return false;
    }
    int nx = x, ny = y;
    if (prevDir == 0) ny--;
    else if (prevDir == 1) nx++;
    else if (prevDir == 2) ny++;
    else nx--;
    if (nx < 0 || ny < 0 || nx >= GW || ny >= GH) return false;
    if (grid[ny][nx] == TILE_EMPTY) return false;
    if (!connOut(grid[ny][nx], (prevDir + 2) % 4)) return false;
    grid[ny][nx] = TILE_FLOW;
    flowLen++;
    score += 5;
    return true;
}

void drawPipe(int sx, int sy, int type, uint16_t col) {
    tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
    int cx = sx + cell / 2;
    int cy = sy + cell / 2;
    int w = max(2, cell / 4);
    if (type == TILE_H || type == TILE_FLOW) {
        tft.fillRect(sx + 2, cy - w, cell - 4, w * 2, col);
    }
    if (type == TILE_V || type == TILE_FLOW) {
        tft.fillRect(cx - w, sy + 2, w * 2, cell - 4, col);
    }
    if (type == TILE_TL || type == TILE_BL) tft.fillRect(sx + 2, cy - w, cell / 2, w * 2, col);
    if (type == TILE_TR || type == TILE_BR) tft.fillRect(cx - w, cy - w, cell / 2, w * 2, col);
    if (type == TILE_TL || type == TILE_TR) tft.fillRect(cx - w, sy + 2, w * 2, cell / 2, col);
    if (type == TILE_BL || type == TILE_BR) tft.fillRect(cx - w, cy - w, w * 2, cell / 2, col);
}

void render() {
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            if (grid[y][x])
                drawPipe(sx, sy, grid[y][x], grid[y][x] == TILE_FLOW ? TFT_YELLOW : TFT_GREEN);
            else
                tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
        }
    tft.drawRect(ox + cursorX * cell, oy + cursorY * cell, cell, cell, TFT_WHITE);
    drawPipe(ox + GW * cell + 4, oy, nextPiece, TFT_CYAN);
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Pipe %d L%d", score, level);
    drawControlHint();
}

} // namespace

void game_pipe_dream() {
    score = 0;
    level = 1;
    flowLen = 0;
    flowDelay = 800;
    memset(grid, 0, sizeof(grid));
    cell = min((playW() - 20) / (GW + 1), (playH() - 24) / GH);
    if (cell < 6) cell = 6;
    ox = 4;
    oy = topBar() + 18;
    cursorX = 0;
    cursorY = 0;
    randomPiece();

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) cursorX = max(0, cursorX - 1);
        if (pressedRight()) cursorX = min(GW - 1, cursorX + 1);
        if (pressedUp()) cursorY = max(0, cursorY - 1);
        if (pressedDown()) cursorY = min(GH - 1, cursorY + 1);

        if (pressedAction() && grid[cursorY][cursorX] == TILE_EMPTY) {
            grid[cursorY][cursorX] = nextPiece;
            randomPiece();
            waitRelease();
        }

        if (millis() - lastFlow > flowDelay) {
            if (!extendFlow()) {
                displayError("Leak!", true);
                memset(grid, 0, sizeof(grid));
                flowLen = 0;
                level = 1;
                flowDelay = 800;
            } else if (flowLen > 15 + level * 5) {
                level++;
                flowDelay = max(300UL, flowDelay - 60);
                flowLen = 0;
                memset(grid, 0, sizeof(grid));
                score += 100;
            }
            lastFlow = millis();
        }

        render();
        delay(16);
    }
}
