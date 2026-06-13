#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MAX = 20;
constexpr int GW = 20;

struct Lemming {
    float x;
    int y;
    int job;
    bool alive;
};

enum { WALKER = 0, DIGGER = 1, BLOCKER = 2, BUILDER = 3 };

Lemming lemmings[MAX];
uint8_t terrain[4];
int spawnCount = 0;
int saved = 0;
int cursorX = 0;
int groundY = 0;
int playTop = 0;
int exitX = 0;
int score = 0;
unsigned long lastSpawn = 0;
unsigned long lastStep = 0;

void initTerrain() {
    for (int i = 0; i < 4; i++) terrain[i] = 0;
}

void spawnLemming() {
    for (int i = 0; i < MAX; i++) {
        if (lemmings[i].alive) continue;
        lemmings[i] = {12.0f, groundY - 8, WALKER, true};
        spawnCount++;
        return;
    }
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), TFT_BLUE);
    tft.fillRect(0, groundY, playW(), tftHeight - groundY, TFT_BROWN);

    for (int i = 0; i < 4; i++) {
        int tx = 40 + i * 50;
        if (terrain[i] > 0)
            tft.fillRect(tx, groundY - terrain[i] * 4, 30, terrain[i] * 4, TFT_BROWN);
    }

    tft.fillRect(exitX, groundY - 16, 14, 16, TFT_GREEN);

    for (int i = 0; i < MAX; i++) {
        if (!lemmings[i].alive) continue;
        uint16_t c = TFT_GREEN;
        if (lemmings[i].job == DIGGER) c = TFT_ORANGE;
        else if (lemmings[i].job == BLOCKER) c = TFT_RED;
        else if (lemmings[i].job == BUILDER) c = TFT_CYAN;
        tft.fillCircle((int)lemmings[i].x, lemmings[i].y, 4, c);
    }

    tft.drawFastVLine(cursorX, playTop + 10, groundY - playTop - 10, TFT_WHITE);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Lemmings %d/%d", saved, spawnCount);
    drawControlHint();
}

int terrainAt(int x) {
    for (int i = 0; i < 4; i++) {
        int tx = 40 + i * 50;
        if (x >= tx && x <= tx + 30) return terrain[i];
    }
    return 0;
}

void setTerrainAt(int x, int delta) {
    for (int i = 0; i < 4; i++) {
        int tx = 40 + i * 50;
        if (x >= tx && x <= tx + 30) {
            terrain[i] = max(0, min(12, (int)terrain[i] + delta));
            return;
        }
    }
}

} // namespace

void game_lemmings() {
    saved = 0;
    spawnCount = 0;
    playTop = topBar() + 18;
    groundY = playTop + playH() / 2 + 20;
    exitX = playW() - 24;
    cursorX = playW() / 2;
    initTerrain();

    for (int i = 0; i < MAX; i++) lemmings[i].alive = false;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) cursorX = max(8, cursorX - 6);
        if (pressedRight()) cursorX = min(playW() - 8, cursorX + 6);

        if (pressedUp()) {
            for (int i = 0; i < MAX; i++)
                if (lemmings[i].alive && abs((int)lemmings[i].x - cursorX) < 10 && lemmings[i].job == WALKER)
                    lemmings[i].job = BLOCKER;
            waitRelease();
        }
        if (pressedDown()) {
            for (int i = 0; i < MAX; i++)
                if (lemmings[i].alive && abs((int)lemmings[i].x - cursorX) < 10 && lemmings[i].job == WALKER)
                    lemmings[i].job = DIGGER;
            waitRelease();
        }
        if (pressedAction()) {
            for (int i = 0; i < MAX; i++)
                if (lemmings[i].alive && abs((int)lemmings[i].x - cursorX) < 10 && lemmings[i].job == WALKER)
                    lemmings[i].job = BUILDER;
            waitRelease();
        }

        if (millis() - lastSpawn > 1200 && spawnCount < 15) {
            spawnLemming();
            lastSpawn = millis();
        }

        if (millis() - lastStep > 80) {
            for (int i = 0; i < MAX; i++) {
                if (!lemmings[i].alive) continue;
                Lemming &l = lemmings[i];

                if (l.x >= exitX && l.x <= exitX + 14) {
                    l.alive = false;
                    saved++;
                    score += 50;
                    continue;
                }

                if (l.y > groundY + 20) {
                    l.alive = false;
                    continue;
                }

                if (l.job == BLOCKER) continue;

                if (l.job == DIGGER) {
                    setTerrainAt((int)l.x, -1);
                    l.y += 2;
                } else if (l.job == BUILDER) {
                    setTerrainAt((int)l.x, 1);
                    l.x += 1.5f;
                } else {
                    l.x += 1.2f;
                }

                int elev = terrainAt((int)l.x);
                int targetY = groundY - 8 - elev * 4;
                if (l.y < targetY) l.y += 2;
                else if (l.y > targetY) l.y = targetY;

                if (l.x > playW() + 10) l.alive = false;
            }
            lastStep = millis();
        }

        if (spawnCount >= 15 && saved >= 10) {
            render();
            displaySuccess("Saved!", true);
            break;
        }

        render();
        delay(16);
    }
}
