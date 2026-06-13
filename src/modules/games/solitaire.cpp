#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

struct Card {
    uint8_t rank; // 1-13
    uint8_t suit; // 0-3
    bool face;
};

Card cols[7][20];
int colLen[7];
Card foundation[4];
Card waste;
bool hasWaste = false;
Card stock[24];
int stockLen = 0;
int selCol = -1;
int score = 0;
int cardW = 18;
int cardH = 22;
int ox = 0;
int oy = 0;

bool redSuit(uint8_t s) { return s == 0 || s == 2; }

uint16_t suitColor(uint8_t s) { return redSuit(s) ? TFT_RED : TFT_WHITE; }

const char *rankStr(uint8_t r) {
    static const char *names[] = {"", "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"};
    if (r <= 13) return names[r];
    return "?";
}

void shuffleDeck(Card *deck, int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = random(i + 1);
        Card t = deck[i];
        deck[i] = deck[j];
        deck[j] = t;
    }
}

void newGame() {
    Card deck[52];
    int k = 0;
    for (int s = 0; s < 4; s++)
        for (int r = 1; r <= 13; r++) deck[k++] = {(uint8_t)r, (uint8_t)s, false};
    shuffleDeck(deck, 52);

    memset(colLen, 0, sizeof(colLen));
    int idx = 0;
    for (int c = 0; c < 7; c++) {
        for (int i = 0; i <= c; i++) {
            cols[c][i] = deck[idx++];
            cols[c][i].face = (i == c);
        }
        colLen[c] = c + 1;
    }
    stockLen = 52 - 28;
    for (int i = 0; i < stockLen; i++) stock[i] = deck[idx++];
    for (int i = 0; i < stockLen; i++) stock[i].face = false;
    for (int i = 0; i < 4; i++) foundation[i] = {0, 0, false};
    hasWaste = false;
    selCol = -1;
    score = 0;
}

bool canPlaceOnCol(const Card &card, int dest) {
    if (colLen[dest] == 0) return card.rank == 13;
    Card top = cols[dest][colLen[dest] - 1];
    if (!top.face) return false;
    return top.rank == card.rank + 1 && redSuit(top.suit) != redSuit(card.suit);
}

bool canFoundation(const Card &card, int f) {
    if (foundation[f].rank == 0) return card.rank == 1;
    return foundation[f].suit == card.suit && card.rank == foundation[f].rank + 1;
}

void drawCard(int x, int y, const Card &c, bool sel) {
    uint16_t bg = sel ? TFT_YELLOW : (c.face ? bruceConfig.bgColor : TFT_DARKGREY);
    tft.fillRoundRect(x, y, cardW, cardH, 2, bg);
    tft.drawRoundRect(x, y, cardW, cardH, 2, bruceConfig.priColor);
    if (c.face) {
        tft.setTextColor(suitColor(c.suit), bg);
        tft.setTextSize(FP);
        tft.setCursor(x + 2, y + 2);
        tft.print(rankStr(c.rank));
    }
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
    for (int f = 0; f < 4; f++) {
        int fx = ox + f * (cardW + 4);
        if (foundation[f].rank) drawCard(fx, oy, foundation[f], false);
        else tft.drawRoundRect(fx, oy, cardW, cardH, 2, bruceConfig.priColor);
    }

    int sx = ox + 4 * (cardW + 4) + 8;
    if (stockLen > 0) tft.fillRoundRect(sx, oy, cardW, cardH, 2, TFT_DARKGREY);
    else tft.drawRoundRect(sx, oy, cardW, cardH, 2, bruceConfig.priColor);
    if (hasWaste) drawCard(sx + cardW + 4, oy, waste, selCol == 7);

    for (int c = 0; c < 7; c++) {
        int cx = ox + c * (cardW + 3);
        int cy = oy + cardH + 8;
        if (colLen[c] == 0) {
            tft.drawRoundRect(cx, cy, cardW, cardH, 2, bruceConfig.priColor);
            continue;
        }
        int show = min(colLen[c], 3);
        for (int i = colLen[c] - show; i < colLen[c]; i++) {
            int off = (i - (colLen[c] - show)) * 6;
            drawCard(cx, cy + off, cols[c][i], selCol == c && i == colLen[c] - 1);
        }
    }
    drawHud("Solitaire", score);
}

bool win() {
    for (int f = 0; f < 4; f++)
        if (foundation[f].rank != 13) return false;
    return true;
}

} // namespace

void game_solitaire() {
    cardW = min(22, (playW() - 14) / 8);
    cardH = cardW + 4;
    ox = 2;
    oy = topBar() + 20;
    tft.fillScreen(bruceConfig.bgColor);
    newGame();
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) selCol = selCol <= 0 ? 7 : selCol - 1;
        if (pressedRight()) selCol = selCol >= 7 ? 0 : selCol + 1;
        if (selCol < 0) selCol = 0;

        if (pressedAction()) {
            if (selCol == 7) {
                if (hasWaste) {
                    for (int c = 0; c < 7; c++) {
                        if (canPlaceOnCol(waste, c)) {
                            cols[c][colLen[c]++] = waste;
                            hasWaste = false;
                            score += 5;
                            break;
                        }
                    }
                    for (int f = 0; f < 4 && hasWaste; f++) {
                        if (canFoundation(waste, f)) {
                            foundation[f] = waste;
                            hasWaste = false;
                            score += 15;
                        }
                    }
                }
            } else if (selCol >= 0 && selCol < 7) {
                if (colLen[selCol] && !cols[selCol][colLen[selCol] - 1].face)
                    cols[selCol][colLen[selCol] - 1].face = true;
                else if (colLen[selCol]) {
                    Card top = cols[selCol][colLen[selCol] - 1];
                    for (int f = 0; f < 4; f++) {
                        if (canFoundation(top, f)) {
                            foundation[f] = top;
                            colLen[selCol]--;
                            if (colLen[selCol]) cols[selCol][colLen[selCol] - 1].face = true;
                            score += 10;
                            break;
                        }
                    }
                }
            }
            waitRelease();
        }

        if (pressedUp() && stockLen > 0) {
            if (hasWaste) stock[stockLen++] = waste;
            waste = stock[--stockLen];
            waste.face = true;
            hasWaste = true;
            waitRelease();
        }

        if (win()) {
            render();
            displaySuccess("You win!", true);
            break;
        }

        render();
        delay(16);
    }
}
