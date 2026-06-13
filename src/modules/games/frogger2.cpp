#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int ROWS = 9;
constexpr int LAYER_WATER = 0;
constexpr int LAYER_SURFACE = 1;
constexpr int LAYER_SKY = 2;

struct Mover {
    int x, w, speed;
    uint16_t color;
};

Mover hazards[8];
int frogRow = 0;
int frogX = 0;
int score = 0;
int lives = 3;
int rowH = 0;
int oy = 0;

int layerOf(int row) {
    if (row <= 2) return LAYER_WATER;
    if (row <= 5) return LAYER_SURFACE;
    return LAYER_SKY;
}

void resetFrog() {
    frogRow = 0;
    frogX = playW() / 2;
}

void initLevel() {
    for (int i = 0; i < 8; i++) {
        hazards[i].w = 20 + (i % 3) * 8;
        hazards[i].speed = (i % 2 ? 1 : -1) * (2 + i % 4);
        hazards[i].x = i * 30;
        if (i < 3) hazards[i].color = TFT_CYAN;
        else if (i < 6) hazards[i].color = TFT_RED;
        else hazards[i].color = TFT_WHITE;
    }
}

int rowY(int row) { return oy + row * rowH; }

bool overlaps(int fx, int fy, int mx, int my, int mw, int mh) {
    return fx + 5 > mx && fx - 5 < mx + mw && fy + 5 > my && fy - 5 < my + mh;
}

void render() {
    for (int r = 0; r < ROWS; r++) {
        uint16_t bg = TFT_NAVY;
        if (layerOf(r) == LAYER_SURFACE) bg = TFT_BLUE;
        if (layerOf(r) == LAYER_SKY) bg = TFT_SKYBLUE;
        if (r == ROWS - 1) bg = TFT_GREEN;
        tft.fillRect(0, rowY(r), playW(), rowH - 1, bg);
    }

    for (int i = 0; i < 8; i++) {
        int lane = i % 3;
        int row = lane;
        if (i >= 3 && i < 6) row = 3 + lane;
        else if (i >= 6) row = 6 + lane;
        int y = rowY(row);
        if (hazards[i].color == TFT_CYAN)
            tft.fillEllipse(hazards[i].x + hazards[i].w / 2, y + rowH / 2, hazards[i].w / 2, rowH / 3, hazards[i].color);
        else if (hazards[i].color == TFT_WHITE)
            tft.fillTriangle(hazards[i].x, y + rowH, hazards[i].x + hazards[i].w / 2, y + 4, hazards[i].x + hazards[i].w, y + rowH,
                             TFT_WHITE);
        else
            tft.fillRect(hazards[i].x, y + 4, hazards[i].w, rowH - 8, hazards[i].color);
    }

    if (frogRow == ROWS - 1)
        tft.drawRect(playW() / 2 - 12, rowY(ROWS - 1) + 4, 24, rowH - 8, TFT_YELLOW);

    tft.fillCircle(frogX, rowY(frogRow) + rowH / 2, 5, TFT_GREEN);
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Frogger II %d L%d", score, lives);
    drawControlHint();
}

void die() {
    lives--;
    resetFrog();
    if (lives <= 0) {
        render();
        displayError("Game Over", true);
    }
}

} // namespace

void game_frogger2() {
    score = 0;
    lives = 3;
    oy = topBar() + 18;
    rowH = (playH() - 18) / ROWS;
    if (rowH < 10) rowH = 10;
    initLevel();
    resetFrog();
    tft.fillScreen(bruceConfig.bgColor);

    while (true) {
        if (exitRequested()) break;
        if (lives <= 0) break;

        if (pressedLeft()) frogX = max(8, frogX - 10);
        if (pressedRight()) frogX = min(playW() - 8, frogX + 10);
        if (pressedUp() && frogRow < ROWS - 1) {
            frogRow++;
            score += 15;
            waitRelease();
        }
        if (pressedDown() && frogRow > 0) {
            frogRow--;
            waitRelease();
        }

        for (int i = 0; i < 8; i++) {
            hazards[i].x += hazards[i].speed;
            if (hazards[i].x > playW()) hazards[i].x = -hazards[i].w;
            if (hazards[i].x < -hazards[i].w) hazards[i].x = playW();
        }

        int fy = rowY(frogRow) + rowH / 2;
        for (int i = 0; i < 8; i++) {
            int lane = i % 3;
            int row = lane;
            if (i >= 3 && i < 6) row = 3 + lane;
            else if (i >= 6) row = 6 + lane;
            if (row != frogRow) continue;
            if (overlaps(frogX, fy, hazards[i].x, rowY(row), hazards[i].w, rowH)) {
                die();
                break;
            }
        }

        if (frogRow == ROWS - 1 && abs(frogX - playW() / 2) < 16) {
            score += 200;
            render();
            displaySuccess("You win!", true);
            break;
        }

        frogX = constrain(frogX, 8, playW() - 8);
        render();
        delay(16);
    }
}
