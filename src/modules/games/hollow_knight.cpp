#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MW = 36;
constexpr int MH = 11;

const char LEVEL[MH][MW + 1] = {
    "....................................",
    "....................................",
    "..G..............................G..",
    "....###....................####.....",
    "........###....####....###..........",
    "..G..........##..##..............G..",
    "....##....................##........",
    "..@.......E.......B.......E....D....",
    "....##....##....####....##....##....",
    "....##^..^##....^..^....##^..^##....",
    "####################################",
};

enum Tile : uint8_t {
    T_EMPTY = 0,
    T_WALL,
    T_SPIKE,
    T_GEO,
    T_BENCH,
    T_DOOR,
};

enum : uint8_t { FACE_L = 0, FACE_R = 1 };

struct Enemy {
    float x, y;
    float vx;
    int hp;
    bool active;
    bool boss;
};

constexpr int MAX_EN = 7;
Enemy enemies[MAX_EN];
int enemySpawns[MW];
int enemySpawnN = 0;

uint8_t grid[MH][MW];
float px = 0, py = 0;
float vx = 0, vy = 0;
int camX = 0;
int face = FACE_R;
int geo = 0;
int masks = 3;
int maxMasks = 3;
int soul = 0;
bool onGround = false;
bool canDoubleJump = false;
bool doubleJumped = false;
bool attacking = false;
unsigned long attackMs = 0;
int attackDir = 0;
int cell = 0;
int oy = 0;
unsigned long invulnMs = 0;
bool bossSpawned = false;

void loadGrid() {
    enemySpawnN = 0;
    bossSpawned = false;
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            char c = LEVEL[y][x];
            if (c == '#') grid[y][x] = T_WALL;
            else if (c == '^') grid[y][x] = T_SPIKE;
            else if (c == 'G') grid[y][x] = T_GEO;
            else if (c == 'B') grid[y][x] = T_BENCH;
            else if (c == 'D') grid[y][x] = T_DOOR;
            else if (c == 'E') {
                grid[y][x] = T_EMPTY;
                if (enemySpawnN < MW) enemySpawns[enemySpawnN++] = x;
            } else if (c == '@') {
                grid[y][x] = T_EMPTY;
                px = x * cell;
                py = y * cell;
            } else grid[y][x] = T_EMPTY;
        }
}

void spawnEnemies() {
    for (int i = 0; i < MAX_EN; i++) enemies[i].active = false;
    int n = min(enemySpawnN, MAX_EN - 1);
    for (int i = 0; i < n; i++) {
        int sx = enemySpawns[i];
        enemies[i] = {(float)(sx * cell), (float)((MH - 3) * cell), i & 1 ? 0.75f : -0.75f, 2, true, false};
    }
}

void spawnBoss() {
    if (bossSpawned) return;
    for (int i = 0; i < MAX_EN; i++) {
        if (enemies[i].active) continue;
        enemies[i] = {(float)((MW - 4) * cell), (float)((MH - 3) * cell), -0.5f, 10, true, true};
        bossSpawned = true;
        return;
    }
}

bool solid(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= MW || ty >= MH) return ty >= MH;
    return grid[ty][tx] == T_WALL || grid[ty][tx] == T_SPIKE;
}

int tileAt(float wx, float wy) {
    int tx = (int)(wx + cell / 2) / cell;
    int ty = (int)(wy + cell / 2) / cell;
    if (tx < 0 || ty < 0 || tx >= MW || ty >= MH) return T_WALL;
    return grid[ty][tx];
}

void collectTile(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= MW || ty >= MH) return;
    if (grid[ty][tx] == T_GEO) {
        grid[ty][tx] = T_EMPTY;
        geo += 5;
        soul = min(99, soul + 8);
        if (geo >= 30) canDoubleJump = true;
    }
    if (grid[ty][tx] == T_BENCH) {
        masks = maxMasks;
        soul = min(99, soul + 33);
        invulnMs = millis() + 800;
    }
}

void drawTile(int sx, int sy, uint8_t t) {
    switch (t) {
    case T_WALL:
        tft.fillRect(sx, sy, cell, cell, 0x2104);
        tft.drawRect(sx, sy, cell, cell, 0x4A69);
        tft.drawPixel(sx + 2, sy + 2, 0x1082);
        break;
    case T_SPIKE:
        tft.fillRect(sx, sy, cell, cell, 0x0841);
        tft.fillTriangle(sx, sy + cell, sx + cell / 2, sy + 2, sx + cell, sy + cell, 0xC618);
        break;
    case T_GEO:
        tft.fillRect(sx, sy, cell, cell, 0x0841);
        tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 4, TFT_YELLOW);
        break;
    case T_BENCH:
        tft.fillRect(sx, sy, cell, cell, 0x0841);
        tft.fillRect(sx + 2, sy + cell - 6, cell - 4, 4, TFT_BROWN);
        tft.fillRect(sx + 4, sy + cell - 10, cell - 8, 4, TFT_BROWN);
        break;
    case T_DOOR:
        tft.fillRect(sx, sy, cell, cell, 0x0841);
        tft.fillRect(sx + 4, sy + 2, cell - 8, cell - 4, bossSpawned ? 0x07E0 : 0xF81F);
        break;
    default:
        tft.fillRect(sx, sy, cell, cell, 0x0841);
        break;
    }
}

void drawKnight(int sx, int sy) {
    bool blink = invulnMs > millis() && (millis() / 80) % 2;
    if (blink) return;

    int cx = sx + cell / 2;
    int cy = sy + cell / 2;
    tft.fillRect(cx - 5, cy - 2, 10, 12, 0x18C3);
    tft.fillCircle(cx, cy - 6, 6, TFT_WHITE);
    if (face == FACE_R) {
        tft.fillRect(cx + 2, cy - 8, 4, 3, 0x18C3);
        tft.fillRect(cx + 4, cy - 10, 2, 5, TFT_WHITE);
    } else {
        tft.fillRect(cx - 6, cy - 8, 4, 3, 0x18C3);
        tft.fillRect(cx - 6, cy - 10, 2, 5, TFT_WHITE);
    }
    tft.fillRect(cx - 7, cy + 4, 4, 6, 0x18C3);
    tft.fillRect(cx + 3, cy + 4, 4, 6, 0x18C3);

    if (attacking) {
        int ax = face == FACE_R ? cx + 8 : cx - 8;
        if (attackDir < 0) {
            tft.drawLine(cx, cy - 4, cx, cy + 14, TFT_WHITE);
        } else {
            tft.drawLine(cx, cy, ax, cy - 6, TFT_WHITE);
            tft.drawLine(cx, cy + 2, ax, cy + 4, TFT_WHITE);
        }
    }
}

void drawEnemy(const Enemy &e) {
    int sx = (int)e.x - camX;
    int sy = oy + (int)e.y;
    if (sx < -cell * 2 || sx > playW() + cell * 2) return;
    int r = e.boss ? cell : cell / 3;
    uint16_t c = e.boss ? 0x780F : 0xF800;
    tft.fillCircle(sx + cell / 2, sy + cell / 2, r, c);
    if (e.boss) {
        tft.drawCircle(sx + cell / 2, sy + cell / 2, r, TFT_WHITE);
        tft.fillRect(sx + cell / 2 - 8, sy + cell / 2 - 12, 16, 4, 0xF800);
    } else {
        tft.fillCircle(sx + cell / 2 - 3, sy + cell / 2 - 2, 2, TFT_WHITE);
        tft.fillCircle(sx + cell / 2 + 3, sy + cell / 2 - 2, 2, TFT_WHITE);
    }
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, 0x0841);

    int startCol = camX / cell;
    int endCol = startCol + playW() / cell + 2;
    for (int y = 0; y < MH; y++)
        for (int x = max(0, startCol); x < min(MW, endCol); x++) {
            int sx = x * cell - camX;
            int sy = oy + y * cell;
            if ((x + y) % 7 == 0) tft.drawPixel(sx + cell / 2, sy + 2, 0x1082);
            drawTile(sx, sy, grid[y][x]);
        }

    for (int i = 0; i < MAX_EN; i++)
        if (enemies[i].active) drawEnemy(enemies[i]);

    int psx = (int)px - camX;
    int psy = oy + (int)py;
    tft.fillCircle(psx + cell / 2, psy + cell / 2, cell + 4, 0x1082);
    drawKnight(psx, psy);

    int soulW = min(40, soul * 40 / 99);
    tft.fillRect(4, oy - 6, 40, 4, 0x2104);
    tft.fillRect(4, oy - 6, soulW, 4, 0x59DF);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("HK G:%d", geo);
    if (canDoubleJump) {
        tft.setCursor(52, topBar() + 2);
        tft.print("2J");
    }
    for (int m = 0; m < maxMasks; m++) {
        int mx = playW() - 8 - m * 10;
        uint16_t c = m < masks ? TFT_WHITE : 0x4208;
        tft.fillCircle(mx, topBar() + 7, 3, c);
    }
    drawControlHint();
}

void hurt() {
    if (invulnMs > millis()) return;
    masks--;
    invulnMs = millis() + 1200;
    vx = face == FACE_R ? -2.5f : 2.5f;
    vy = -3.0f;
    soul = max(0, soul - 15);
    if (masks <= 0) {
        render();
        displayError("Shade taken", true);
        masks = maxMasks;
        geo = max(0, geo - 20);
        px = 2 * cell;
        py = (MH - 3) * cell;
        vx = vy = 0;
        doubleJumped = false;
        spawnEnemies();
        bossSpawned = false;
    }
}

bool attackHit(float ex, float ey, bool boss) {
    if (!attacking) return false;
    float hx = px + (face == FACE_R ? cell : -cell);
    float hy = py;
    float hw = cell * (boss ? 1.5f : 1.0f);
    float hh = cell;
    if (attackDir < 0) {
        hx = px;
        hy = py + cell;
        hw = cell;
        hh = cell / 2;
    }
    return ex + cell > hx && ex < hx + hw && ey + cell > hy && ey < hy + hh;
}

void focusHeal() {
    if (soul < 33 || masks >= maxMasks || !onGround) return;
    soul -= 33;
    masks++;
    invulnMs = millis() + 500;
}

} // namespace

void game_hollow_knight() {
    geo = 0;
    soul = 0;
    masks = maxMasks = 3;
    face = FACE_R;
    attacking = false;
    canDoubleJump = false;
    doubleJumped = false;
    camX = 0;

    cell = min(playW() / 10, (playH() - 24) / MH);
    if (cell < 8) cell = 8;
    oy = topBar() + 18 + max(0, (playH() - 18 - MH * cell) / 2);

    loadGrid();
    spawnEnemies();

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) {
            vx = -2.4f;
            face = FACE_L;
        } else if (pressedRight()) {
            vx = 2.4f;
            face = FACE_R;
        } else {
            vx *= 0.65f;
        }

        if (pressedAction()) {
            if (onGround) {
                vy = -5.8f;
                onGround = false;
                doubleJumped = false;
                waitRelease();
            } else if (canDoubleJump && !doubleJumped) {
                vy = -5.2f;
                doubleJumped = true;
                waitRelease();
            }
        }

        if (pressedUp() && onGround && soul >= 33 && masks < maxMasks) {
            focusHeal();
            waitRelease();
        }

        if ((pressedUp() || pressedDown()) && !attacking) {
            attacking = true;
            attackMs = millis();
            attackDir = pressedDown() ? -1 : 0;
            waitRelease();
        }

        if (attacking && millis() - attackMs > 180) attacking = false;

        vy += 0.34f;
        float npx = px + vx;
        float npy = py + vy;

        int feetX = (int)(npx + cell / 2) / cell;
        int feetY = (int)(npy + cell) / cell;
        if (solid(feetX, feetY) && vy >= 0) {
            npy = feetY * cell - cell;
            vy = 0;
            onGround = true;
            doubleJumped = false;
        } else {
            onGround = false;
        }

        int headY = (int)npy / cell;
        if (solid((int)(npx + cell / 2) / cell, headY)) {
            npy = (headY + 1) * cell;
            vy = 0;
        }

        if (vx > 0 && solid((int)(npx + cell) / cell, (int)(npy + cell / 2) / cell)) npx = px;
        if (vx < 0 && solid((int)npx / cell, (int)(npy + cell / 2) / cell)) npx = px;

        px = npx;
        py = npy;

        collectTile((int)(px + cell / 2) / cell, (int)(py + cell / 2) / cell);

        if (tileAt(px, py) == T_SPIKE) hurt();

        if (px > (MW - 10) * cell && !bossSpawned) spawnBoss();

        bool bossAlive = false;
        for (int i = 0; i < MAX_EN; i++)
            if (enemies[i].active && enemies[i].boss) bossAlive = true;

        if (tileAt(px, py) == T_DOOR && !bossAlive) {
            render();
            reportBest("hollow_knight", geo + (masks * 10));
            displaySuccess("Path opened!", true);
            break;
        }

        if (py > MH * cell) hurt();

        for (int i = 0; i < MAX_EN; i++) {
            Enemy &e = enemies[i];
            if (!e.active) continue;

            e.x += e.vx;
            int etx = (int)(e.x + cell / 2) / cell;
            if (solid(etx, (int)(e.y + cell) / cell) ||
                solid(etx + (e.vx > 0 ? 1 : -1), (int)(e.y + cell / 2) / cell))
                e.vx = -e.vx;

            if (attackHit(e.x, e.y, e.boss)) {
                if (--e.hp <= 0) {
                    e.active = false;
                    geo += e.boss ? 50 : 15;
                    soul = min(99, soul + (e.boss ? 33 : 12));
                }
            } else if (fabs(e.x - px) < cell && fabs(e.y - py) < cell) {
                hurt();
            }
        }

        int targetCam = (int)px - playW() / 3;
        targetCam = constrain(targetCam, 0, max(0, MW * cell - playW()));
        camX += (targetCam - camX) / 3;

        render();
        delay(16);
    }
}
