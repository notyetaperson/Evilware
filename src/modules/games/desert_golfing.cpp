#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

float ballX = 0, ballY = 0;
float vx = 0, vy = 0;
float holeX = 0;
int strokes = 0;
int holeNum = 1;
float power = 0;
float aim = -45.0f;
bool rolling = false;
int playTop = 0;
int groundY = 0;

float terrainY(float x) { return groundY + sin(x * 0.04f) * 12 + cos(x * 0.02f) * 8; }

void nextHole() {
    holeX = ballX + 80 + random(40, 90);
    holeNum++;
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), 0xFD20);

    for (int x = 0; x < playW(); x += 2) {
        float wx = ballX - playW() / 3 + x;
        int gy = (int)terrainY(wx);
        tft.drawLine(x, gy, x + 2, (int)terrainY(wx + 2), 0xC260);
    }

    int hx = playW() / 3 + (int)(holeX - ballX);
    int hy = (int)terrainY(holeX);
    if (hx > -10 && hx < playW() + 10) {
        tft.fillCircle(hx, hy, 6, 0x0320);
        tft.drawCircle(hx, hy, 7, TFT_BLACK);
    }

    int bx = playW() / 3;
    int by = (int)terrainY(ballX) - 3;
    tft.fillCircle(bx, by, 4, TFT_WHITE);

    if (!rolling) {
        float rad = aim * PI / 180.0f;
        int ex = bx + (int)(cos(rad) * power / 2);
        int ey = by + (int)(sin(rad) * power / 2);
        tft.drawLine(bx, by, ex, ey, TFT_BLACK);
    }

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_BLACK, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Golf %d S%d", holeNum, strokes);
    drawControlHint();
}

} // namespace

void game_desert_golfing() {
    strokes = 0;
    holeNum = 1;
    playTop = topBar() + 18;
    groundY = playTop + playH() / 2;
    ballX = 20;
    ballY = terrainY(ballX) - 2;
    holeX = ballX + 100;
    power = 30;
    aim = -35;
    rolling = false;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (!rolling) {
            if (pressedLeft()) aim = max(-80.0f, aim - 3);
            if (pressedRight()) aim = min(-10.0f, aim + 3);
            if (pressedUp()) power = min(100.0f, power + 2);
            if (pressedDown()) power = max(10.0f, power - 2);

            if (pressedAction()) {
                float rad = aim * PI / 180.0f;
                vx = cos(rad) * power * 0.08f;
                vy = sin(rad) * power * 0.08f;
                rolling = true;
                strokes++;
                waitRelease();
            }
        } else {
            ballX += vx;
            vy += 0.06f;
            float ty = terrainY(ballX);
            if (ballY >= ty - 2 || vy > 0) {
                ballY = ty - 2;
                vy = -vy * 0.45f;
                vx *= 0.92f;
                if (fabs(vy) < 0.15f && fabs(vx) < 0.2f) {
                    rolling = false;
                    vx = vy = 0;
                }
            } else {
                ballY += vy;
            }

            if (fabs(ballX - holeX) < 8 && fabs(ballY - terrainY(holeX)) < 6) {
                nextHole();
                rolling = false;
            }
        }

        render();
        delay(rolling ? 12 : 16);
    }
}
