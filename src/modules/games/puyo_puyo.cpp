#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int COLS = 6;
constexpr int ROWS = 12;

uint8_t grid[ROWS][COLS];
uint8_t pair[2];
int px = 2;
int py = -1;
int score = 0;
int cell = 0;
int ox = 0, oy = 0;
unsigned long lastFall = 0;

const uint16_t COLORS[] = {TFT_RED, TFT_GREEN, TFT_BLUE, TFT_YELLOW};

void newPair() {
    pair[0] = random(4);
    pair[1] = random(4);
}

bool blocked(int x, int y) {
    if (x < 0 || x >= COLS || y >= ROWS) return true;
    if (y < 0) return false;
    return grid[y][x] != 0;
}

int flood(int r, int c, int color, bool seen[ROWS][COLS]) {
    if (r < 0 || c < 0 || r >= ROWS || c >= COLS) return 0;
    if (seen[r][c] || grid[r][c] != color + 1) return 0;
    seen[r][c] = true;
    return 1 + flood(r + 1, c, color, seen) + flood(r - 1, c, color, seen) + flood(r, c + 1, color, seen) +
           flood(r, c - 1, color, seen);
}

void clearPuyos() {
    bool again = true;
    while (again) {
        again = false;
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++) {
                if (!grid[r][c]) continue;
                bool seen[ROWS][COLS] = {};
                if (flood(r, c, grid[r][c] - 1, seen) >= 4) {
                    for (int y = 0; y < ROWS; y++)
                        for (int x = 0; x < COLS; x++)
                            if (seen[y][x]) grid[y][x] = 0;
                    score += 40;
                    again = true;
                }
            }
        for (int c = 0; c < COLS; c++) {
            int w = ROWS - 1;
            for (int r = ROWS - 1; r >= 0; r--)
                if (grid[r][c]) grid[w--][c] = grid[r][c];
            while (w >= 0) grid[w--][c] = 0;
        }
    }
}

void lockPair() {
    if (py >= 0) grid[py][px] = pair[0] + 1;
    if (py >= 1) grid[py - 1][px] = pair[1] + 1;
    clearPuyos();
    py = 0;
    px = COLS / 2 - 1;
    newPair();
}

void render() {
    tft.fillRect(ox - 1, oy - 1, COLS * cell + 2, ROWS * cell + 2, TFT_DARKGREY);
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (grid[r][c])
                tft.fillCircle(ox + c * cell + cell / 2, oy + r * cell + cell / 2, cell / 2 - 2, COLORS[grid[r][c] - 1]);
    if (py >= 0)
        tft.fillCircle(ox + px * cell + cell / 2, oy + py * cell + cell / 2, cell / 2 - 2, COLORS[pair[0]]);
    if (py >= 1)
        tft.fillCircle(ox + px * cell + cell / 2, oy + (py - 1) * cell + cell / 2, cell / 2 - 2, COLORS[pair[1]]);
    drawHud("Puyo Puyo", score);
}

} // namespace

void game_puyo_puyo() {
    score = 0;
    memset(grid, 0, sizeof(grid));
    cell = min((playW() - 4) / COLS, (playH() - 20) / (ROWS + 1));
    if (cell < 8) cell = 8;
    ox = (playW() - COLS * cell) / 2;
    oy = topBar() + 18 + cell;
    px = COLS / 2 - 1;
    py = 0;
    newPair();
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) px = max(0, px - 1);
        if (pressedRight()) px = min(COLS - 1, px + 1);
        if (pressedUp()) {
            uint8_t t = pair[0];
            pair[0] = pair[1];
            pair[1] = t;
            waitRelease();
        }
        if (pressedDown()) {
            while (!blocked(px, py + 1)) py++;
            lockPair();
            if (blocked(px, 0)) {
                render();
                displayError("Game Over", true);
                break;
            }
            waitRelease();
        }

        if (millis() - lastFall > 400) {
            if (!blocked(px, py + 1)) py++;
            else {
                lockPair();
                if (blocked(px, 0)) {
                    render();
                    displayError("Game Over", true);
                    break;
                }
            }
            lastFall = millis();
        }

        render();
        delay(16);
    }
}
