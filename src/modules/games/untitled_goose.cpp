#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MW = 11;
constexpr int MH = 9;

enum : uint8_t { FLOOR = 0, FENCE, ITEM_HAT, ITEM_BELL, NPC, GOAL };

uint8_t grid[MH][MW];
int gx = 0, gy = 0;
int tasksDone = 0;
int cell = 0, ox = 0, oy = 0;

const char LEVEL[MH][MW + 1] = {
    "###########",
    "#...#.....#",
    "#.H.#..N..#",
    "#...#.....#",
    "#....G....#",
    "#...#..B..#",
    "#.F.#.....#",
    "#g....#...#",
    "###########",
};

void loadMap() {
    tasksDone = 0;
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            char c = LEVEL[y][x];
            if (c == '#') grid[y][x] = FENCE;
            else if (c == 'H') grid[y][x] = ITEM_HAT;
            else if (c == 'B') grid[y][x] = ITEM_BELL;
            else if (c == 'N') grid[y][x] = NPC;
            else if (c == 'G') grid[y][x] = GOAL;
            else if (c == 'g') {
                grid[y][x] = FLOOR;
                gx = x;
                gy = y;
            } else grid[y][x] = FLOOR;
        }
}

void render() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            int sx = ox + x * cell, sy = oy + y * cell;
            switch (grid[y][x]) {
            case FENCE:
                tft.fillRect(sx, sy, cell, cell, TFT_GREEN);
                tft.drawRect(sx, sy, cell, cell, TFT_DARKGREEN);
                break;
            case ITEM_HAT:
                tft.fillRect(sx, sy, cell, cell, 0xEF5D);
                tft.fillRect(sx + 4, sy + 4, cell - 8, 4, TFT_RED);
                break;
            case ITEM_BELL:
                tft.fillRect(sx, sy, cell, cell, 0xEF5D);
                tft.fillCircle(sx + cell / 2, sy + cell / 2, 4, TFT_YELLOW);
                break;
            case NPC:
                tft.fillRect(sx, sy, cell, cell, 0xEF5D);
                tft.fillCircle(sx + cell / 2, sy + cell / 2, 5, TFT_CYAN);
                break;
            case GOAL:
                tft.fillRect(sx, sy, cell, cell, 0xC618);
                tft.drawRect(sx + 2, sy + 2, cell - 4, cell - 4, TFT_WHITE);
                break;
            default:
                tft.fillRect(sx, sy, cell, cell, 0xEF5D);
                break;
            }
        }

    int sx = ox + gx * cell, sy = oy + gy * cell;
    tft.fillEllipse(sx + cell / 2, sy + cell / 2 + 2, cell / 2 - 2, cell / 3, TFT_WHITE);
    tft.fillCircle(sx + cell / 2 + 4, sy + cell / 2 - 4, 3, TFT_ORANGE);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Goose %d/3", tasksDone);
    drawControlHint();
}

bool tryMove(int dx, int dy) {
    int nx = gx + dx, ny = gy + dy;
    if (grid[ny][nx] == FENCE) return false;
    gx = nx;
    gy = ny;
    return true;
}

void honk() {
    for (int y = max(0, gy - 1); y <= min(MH - 1, gy + 1); y++)
        for (int x = max(0, gx - 1); x <= min(MW - 1, gx + 1); x++)
            if (grid[y][x] == NPC) {
                grid[y][x] = FLOOR;
                tasksDone++;
            }
}

void grab() {
    if (grid[gy][gx] == ITEM_HAT || grid[gy][gx] == ITEM_BELL) {
        grid[gy][gx] = FLOOR;
        tasksDone++;
    }
}

} // namespace

void game_untitled_goose() {
    cell = min((playW() - 4) / MW, (playH() - 24) / MH);
    if (cell < 10) cell = 10;
    ox = (playW() - MW * cell) / 2;
    oy = topBar() + 22;

    loadMap();
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) tryMove(-1, 0);
        else if (pressedRight()) tryMove(1, 0);
        else if (pressedDown()) tryMove(0, 1);
        else if (pressedUp()) {
            if (!tryMove(0, -1)) honk();
        }

        if (pressedAction()) {
            grab();
            waitRelease();
        }

        if (tasksDone >= 3 && grid[gy][gx] == GOAL) {
            render();
            displaySuccess("Horrible!", true);
            break;
        }

        render();
        delay(16);
    }
}
