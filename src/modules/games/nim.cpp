#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int PILES = 3;
int stones[PILES];
bool playerTurn = true;
int selected = 0;
int takeCount = 1;
int cell = 0;
int ox = 0, oy = 0;

int totalStones() {
    return stones[0] + stones[1] + stones[2];
}

int bestMove(int s[]) {
    int xorSum = s[0] ^ s[1] ^ s[2];
    if (xorSum == 0) return -1;
    for (int i = 0; i < PILES; i++)
        if ((s[i] ^ xorSum) < s[i]) return i;
    return 0;
}

void aiMove() {
    int pile = bestMove(stones);
    if (pile < 0) {
        pile = random(PILES);
        while (stones[pile] == 0) pile = random(PILES);
    }
    int target = stones[pile] ^ (stones[0] ^ stones[1] ^ stones[2]);
    int remove = stones[pile] - target;
    if (remove <= 0) remove = 1;
    stones[pile] -= remove;
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
    for (int p = 0; p < PILES; p++) {
        int px = ox + p * (cell * 3 + 12);
        int py = oy;
        uint16_t border = (playerTurn && p == selected) ? TFT_YELLOW : TFT_DARKGREY;
        tft.drawRect(px - 4, py - 4, cell * 2 + 8, cell * 6 + 8, border);
        for (int i = 0; i < stones[p]; i++) {
            int col = i % 3;
            int row = i / 3;
            tft.fillCircle(px + col * (cell - 2), py + row * (cell - 2) + cell, cell / 3, TFT_WHITE);
        }
        tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
        tft.setCursor(px, py + cell * 6 + 10);
        tft.printf("%d", stones[p]);
    }
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Nim %s T:%d", playerTurn ? "You" : "AI", takeCount);
    drawControlHint();
}

} // namespace

void game_nim() {
    stones[0] = 3;
    stones[1] = 5;
    stones[2] = 7;
    playerTurn = true;
    selected = 0;
    takeCount = 1;
    cell = min((playW() - 20) / 9, (playH() - 40) / 6);
    if (cell < 8) cell = 8;
    ox = (playW() - (PILES * (cell * 3 + 12) - 12)) / 2;
    oy = topBar() + 30;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (playerTurn) {
            if (pressedLeft()) selected = max(0, selected - 1);
            if (pressedRight()) selected = min(PILES - 1, selected + 1);
            if (pressedUp()) takeCount = min(stones[selected], takeCount + 1);
            if (pressedDown()) takeCount = max(1, takeCount - 1);

            if (pressedAction() && stones[selected] >= takeCount) {
                stones[selected] -= takeCount;
                takeCount = 1;
                waitRelease();
                if (totalStones() == 0) {
                    render();
                    displayError("You lose!", true);
                    break;
                }
                playerTurn = false;
            }
        } else {
            delay(400);
            aiMove();
            playerTurn = true;
            if (totalStones() == 0) {
                render();
                displaySuccess("You win!", true);
                break;
            }
        }

        render();
        delay(16);
    }
}
