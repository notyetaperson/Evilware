#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int BS = 8;
enum { EMPTY = 0, RED = 1, RED_KING = 2, BLACK = 3, BLACK_KING = 4 };

uint8_t board[BS][BS];
bool redTurn = true;
int selX = -1, selY = -1;
int cell = 0;
int ox = 0, oy = 0;

bool darkSquare(int x, int y) { return (x + y) % 2 == 1; }

void setupBoard() {
    memset(board, 0, sizeof(board));
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < BS; x++)
            if (darkSquare(x, y)) board[y][x] = RED;
    for (int y = 5; y < BS; y++)
        for (int x = 0; x < BS; x++)
            if (darkSquare(x, y)) board[y][x] = BLACK;
}

bool isRed(int p) { return p == RED || p == RED_KING; }
bool isBlack(int p) { return p == BLACK || p == BLACK_KING; }
bool own(int p) { return redTurn ? isRed(p) : isBlack(p); }
bool enemy(int p) { return redTurn ? isBlack(p) : isRed(p); }

bool validMove(int fx, int fy, int tx, int ty) {
    if (!darkSquare(tx, ty)) return false;
    int p = board[fy][fx];
    if (board[ty][tx] != EMPTY && own(board[ty][tx])) return false;
    int dx = tx - fx;
    int dy = ty - fy;
    if (abs(dx) != 1 || abs(dy) != 1) return false;
    if (board[ty][tx] != EMPTY && !enemy(board[ty][tx])) return false;
    if (board[ty][tx] == EMPTY && dy != (redTurn ? 1 : -1)) return false;
    return true;
}

void maybeKing(int x, int y) {
    if (board[y][x] == RED && y == BS - 1) board[y][x] = RED_KING;
    if (board[y][x] == BLACK && y == 0) board[y][x] = BLACK_KING;
}

void aiMove() {
    int moves[64][4];
    int count = 0;
    for (int y = 0; y < BS; y++)
        for (int x = 0; x < BS; x++) {
            if (!isBlack(board[y][x])) continue;
            for (int ty = 0; ty < BS; ty++)
                for (int tx = 0; tx < BS; tx++) {
                    redTurn = false;
                    if (validMove(x, y, tx, ty)) {
                        moves[count][0] = x;
                        moves[count][1] = y;
                        moves[count][2] = tx;
                        moves[count][3] = ty;
                        count++;
                    }
                }
        }
    redTurn = true;
    if (!count) return;
    int m = random(count);
    board[moves[m][3]][moves[m][2]] = board[moves[m][1]][moves[m][0]];
    board[moves[m][1]][moves[m][0]] = EMPTY;
    maybeKing(moves[m][2], moves[m][3]);
}

int countPieces(bool red) {
    int n = 0;
    for (int y = 0; y < BS; y++)
        for (int x = 0; x < BS; x++)
            if (red ? isRed(board[y][x]) : isBlack(board[y][x])) n++;
    return n;
}

void render() {
    for (int y = 0; y < BS; y++)
        for (int x = 0; x < BS; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            uint16_t bg = darkSquare(x, y) ? TFT_BROWN : TFT_DARKGREY;
            if (x == selX && y == selY) bg = TFT_YELLOW;
            tft.fillRect(sx, sy, cell - 1, cell - 1, bg);
            int p = board[y][x];
            if (p) {
                uint16_t c = isRed(p) ? TFT_RED : TFT_WHITE;
                if (p == RED_KING || p == BLACK_KING) tft.drawCircle(sx + cell / 2, sy + cell / 2, cell / 3, c);
                else tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 3, c);
            }
        }
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Checkers %s", redTurn ? "Red" : "Black");
    drawControlHint();
}

} // namespace

void game_checkers() {
    cell = min((playW() - 4) / BS, (playH() - 20) / BS);
    if (cell < 8) cell = 8;
    ox = (playW() - BS * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - BS * cell) / 2;
    setupBoard();
    redTurn = true;
    selX = selY = -1;
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) selX = selX < 0 ? 0 : max(0, selX - 1);
        if (pressedRight()) selX = selX < 0 ? 0 : min(BS - 1, selX + 1);
        if (pressedUp()) selY = selY < 0 ? 0 : max(0, selY - 1);
        if (pressedDown()) selY = selY < 0 ? 0 : min(BS - 1, selY + 1);

        if (pressedAction() && selX >= 0 && selY >= 0 && own(board[selY][selX])) {
            int fx = selX, fy = selY;
            waitRelease();
            while (!pressedAction() && !exitRequested()) {
                if (pressedLeft()) selX = max(0, selX - 1);
                if (pressedRight()) selX = min(BS - 1, selX + 1);
                if (pressedUp()) selY = max(0, selY - 1);
                if (pressedDown()) selY = min(BS - 1, selY + 1);
                render();
                delay(16);
            }
            if (validMove(fx, fy, selX, selY)) {
                int capX = fx + (selX - fx) / 2;
                int capY = fy + (selY - fy) / 2;
                if (board[capY][capX] != EMPTY) board[capY][capX] = EMPTY;
                board[selY][selX] = board[fy][fx];
                board[fy][fx] = EMPTY;
                maybeKing(selX, selY);
                redTurn = false;
                aiMove();
                if (countPieces(true) == 0) {
                    render();
                    displayError("You lose", true);
                    break;
                }
                if (countPieces(false) == 0) {
                    render();
                    displaySuccess("You win!", true);
                    break;
                }
            }
            selX = selY = -1;
            waitRelease();
        }

        render();
        delay(16);
    }
}
