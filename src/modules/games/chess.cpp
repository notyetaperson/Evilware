#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int BS = 8;
char board[BS][BS];
bool whiteTurn = true;
int selX = -1, selY = -1;
int cell = 0;
int ox = 0, oy = 0;

const char *start =
    "rnbqkbnr"
    "pppppppp"
    "........"
    "........"
    "........"
    "........"
    "PPPPPPPP"
    "RNBQKBNR";

bool inBounds(int x, int y) { return x >= 0 && y >= 0 && x < BS && y < BS; }
bool isWhite(char p) { return p >= 'A' && p <= 'Z'; }
bool isBlack(char p) { return p >= 'a' && p <= 'z'; }
bool ownPiece(char p) { return whiteTurn ? isWhite(p) : isBlack(p); }
bool enemyPiece(char p) { return whiteTurn ? isBlack(p) : isWhite(p); }

void loadBoard() {
    for (int y = 0; y < BS; y++)
        for (int x = 0; x < BS; x++) board[y][x] = start[y * BS + x];
}

bool empty(int x, int y) { return inBounds(x, y) && board[y][x] == '.'; }
bool enemyOrEmpty(int x, int y) { return inBounds(x, y) && (empty(x, y) || enemyPiece(board[y][x])); }

bool canMoveTo(int fx, int fy, int tx, int ty) {
    if (!inBounds(tx, ty)) return false;
    char p = board[fy][fx];
    char target = board[ty][tx];
    if (target != '.' && ownPiece(target)) return false;
    int dx = tx - fx;
    int dy = ty - fy;
    char up = whiteTurn ? 'P' : 'p';

    if (p == up) {
        int dir = whiteTurn ? -1 : 1;
        if (dx == 0 && dy == dir && empty(tx, ty)) return true;
        if (dx == 0 && dy == 2 * dir && fy == (whiteTurn ? 6 : 1) && empty(fx, fy + dir) && empty(tx, ty)) return true;
        if (abs(dx) == 1 && dy == dir && enemyPiece(target)) return true;
        return false;
    }

    auto ray = [&](int sx, int sy) {
        for (int s = 1; s < BS; s++) {
            int nx = fx + sx * s;
            int ny = fy + sy * s;
            if (!inBounds(nx, ny)) break;
            if (nx == tx && ny == ty) return board[ny][nx] == '.' || enemyPiece(board[ny][nx]);
            if (board[ny][nx] != '.') return false;
        }
        return false;
    };

    switch (toupper(p)) {
        case 'R':
            return (dx == 0 || dy == 0) && ray(dx == 0 ? 0 : (dx > 0 ? 1 : -1), dy == 0 ? 0 : (dy > 0 ? 1 : -1));
        case 'B':
            return abs(dx) == abs(dy) && ray(dx > 0 ? 1 : -1, dy > 0 ? 1 : -1);
        case 'Q':
            return ray(dx == 0 ? 0 : (dx > 0 ? 1 : -1), dy == 0 ? 0 : (dy > 0 ? 1 : -1)) ||
                   (abs(dx) == abs(dy) && ray(dx > 0 ? 1 : -1, dy > 0 ? 1 : -1));
        case 'N':
            return (abs(dx) == 1 && abs(dy) == 2) || (abs(dx) == 2 && abs(dy) == 1);
        case 'K':
            return abs(dx) <= 1 && abs(dy) <= 1;
    }
    return false;
}

void aiMove() {
    for (int y = 0; y < BS; y++)
        for (int x = 0; x < BS; x++) {
            if (!isBlack(board[y][x])) continue;
            for (int ty = 0; ty < BS; ty++)
                for (int tx = 0; tx < BS; tx++) {
                    whiteTurn = false;
                    if (canMoveTo(x, y, tx, ty)) {
                        board[ty][tx] = board[y][x];
                        board[y][x] = '.';
                        whiteTurn = true;
                        return;
                    }
                }
        }
    whiteTurn = true;
}

void render() {
    for (int y = 0; y < BS; y++)
        for (int x = 0; x < BS; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            uint16_t bg = ((x + y) % 2) ? TFT_BROWN : TFT_DARKGREY;
            if (x == selX && y == selY) bg = TFT_YELLOW;
            tft.fillRect(sx, sy, cell - 1, cell - 1, bg);
            char p = board[y][x];
            if (p != '.') {
                tft.setTextColor(isWhite(p) ? TFT_WHITE : TFT_BLACK, bg);
                tft.setTextSize(FP);
                tft.setCursor(sx + cell / 4, sy + cell / 4);
                tft.print((char)toupper(p));
            }
        }
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Chess %s", whiteTurn ? "White" : "Black");
    drawControlHint();
}

} // namespace

void game_chess() {
    cell = min((playW() - 4) / BS, (playH() - 20) / BS);
    if (cell < 8) cell = 8;
    ox = (playW() - BS * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - BS * cell) / 2;
    loadBoard();
    whiteTurn = true;
    selX = selY = -1;
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) {
            if (selX < 0) selX = 0;
            else selX = max(0, selX - 1);
        }
        if (pressedRight()) {
            if (selX < 0) selX = 0;
            else selX = min(BS - 1, selX + 1);
        }
        if (pressedUp()) {
            if (selY < 0) selY = 0;
            else selY = max(0, selY - 1);
        }
        if (pressedDown()) {
            if (selY < 0) selY = 0;
            else selY = min(BS - 1, selY + 1);
        }

        if (pressedAction() && selX >= 0 && selY >= 0) {
            if (board[selY][selX] != '.' && ownPiece(board[selY][selX])) {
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
                if (canMoveTo(fx, fy, selX, selY)) {
                    board[selY][selX] = board[fy][fx];
                    board[fy][fx] = '.';
                    whiteTurn = false;
                    aiMove();
                }
                selX = selY = -1;
            }
            waitRelease();
        }

        render();
        delay(16);
    }
}
