#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int GW = 16;
constexpr int GH = 14;

enum { EMPTY = 0, MUSH = 1, SEG = 2 };

uint8_t grid[GH][GW];
struct Segment {
    int x, y;
    bool alive;
};
Segment segs[32];
int segCount = 0;
int px = 0;
int bulletY = -1;
int bulletX = 0;
int score = 0;
int cell = 0;
int ox = 0;
int oy = 0;
int centDir = 1;
unsigned long lastStep = 0;
unsigned long lastShot = 0;

void addMush(int x, int y) {
    if (x >= 0 && y >= 0 && x < GW && y < GH) grid[y][x] = MUSH;
}

void spawnCentipede() {
    segCount = 8;
    for (int i = 0; i < segCount; i++) {
        segs[i].x = i;
        segs[i].y = 0;
        segs[i].alive = true;
    }
    centDir = 1;
}

void initField() {
    memset(grid, 0, sizeof(grid));
    for (int i = 0; i < 12; i++) addMush(random(GW), random(GH / 2 + 1));
    spawnCentipede();
}

void render() {
    tft.fillRect(ox - 1, oy - 1, GW * cell + 2, GH * cell + 2, TFT_DARKGREY);
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            if (grid[y][x] == MUSH)
                tft.fillRect(sx + 1, sy + 1, cell - 2, cell - 2, TFT_ORANGE);
            else
                tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
        }
    for (int i = 0; i < segCount; i++) {
        if (!segs[i].alive) continue;
        tft.fillCircle(ox + segs[i].x * cell + cell / 2, oy + segs[i].y * cell + cell / 2, cell / 2 - 1, TFT_GREEN);
    }
    tft.fillRect(ox + px * cell + 2, oy + (GH - 1) * cell + 2, cell - 4, cell - 4, TFT_CYAN);
    if (bulletY >= 0) tft.fillRect(ox + bulletX * cell + cell / 2 - 1, oy + bulletY * cell, 2, cell, TFT_WHITE);
    drawHud("Centipede", score);
}

bool moveCentipede() {
    bool hitEdge = false;
    for (int i = 0; i < segCount; i++) {
        if (!segs[i].alive) continue;
        if ((centDir > 0 && segs[i].x >= GW - 1) || (centDir < 0 && segs[i].x <= 0)) hitEdge = true;
    }
    if (hitEdge) {
        centDir = -centDir;
        for (int i = 0; i < segCount; i++)
            if (segs[i].alive) segs[i].y++;
    } else {
        for (int i = 0; i < segCount; i++)
            if (segs[i].alive) segs[i].x += centDir;
    }

    for (int i = 0; i < segCount; i++) {
        if (!segs[i].alive) continue;
        if (segs[i].y >= GH - 1 || (segs[i].x == px && segs[i].y == GH - 1)) return false;
    }

    bool any = false;
    for (int i = 0; i < segCount; i++)
        if (segs[i].alive) any = true;
    if (!any) spawnCentipede();
    return true;
}

} // namespace

void game_centipede() {
    score = 0;
    px = GW / 2;
    bulletY = -1;
    cell = min((playW() - 4) / GW, (playH() - 20) / GH);
    if (cell < 6) cell = 6;
    ox = (playW() - GW * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - GH * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    initField();
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) px = max(0, px - 1);
        if (pressedRight()) px = min(GW - 1, px + 1);
        if ((pressedAction() || pressedUp()) && bulletY < 0 && millis() - lastShot > 180) {
            bulletX = px;
            bulletY = GH - 2;
            lastShot = millis();
        }

        if (millis() - lastStep > 350) {
            if (!moveCentipede()) {
                render();
                displayError("Game Over", true);
                break;
            }
            lastStep = millis();
        }

        if (bulletY >= 0) {
            bulletY--;
            if (bulletY < 0) bulletY = -1;
            else if (grid[bulletY][bulletX] == MUSH) {
                grid[bulletY][bulletX] = EMPTY;
                bulletY = -1;
                score += 10;
            } else {
                for (int i = 0; i < segCount; i++) {
                    if (!segs[i].alive) continue;
                    if (segs[i].x == bulletX && segs[i].y == bulletY) {
                        segs[i].alive = false;
                        addMush(segs[i].x, segs[i].y);
                        bulletY = -1;
                        score += 50;
                        break;
                    }
                }
            }
        }

        render();
        delay(16);
    }
}
