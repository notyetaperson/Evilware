#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int COLS = 8;
constexpr int ROWS = 12;

uint8_t grid[ROWS][COLS];
uint8_t virus[ROWS][COLS];
uint8_t pillA = 0, pillB = 0;
bool horizontal = true;
int px = 3, py = 0;
int score = 0;
int cell = 0, ox = 0, oy = 0;
unsigned long lastFall = 0;

const uint16_t COLORS[] = {TFT_RED, TFT_BLUE, TFT_YELLOW};

void placeViruses() {
    memset(virus, 0, sizeof(virus));
    for (int i = 0; i < 8; i++) {
        int r = random(2, ROWS - 3);
        int c = random(COLS);
        virus[r][c] = random(3) + 1;
    }
}

void newPill() {
    pillA = random(3);
    pillB = random(3);
    horizontal = random(2) == 0;
    px = COLS / 2 - 1;
    py = 0;
}

bool blocked(int x, int y) {
    if (x < 0 || x >= COLS || y >= ROWS) return true;
    return grid[y][x] != 0;
}

void clearMatches() {
    bool changed = true;
    while (changed) {
        changed = false;
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS - 3; c++) {
                uint8_t v = grid[r][c];
                if (v && v == grid[r][c + 1] && v == grid[r][c + 2] && v == grid[r][c + 3]) {
                    for (int k = 0; k < 4; k++) {
                        if (virus[r][c + k]) score += 50;
                        virus[r][c + k] = 0;
                        grid[r][c + k] = 0;
                    }
                    score += 20;
                    changed = true;
                }
            }
        for (int c = 0; c < COLS; c++)
            for (int r = 0; r < ROWS - 3; r++) {
                uint8_t v = grid[r][c];
                if (v && v == grid[r + 1][c] && v == grid[r + 2][c] && v == grid[r + 3][c]) {
                    for (int k = 0; k < 4; k++) {
                        if (virus[r + k][c]) score += 50;
                        virus[r + k][c] = 0;
                        grid[r + k][c] = 0;
                    }
                    score += 20;
                    changed = true;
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

int virusesLeft() {
    int n = 0;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) if (virus[r][c]) n++;
    return n;
}

void lockPill() {
    grid[py][px] = pillA + 1;
    if (horizontal) {
        if (px + 1 < COLS) grid[py][px + 1] = pillB + 1;
    } else if (py + 1 < ROWS) grid[py + 1][px] = pillB + 1;
    clearMatches();
    newPill();
}

void render() {
    tft.fillRect(ox - 1, oy - 1, COLS * cell + 2, ROWS * cell + 2, TFT_DARKGREY);
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            int sx = ox + c * cell + 1;
            int sy = oy + r * cell + 1;
            if (virus[r][c])
                tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 3, COLORS[virus[r][c] - 1]);
            if (grid[r][c])
                tft.fillRect(sx, sy, cell - 2, cell - 2, COLORS[grid[r][c] - 1]);
        }
    tft.fillRect(ox + px * cell + 1, oy + py * cell + 1, cell - 2, cell - 2, COLORS[pillA]);
    if (horizontal && px + 1 < COLS)
        tft.fillRect(ox + (px + 1) * cell + 1, oy + py * cell + 1, cell - 2, cell - 2, COLORS[pillB]);
    else if (!horizontal && py + 1 < ROWS)
        tft.fillRect(ox + px * cell + 1, oy + (py + 1) * cell + 1, cell - 2, cell - 2, COLORS[pillB]);
    drawHud("Dr Mario", score);
}

bool pillBlocked(int x, int y) {
    if (blocked(x, y)) return true;
    if (horizontal) return blocked(x + 1, y);
    return blocked(x, y + 1);
}

} // namespace

void game_dr_mario() {
    score = 0;
    memset(grid, 0, sizeof(grid));
    cell = min((playW() - 4) / COLS, (playH() - 24) / ROWS);
    if (cell < 6) cell = 6;
    ox = (playW() - COLS * cell) / 2;
    oy = topBar() + 18;
    placeViruses();
    newPill();

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) px = max(0, px - 1);
        if (pressedRight()) px = min(COLS - (horizontal ? 2 : 1), px + 1);
        if (pressedAction()) horizontal = !horizontal;

        if (millis() - lastFall > 400) {
            if (!pillBlocked(px, py + 1)) py++;
            else lockPill();
            lastFall = millis();
            if (pillBlocked(px, py)) {
                render();
                displayError("Game Over", true);
                break;
            }
        }

        if (virusesLeft() == 0) {
            render();
            displaySuccess("Cured!", true);
            placeViruses();
            memset(grid, 0, sizeof(grid));
            newPill();
        }

        render();
        delay(16);
    }
}
