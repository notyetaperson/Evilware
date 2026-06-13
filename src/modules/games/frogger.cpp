#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int ROWS = 6;

struct Mover {
    int x, w, speed;
    uint16_t color;
};

Mover cars[6];
Mover logs[3];
int frogRow = 0;
int frogX = 0;
int homeMask = 0;
int score = 0;
int lives = 3;
int rowH = 0;
int oy = 0;

void resetFrog() {
    frogRow = 0;
    frogX = playW() / 2;
}

void initLevel() {
    for (int i = 0; i < 6; i++) {
        cars[i].w = 24 + (i % 2) * 10;
        cars[i].speed = (i % 2 ? 1 : -1) * (2 + i % 3);
        cars[i].x = i * 35;
        cars[i].color = TFT_RED;
    }
    for (int i = 0; i < 3; i++) {
        logs[i].w = 48;
        logs[i].speed = (i % 2 ? 1 : -1) * 2;
        logs[i].x = i * 55;
        logs[i].color = TFT_BROWN;
    }
    homeMask = 0;
}

int rowY(int row) { return oy + row * rowH; }

bool overlaps(int fx, int fy, int mx, int my, int mw, int mh) {
    return fx + 5 > mx && fx - 5 < mx + mw && fy + 5 > my && fy - 5 < my + mh;
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
    for (int r = 0; r < 3; r++) tft.fillRect(0, rowY(r), playW(), rowH - 1, TFT_DARKGREY);
    for (int r = 3; r < 5; r++) tft.fillRect(0, rowY(r), playW(), rowH - 1, TFT_BLUE);
    tft.fillRect(0, rowY(5), playW(), rowH, TFT_GREEN);

    for (int i = 0; i < 6; i++)
        tft.fillRect(cars[i].x, rowY(i % 3) + 4, cars[i].w, rowH - 8, cars[i].color);
    for (int i = 0; i < 3; i++)
        tft.fillRect(logs[i].x, rowY(3 + i % 2) + 6, logs[i].w, rowH - 10, logs[i].color);

    for (int i = 0; i < 5; i++) {
        if (!(homeMask & (1 << i)))
            tft.drawRect(i * (playW() / 5) + 6, rowY(5) + 6, 18, rowH - 12, TFT_WHITE);
    }

    tft.fillCircle(frogX, rowY(frogRow) + rowH / 2, 5, TFT_GREEN);
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Frogger %d L%d", score, lives);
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

void game_frogger() {
    score = 0;
    lives = 3;
    oy = topBar() + 18;
    rowH = (playH() - 18) / ROWS;
    if (rowH < 12) rowH = 12;
    initLevel();
    resetFrog();
    tft.fillScreen(bruceConfig.bgColor);

    while (true) {
        if (exitRequested()) break;
        if (lives <= 0) break;

        if (pressedLeft()) frogX = max(8, frogX - 12);
        if (pressedRight()) frogX = min(playW() - 8, frogX + 12);
        if (pressedUp() && frogRow < ROWS - 1) {
            frogRow++;
            score += 10;
            waitRelease();
        }
        if (pressedDown() && frogRow > 0) {
            frogRow--;
            waitRelease();
        }

        for (int i = 0; i < 6; i++) {
            cars[i].x += cars[i].speed;
            if (cars[i].x > playW()) cars[i].x = -cars[i].w;
            if (cars[i].x < -cars[i].w) cars[i].x = playW();
        }
        for (int i = 0; i < 3; i++) {
            logs[i].x += logs[i].speed;
            if (logs[i].x > playW()) logs[i].x = -logs[i].w;
            if (logs[i].x < -logs[i].w) logs[i].x = playW();
        }

        int fy = rowY(frogRow) + rowH / 2;

        if (frogRow < 3) {
            int lane = frogRow;
            for (int i = 0; i < 6; i++) {
                if (i % 3 != lane) continue;
                if (overlaps(frogX, fy, cars[i].x, rowY(lane), cars[i].w, rowH)) {
                    die();
                    break;
                }
            }
        } else if (frogRow == 3 || frogRow == 4) {
            int lane = frogRow - 3;
            bool safe = false;
            for (int i = 0; i < 3; i++) {
                if (i % 2 != lane) continue;
                if (overlaps(frogX, fy, logs[i].x, rowY(3 + lane), logs[i].w, rowH)) {
                    safe = true;
                    frogX += logs[i].speed;
                }
            }
            if (!safe) die();
        } else if (frogRow == 5) {
            int slot = frogX / (playW() / 5);
            if (slot >= 0 && slot < 5 && !(homeMask & (1 << slot))) {
                homeMask |= (1 << slot);
                score += 100;
                resetFrog();
                if (homeMask == 0x1F) {
                    render();
                    displaySuccess("You win!", true);
                    break;
                }
            } else {
                die();
            }
        }

        frogX = constrain(frogX, 8, playW() - 8);
        render();
        delay(16);
    }
}
