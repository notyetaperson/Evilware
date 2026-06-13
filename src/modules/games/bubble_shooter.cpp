#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int COLS = 8;
constexpr int ROWS = 10;
constexpr int COLORS = 5;

uint8_t grid[ROWS][COLS];
float aimX = 0;
int curColor = 0;
int nextColor = 0;
int score = 0;
int cell = 0;
int ox = 0, oy = 0;
int shooterY = 0;

void removeCluster(int r, int c, int color) {
    if (r < 0 || c < 0 || r >= ROWS || c >= COLS) return;
    if (grid[r][c] != color) return;
    grid[r][c] = 0;
    removeCluster(r + 1, c, color);
    removeCluster(r - 1, c, color);
    removeCluster(r, c + 1, color);
    removeCluster(r, c - 1, color);
}

int floodCount(int r, int c, int color, bool visited[ROWS][COLS]) {
    if (r < 0 || c < 0 || r >= ROWS || c >= COLS) return 0;
    if (visited[r][c] || grid[r][c] != color) return 0;
    visited[r][c] = true;
    return 1 + floodCount(r + 1, c, color, visited) + floodCount(r - 1, c, color, visited) +
           floodCount(r, c + 1, color, visited) + floodCount(r, c - 1, color, visited);
}

bool popMatches() {
    bool popped = false;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            if (!grid[r][c]) continue;
            bool visited[ROWS][COLS] = {};
            if (floodCount(r, c, grid[r][c], visited) >= 3) {
                removeCluster(r, c, grid[r][c]);
                score += 30;
                popped = true;
            }
        }
    for (int c = 0; c < COLS; c++) {
        int write = ROWS - 1;
        for (int r = ROWS - 1; r >= 0; r--)
            if (grid[r][c]) grid[write--][c] = grid[r][c];
        while (write >= 0) grid[write--][c] = 0;
    }
    return popped;
}

uint16_t bubbleColor(int v) {
    static const uint16_t c[] = {TFT_RED, TFT_BLUE, TFT_GREEN, TFT_YELLOW, TFT_MAGENTA};
    if (v >= 1 && v <= COLORS) return c[v - 1];
    return TFT_WHITE;
}

void render() {
    tft.fillRect(ox - 1, oy - 1, COLS * cell + 2, ROWS * cell + 2, TFT_DARKGREY);
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (grid[r][c])
                tft.fillCircle(ox + c * cell + cell / 2, oy + r * cell + cell / 2, cell / 2 - 2, bubbleColor(grid[r][c]));
    tft.fillCircle((int)aimX, shooterY, cell / 2 - 1, bubbleColor(curColor));
    tft.fillCircle(ox + COLS * cell - cell, shooterY, cell / 3, bubbleColor(nextColor));
    drawHud("Bubbles", score);
}

} // namespace

void game_bubble_shooter() {
    score = 0;
    cell = min((playW() - 8) / COLS, (playH() - 30) / (ROWS + 2));
    if (cell < 8) cell = 8;
    ox = (playW() - COLS * cell) / 2;
    oy = topBar() + 20;
    shooterY = oy + ROWS * cell + cell;
    aimX = playW() / 2;
    curColor = random(COLORS) + 1;
    nextColor = random(COLORS) + 1;

    memset(grid, 0, sizeof(grid));
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < COLS; c++) grid[r][c] = random(COLORS) + 1;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    float bx = aimX, by = shooterY;
    float bdx = 0, bdy = -4;
    bool shooting = false;

    while (true) {
        if (exitRequested()) break;

        if (!shooting) {
            if (pressedLeft()) aimX = max((float)ox + cell / 2, aimX - 4);
            if (pressedRight()) aimX = min((float)ox + COLS * cell - cell / 2, aimX + 4);
            if (pressedAction()) {
                bx = aimX;
                by = shooterY;
                bdx = 0;
                bdy = -4;
                shooting = true;
                waitRelease();
            }
        } else {
            bx += bdx;
            by += bdy;
            if (bx <= ox + cell / 2 || bx >= ox + COLS * cell - cell / 2) bdx = -bdx;
            if (by <= oy + cell / 2) {
                int c = (int)((bx - ox) / cell);
                int r = 0;
                if (c >= 0 && c < COLS) {
                    for (; r < ROWS && grid[r][c]; r++) {}
                    if (r < ROWS) {
                        grid[r][c] = curColor;
                        popMatches();
                    }
                }
                curColor = nextColor;
                nextColor = random(COLORS) + 1;
                shooting = false;
            }
            for (int r = 0; r < ROWS && shooting; r++)
                for (int c = 0; c < COLS; c++)
                    if (grid[r][c]) {
                        int cx = ox + c * cell + cell / 2;
                        int cy = oy + r * cell + cell / 2;
                        if ((bx - cx) * (bx - cx) + (by - cy) * (by - cy) < cell * cell / 2) {
                            grid[r][c] = curColor;
                            popMatches();
                            curColor = nextColor;
                            nextColor = random(COLORS) + 1;
                            shooting = false;
                            break;
                        }
                    }
            tft.fillCircle((int)bx, (int)by, 3, bubbleColor(curColor));
        }

        bool empty = true;
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++)
                if (grid[r][c]) empty = false;
        if (empty) {
            render();
            displaySuccess("You win!", true);
            break;
        }

        if (!shooting) render();
        delay(16);
    }
}
