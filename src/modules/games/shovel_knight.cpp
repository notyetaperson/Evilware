#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MW = 28;
constexpr int MH = 10;

const char LEVEL[MH][MW + 1] = {
    "............................",
    "............................",
    "...........####.............",
    "......E...##..##............",
    "....####.......##...........",
    "....#..#...^^....###........",
    "..@.#..#..........#.........",
    "....####..........#.........",
    "..................#...G.....",
    "############################",
};

enum : uint8_t { T_EMPTY = 0, T_WALL, T_SPIKE, T_ENEMY, T_EXIT };

uint8_t grid[MH][MW];
float px = 0, py = 0, vx = 0, vy = 0;
int face = 1;
bool onGround = false;
bool attacking = false;
unsigned long attackMs = 0;
int geo = 0;
int cell = 0, ox = 0, oy = 0, camX = 0;

struct Foe {
    float x, y;
    int hp;
    bool active;
};

constexpr int MAX_F = 4;
Foe foes[MAX_F];

void loadLevel() {
    int en = 0;
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            char c = LEVEL[y][x];
            if (c == '#') grid[y][x] = T_WALL;
            else if (c == '^') grid[y][x] = T_SPIKE;
            else if (c == 'E') {
                grid[y][x] = T_EMPTY;
                if (en < MAX_F) {
                    foes[en++] = {(float)(x * cell), (float)(y * cell), 2, true};
                }
            } else if (c == '@') {
                grid[y][x] = T_EMPTY;
                px = x * cell;
                py = y * cell;
            } else if (c == 'G') grid[y][x] = T_EXIT;
            else grid[y][x] = T_EMPTY;
        }
    for (int i = en; i < MAX_F; i++) foes[i].active = false;
}

bool solid(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= MW || ty >= MH) return ty >= MH;
    return grid[ty][tx] == T_WALL || grid[ty][tx] == T_SPIKE;
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, 0x18EB);

    int c0 = camX / cell, c1 = c0 + playW() / cell + 2;
    for (int y = 0; y < MH; y++)
        for (int x = max(0, c0); x < min(MW, c1); x++) {
            int sx = ox + x * cell - camX;
            int sy = oy + y * cell;
            if (grid[y][x] == T_WALL) tft.fillRect(sx, sy, cell, cell, 0x4A69);
            else if (grid[y][x] == T_SPIKE)
                tft.fillTriangle(sx, sy + cell, sx + cell / 2, sy + 2, sx + cell, sy + cell, TFT_RED);
            else if (grid[y][x] == T_EXIT) tft.fillRect(sx, sy, cell, cell, TFT_YELLOW);
        }

    for (int i = 0; i < MAX_F; i++) {
        if (!foes[i].active) continue;
        int sx = ox + (int)foes[i].x - camX;
        tft.fillRect(sx + 2, oy + (int)foes[i].y + 4, cell - 4, cell - 6, TFT_GREEN);
    }

    int psx = ox + (int)px - camX;
    int psy = oy + (int)py;
    tft.fillRect(psx + 2, psy + 4, cell - 4, cell - 4, TFT_BLUE);
    tft.fillRect(psx + 4, psy - 2, cell - 8, 6, 0xFBE0);
    if (attacking) {
        int ax = face ? psx + cell : psx - 8;
        tft.fillRect(ax, psy + 6, 8, 4, 0xC618);
    }

    drawHud("Shovel", geo);
}

} // namespace

void game_shovel_knight() {
    geo = 0;
    face = 1;
    cell = min(playW() / 10, (playH() - 24) / MH);
    if (cell < 8) cell = 8;
    ox = 0;
    oy = topBar() + 20;

    loadLevel();
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) {
            vx = -2.2f;
            face = 0;
        } else if (pressedRight()) {
            vx = 2.2f;
            face = 1;
        } else vx *= 0.7f;

        if (pressedAction()) {
            if (onGround) {
                vy = -5.5f;
                onGround = false;
            } else {
                vy = 4.5f;
                attacking = true;
                attackMs = millis();
            }
            waitRelease();
        }

        if (attacking && millis() - attackMs > 200) attacking = false;

        vy += 0.34f;
        float npx = px + vx, npy = py + vy;
        onGround = false;

        int ftX = (int)(npx + cell / 2) / cell, ftY = (int)(npy + cell) / cell;
        if (solid(ftX, ftY) && vy >= 0) {
            npy = ftY * cell - cell;
            vy = 0;
            onGround = true;
        }
        if (solid((int)(npx + cell / 2) / cell, (int)npy / cell)) {
            npy = ((int)npy / cell + 1) * cell;
            vy = 0;
        }
        if (vx > 0 && solid((int)(npx + cell) / cell, (int)(npy + cell / 2) / cell)) npx = px;
        if (vx < 0 && solid((int)npx / cell, (int)(npy + cell / 2) / cell)) npx = px;

        px = npx;
        py = npy;

        if (grid[(int)(py + cell / 2) / cell][(int)(px + cell / 2) / cell] == T_SPIKE) {
            px = 2 * cell;
            py = 6 * cell;
        }

        for (int i = 0; i < MAX_F; i++) {
            if (!foes[i].active) continue;
            if (attacking && fabs(foes[i].x - px) < cell * 1.2f && fabs(foes[i].y - py) < cell) {
                if (--foes[i].hp <= 0) {
                    foes[i].active = false;
                    geo += 10;
                }
            } else if (fabs(foes[i].x - px) < cell * 0.8f && fabs(foes[i].y - py) < cell) {
                px = 2 * cell;
                py = 6 * cell;
            }
        }

        int tx = (int)(px + cell / 2) / cell, ty = (int)(py + cell / 2) / cell;
        if (ty >= 0 && ty < MH && tx >= 0 && tx < MW && grid[ty][tx] == T_EXIT) {
            displaySuccess("Quest!", true);
            break;
        }

        int target = (int)px - playW() / 3;
        if (target < 0) target = 0;
        camX += (target - camX) / 3;

        render();
        delay(16);
    }
}
