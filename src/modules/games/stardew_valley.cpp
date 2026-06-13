#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int FW = 7;
constexpr int FH = 6;

enum Cell : uint8_t { C_DIRT = 0, C_TILLED, C_SEED, C_GROW, C_READY };

uint8_t farm[FH][FW];
int curX = 0, curY = 0;
int day = 1;
int gold = 50;
int energy = 20;
int cell = 0, ox = 0, oy = 0;
unsigned long lastGrow = 0;

void initFarm() {
    for (int y = 0; y < FH; y++)
        for (int x = 0; x < FW; x++) farm[y][x] = C_DIRT;
}

void growCrops() {
    for (int y = 0; y < FH; y++)
        for (int x = 0; x < FW; x++) {
            if (farm[y][x] == C_SEED) farm[y][x] = C_GROW;
            else if (farm[y][x] == C_GROW) farm[y][x] = C_READY;
        }
}

void render() {
    for (int y = 0; y < FH; y++)
        for (int x = 0; x < FW; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            switch (farm[y][x]) {
            case C_TILLED:
                tft.fillRect(sx, sy, cell, cell, 0x8200);
                break;
            case C_SEED:
                tft.fillRect(sx, sy, cell, cell, 0x8200);
                tft.fillRect(sx + cell / 2 - 1, sy + cell / 2, 2, 4, TFT_BROWN);
                break;
            case C_GROW:
                tft.fillRect(sx, sy, cell, cell, 0x8200);
                tft.fillRect(sx + cell / 3, sy + cell / 3, cell / 3, cell / 2, TFT_GREEN);
                break;
            case C_READY:
                tft.fillRect(sx, sy, cell, cell, 0x8200);
                tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 4, TFT_ORANGE);
                break;
            default:
                tft.fillRect(sx, sy, cell, cell, TFT_GREEN);
                break;
            }
        }

    tft.drawRect(ox + curX * cell, oy + curY * cell, cell, cell, TFT_YELLOW);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Stardew D%d G%d E%d", day, gold, energy);
    drawControlHint();
}

void act() {
    if (energy <= 0) return;
    uint8_t &c = farm[curY][curX];
    if (c == C_DIRT) {
        c = C_TILLED;
        energy--;
    } else if (c == C_TILLED && gold >= 5) {
        c = C_SEED;
        gold -= 5;
        energy--;
    } else if (c == C_READY) {
        c = C_TILLED;
        gold += 20;
        energy--;
    }
}

} // namespace

void game_stardew_valley() {
    day = 1;
    gold = 50;
    energy = 20;
    curX = curY = 0;
    cell = min((playW() - 8) / FW, (playH() - 40) / FH);
    if (cell < 10) cell = 10;
    ox = (playW() - FW * cell) / 2;
    oy = topBar() + 22;

    initFarm();
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) curX = max(0, curX - 1);
        if (pressedRight()) curX = min(FW - 1, curX + 1);
        if (pressedUp()) curY = max(0, curY - 1);
        if (pressedDown()) curY = min(FH - 1, curY + 1);

        if (pressedAction()) {
            act();
            waitRelease();
        }

        if (millis() - lastGrow > 4000) {
            growCrops();
            lastGrow = millis();
        }

        if (energy <= 0) {
            day++;
            energy = 20;
            displaySuccess("New day!", true);
        }

        render();
        delay(16);
    }
}
