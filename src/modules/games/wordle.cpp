#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int WORD_LEN = 5;
constexpr int MAX_GUESSES = 6;

const char *WORDS[] = {
    "BRAVE", "CRANE", "PLANT", "STALE", "WORLD", "GHOST", "FLAME", "PRIDE", "SNACK", "QUILT",
    "BRICK", "CHARM", "DREAM", "EAGLE", "FROST", "GRAPE", "HAPPY", "IVORY", "JUMBO", "KNIFE",
    "LEMON", "MUSIC", "NIGHT", "OCEAN", "PIZZA", "ROBOT", "SHARK", "TIGER", "ULTRA", "VIVID",
};
constexpr int WORD_COUNT = 30;

enum CellState : uint8_t { CELL_EMPTY = 0, CELL_GREY, CELL_YELLOW, CELL_GREEN };

char target[WORD_LEN + 1];
char guess[WORD_LEN + 1];
uint8_t results[MAX_GUESSES][WORD_LEN];
char board[MAX_GUESSES][WORD_LEN + 1];
int currentRow = 0;
int cursorCol = 0;
int cell = 0;
int ox = 0;
int oy = 0;
bool won = false;
bool lost = false;

void pickWord() {
    strncpy(target, WORDS[random(WORD_COUNT)], WORD_LEN + 1);
    target[WORD_LEN] = 0;
}

void resetGuess() {
    for (int i = 0; i < WORD_LEN; i++) guess[i] = 'A';
    guess[WORD_LEN] = 0;
    cursorCol = 0;
}

uint16_t cellColor(uint8_t state) {
    switch (state) {
    case CELL_GREEN:
        return TFT_GREEN;
    case CELL_YELLOW:
        return TFT_YELLOW;
    case CELL_GREY:
        return TFT_DARKGREY;
    default:
        return bruceConfig.bgColor;
    }
}

void evaluateRow(int row) {
    uint8_t used[WORD_LEN] = {};
    for (int i = 0; i < WORD_LEN; i++) results[row][i] = CELL_GREY;

    for (int i = 0; i < WORD_LEN; i++) {
        if (board[row][i] == target[i]) {
            results[row][i] = CELL_GREEN;
            used[i] = 2;
        }
    }

    for (int i = 0; i < WORD_LEN; i++) {
        if (results[row][i] == CELL_GREEN) continue;
        for (int j = 0; j < WORD_LEN; j++) {
            if (used[j] == 2) continue;
            if (board[row][i] == target[j]) {
                results[row][i] = CELL_YELLOW;
                used[j] = 1;
                break;
            }
        }
    }
}

bool submitGuess() {
    strncpy(board[currentRow], guess, WORD_LEN);
    board[currentRow][WORD_LEN] = 0;
    evaluateRow(currentRow);

    if (strncmp(board[currentRow], target, WORD_LEN) == 0) {
        won = true;
        return true;
    }

    currentRow++;
    if (currentRow >= MAX_GUESSES) {
        lost = true;
        return true;
    }
    resetGuess();
    return false;
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);

    for (int r = 0; r < MAX_GUESSES; r++)
        for (int c = 0; c < WORD_LEN; c++) {
            int sx = ox + c * (cell + 2);
            int sy = oy + r * (cell + 2);
            uint8_t st = (r < currentRow) ? results[r][c] : CELL_EMPTY;
            uint16_t bg = cellColor(st);
            tft.fillRect(sx, sy, cell, cell, bg);
            tft.drawRect(sx, sy, cell, cell, TFT_DARKGREY);
            char ch = (r < currentRow) ? board[r][c] : ((r == currentRow) ? guess[c] : ' ');
            if (ch != ' ') {
                tft.setTextColor(st == CELL_EMPTY ? bruceConfig.priColor : TFT_BLACK, bg);
                tft.setTextSize(FP);
                tft.setCursor(sx + cell / 3, sy + cell / 4);
                tft.print(ch);
            }
            if (r == currentRow && c == cursorCol) tft.drawRect(sx - 1, sy - 1, cell + 2, cell + 2, TFT_WHITE);
        }

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Wordle %d/%d", currentRow + 1, MAX_GUESSES);

#if defined(GAME_ENCODER_INPUT)
    tft.fillRect(0, tftHeight - 10, playW(), 10, bruceConfig.bgColor);
    tft.setCursor(2, tftHeight - 9);
    tft.print("Enc:col Sel+Enc:letter Sel:next/go");
#endif
}

} // namespace

void game_wordle() {
    pickWord();
    currentRow = 0;
    won = lost = false;
    memset(board, 0, sizeof(board));
    memset(results, 0, sizeof(results));
    resetGuess();

    cell = min((playW() - 8) / (WORD_LEN * 6), (playH() - 30) / (MAX_GUESSES * 6));
    if (cell < 10) cell = 10;
    ox = (playW() - WORD_LEN * (cell + 2)) / 2;
    oy = topBar() + 20;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;
        if (won || lost) break;

        if (pressedLeft()) cursorCol = max(0, cursorCol - 1);
        if (pressedRight()) cursorCol = min(WORD_LEN - 1, cursorCol + 1);

        if (pressedUp()) {
            if (guess[cursorCol] > 'A') guess[cursorCol]--;
            else guess[cursorCol] = 'Z';
        }
        if (pressedDown()) {
            if (guess[cursorCol] < 'Z') guess[cursorCol]++;
            else guess[cursorCol] = 'A';
        }

        if (pressedAction()) {
            if (cursorCol < WORD_LEN - 1) {
                cursorCol++;
            } else {
                submitGuess();
            }
            waitRelease();
        }

        render();
        delay(16);
    }

    render();
    if (won) displaySuccess("You got it!", true);
    else if (lost) {
        tft.setCursor(ox, oy + MAX_GUESSES * (cell + 2) + 4);
        tft.printf("Word: %s", target);
        displayError("Out of tries", true);
    }
}
