#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

float anchorX = 0, anchorY = 0;
float candyX = 0, candyY = 0;
float candyVX = 0, candyVY = 0;
bool ropeIntact = true;
bool falling = false;
float swingT = 0;
int level = 1;
int score = 0;
int playTop = 0;
int omNomX = 0, omNomY = 0;
int stars = 0;

void resetLevel() {
    anchorX = playW() / 2;
    anchorY = playTop + 24;
    candyX = anchorX;
    candyY = anchorY + 50;
    candyVX = candyVY = 0;
    ropeIntact = true;
    falling = false;
    swingT = 0;
    omNomX = playW() / 2;
    omNomY = playTop + playH() - 28;
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), TFT_BLACK);

    if (ropeIntact) tft.drawLine((int)anchorX, (int)anchorY, (int)candyX, (int)candyY, TFT_BROWN);

    tft.fillCircle((int)candyX, (int)candyY, 8, TFT_RED);
    tft.fillCircle(omNomX, omNomY, 12, TFT_GREEN);
    tft.fillCircle(omNomX - 4, omNomY - 4, 3, TFT_WHITE);
    tft.fillCircle(omNomX + 4, omNomY - 4, 3, TFT_WHITE);
    tft.fillRect(omNomX - 6, omNomY + 4, 12, 4, TFT_DARKGREEN);

    drawHud("Cut Rope", score);
    tft.setCursor(2, playTop + 2);
    tft.printf("Lv%d *%d", level, stars);
}

void nextLevel() {
    level++;
    stars = 0;
    resetLevel();
}

} // namespace

void game_cut_the_rope() {
    score = 0;
    level = 1;
    playTop = topBar() + 18;
    resetLevel();

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (ropeIntact && !falling) {
            swingT += 0.04f;
            candyX = anchorX + sin(swingT) * 40;
            candyY = anchorY + 50 + cos(swingT * 0.7f) * 5;
        }

        if (pressedAction() && ropeIntact) {
            ropeIntact = false;
            falling = true;
            candyVX = cos(swingT) * 1.5f;
            waitRelease();
        }

        if (falling) {
            candyVY += 0.22f;
            candyX += candyVX;
            candyY += candyVY;

            if (candyY > omNomY - 10 && fabs(candyX - omNomX) < 18) {
                score += 100;
                stars++;
                displaySuccess("Om Nom!", true);
                nextLevel();
            }

            if (candyY > playTop + playH()) {
                displayError("Missed!", true);
                resetLevel();
            }
        }

        render();
        delay(16);
    }
}
