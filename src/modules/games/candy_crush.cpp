#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int COLS = 7;
constexpr int ROWS = 9;
constexpr int COLORS = 5;
constexpr int TARGET = 500;

uint8_t grid[ROWS][COLS];
int selR = -1, selC = -1;
int curR = 0, curC = 0;
int score = 0;
int moves = 25;
int cell = 0;
int ox = 0, oy = 0;

const uint16_t CANDY_COL[] = {TFT_RED, TFT_BLUE, TFT_GREEN, TFT_YELLOW, TFT_MAGENTA};

void fillGrid() {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            uint8_t v;
            do v = random(COLORS) + 1;
            while ((c >= 2 && grid[r][c - 1] == v && grid[r][c - 2] == v) ||
                   (r >= 2 && grid[r - 1][c] == v && grid[r - 2][c] == v));
            grid[r][c] = v;
        }
}

bool clearMatches() {
    bool marked[ROWS][COLS] = {};
    bool found = false;

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS - 2; c++)
            if (grid[r][c] && grid[r][c] == grid[r][c + 1] && grid[r][c] == grid[r][c + 2]) {
                marked[r][c] = marked[r][c + 1] = marked[r][c + 2] = true;
                found = true;
            }

    for (int c = 0; c < COLS; c++)
        for (int r = 0; r < ROWS - 2; r++)
            if (grid[r][c] && grid[r][c] == grid[r + 1][c] && grid[r][c] == grid[r + 2][c]) {
                marked[r][c] = marked[r + 1][c] = marked[r + 2][c] = true;
                found = true;
            }

    if (!found) return false;

    int cleared = 0;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (marked[r][c]) {
                grid[r][c] = 0;
                cleared++;
            }
    score += cleared * 15;

    for (int c = 0; c < COLS; c++) {
        int w = ROWS - 1;
        for (int r = ROWS - 1; r >= 0; r--)
            if (grid[r][c]) grid[w--][c] = grid[r][c];
        while (w >= 0) grid[w--][c] = random(COLORS) + 1;
    }
    return true;
}

bool hasMatch() {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS - 2; c++)
            if (grid[r][c] && grid[r][c] == grid[r][c + 1] && grid[r][c] == grid[r][c + 2]) return true;
    for (int c = 0; c < COLS; c++)
        for (int r = 0; r < ROWS - 2; r++)
            if (grid[r][c] && grid[r][c] == grid[r + 1][c] && grid[r][c] == grid[r + 2][c]) return true;
    return false;
}

void cascade() {
    while (clearMatches()) delay(120);
}

bool adjacent(int r1, int c1, int r2, int c2) {
    return abs(r1 - r2) + abs(c1 - c2) == 1;
}

bool trySwap(int r1, int c1, int r2, int c2) {
    uint8_t t = grid[r1][c1];
    grid[r1][c1] = grid[r2][c2];
    grid[r2][c2] = t;
    if (hasMatch()) {
        moves--;
        cascade();
        return true;
    }
    grid[r2][c2] = grid[r1][c1];
    grid[r1][c1] = t;
    return false;
}

void render() {
    tft.fillRect(ox - 1, oy - 1, COLS * cell + 2, ROWS * cell + 2, TFT_DARKGREY);
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            int sx = ox + c * cell;
            int sy = oy + r * cell;
            uint8_t v = grid[r][c];
            if (!v) {
                tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
                continue;
            }
            tft.fillRoundRect(sx + 1, sy + 1, cell - 2, cell - 2, 4, CANDY_COL[v - 1]);
        }

    if (selR >= 0) tft.drawRect(ox + selC * cell, oy + selR * cell, cell, cell, TFT_WHITE);
    tft.drawRect(ox + curC * cell, oy + curR * cell, cell, cell, TFT_CYAN);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Candy %d/%d M%d", score, TARGET, moves);
    drawControlHint();
}

} // namespace

void game_candy_crush() {
    score = 0;
    moves = 25;
    selR = selC = -1;
    curR = curC = 0;
    cell = min((playW() - 4) / COLS, (playH() - 24) / ROWS);
    if (cell < 8) cell = 8;
    ox = (playW() - COLS * cell) / 2;
    oy = topBar() + 18;

    fillGrid();
    while (hasMatch()) cascade();

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) curC = max(0, curC - 1);
        if (pressedRight()) curC = min(COLS - 1, curC + 1);
        if (pressedUp()) curR = max(0, curR - 1);
        if (pressedDown()) curR = min(ROWS - 1, curR + 1);

        if (pressedAction()) {
            if (selR < 0) {
                selR = curR;
                selC = curC;
            } else if (selR == curR && selC == curC) {
                selR = selC = -1;
            } else if (adjacent(selR, selC, curR, curC)) {
                trySwap(selR, selC, curR, curC);
                selR = selC = -1;
            } else {
                selR = curR;
                selC = curC;
            }
            waitRelease();
        }

        if (score >= TARGET) {
            render();
            displaySuccess("Level clear!", true);
            break;
        }
        if (moves <= 0) {
            render();
            displayError("Out of moves", true);
            break;
        }

        render();
        delay(16);
    }
}
