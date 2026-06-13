#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MW = 22;
constexpr int MH = 10;

const char *L1[MH] = {
    "......................",
    "......................",
    ".........####.........",
    ".......##....##.......",
    "..@....#......#...G...",
    "####..#..^^....#..####",
    "#......#........#.....",
    "#......####..####.....",
    "#.....................",
    "######################",
};

const char *L2[MH] = {
    "......................",
    "......................",
    "....@.................",
    "....##....^^^....##...",
    "......##.......##.....",
    "........##...##.......",
    "....^^....##.....^^...",
    "....##........##......",
    "........G.............",
    "######################",
};

const char *L3[MH] = {
    "......................",
    "....@.................",
    "....##..^^^..^^^..##..",
    "......##.......##.....",
    "........##...##.......",
    "....^^....##.....^^...",
    "....##..##..##..##....",
    "........#....#........",
    "........G...S.........",
    "######################",
};

const char *L4[MH] = {
    "......................",
    "....@....^^^..........",
    "....##........##......",
    "......##...##.........",
    "........##............",
    "....^^....##....^^....",
    "....##........##......",
    "......##...##.........",
    "........G...S.........",
    "######################",
};

const char **levels[] = {L1, L2, L3, L4};
constexpr int NUM_LEVELS = 4;

uint8_t grid[MH][MW];
float px = 0, py = 0, vx = 0, vy = 0;
bool onGround = false;
bool dashing = false;
bool dashReady = true;
bool gotStrawberry = false;
unsigned long dashMs = 0;
unsigned long lastGroundMs = 0;
unsigned long jumpBufMs = 0;
int dashDir = 1;
int level = 1;
int deaths = 0;
int berries = 0;
float spawnX = 0, spawnY = 0;
int cell = 0, ox = 0, oy = 0;

void loadLevel(int idx) {
    const char **lv = levels[idx];
    gotStrawberry = false;
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            char c = lv[y][x];
            if (c == '#') grid[y][x] = 1;
            else if (c == '^') grid[y][x] = 2;
            else if (c == 'G') grid[y][x] = 3;
            else if (c == 'S') grid[y][x] = 4;
            else if (c == '@') {
                grid[y][x] = 0;
                px = spawnX = x * cell;
                py = spawnY = y * cell;
            } else grid[y][x] = 0;
        }
    vx = vy = 0;
    dashing = false;
    dashReady = true;
}

bool solid(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= MW || ty >= MH) return ty >= MH;
    return grid[ty][tx] == 1 || grid[ty][tx] == 2;
}

void respawn() {
    px = spawnX;
    py = spawnY;
    vx = vy = 0;
    dashing = false;
    dashReady = true;
    deaths++;
}

void render() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            if (grid[y][x] == 1) {
                tft.fillRect(sx, sy, cell, cell, 0x528A);
                tft.drawPixel(sx + 2, sy + 2, 0x6B4D);
            } else if (grid[y][x] == 2) {
                tft.fillRect(sx, sy, cell, cell, 0x18C3);
                tft.fillRect(sx + 2, sy + cell - 4, cell - 4, 3, TFT_WHITE);
                tft.fillRect(sx + 4, sy + 2, cell - 8, cell - 6, TFT_RED);
            } else if (grid[y][x] == 3) {
                tft.fillRect(sx, sy, cell, cell, 0x18C3);
                tft.fillRect(sx + cell / 2 - 2, sy + 4, 4, cell - 8, TFT_YELLOW);
                tft.fillRect(sx + 4, sy + cell / 2 - 2, cell - 8, 4, TFT_YELLOW);
            } else if (grid[y][x] == 4) {
                tft.fillRect(sx, sy, cell, cell, 0x18C3);
                tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 4, gotStrawberry ? 0x4208 : TFT_RED);
            } else {
                tft.fillRect(sx, sy, cell, cell, 0x18C3);
            }
        }

    int sx = ox + (int)px, sy = oy + (int)py;
    tft.fillRect(sx + 3, sy + 4, cell - 6, cell - 4, 0x07FF);
    tft.fillRect(sx + 5, sy - 2, cell - 10, 6, 0xF81F);
    tft.fillRect(sx + 6, sy - 4, cell - 12, 3, 0xF800);
    if (dashing) {
        tft.drawRect(sx, sy, cell, cell, TFT_WHITE);
        tft.drawLine(sx, sy + cell / 2, sx - dashDir * 8, sy + cell / 2, 0x7BEF);
    }

    int barX = ox;
    int barY = oy - 8;
    tft.fillRect(barX, barY, cell * 3, 4, 0x2104);
    if (dashReady)
        tft.fillRect(barX, barY, cell * 3, 4, 0x59DF);
    else {
        int fill = (int)((600 - min(600UL, millis() - dashMs)) * cell * 3 / 600);
        tft.fillRect(barX, barY, fill, 4, 0x59DF);
    }

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Celeste %d/%d", level, NUM_LEVELS);
    tft.setCursor(playW() / 2 - 12, topBar() + 2);
    tft.printf("D:%d", deaths);
    tft.setCursor(playW() - 36, topBar() + 2);
    tft.printf("S:%d", berries);
    drawControlHint();
}

} // namespace

void game_celeste() {
    level = 1;
    deaths = 0;
    berries = 0;
    cell = min((playW() - 4) / MW, (playH() - 28) / MH);
    if (cell < 8) cell = 8;
    ox = (playW() - MW * cell) / 2;
    oy = topBar() + 22;

    loadLevel(0);
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        unsigned long now = millis();
        if (pressedAction()) jumpBufMs = now + 120;

        if (!dashing) {
            if (pressedLeft()) vx = -2.2f;
            else if (pressedRight()) vx = 2.2f;
            else vx *= 0.78f;

            bool coyote = onGround || (now - lastGroundMs < 100);
            if (jumpBufMs > now && coyote) {
                vy = -6.0f;
                onGround = false;
                jumpBufMs = 0;
            }

            if ((pressedUp() || pressedDown()) && dashReady && !onGround) {
                dashing = true;
                dashMs = now;
                dashReady = false;
                dashDir = pressedLeft() ? -1 : pressedRight() ? 1 : (vx >= 0 ? 1 : -1);
                vx = dashDir * 6.0f;
                vy = pressedUp() ? -6.0f : pressedDown() ? 6.0f : 0;
                waitRelease();
            }
        } else if (now - dashMs > 140) {
            dashing = false;
            vx *= 0.45f;
        }

        if (!dashing) vy += 0.36f;

        float npx = px + vx, npy = py + vy;
        onGround = false;

        int ftX = (int)(npx + cell / 2) / cell, ftY = (int)(npy + cell) / cell;
        if (solid(ftX, ftY) && vy >= 0) {
            npy = ftY * cell - cell;
            vy = 0;
            onGround = true;
            dashReady = true;
            lastGroundMs = now;
        }
        if (solid((int)(npx + cell / 2) / cell, (int)npy / cell)) {
            npy = ((int)npy / cell + 1) * cell;
            vy = 0;
        }
        if (vx > 0 && solid((int)(npx + cell) / cell, (int)(npy + cell / 2) / cell)) npx = px;
        if (vx < 0 && solid((int)npx / cell, (int)(npy + cell / 2) / cell)) npx = px;

        px = npx;
        py = npy;

        int tx = (int)(px + cell / 2) / cell, ty = (int)(py + cell / 2) / cell;
        if (ty >= 0 && ty < MH && tx >= 0 && tx < MW) {
            if (grid[ty][tx] == 2) respawn();
            if (grid[ty][tx] == 4 && !gotStrawberry) {
                gotStrawberry = true;
                grid[ty][tx] = 0;
                berries++;
            }
            if (grid[ty][tx] == 3) {
                if (level >= NUM_LEVELS) {
                    render();
                    reportBest("celeste", 1000 - deaths * 25 + berries * 100);
                    displaySuccess("Summit!", true);
                    break;
                }
                level++;
                loadLevel(level - 1);
                displaySuccess("Chapter clear!", true);
            }
        }

        if (!dashReady && onGround && now - dashMs > 600) dashReady = true;

        if (py > MH * cell) respawn();

        render();
        delay(14);
    }
}
