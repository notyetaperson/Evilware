#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MW = 15;
constexpr int MH = 10;

const char LEVEL[MH][MW + 1] = {
    "###############",
    "#C....#....#..#",
    "#.###.#.##.#..#",
    "#...#...#..#..#",
    "###.#.###.#.###",
    "#...#.....#...#",
    "#.###.###.#.###",
    "#@....#...#...#",
    "#.###.#.###.E.#",
    "###############",
};

enum { FLOOR = 0, WALL = 1, CHIP = 2, EXIT = 3 };

uint8_t grid[MH][MW];
int px = 1, py = 1;
int chipsLeft = 0;
int score = 0;
int cell = 0, ox = 0, oy = 0;

void loadLevel() {
    chipsLeft = 0;
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            char c = LEVEL[y][x];
            if (c == '#') grid[y][x] = WALL;
            else if (c == 'C') {
                grid[y][x] = CHIP;
                chipsLeft++;
            }             else if (c == 'E') grid[y][x] = EXIT;
            else if (c == '@') {
                grid[y][x] = FLOOR;
                px = x;
                py = y;
            } else grid[y][x] = FLOOR;
        }
}

void render() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            switch (grid[y][x]) {
            case WALL:
                tft.fillRect(sx, sy, cell, cell, TFT_DARKGREY);
                break;
            case CHIP:
                tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
                tft.fillRect(sx + cell / 3, sy + cell / 3, cell / 3, cell / 3, TFT_YELLOW);
                break;
            case EXIT:
                tft.fillRect(sx, sy, cell, cell, TFT_GREEN);
                break;
            default:
                tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
                break;
            }
        }
    tft.fillRect(ox + px * cell + 2, oy + py * cell + 2, cell - 4, cell - 4, TFT_CYAN);
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Chip %d C%d", score, chipsLeft);
    drawControlHint();
}

bool tryMove(int dx, int dy) {
    int nx = px + dx;
    int ny = py + dy;
    if (grid[ny][nx] == WALL) return false;
    px = nx;
    py = ny;
    if (grid[ny][nx] == CHIP) {
        grid[ny][nx] = FLOOR;
        chipsLeft--;
        score += 25;
    }
    return true;
}

} // namespace

void game_chips_challenge() {
    score = 0;
    cell = min((playW() - 4) / MW, (playH() - 20) / MH);
    if (cell < 5) cell = 5;
    ox = (playW() - MW * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - MH * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    loadLevel();
    render();

    while (true) {
        if (exitRequested()) break;

        bool moved = false;
        if (pressedLeft()) moved = tryMove(-1, 0);
        else if (pressedRight()) moved = tryMove(1, 0);
        else if (pressedUp()) moved = tryMove(0, -1);
        else if (pressedDown()) moved = tryMove(0, 1);

        if (moved) waitRelease();

        if (chipsLeft == 0 && grid[py][px] == EXIT) {
            render();
            displaySuccess("Level clear!", true);
            loadLevel();
        }

        render();
        delay(16);
    }
}
