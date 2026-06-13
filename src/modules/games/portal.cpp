#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

constexpr int MW = 15;
constexpr int MH = 9;

enum Tile : uint8_t {
    T_FLOOR = 0,
    T_WALL,
    T_EXIT,
    T_HAZARD,
    T_DOOR,
    T_PLATE,
};

const char *L1[MH] = {
    "###############",
    "#@............#",
    "#.#####.#####.#",
    "#.#.........#.#",
    "#.#.#####.#.#E#",
    "#...#...#.....#",
    "###.#...#.#####",
    "#.............#",
    "###############",
};

const char *L2[MH] = {
    "###############",
    "#@....#.......#",
    "###.#####.#####",
    "#.....#.......#",
    "#.###########.#",
    "#.....#...#...#",
    "#####.#.###.###",
    "#..E....#.....#",
    "###############",
};

const char *L3[MH] = {
    "###############",
    "#@...........^#",
    "#.###.###.###.#",
    "#...#.....#...#",
    "###.#.###.#.###",
    "#...#.....#...#",
    "#.#######.#.#E#",
    "#.........#...#",
    "###############",
};

const char *L4[MH] = {
    "###############",
    "#@............#",
    "#.#####C#####.#",
    "#.#.....P....D#",
    "#.#.#####.#####",
    "#...#...#.....#",
    "###.#...#.#####",
    "#.......E.....#",
    "###############",
};

const char *L5[MH] = {
    "###############",
    "#@..#.........#",
    "###.#.#####.###",
    "#...#...#...#E#",
    "#.#####.#.#####",
    "#.....#.#.....#",
    "#.C...P.D.....#",
    "#.............#",
    "###############",
};

const char **levels[] = {L1, L2, L3, L4, L5};
constexpr int NUM_LEVELS = 5;

uint8_t grid[MH][MW];
int px = 0, py = 0;
int face = 1;
int level = 1;
int moves = 0;
int cell = 0, ox = 0, oy = 0;

int cubeX = -1, cubeY = -1;
bool hasCube = false;
int plateX = -1, plateY = -1;
bool doorOpen = false;
int pendingDx = 0, pendingDy = 0;

struct Portal {
    int x, y;
    bool active;
};

Portal blueP = {};
Portal orangeP = {};
bool nextOrange = false;
unsigned long portalAnim = 0;

void loadLevel(int idx) {
    const char **lv = levels[idx];
    blueP.active = orangeP.active = false;
    nextOrange = false;
    doorOpen = false;
    hasCube = false;
    cubeX = cubeY = plateX = plateY = -1;
    pendingDx = pendingDy = 0;

    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            char c = lv[y][x];
            if (c == '#') grid[y][x] = T_WALL;
            else if (c == 'E') grid[y][x] = T_EXIT;
            else if (c == '^') grid[y][x] = T_HAZARD;
            else if (c == 'D') grid[y][x] = T_DOOR;
            else if (c == 'P') {
                grid[y][x] = T_PLATE;
                plateX = x;
                plateY = y;
            } else if (c == 'C') {
                grid[y][x] = T_FLOOR;
                cubeX = x;
                cubeY = y;
                hasCube = true;
            } else if (c == '@') {
                grid[y][x] = T_FLOOR;
                px = x;
                py = y;
            } else grid[y][x] = T_FLOOR;
        }
}

bool blocked(int x, int y) {
    if (x < 0 || y < 0 || x >= MW || y >= MH) return true;
    uint8_t t = grid[y][x];
    if (t == T_WALL || t == T_HAZARD) return true;
    if (t == T_DOOR && !doorOpen) return true;
    if (hasCube && x == cubeX && y == cubeY) return true;
    return false;
}

void updateDoor() {
    if (plateX < 0) return;
    doorOpen = hasCube && cubeX == plateX && cubeY == plateY;
}

int dxFace() {
    if (face == 0) return -1;
    if (face == 1) return 1;
    return 0;
}

int dyFace() {
    if (face == 2) return -1;
    if (face == 3) return 1;
    return 0;
}

bool shootPortal() {
    int dx = dxFace(), dy = dyFace();
    if (!dx && !dy) return false;

    int x = px, y = py;
    int spotX = -1, spotY = -1;

    while (true) {
        int nx = x + dx, ny = y + dy;
        if (nx < 0 || ny < 0 || nx >= MW || ny >= MH) break;
        if (grid[ny][nx] == T_WALL || (grid[ny][nx] == T_DOOR && !doorOpen)) {
            spotX = x;
            spotY = y;
            break;
        }
        if (grid[ny][nx] == T_HAZARD) break;
        x = nx;
        y = ny;
    }

    if (spotX < 0) return false;

    Portal &p = nextOrange ? orangeP : blueP;
    p.x = spotX;
    p.y = spotY;
    p.active = true;
    nextOrange = !nextOrange;
    return true;
}

void tryTeleport(int entryDx, int entryDy) {
    Portal *here = nullptr;
    if (blueP.active && px == blueP.x && py == blueP.y) here = &blueP;
    if (orangeP.active && px == orangeP.x && py == orangeP.y) here = &orangeP;
    if (!here) return;

    Portal *other = (here == &blueP) ? &orangeP : &blueP;
    if (!other->active) return;

    px = other->x;
    py = other->y;
    pendingDx = entryDx;
    pendingDy = entryDy;
}

bool hazardAt(int x, int y) { return x >= 0 && y >= 0 && x < MW && y < MH && grid[y][x] == T_HAZARD; }

void die() {
    displayError("SPLOOSH!", true);
    loadLevel(level - 1);
    moves = 0;
}

bool tryMove(int dx, int dy) {
    int nx = px + dx, ny = py + dy;
    if (blocked(nx, ny)) {
        if (hasCube && nx == cubeX && ny == cubeY) {
            int cx2 = cubeX + dx, cy2 = cubeY + dy;
            if (blocked(cx2, cy2)) return false;
            if (hazardAt(cx2, cy2)) {
                die();
                return false;
            }
            cubeX = cx2;
            cubeY = cy2;
            px = nx;
            py = ny;
            moves++;
            updateDoor();
            if (dx < 0) face = 0;
            if (dx > 0) face = 1;
            if (dy < 0) face = 2;
            if (dy > 0) face = 3;
            tryTeleport(dx, dy);
            return true;
        }
        return false;
    }
    if (hazardAt(nx, ny)) {
        die();
        return false;
    }

    px = nx;
    py = ny;
    moves++;
    if (dx < 0) face = 0;
    if (dx > 0) face = 1;
    if (dy < 0) face = 2;
    if (dy > 0) face = 3;
    tryTeleport(dx, dy);
    updateDoor();
    return true;
}

void applyPortalMomentum() {
    if (!pendingDx && !pendingDy) return;
    int dx = pendingDx, dy = pendingDy;
    pendingDx = pendingDy = 0;
    int nx = px + dx, ny = py + dy;
    if (blocked(nx, ny) || hazardAt(nx, ny)) return;
    px = nx;
    py = ny;
    tryTeleport(dx, dy);
}

void drawPortal(const Portal &p, uint16_t inner, uint16_t outer) {
    if (!p.active) return;
    int sx = ox + p.x * cell;
    int sy = oy + p.y * cell;
    float pulse = sin((millis() - portalAnim) * 0.012f + p.x) * 2.0f;
    int rx = cell / 2 - 2 + (int)pulse;
    int ry = cell / 3 + (int)(pulse * 0.5f);
    tft.fillEllipse(sx + cell / 2, sy + cell / 2, rx + 2, ry + 2, outer);
    tft.fillEllipse(sx + cell / 2, sy + cell / 2, rx, ry, inner);
    tft.drawEllipse(sx + cell / 2, sy + cell / 2, rx - 1, ry - 1, TFT_WHITE);
}

void drawCube(int cx, int cy) {
    int sx = ox + cx * cell;
    int sy = oy + cy * cell;
    tft.fillRect(sx + 2, sy + 2, cell - 4, cell - 4, 0xC618);
    tft.drawRect(sx + 2, sy + 2, cell - 4, cell - 4, TFT_WHITE);
    tft.drawFastHLine(sx + 4, sy + cell / 2, cell - 8, 0x8410);
    tft.drawFastVLine(sx + cell / 2, sy + 4, cell - 8, 0x8410);
}

void render() {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            switch (grid[y][x]) {
            case T_WALL:
                tft.fillRect(sx, sy, cell, cell, 0xBDF7);
                tft.drawRect(sx, sy, cell, cell, 0x8410);
                tft.drawPixel(sx + 2, sy + 2, 0xEF5D);
                break;
            case T_EXIT:
                tft.fillRect(sx, sy, cell, cell, 0x0320);
                tft.drawRect(sx + 2, sy + 2, cell - 4, cell - 4, TFT_YELLOW);
                tft.fillRect(sx + cell / 2 - 1, sy + 3, 2, cell - 6, TFT_WHITE);
                break;
            case T_HAZARD:
                tft.fillRect(sx, sy, cell, cell, 0xF800);
                tft.fillRect(sx + 2, sy + 2, cell - 4, cell - 4, TFT_ORANGE);
                tft.drawFastHLine(sx, sy + cell / 2, cell, TFT_YELLOW);
                break;
            case T_DOOR:
                if (doorOpen)
                    tft.fillRect(sx, sy, cell, cell, 0x4B0D);
                else {
                    tft.fillRect(sx, sy, cell, cell, 0x2965);
                    tft.drawRect(sx + 1, sy + 1, cell - 2, cell - 2, 0x07FF);
                }
                break;
            case T_PLATE:
                tft.fillRect(sx, sy, cell, cell, 0xEF5D);
                tft.drawRect(sx + 3, sy + 3, cell - 6, cell - 6, doorOpen ? TFT_GREEN : 0x8410);
                break;
            default:
                tft.fillRect(sx, sy, cell, cell, 0xEF5D);
                break;
            }
        }

    drawPortal(blueP, TFT_CYAN, TFT_BLUE);
    drawPortal(orangeP, TFT_ORANGE, 0xFC00);

    if (hasCube) drawCube(cubeX, cubeY);

    int sx = ox + px * cell;
    int sy = oy + py * cell;
    tft.fillRect(sx + 3, sy + 5, cell - 6, cell - 6, 0xEF5D);
    tft.fillRect(sx + 4, sy + 2, cell - 8, 6, TFT_WHITE);
    tft.fillRect(sx + cell - 7, sy + cell / 2 + 1, 5, 4, nextOrange ? TFT_ORANGE : TFT_BLUE);
    if (face == 1) tft.fillRect(sx + cell - 5, sy + cell / 2 - 1, 3, 3, 0x528A);
    if (face == 0) tft.fillRect(sx + 2, sy + cell / 2 - 1, 3, 3, 0x528A);
    if (face == 2) tft.fillRect(sx + cell / 2 - 1, sy + 2, 3, 3, 0x528A);
    if (face == 3) tft.fillRect(sx + cell / 2 - 1, sy + cell - 5, 3, 3, 0x528A);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Portal %d/%d", level, NUM_LEVELS);
    tft.setCursor(playW() / 2 - 16, topBar() + 2);
    tft.printf("mv:%d", moves);
    tft.setCursor(playW() - 44, topBar() + 2);
    tft.setTextColor(nextOrange ? TFT_ORANGE : TFT_CYAN, bruceConfig.bgColor);
    tft.print(nextOrange ? "O" : "B");
    drawControlHint();
}

} // namespace

void game_portal() {
    level = 1;
    moves = 0;
    face = 1;
    portalAnim = millis();
    cell = min((playW() - 4) / MW, (playH() - 24) / MH);
    if (cell < 8) cell = 8;
    ox = (playW() - MW * cell) / 2;
    oy = topBar() + 20 + max(0, (playH() - 20 - MH * cell) / 2);

    loadLevel(0);
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        bool moved = false;
        if (pressedLeft()) moved = tryMove(-1, 0);
        else if (pressedRight()) moved = tryMove(1, 0);
        else if (pressedUp()) moved = tryMove(0, -1);
        else if (pressedDown()) moved = tryMove(0, 1);

        if (moved) applyPortalMomentum();

        if (pressedAction()) {
            shootPortal();
            waitRelease();
        }

        if (grid[py][px] == T_EXIT) {
            if (level >= NUM_LEVELS) {
                render();
                displaySuccess("You win!", true);
                break;
            }
            level++;
            moves = 0;
            loadLevel(level - 1);
            displaySuccess("Chamber clear!", true);
        }

        render();
        delay(16);
    }
}
