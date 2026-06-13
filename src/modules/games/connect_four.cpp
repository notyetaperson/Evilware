#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int COLS = 7;
constexpr int ROWS = 6;

uint8_t grid[ROWS][COLS];
int cursorCol = 3;
bool redTurn = true;
int cell = 0;
int ox = 0, oy = 0;

int lowestRow(int col) {
    for (int r = ROWS - 1; r >= 0; r--)
        if (grid[r][col] == 0) return r;
    return -1;
}

bool checkWin(int player) {
    auto countDir = [&](int r, int c, int dr, int dc) {
        int n = 0;
        while (r >= 0 && c >= 0 && r < ROWS && c < COLS && grid[r][c] == player) {
            n++;
            r += dr;
            c += dc;
        }
        return n;
    };

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            if (grid[r][c] != player) continue;
            if (countDir(r, c, 0, 1) + countDir(r, c, 0, -1) - 1 >= 4) return true;
            if (countDir(r, c, 1, 0) + countDir(r, c, -1, 0) - 1 >= 4) return true;
            if (countDir(r, c, 1, 1) + countDir(r, c, -1, -1) - 1 >= 4) return true;
            if (countDir(r, c, 1, -1) + countDir(r, c, -1, 1) - 1 >= 4) return true;
        }
    return false;
}

void aiDrop() {
    int col = random(COLS);
    for (int tryCol = 0; tryCol < COLS; tryCol++) {
        int c = (col + tryCol) % COLS;
        int r = lowestRow(c);
        if (r >= 0) {
            grid[r][c] = 2;
            return;
        }
    }
}

void render() {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            int sx = ox + c * cell;
            int sy = oy + r * cell;
            tft.fillRect(sx, sy, cell - 2, cell - 2, TFT_BLUE);
            if (grid[r][c] == 1) tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 3, TFT_RED);
            if (grid[r][c] == 2) tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 3, TFT_YELLOW);
        }
    int hx = ox + cursorCol * cell + cell / 2;
    tft.drawLine(hx - cell / 3, oy - 4, hx + cell / 3, oy - 4, redTurn ? TFT_RED : TFT_YELLOW);
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Connect4 %s", redTurn ? "Red" : "Yellow");
    drawControlHint();
}

} // namespace

void game_connect_four() {
    memset(grid, 0, sizeof(grid));
    redTurn = true;
    cursorCol = 3;
    cell = min((playW() - 8) / COLS, (playH() - 24) / ROWS);
    if (cell < 12) cell = 12;
    ox = (playW() - COLS * cell) / 2;
    oy = topBar() + 22 + (playH() - 22 - ROWS * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) cursorCol = max(0, cursorCol - 1);
        if (pressedRight()) cursorCol = min(COLS - 1, cursorCol + 1);

        if (pressedAction() && redTurn) {
            int row = lowestRow(cursorCol);
            if (row >= 0) {
                grid[row][cursorCol] = 1;
                if (checkWin(1)) {
                    render();
                    displaySuccess("You win!", true);
                    break;
                }
                aiDrop();
                if (checkWin(2)) {
                    render();
                    displayError("You lose", true);
                    break;
                }
            }
            waitRelease();
        }

        render();
        delay(16);
    }
}
