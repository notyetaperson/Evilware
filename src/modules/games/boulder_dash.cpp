#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MW = 13;
constexpr int MH = 9;

const char LEVEL[MH][MW + 1] = {
    "#############",
    "#G..R...R..G#",
    "#..###.###..#",
    "#R.........R#",
    "#..#.....#..#",
    "#G..R...R..G#",
    "#..###.###..#",
    "#...........#",
    "#############",
};

enum { EMPTY = 0, WALL = 1, DIRT = 2, ROCK = 3, GEM = 4 };

uint8_t grid[MH][MW];
int px = 6, py = 7;
int gemsLeft = 0;
int score = 0;
int cell = 0, ox = 0, oy = 0;
unsigned long lastFall = 0;

void loadLevel() {
    gemsLeft = 0;
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            char c = LEVEL[y][x];
            if (c == '#') grid[y][x] = WALL;
            else if (c == '.') grid[y][x] = DIRT;
            else if (c == 'R') grid[y][x] = ROCK;
            else if (c == 'G') {
                grid[y][x] = GEM;
                gemsLeft++;
            } else grid[y][x] = EMPTY;
        }
    px = 6;
    py = 7;
}

bool solid(int x, int y) {
    if (x < 0 || y < 0 || x >= MW || y >= MH) return true;
    return grid[y][x] == WALL || grid[y][x] == ROCK;
}

void fallRocks() {
    for (int y = MH - 2; y >= 1; y--)
        for (int x = 1; x < MW - 1; x++) {
            if (grid[y][x] != ROCK) continue;
            if (grid[y + 1][x] == EMPTY || grid[y + 1][x] == DIRT || grid[y + 1][x] == GEM) {
                if (grid[y + 1][x] == GEM) {
                    grid[y + 1][x] = EMPTY;
                    gemsLeft--;
                    score += 5;
                } else if (grid[y + 1][x] == DIRT) grid[y + 1][x] = EMPTY;
                grid[y + 1][x] = ROCK;
                grid[y][x] = EMPTY;
                if (y + 1 == py && x == px) {
                    displayError("Crushed!", true);
                    loadLevel();
                    return;
                }
            }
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
            case DIRT:
                tft.fillRect(sx, sy, cell, cell, TFT_BROWN);
                break;
            case ROCK:
                tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
                tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 3, TFT_SILVER);
                break;
            case GEM:
                tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
                tft.fillRect(sx + cell / 3, sy + cell / 3, cell / 3, cell / 3, TFT_GREEN);
                break;
            default:
                tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
                break;
            }
        }
    tft.fillRect(ox + px * cell + 2, oy + py * cell + 2, cell - 4, cell - 4, TFT_CYAN);
    drawHud("Boulder Dash", score);
}

} // namespace

void game_boulder_dash() {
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

        int nx = px, ny = py;
        if (pressedLeft()) nx--;
        else if (pressedRight()) nx++;
        else if (pressedUp()) ny--;
        else if (pressedDown()) ny++;

        if ((nx != px || ny != py) && nx > 0 && ny > 0 && nx < MW - 1 && ny < MH - 1) {
            uint8_t t = grid[ny][nx];
            if (t == DIRT || t == EMPTY || t == GEM) {
                if (t == GEM) {
                    gemsLeft--;
                    score += 25;
                }
                grid[ny][nx] = EMPTY;
                px = nx;
                py = ny;
                waitRelease();
            } else if (t == ROCK && ny == py && nx == px + (pressedRight() ? 1 : -1)) {
                int rx = nx + (nx - px);
                if (rx > 0 && rx < MW - 1 && (grid[ny][rx] == EMPTY || grid[ny][rx] == DIRT)) {
                    if (grid[ny][rx] == DIRT) grid[ny][rx] = EMPTY;
                    grid[ny][rx] = ROCK;
                    grid[ny][nx] = EMPTY;
                    px = nx;
                    waitRelease();
                }
            }
        }

        if (millis() - lastFall > 400) {
            fallRocks();
            lastFall = millis();
            if (gemsLeft <= 0) {
                render();
                displayError("Level Clear!", true);
                loadLevel();
            }
        }

        render();
        delay(16);
    }
}
