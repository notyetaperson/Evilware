#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MW = 19;
constexpr int MH = 15;

// # wall  . dot  P pac  G ghost
const char MAZE[MH][MW + 1] = {
    "###################",
    "#........#........#",
    "#.##.###.#.###.##.#",
    "#.................#",
    "#.##.#.#####.#.##.#",
    "#....#...#...#....#",
    "####.###...###.####",
    "#.................#",
    "#.##.###.#.###.##.#",
    "#..#..............#",
    "#.##.#.#####.#.##.#",
    "#.................#",
    "#.##.###.#.###.##.#",
    "#..#.......#...#..#",
    "###################",
};

enum { WALL = 1, DOT = 2 };

uint8_t grid[MH][MW];
int px = 9, py = 11;
int gx = 9, gy = 9;
int score = 0;
int dots = 0;
int cell = 0;
int ox = 0;
int oy = 0;

bool walkable(int x, int y) {
    if (x < 0 || y < 0 || x >= MW || y >= MH) return false;
    return grid[y][x] != WALL;
}

void loadMaze() {
    dots = 0;
    px = 9;
    py = 11;
    gx = 9;
    gy = 9;
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            char c = MAZE[y][x];
            if (c == '#') grid[y][x] = WALL;
            else if (c == '.') {
                grid[y][x] = DOT;
                dots++;
            } else {
                grid[y][x] = 0;
            }
        }
}

void drawCell(int x, int y) {
    int sx = ox + x * cell;
    int sy = oy + y * cell;
    uint8_t v = grid[y][x];
    if (v == WALL) tft.fillRect(sx, sy, cell, cell, TFT_BLUE);
    else {
        tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
        if (v == DOT) tft.fillCircle(sx + cell / 2, sy + cell / 2, max(1, cell / 6), TFT_YELLOW);
    }
    if (x == px && y == py)
        tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 2 - 1, TFT_YELLOW);
    if (x == gx && y == gy)
        tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 2 - 1, TFT_RED);
}

void render() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) drawCell(x, y);
    drawHud("Pac-Man", score);
}

void moveGhost() {
    int options[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    int start = random(4);
    for (int i = 0; i < 4; i++) {
        int idx = (start + i) % 4;
        int nx = gx + options[idx][0];
        int ny = gy + options[idx][1];
        if (walkable(nx, ny)) {
            gx = nx;
            gy = ny;
            return;
        }
    }
}

} // namespace

void game_pacman() {
    score = 0;
    loadMaze();
    cell = min((playW() - 4) / MW, (playH() - 20) / MH);
    if (cell < 5) cell = 5;
    ox = (playW() - MW * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - MH * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    unsigned long lastGhost = millis();

    while (true) {
        if (exitRequested()) break;

        int dx = 0, dy = 0;
        if (pressedLeft()) dx = -1;
        else if (pressedRight()) dx = 1;
        else if (pressedUp()) dy = -1;
        else if (pressedDown()) dy = 1;

        if (dx || dy) {
            int nx = px + dx;
            int ny = py + dy;
            if (walkable(nx, ny)) {
                px = nx;
                py = ny;
                if (grid[py][px] == DOT) {
                    grid[py][px] = 0;
                    score += 10;
                    dots--;
                }
            }
            waitRelease();
        }

        if (millis() - lastGhost > 280) {
            moveGhost();
            lastGhost = millis();
        }

        if (px == gx && py == gy) {
            render();
            displayError("Caught!", true);
            break;
        }
        if (dots <= 0) {
            render();
            displaySuccess("You win!", true);
            break;
        }

        render();
        delay(16);
    }
}
