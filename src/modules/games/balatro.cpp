#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

int chips = 50;
int goal = 100;
int hand[5];
int sel = 0;
bool held[5];

const char *ranks = "23456789TJQKA";

int cardVal(int c) { return (c % 13) + 2; }

void deal() {
    for (int i = 0; i < 5; i++) hand[i] = random(52);
}

int scoreHand() {
    int vals[5], suits[5];
    for (int i = 0; i < 5; i++) {
        vals[i] = cardVal(hand[i]);
        suits[i] = hand[i] / 13;
    }
    int score = 0;
    for (int i = 0; i < 5; i++)
        if (held[i]) score += vals[i];

    bool flush = suits[0] == suits[1] && suits[1] == suits[2] && suits[2] == suits[3] && suits[3] == suits[4];
    if (flush) score *= 2;

    bool pair = false;
    for (int i = 0; i < 5; i++)
        for (int j = i + 1; j < 5; j++)
            if (vals[i] == vals[j]) pair = true;
    if (pair) score += 10;

    return score;
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, 0x6000);

    for (int i = 0; i < 5; i++) {
        int x = 8 + i * (playW() - 16) / 5;
        int y = topBar() + 40;
        uint16_t bg = held[i] ? TFT_YELLOW : TFT_WHITE;
        tft.fillRoundRect(x, y, (playW() - 24) / 5, 36, 4, bg);
        tft.setTextColor(TFT_BLACK, bg);
        tft.setTextSize(FP);
        char buf[2] = {ranks[hand[i] % 13], 0};
        tft.setCursor(x + 6, y + 12);
        tft.print(buf);
        if (i == sel) tft.drawRoundRect(x - 1, y - 1, (playW() - 24) / 5 + 2, 38, 4, TFT_CYAN);
    }

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_ORANGE, bruceConfig.bgColor);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Balatro %d/%d", chips, goal);
    drawControlHint();
}

} // namespace

void game_balatro() {
    chips = 50;
    goal = 100;
    sel = 0;
    for (int i = 0; i < 5; i++) held[i] = false;

    deal();
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) sel = max(0, sel - 1);
        if (pressedRight()) sel = min(4, sel + 1);

        if (pressedAction()) {
            held[sel] = !held[sel];
            waitRelease();
        }

        if (pressedUp()) {
            int gain = scoreHand();
            chips += gain;
            deal();
            for (int i = 0; i < 5; i++) held[i] = false;
            waitRelease();
        }

        if (chips >= goal) {
            goal += 80;
            displaySuccess("Blind beat!", true);
        }
        if (chips <= 0) {
            displayError("Busted!", true);
            break;
        }

        render();
        delay(16);
    }
}
