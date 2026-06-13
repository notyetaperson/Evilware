#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int LANES = 7;
constexpr int COLS = 5;

enum RowType : uint8_t { ROW_GRASS = 0, ROW_ROAD, ROW_RIVER };

RowType rowTypes[LANES];
int rowY[LANES];
struct Mover {
    float x;
    int w;
    int speed;
    int row;
    bool active;
};

constexpr int MAX_MV = 10;
Mover movers[MAX_MV];
int playerCol = 2;
int playerRow = 0;
int score = 0;
int playTop = 0;
int laneH = 0;
unsigned long lastTick = 0;

void initRows() {
    for (int r = 0; r < LANES; r++) {
        rowY[r] = playTop + r * laneH;
        if (r == 0) rowTypes[r] = ROW_GRASS;
        else rowTypes[r] = (r % 3 == 1) ? ROW_ROAD : (r % 3 == 2) ? ROW_RIVER : ROW_GRASS;
    }
}

void spawnMover(int row) {
    if (rowTypes[row] == ROW_GRASS) return;
    for (int i = 0; i < MAX_MV; i++) {
        if (movers[i].active) continue;
        movers[i].row = row;
        movers[i].w = rowTypes[row] == ROW_RIVER ? 40 : 22 + random(0, 16);
        movers[i].speed = rowTypes[row] == ROW_RIVER ? (row & 1 ? 2 : -2) : (row & 1 ? 3 : -3);
        movers[i].x = movers[i].speed > 0 ? (float)-movers[i].w : (float)playW();
        movers[i].active = true;
        return;
    }
}

void spawnMovers() {
    for (int r = 1; r < LANES; r++) spawnMover(r);
}

void drawVoxelBlock(int x, int y, int s, uint16_t c) {
    tft.fillRect(x, y, s, s, c);
    tft.drawLine(x, y, x + s, y, TFT_WHITE);
    tft.drawLine(x, y, x, y + s, TFT_WHITE);
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), 0x0640);

    for (int r = 0; r < LANES; r++) {
        uint16_t bg = rowTypes[r] == ROW_ROAD ? 0x4208 : rowTypes[r] == ROW_RIVER ? TFT_BLUE : 0x0660;
        tft.fillRect(0, rowY[r], playW(), laneH, bg);
    }

    for (int i = 0; i < MAX_MV; i++) {
        if (!movers[i].active) continue;
        int ry = rowY[movers[i].row];
        uint16_t c = rowTypes[movers[i].row] == ROW_RIVER ? TFT_BROWN : TFT_RED;
        drawVoxelBlock((int)movers[i].x, ry + 4, movers[i].w, c);
    }

    int px = playerCol * (playW() / COLS) + (playW() / COLS) / 2;
    int py = rowY[playerRow] + laneH / 2;
    drawVoxelBlock(px - 6, py - 8, 12, TFT_YELLOW);
    tft.fillCircle(px, py - 10, 4, TFT_WHITE);

    drawHud("Crossy", score);
}

bool safeOnRow(int row) {
    if (rowTypes[row] == ROW_GRASS) return true;
    int px = playerCol * (playW() / COLS) + (playW() / COLS) / 2;
    bool onObj = false;
    for (int i = 0; i < MAX_MV; i++) {
        if (!movers[i].active || movers[i].row != row) continue;
        if (px > movers[i].x && px < movers[i].x + movers[i].w) onObj = true;
    }
    if (rowTypes[row] == ROW_ROAD) return !onObj;
    return onObj;
}

} // namespace

void game_crossy_road() {
    score = 0;
    playerCol = 2;
    playerRow = 0;
    playTop = topBar() + 18;
    laneH = (playH() - 20) / LANES;
    if (laneH < 14) laneH = 14;

    for (int i = 0; i < MAX_MV; i++) movers[i].active = false;
    initRows();
    spawnMovers();

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) playerCol = max(0, playerCol - 1);
        if (pressedRight()) playerCol = min(COLS - 1, playerCol + 1);
        if (pressedAction()) {
            if (playerRow < LANES - 1) {
                playerRow++;
                score++;
            }
            waitRelease();
        }

        if (millis() - lastTick > 40) {
            for (int i = 0; i < MAX_MV; i++) {
                if (!movers[i].active) continue;
                movers[i].x += movers[i].speed;
                if (movers[i].speed > 0 && movers[i].x > playW() + 10) movers[i].active = false;
                if (movers[i].speed < 0 && movers[i].x + movers[i].w < -10) movers[i].active = false;
            }
            if (random(100) < 30) spawnMover(1 + random(LANES - 1));
            lastTick = millis();
        }

        if (!safeOnRow(playerRow)) {
            displayError(rowTypes[playerRow] == ROW_RIVER ? "Splash!" : "Squish!", true);
            playerRow = 0;
            playerCol = 2;
            score = max(0, score - 5);
        }

        render();
        delay(14);
    }
}
