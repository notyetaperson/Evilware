#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int BS = 8;
enum { EMPTY = 0, BLACK = 1, WHITE = 2 };

uint8_t board[BS][BS];
bool blackTurn = true;
int cursorX = 3, cursorY = 3;
int cell = 0;
int ox = 0, oy = 0;

const int DX[8] = {-1, 1, 0, 0, -1, 1, -1, 1};
const int DY[8] = {0, 0, -1, 1, -1, -1, 1, 1};

bool inBounds(int x, int y) { return x >= 0 && y >= 0 && x < BS && y < BS; }
int opponent(int p) { return p == BLACK ? WHITE : BLACK; }

bool wouldFlip(int x, int y, int dx, int dy, int player) {
    int nx = x + dx, ny = y + dy;
    bool foundEnemy = false;
    while (inBounds(nx, ny) && board[ny][nx] == opponent(player)) {
        foundEnemy = true;
        nx += dx;
        ny += dy;
    }
    return foundEnemy && inBounds(nx, ny) && board[ny][nx] == player;
}

bool validMove(int x, int y, int player) {
    if (!inBounds(x, y) || board[y][x] != EMPTY) return false;
    for (int d = 0; d < 8; d++)
        if (wouldFlip(x, y, DX[d], DY[d], player)) return true;
    return false;
}

void applyMove(int x, int y, int player) {
    board[y][x] = player;
    for (int d = 0; d < 8; d++) {
        if (!wouldFlip(x, y, DX[d], DY[d], player)) continue;
        int nx = x + DX[d], ny = y + DY[d];
        while (board[ny][nx] == opponent(player)) {
            board[ny][nx] = player;
            nx += DX[d];
            ny += DY[d];
        }
    }
}

bool hasMove(int player) {
    for (int y = 0; y < BS; y++)
        for (int x = 0; x < BS; x++)
            if (validMove(x, y, player)) return true;
    return false;
}

int count(int player) {
    int n = 0;
    for (int y = 0; y < BS; y++)
        for (int x = 0; x < BS; x++)
            if (board[y][x] == player) n++;
    return n;
}

void aiMove() {
    for (int y = 0; y < BS; y++)
        for (int x = 0; x < BS; x++)
            if (validMove(x, y, WHITE)) {
                applyMove(x, y, WHITE);
                return;
            }
}

void initBoard() {
    memset(board, 0, sizeof(board));
    board[3][3] = WHITE;
    board[3][4] = BLACK;
    board[4][3] = BLACK;
    board[4][4] = WHITE;
    blackTurn = true;
}

void render() {
    for (int y = 0; y < BS; y++)
        for (int x = 0; x < BS; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            uint16_t bg = TFT_DARKGREEN;
            if (x == cursorX && y == cursorY) bg = TFT_GREEN;
            tft.fillRect(sx, sy, cell - 1, cell - 1, bg);
            if (board[y][x] == BLACK) tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 3, TFT_BLACK);
            if (board[y][x] == WHITE) tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 3, TFT_WHITE);
        }
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Reversi B%d W%d", count(BLACK), count(WHITE));
    drawControlHint();
}

} // namespace

void game_reversi() {
    cell = min((playW() - 4) / BS, (playH() - 20) / BS);
    if (cell < 8) cell = 8;
    ox = (playW() - BS * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - BS * cell) / 2;
    initBoard();
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) cursorX = max(0, cursorX - 1);
        if (pressedRight()) cursorX = min(BS - 1, cursorX + 1);
        if (pressedUp()) cursorY = max(0, cursorY - 1);
        if (pressedDown()) cursorY = min(BS - 1, cursorY + 1);

        if (pressedAction() && blackTurn && validMove(cursorX, cursorY, BLACK)) {
            applyMove(cursorX, cursorY, BLACK);
            blackTurn = false;
            if (hasMove(WHITE)) aiMove();
            else if (!hasMove(BLACK)) {
                render();
                displaySuccess(count(BLACK) > count(WHITE) ? "You win!" : "You lose", true);
                break;
            }
            blackTurn = true;
            if (!hasMove(BLACK) && !hasMove(WHITE)) {
                render();
                displaySuccess(count(BLACK) >= count(WHITE) ? "You win!" : "You lose", true);
                break;
            }
            waitRelease();
        }

        render();
        delay(16);
    }
}
