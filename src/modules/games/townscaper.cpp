#include "games.h"
#include "game_common.h"
#include <string.h>

using namespace game;

namespace {

constexpr int GW = 9;
constexpr int GH = 7;

uint16_t grid[GH][GW];
int cell = 0, ox = 0, oy = 0;
int curX = 4, curY = 3;
unsigned long seed = 1;

uint16_t palette[] = {0xF800, 0xFD20, 0x07E0, 0x07FF, 0xF81F, 0xFFE0};

uint16_t pickColor() {
    seed = seed * 1103515245 + 12345;
    return palette[(seed >> 16) % 6];
}

void render() {
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) {
            int sx = ox + x * cell, sy = oy + y * cell;
            if (grid[y][x]) {
                tft.fillRect(sx, sy, cell, cell, grid[y][x]);
                tft.drawRect(sx, sy, cell, cell, TFT_WHITE);
            } else
                tft.fillRect(sx, sy, cell, cell, 0x86DF);
        }

    tft.drawRect(ox + curX * cell, oy + curY * cell, cell, cell, TFT_BLACK);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setCursor(2, topBar() + 2);
    tft.print("Townscaper");
    drawControlHint();
}

} // namespace

void game_townscaper() {
    seed = millis();
    cell = min((playW() - 8) / GW, (playH() - 30) / GH);
    if (cell < 12) cell = 12;
    ox = (playW() - GW * cell) / 2;
    oy = topBar() + 24;
    curX = GW / 2;
    curY = GH / 2;

    memset(grid, 0, sizeof(grid));

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) curX = max(0, curX - 1);
        if (pressedRight()) curX = min(GW - 1, curX + 1);
        if (pressedUp()) curY = max(0, curY - 1);
        if (pressedDown()) curY = min(GH - 1, curY + 1);

        if (pressedAction()) {
            if (grid[curY][curX]) grid[curY][curX] = 0;
            else grid[curY][curX] = pickColor();
            waitRelease();
        }

        render();
        delay(16);
    }
}
