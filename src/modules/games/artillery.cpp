#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

constexpr int TW = 72;

float hills[TW];
float px = 10, py = 0;
float ex = 0, ey = 0;
float angle = 35.0f;
float power = 55.0f;
float wind = 0.0f;
int pHp = 100;
int eHp = 100;
bool playerTurn = true;
int playTop = 0;
int baseY = 0;
int sx = 0;

float hillY(float x) {
    int i = constrain((int)x, 0, TW - 1);
    return baseY - hills[i];
}

void buildHills() {
    for (int i = 0; i < TW; i++)
        hills[i] = 25 + 18 * sin(i * 0.12f) + 10 * cos(i * 0.25f);
    px = 8;
    ex = TW - 10;
    py = hillY(px);
    ey = hillY(ex);
    wind = random(-20, 21) / 10.0f;
}

void drawScene() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), TFT_DARKGREEN);
    for (int x = 0; x < TW - 1; x++) {
        int x0 = x * sx;
        int x1 = (x + 1) * sx;
        tft.fillTriangle(x0, baseY + 30, x1, baseY + 30, x0, (int)hillY(x), TFT_BROWN);
        tft.fillTriangle(x1, baseY + 30, x1, (int)hillY(x + 1), x0, (int)hillY(x), TFT_BROWN);
    }
    tft.fillRect(px * sx - 6, (int)py - 10, 12, 8, TFT_CYAN);
    tft.fillRect(ex * sx - 6, (int)ey - 10, 12, 8, TFT_RED);
}

void render() {
    drawScene();
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Artillery %d:%d", pHp, eHp);
    tft.setCursor(2, playTop + 2);
    tft.printf("Wind %.1f  A:%d P:%d", wind, (int)angle, (int)power);
    drawControlHint();
}

bool shoot(float ox, float oy, float ang, float pwr, bool fromPlayer) {
    float rad = ang * PI / 180.0f;
    float vx = cos(rad) * pwr * 0.07f;
    float vy = -sin(rad) * pwr * 0.07f;
    float x = ox, y = oy;
    for (int i = 0; i < 220; i++) {
        x += vx;
        vy += 0.12f;
        y += vy;
        vx += wind * 0.0025f;
        if (x < 0 || x >= TW) return false;
        if (y >= hillY(x)) {
            int idx = constrain((int)x, 0, TW - 1);
            for (int d = -4; d <= 4; d++) {
                int j = idx + d;
                if (j >= 0 && j < TW) hills[j] = max(0.0f, hills[j] - 10.0f);
            }
            py = hillY(px);
            ey = hillY(ex);
            float tx = fromPlayer ? ex : px;
            float ty = fromPlayer ? ey : py;
            if ((x - tx) * (x - tx) + (y - ty) * (y - ty) < 64) {
                if (fromPlayer) eHp = max(0, eHp - 40);
                else pHp = max(0, pHp - 40);
            }
            return true;
        }
        drawScene();
        tft.fillCircle((int)(x * sx), (int)y, 2, TFT_YELLOW);
        delay(6);
    }
    return false;
}

} // namespace

void game_artillery() {
    pHp = 100;
    eHp = 100;
    playerTurn = true;
    angle = 35;
    power = 55;
    playTop = topBar() + 18;
    baseY = tftHeight - 18;
    sx = max(1, playW() / TW);

    tft.fillScreen(bruceConfig.bgColor);
    buildHills();
    render();

    while (true) {
        if (exitRequested()) break;

        if (playerTurn) {
            if (pressedUp()) angle = min(80.0f, angle + 2);
            if (pressedDown()) angle = max(5.0f, angle - 2);
            if (pressedLeft()) power = max(15.0f, power - 2);
            if (pressedRight()) power = min(100.0f, power + 2);
            if (pressedAction()) {
                shoot(px, py, angle, power, true);
                waitRelease();
                playerTurn = false;
            }
        } else {
            angle = 140 + random(-15, 16);
            power = 40 + random(40);
            shoot(ex, ey, angle, power, false);
            playerTurn = true;
            wind = random(-20, 21) / 10.0f;
        }

        if (pHp <= 0) {
            render();
            displayError("Defeat!", true);
            break;
        }
        if (eHp <= 0) {
            render();
            displaySuccess("Victory!", true);
            break;
        }

        render();
        delay(16);
    }
}
