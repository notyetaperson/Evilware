#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int GW = 10;
constexpr int GH = 8;

enum : uint8_t {
    EMPTY = 0,
    TOWN_HALL,
    GOLD_MINE,
    BARRACKS,
    WALL,
    STORAGE,
    ENEMY_TH,
    ENEMY_WALL,
    ENEMY_STORAGE,
};

enum Mode : uint8_t { MODE_BUILD = 0, MODE_RAID, MODE_RESULT };

uint8_t grid[GH][GW];
int gold = 200;
int elixir = 100;
int cursorX = 0;
int cursorY = 0;
int buildType = GOLD_MINE;
int cell = 0;
int ox = 0, oy = 0;
Mode mode = MODE_BUILD;
unsigned long lastIncome = 0;

struct Troop {
    float x, y;
    int hp;
    bool alive;
};

constexpr int MAX_TROOPS = 12;
Troop troops[MAX_TROOPS];
int troopsLeft = 0;
int raidGold = 0;

const uint16_t BUILD_COL[] = {
    0, TFT_YELLOW, TFT_GOLD, TFT_RED, TFT_DARKGREY, TFT_ORANGE, TFT_MAROON, TFT_DARKGREY, TFT_ORANGE
};

int buildCost(uint8_t t) {
    switch (t) {
    case GOLD_MINE:
        return 50;
    case BARRACKS:
        return 80;
    case WALL:
        return 20;
    case STORAGE:
        return 60;
    default:
        return 999;
    }
}

void initBase() {
    memset(grid, EMPTY, sizeof(grid));
    grid[GH / 2][GW / 2] = TOWN_HALL;
    grid[GH / 2 - 1][GW / 2] = GOLD_MINE;
    grid[GH / 2 + 1][GW / 2] = BARRACKS;
    gold = 200;
    elixir = 100;
}

void buildEnemyVillage() {
    memset(grid, EMPTY, sizeof(grid));
    int cx = GW - 3;
    int cy = GH / 2;
    grid[cy][cx] = ENEMY_TH;
    grid[cy - 1][cx] = ENEMY_STORAGE;
    grid[cy + 1][cx] = ENEMY_WALL;
    grid[cy][cx - 1] = ENEMY_WALL;
    grid[cy - 1][cx - 1] = ENEMY_WALL;
    grid[cy + 1][cx - 1] = ENEMY_WALL;
}

void spawnTroop() {
    for (int i = 0; i < MAX_TROOPS; i++) {
        if (troops[i].alive) continue;
        troops[i] = {4.0f, (float)(oy + (GH / 2) * cell), 30, true};
        troopsLeft++;
        return;
    }
}

bool cellSolid(int x, int y) {
    if (x < 0 || y < 0 || x >= GW || y >= GH) return true;
    uint8_t v = grid[y][x];
    return v == WALL || v == ENEMY_WALL || v == TOWN_HALL || v == ENEMY_TH || v == STORAGE || v == ENEMY_STORAGE;
}

void damageCell(int x, int y, int dmg) {
    if (x < 0 || y < 0 || x >= GW || y >= GH) return;
    uint8_t &v = grid[y][x];
    if (v == ENEMY_WALL || v == ENEMY_STORAGE) {
        v = EMPTY;
        raidGold += 30;
    } else if (v == ENEMY_TH) {
        v = EMPTY;
        raidGold += 100;
        mode = MODE_RESULT;
    }
}

void updateTroops() {
    for (int i = 0; i < MAX_TROOPS; i++) {
        if (!troops[i].alive) continue;
        troops[i].x += 1.4f;
        int tx = (int)(troops[i].x - ox) / cell;
        int ty = (int)(troops[i].y - oy) / cell;
        if (cellSolid(tx, ty)) {
            damageCell(tx, ty, 10);
            troops[i].hp -= 5;
        }
        if (troops[i].x > playW() + 10 || troops[i].hp <= 0) {
            troops[i].alive = false;
            troopsLeft--;
        }
    }
    if (mode == MODE_RAID && troopsLeft <= 0) {
        bool any = false;
        for (int i = 0; i < MAX_TROOPS; i++)
            if (troops[i].alive) any = true;
        if (!any) mode = MODE_RESULT;
    }
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, TFT_GREEN);

    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) {
            uint8_t v = grid[y][x];
            if (!v) continue;
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            tft.fillRect(sx, sy, cell, cell, BUILD_COL[v]);
            if (v == TOWN_HALL || v == ENEMY_TH) tft.drawRect(sx + 2, sy + 2, cell - 4, cell - 4, TFT_WHITE);
        }

    if (mode == MODE_BUILD)
        tft.drawRect(ox + cursorX * cell, oy + cursorY * cell, cell, cell, TFT_CYAN);

    if (mode == MODE_RAID) {
        for (int i = 0; i < MAX_TROOPS; i++)
            if (troops[i].alive)
                tft.fillCircle((int)troops[i].x, (int)troops[i].y - cell / 2, 4, TFT_RED);
    }

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    if (mode == MODE_BUILD)
        tft.printf("CoC G%d E%d", gold, elixir);
    else if (mode == MODE_RAID)
        tft.printf("Raid! %d", raidGold);
    else
        tft.printf("Loot +%d", raidGold);

#if defined(GAME_ENCODER_INPUT)
    tft.fillRect(0, tftHeight - 10, playW(), 10, bruceConfig.bgColor);
    tft.setCursor(2, tftHeight - 9);
    if (mode == MODE_BUILD)
        tft.print("Enc:move Sel+Enc:build/raid Sel:place");
    else
        tft.print("Sel:deploy troop");
#endif
}

void cycleBuild() {
    switch (buildType) {
    case GOLD_MINE:
        buildType = BARRACKS;
        break;
    case BARRACKS:
        buildType = WALL;
        break;
    case WALL:
        buildType = STORAGE;
        break;
    default:
        buildType = GOLD_MINE;
        break;
    }
}

void startRaid() {
    if (gold < 50) return;
    gold -= 50;
    mode = MODE_RAID;
    raidGold = 0;
    buildEnemyVillage();
    for (int i = 0; i < MAX_TROOPS; i++) troops[i].alive = false;
    troopsLeft = 0;
    spawnTroop();
}

} // namespace

void game_clash_of_clans() {
    mode = MODE_BUILD;
    int cursor = GW / 2 + (GH / 2) * GW;
    buildType = GOLD_MINE;
    cell = min((playW() - 4) / GW, (playH() - 30) / GH);
    if (cell < 8) cell = 8;
    ox = (playW() - GW * cell) / 2;
    oy = topBar() + 20;
    lastIncome = millis();

    initBase();
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (mode == MODE_BUILD) {
            if (millis() - lastIncome > 2000) {
                for (int y = 0; y < GH; y++)
                    for (int x = 0; x < GW; x++) {
                        if (grid[y][x] == GOLD_MINE) gold += 5;
                        if (grid[y][x] == STORAGE) elixir += 2;
                    }
                lastIncome = millis();
            }

            if (pressedLeft()) cursor = max(0, cursor - 1);
            if (pressedRight()) cursor = min(GW * GH - 1, cursor + 1);
            cursorX = cursor % GW;
            cursorY = cursor / GW;

            if (pressedUp()) cycleBuild();
            if (pressedDown()) startRaid();

            if (pressedAction()) {
                int cost = buildCost(buildType);
                if (grid[cursorY][cursorX] == EMPTY && gold >= cost) {
                    grid[cursorY][cursorX] = buildType;
                    gold -= cost;
                }
                waitRelease();
            }
        } else if (mode == MODE_RAID) {
            if (pressedAction()) spawnTroop();
            updateTroops();
        } else if (mode == MODE_RESULT) {
            gold += raidGold;
            render();
            displaySuccess("Raid complete!", true);
            initBase();
            mode = MODE_BUILD;
            continue;
        }

        if (mode == MODE_RAID) updateTroops();

        render();
        delay(16);
    }
}
