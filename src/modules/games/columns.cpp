#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int COLS = 6;
constexpr int ROWS = 14;

uint8_t grid[ROWS][COLS];
uint8_t piece[3];
int px = 2;
int py = -2;
int score = 0;
int cell = 0;
int ox = 0, oy = 0;
unsigned long lastFall = 0;
unsigned long fallDelay = 450;

const uint16_t GEM_COLORS[] = {TFT_RED, TFT_GREEN, TFT_BLUE, TFT_YELLOW, TFT_MAGENTA, TFT_CYAN};

void newPiece() {
    for (int i = 0; i < 3; i++) piece[i] = random(6);
}

bool blocked(int x, int y) {
    if (x < 0 || x >= COLS || y >= ROWS) return true;
    if (y < 0) return false;
    return grid[y][x] != 0;
}

void clearMatches() {
    bool changed = true;
    while (changed) {
        changed = false;
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS - 2; c++)
                if (grid[r][c] && grid[r][c] == grid[r][c + 1] && grid[r][c] == grid[r][c + 2]) {
                    grid[r][c] = grid[r][c + 1] = grid[r][c + 2] = 0;
                    score += 30;
                    changed = true;
                }
        for (int c = 0; c < COLS; c++)
            for (int r = 0; r < ROWS - 2; r++)
                if (grid[r][c] && grid[r][c] == grid[r + 1][c] && grid[r][c] == grid[r + 2][c]) {
                    grid[r][c] = grid[r + 1][c] = grid[r + 2][c] = 0;
                    score += 30;
                    changed = true;
                }
        for (int c = 0; c < COLS; c++) {
            int write = ROWS - 1;
            for (int r = ROWS - 1; r >= 0; r--)
                if (grid[r][c]) grid[write--][c] = grid[r][c];
            while (write >= 0) grid[write--][c] = 0;
        }
    }
}

void lockPiece() {
    for (int i = 0; i < 3; i++) {
        int gy = py - i;
        if (gy >= 0 && gy < ROWS) grid[gy][px] = piece[i] + 1;
    }
    clearMatches();
    py = -2;
    px = COLS / 2 - 1;
    newPiece();
}

void render() {
    tft.fillRect(ox - 1, oy - 1, COLS * cell + 2, ROWS * cell + 2, TFT_DARKGREY);
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (grid[r][c])
                tft.fillRect(ox + c * cell + 1, oy + r * cell + 1, cell - 2, cell - 2, GEM_COLORS[grid[r][c] - 1]);
    for (int i = 0; i < 3; i++) {
        int gy = py - i;
        if (gy < -2) continue;
        int sy = oy + gy * cell + 1;
        if (gy < 0) sy = oy - (1 - gy) * cell + 1;
        tft.fillRect(ox + px * cell + 1, sy, cell - 2, cell - 2, GEM_COLORS[piece[i]]);
    }
    drawHud("Columns", score);
}

} // namespace

void game_columns() {
    score = 0;
    memset(grid, 0, sizeof(grid));
    cell = min((playW() - 4) / COLS, (playH() - 24) / (ROWS + 2));
    if (cell < 8) cell = 8;
    ox = (playW() - COLS * cell) / 2;
    oy = topBar() + 18 + 2 * cell;
    px = COLS / 2 - 1;
    py = -2;
    newPiece();

    tft.fillScreen(bruceConfig.bgColor);
    if (blocked(px, 0)) {
        displayError("Game Over", true);
        return;
    }
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) px = max(0, px - 1);
        if (pressedRight()) px = min(COLS - 1, px + 1);
        if (pressedUp()) {
            uint8_t t = piece[0];
            piece[0] = piece[1];
            piece[1] = piece[2];
            piece[2] = t;
            waitRelease();
        }
        if (pressedDown()) fallDelay = 80;

        if (millis() - lastFall > fallDelay) {
            if (!blocked(px, py + 1)) py++;
            else {
                lockPiece();
                if (blocked(px, 0)) {
                    render();
                    displayError("Game Over", true);
                    break;
                }
            }
            lastFall = millis();
        }
        if (!pressedDown()) fallDelay = 450;
        else fallDelay = 80;

        render();
        delay(16);
    }
}
