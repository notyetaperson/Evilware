#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int LANES = 5;
constexpr int COLS = 6;

enum : uint8_t { EMPTY = 0, PEASHOOTER = 1, WALLNUT = 2 };

uint8_t grid[LANES][COLS];
struct Zombie {
    float x;
    int lane;
    int hp;
    bool alive;
};

constexpr int MAX_Z = 8;
Zombie zombies[MAX_Z];
int sun = 150;
int wave = 1;
int score = 0;
int selectedLane = 2;
int plantType = PEASHOOTER;
int cellW = 0;
int cellH = 0;
int ox = 0;
int oy = 0;
unsigned long lastSpawn = 0;
unsigned long lastSun = 0;
unsigned long lastShoot = 0;

struct Pea {
    float x;
    int lane;
    bool active;
};

constexpr int MAX_PEAS = 12;
Pea peas[MAX_PEAS];

void spawnZombie() {
    for (int i = 0; i < MAX_Z; i++) {
        if (zombies[i].alive) continue;
        zombies[i] = {(float)(ox + COLS * cellW + 10), random(LANES), 40 + wave * 5, true};
        return;
    }
}

void shootPea(int lane) {
    for (int i = 0; i < MAX_PEAS; i++) {
        if (peas[i].active) continue;
        peas[i] = {(float)(ox + cellW), lane, true};
        return;
    }
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, TFT_GREEN);
    tft.drawFastVLine(ox + cellW, oy, LANES * cellH, TFT_DARKGREEN);

    for (int l = 0; l < LANES; l++)
        for (int c = 0; c < COLS; c++) {
            int sx = ox + c * cellW;
            int sy = oy + l * cellH;
            if (grid[l][c] == PEASHOOTER) {
                tft.fillCircle(sx + cellW / 2, sy + cellH / 2, cellW / 3, TFT_GREEN);
                tft.fillCircle(sx + cellW / 2 + 4, sy + cellH / 2 - 2, 3, TFT_DARKGREEN);
            } else if (grid[l][c] == WALLNUT) {
                tft.fillCircle(sx + cellW / 2, sy + cellH / 2, cellW / 3, TFT_BROWN);
            }
        }

    for (int i = 0; i < MAX_Z; i++) {
        if (!zombies[i].alive) continue;
        int zy = oy + zombies[i].lane * cellH + cellH / 2;
        tft.fillRect((int)zombies[i].x, zy - 8, 12, 16, TFT_DARKGREY);
        tft.fillCircle((int)zombies[i].x + 6, zy - 10, 5, TFT_LIGHTGREY);
    }

    for (int i = 0; i < MAX_PEAS; i++) {
        if (!peas[i].active) continue;
        tft.fillCircle((int)peas[i].x, oy + peas[i].lane * cellH + cellH / 2, 3, TFT_YELLOW);
    }

    tft.drawRect(ox, oy + selectedLane * cellH, cellW, cellH, TFT_WHITE);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("PvZ S%d W%d", sun, wave);
    drawControlHint();
}

int plantCost() { return plantType == WALLNUT ? 50 : 100; }

} // namespace

void game_plants_vs_zombies() {
    sun = 150;
    wave = 1;
    score = 0;
    selectedLane = 2;
    plantType = PEASHOOTER;
    memset(grid, EMPTY, sizeof(grid));
    for (int i = 0; i < MAX_Z; i++) zombies[i].alive = false;
    for (int i = 0; i < MAX_PEAS; i++) peas[i].active = false;

    cellW = min((playW() - 20) / (COLS + 1), (playH() - 30) / LANES);
    if (cellW < 10) cellW = 10;
    cellH = cellW;
    ox = 8;
    oy = topBar() + 20;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedUp()) selectedLane = max(0, selectedLane - 1);
        if (pressedDown()) selectedLane = min(LANES - 1, selectedLane + 1);
        if (pressedLeft()) plantType = PEASHOOTER;
        if (pressedRight()) plantType = WALLNUT;

        if (pressedAction()) {
            if (grid[selectedLane][0] == EMPTY && sun >= plantCost()) {
                grid[selectedLane][0] = plantType;
                sun -= plantCost();
            }
            waitRelease();
        }

        if (millis() - lastSun > 3000) {
            sun += 25;
            lastSun = millis();
        }

        if (millis() - lastSpawn > max(1500UL, 3500UL - wave * 200)) {
            spawnZombie();
            lastSpawn = millis();
        }

        if (millis() - lastShoot > 800) {
            for (int l = 0; l < LANES; l++)
                for (int c = 0; c < COLS; c++)
                    if (grid[l][c] == PEASHOOTER) shootPea(l);
            lastShoot = millis();
        }

        for (int i = 0; i < MAX_PEAS; i++) {
            if (!peas[i].active) continue;
            peas[i].x += 3.0f;
            if (peas[i].x > ox + COLS * cellW + 20) peas[i].active = false;
            for (int z = 0; z < MAX_Z; z++) {
                if (!zombies[z].alive || zombies[z].lane != peas[i].lane) continue;
                if (peas[i].x > zombies[z].x && peas[i].x < zombies[z].x + 12) {
                    zombies[z].hp -= 15;
                    peas[i].active = false;
                    if (zombies[z].hp <= 0) {
                        zombies[z].alive = false;
                        score += 50;
                    }
                    break;
                }
            }
        }

        for (int i = 0; i < MAX_Z; i++) {
            if (!zombies[i].alive) continue;
            float speed = 0.6f + wave * 0.05f;
            bool blocked = false;
            for (int c = 0; c < COLS; c++) {
                int gx = ox + c * cellW;
                if (grid[zombies[i].lane][c] && zombies[i].x <= gx + cellW && zombies[i].x >= gx) {
                    blocked = true;
                    if (grid[zombies[i].lane][c] == WALLNUT && random(100) < 3) grid[zombies[i].lane][c] = EMPTY;
                }
            }
            if (!blocked) zombies[i].x -= speed;

            if (zombies[i].x < ox) {
                displayError("Brain eaten!", true);
                return;
            }
        }

        if (score >= wave * 200) {
            wave++;
            sun += 100;
            displaySuccess("Next wave!", true);
        }

        render();
        delay(16);
    }
}
