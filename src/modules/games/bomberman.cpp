#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MW = 13;
constexpr int MH = 11;

const char MAZE[MH][MW + 1] = {
    "#############",
    "#...........#",
    "#.#.#.#.#.#.#",
    "#...........#",
    "#.#.#.#.#.#.#",
    "#...........#",
    "#.#.#.#.#.#.#",
    "#...........#",
    "#.#.#.#.#.#.#",
    "#...........#",
    "#############",
};

enum { WALL = 1, BRICK = 2 };

uint8_t grid[MH][MW];
struct Bomb {
    int x, y, timer;
    bool active;
};
struct Enemy {
    int x, y;
    bool alive;
};

Bomb bombs[4];
Enemy enemies[4];
int px = 1, py = 1;
int score = 0;
int cell = 0;
int ox = 0, oy = 0;
unsigned long lastEnemy = 0;

void loadMaze() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            char c = MAZE[y][x];
            if (c == '#') grid[y][x] = WALL;
            else if (random(3) == 0 && x > 1 && y > 1 && x < MW - 2 && y < MH - 2) grid[y][x] = BRICK;
            else grid[y][x] = 0;
        }
    grid[py][px] = 0;
    grid[1][MW - 2] = 0;
    for (int i = 0; i < 4; i++) {
        bombs[i].active = false;
        enemies[i].alive = false;
    }
    enemies[0] = {MW - 2, 1, true};
    enemies[1] = {MW - 2, MH - 2, true};
}

bool walkable(int x, int y) {
    if (x < 0 || y < 0 || x >= MW || y >= MH) return false;
    return grid[y][x] == 0;
}

void explode(int cx, int cy) {
    int dx[] = {0, 1, 0, -1, 0};
    int dy[] = {0, 0, 1, 0, -1};
    for (int i = 0; i < 5; i++) {
        int x = cx + dx[i], y = cy + dy[i];
        if (x >= 0 && y >= 0 && x < MW && y < MH) {
            if (grid[y][x] == BRICK) {
                grid[y][x] = 0;
                score += 10;
            }
            for (int e = 0; e < 4; e++)
                if (enemies[e].alive && enemies[e].x == x && enemies[e].y == y) {
                    enemies[e].alive = false;
                    score += 100;
                }
        }
    }
    if (cx == px && cy == py) {
        displayError("Boom!", true);
        px = 1;
        py = 1;
    }
}

void render() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            if (grid[y][x] == WALL) tft.fillRect(sx, sy, cell, cell, TFT_DARKGREY);
            else if (grid[y][x] == BRICK) tft.fillRect(sx, sy, cell, cell, TFT_ORANGE);
            else tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
        }
    for (int i = 0; i < 4; i++) {
        if (bombs[i].active)
            tft.fillCircle(ox + bombs[i].x * cell + cell / 2, oy + bombs[i].y * cell + cell / 2, cell / 3, TFT_BLACK);
        if (enemies[i].alive)
            tft.fillRect(ox + enemies[i].x * cell + 2, oy + enemies[i].y * cell + 2, cell - 4, cell - 4, TFT_RED);
    }
    tft.fillRect(ox + px * cell + 2, oy + py * cell + 2, cell - 4, cell - 4, TFT_BLUE);
    drawHud("Bomberman", score);
}

} // namespace

void game_bomberman() {
    score = 0;
    px = 1;
    py = 1;
    cell = min((playW() - 4) / MW, (playH() - 20) / MH);
    if (cell < 6) cell = 6;
    ox = (playW() - MW * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - MH * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    loadMaze();
    render();

    while (true) {
        if (exitRequested()) break;

        int nx = px, ny = py;
        if (pressedLeft()) nx--;
        else if (pressedRight()) nx++;
        else if (pressedUp()) ny--;
        else if (pressedDown()) ny++;
        if ((nx != px || ny != py) && walkable(nx, ny)) {
            px = nx;
            py = ny;
            waitRelease();
        }

        if (pressedAction()) {
            for (int i = 0; i < 4; i++) {
                if (bombs[i].active) continue;
                bombs[i] = {px, py, 40, true};
                break;
            }
            waitRelease();
        }

        for (int i = 0; i < 4; i++) {
            if (!bombs[i].active) continue;
            bombs[i].timer--;
            if (bombs[i].timer <= 0) {
                explode(bombs[i].x, bombs[i].y);
                bombs[i].active = false;
            }
        }

        if (millis() - lastEnemy > 300) {
            for (int e = 0; e < 4; e++) {
                if (!enemies[e].alive) continue;
                int options[4][2];
                int count = 0;
                int dirs[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
                for (int d = 0; d < 4; d++) {
                    int ex = enemies[e].x + dirs[d][0];
                    int ey = enemies[e].y + dirs[d][1];
                    if (walkable(ex, ey)) {
                        options[count][0] = ex;
                        options[count][1] = ey;
                        count++;
                    }
                }
                if (count) {
                    int pick = random(count);
                    enemies[e].x = options[pick][0];
                    enemies[e].y = options[pick][1];
                }
                if (enemies[e].x == px && enemies[e].y == py) {
                    displayError("Caught!", true);
                    px = 1;
                    py = 1;
                }
            }
            lastEnemy = millis();
        }

        bool any = false;
        for (int e = 0; e < 4; e++)
            if (enemies[e].alive) any = true;
        if (!any) {
            render();
            displaySuccess("You win!", true);
            break;
        }

        render();
        delay(16);
    }
}
