#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int GW = 10;
constexpr int GH = 12;
constexpr int MINES = 12;

enum Cell { HIDDEN = 0, REVEALED = 1, FLAGGED = 2, MINE = 3 };

uint8_t board[GH][GW];
uint8_t view[GH][GW];
int cursorX = 0, cursorY = 0;
int score = 0;
int cell = 0;
int ox = 0, oy = 0;
bool generated = false;

int countAdjMines(int x, int y) {
    int n = 0;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            if (!dx && !dy) continue;
            int nx = x + dx, ny = y + dy;
            if (nx >= 0 && ny >= 0 && nx < GW && ny < GH && board[ny][nx] == MINE) n++;
        }
    return n;
}

void generate(int safeX, int safeY) {
    memset(board, 0, sizeof(board));
    int placed = 0;
    while (placed < MINES) {
        int x = random(GW);
        int y = random(GH);
        if ((x == safeX && y == safeY) || board[y][x] == MINE) continue;
        board[y][x] = MINE;
        placed++;
    }
    generated = true;
}

void reveal(int x, int y) {
    if (x < 0 || y < 0 || x >= GW || y >= GH) return;
    if (view[y][x] != HIDDEN) return;
    view[y][x] = REVEALED;
    if (board[y][x] == MINE) return;
    if (countAdjMines(x, y) == 0) {
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) reveal(x + dx, y + dy);
    }
}

bool checkWin() {
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++)
            if (board[y][x] != MINE && view[y][x] != REVEALED) return false;
    return true;
}

uint16_t numColor(int n) {
    static const uint16_t colors[] = {0, TFT_BLUE, TFT_GREEN, TFT_RED, TFT_MAROON, TFT_BROWN, TFT_CYAN, TFT_BLACK, TFT_DARKGREY};
    if (n >= 0 && n <= 8) return colors[n];
    return TFT_WHITE;
}

void render() {
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            bool cur = x == cursorX && y == cursorY;
            if (view[y][x] == HIDDEN) {
                tft.fillRect(sx, sy, cell - 1, cell - 1, cur ? TFT_DARKGREY : TFT_LIGHTGREY);
            } else if (view[y][x] == FLAGGED) {
                tft.fillRect(sx, sy, cell - 1, cell - 1, TFT_RED);
                tft.setTextColor(TFT_WHITE, TFT_RED);
                tft.setTextSize(FP);
                tft.setCursor(sx + cell / 3, sy + cell / 4);
                tft.print('F');
            } else if (board[y][x] == MINE) {
                tft.fillRect(sx, sy, cell - 1, cell - 1, TFT_RED);
            } else {
                tft.fillRect(sx, sy, cell - 1, cell - 1, bruceConfig.bgColor);
                int n = countAdjMines(x, y);
                if (n) {
                    tft.setTextColor(numColor(n), bruceConfig.bgColor);
                    tft.setTextSize(FP);
                    tft.setCursor(sx + cell / 3, sy + cell / 4);
                    tft.print(n);
                }
            }
            if (cur) tft.drawRect(sx, sy, cell - 1, cell - 1, TFT_YELLOW);
        }
    drawHud("Minesweeper", score);
}

} // namespace

void game_minesweeper() {
    score = 0;
    cursorX = GW / 2;
    cursorY = GH / 2;
    generated = false;
    memset(view, 0, sizeof(view));
    cell = min((playW() - 4) / GW, (playH() - 20) / GH);
    if (cell < 8) cell = 8;
    ox = (playW() - GW * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - GH * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) cursorX = max(0, cursorX - 1);
        if (pressedRight()) cursorX = min(GW - 1, cursorX + 1);
        if (pressedUp()) cursorY = max(0, cursorY - 1);
        if (pressedDown()) cursorY = min(GH - 1, cursorY + 1);

        if (pressedAction()) {
            if (view[cursorY][cursorX] == HIDDEN) {
                if (!generated) generate(cursorX, cursorY);
                if (board[cursorY][cursorX] == MINE) {
                    for (int y = 0; y < GH; y++)
                        for (int x = 0; x < GW; x++)
                            if (board[y][x] == MINE) view[y][x] = REVEALED;
                    render();
                    displayError("Boom!", true);
                    break;
                }
                reveal(cursorX, cursorY);
                score += 5;
                if (checkWin()) {
                    render();
                    displaySuccess("You win!", true);
                    break;
                }
            }
            waitRelease();
        }

        if (LongPress && view[cursorY][cursorX] == HIDDEN) {
            view[cursorY][cursorX] = FLAGGED;
            LongPress = false;
            waitRelease();
        }

        render();
        delay(16);
    }
}
