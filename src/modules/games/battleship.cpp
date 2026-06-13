#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int GW = 8;

enum { WATER = 0, SHIP = 1, HIT = 2, MISS = 3, SUNK = 4 };

uint8_t enemy[GW][GW];
uint8_t shots[GW][GW];
int shipsLeft = 0;
int cursorX = 0, cursorY = 0;
int score = 0;
int cell = 0;
int ox = 0, oy = 0;

bool placeShip(int len, int &left) {
    for (int attempt = 0; attempt < 40; attempt++) {
        bool horiz = random(0, 2) == 0;
        int x = random(GW - (horiz ? len : 1) + 1);
        int y = random(GW - (horiz ? 1 : len) + 1);
        bool ok = true;
        for (int i = 0; i < len; i++) {
            int sx = x + (horiz ? i : 0);
            int sy = y + (horiz ? 0 : i);
            if (enemy[sy][sx]) ok = false;
        }
        if (!ok) continue;
        for (int i = 0; i < len; i++) {
            int sx = x + (horiz ? i : 0);
            int sy = y + (horiz ? 0 : i);
            enemy[sy][sx] = SHIP;
        }
        left += len;
        return true;
    }
    return false;
}

void setupFleet() {
    memset(enemy, 0, sizeof(enemy));
    memset(shots, 0, sizeof(shots));
    shipsLeft = 0;
    int lengths[] = {5, 4, 3, 3, 2};
    for (int i = 0; i < 5; i++) placeShip(lengths[i], shipsLeft);
}

bool allSunk() {
    for (int y = 0; y < GW; y++)
        for (int x = 0; x < GW; x++)
            if (enemy[y][x] == SHIP) return false;
    return true;
}

void render() {
    for (int y = 0; y < GW; y++)
        for (int x = 0; x < GW; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            uint16_t color = TFT_BLUE;
            if (shots[y][x] == HIT || shots[y][x] == SUNK) color = TFT_RED;
            else if (shots[y][x] == MISS) color = TFT_DARKGREY;
            tft.fillRect(sx, sy, cell - 1, cell - 1, color);
            if (x == cursorX && y == cursorY) tft.drawRect(sx, sy, cell - 1, cell - 1, TFT_YELLOW);
        }
    drawHud("Battleship", score);
}

} // namespace

void game_battleship() {
    score = 0;
    cursorX = 0;
    cursorY = 0;
    cell = min((playW() - 4) / GW, (playH() - 20) / GW);
    if (cell < 10) cell = 10;
    ox = (playW() - GW * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - GW * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    setupFleet();
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) cursorX = max(0, cursorX - 1);
        if (pressedRight()) cursorX = min(GW - 1, cursorX + 1);
        if (pressedUp()) cursorY = max(0, cursorY - 1);
        if (pressedDown()) cursorY = min(GW - 1, cursorY + 1);

        if (pressedAction() && shots[cursorY][cursorX] == WATER) {
            if (enemy[cursorY][cursorX] == SHIP) {
                shots[cursorY][cursorX] = HIT;
                enemy[cursorY][cursorX] = 0;
                shipsLeft--;
                score += 50;
            } else {
                shots[cursorY][cursorX] = MISS;
            }
            waitRelease();
            if (allSunk()) {
                render();
                displaySuccess("Fleet sunk!", true);
                break;
            }
        }

        render();
        delay(16);
    }
}
