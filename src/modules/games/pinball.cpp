#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

float ballX = 0, ballY = 0;
float ballDX = 2.0f, ballDY = -2.5f;
bool leftFlip = false, rightFlip = false;
int score = 0;
int lives = 3;
int playTop = 0;
int flipperY = 0;

struct Bumper {
    int x, y, r;
    uint16_t color;
};

Bumper bumpers[5] = {
    {0, 0, 10, TFT_YELLOW},
    {0, 0, 10, TFT_ORANGE},
    {0, 0, 10, TFT_MAGENTA},
    {0, 0, 8, TFT_CYAN},
    {0, 0, 8, TFT_GREEN},
};

void layoutBumpers() {
    int cx = playW() / 2;
    int mid = playTop + (flipperY - playTop) / 2;
    bumpers[0].x = cx - 40;
    bumpers[0].y = mid - 20;
    bumpers[1].x = cx + 40;
    bumpers[1].y = mid - 20;
    bumpers[2].x = cx;
    bumpers[2].y = mid - 45;
    bumpers[3].x = cx - 25;
    bumpers[3].y = mid + 10;
    bumpers[4].x = cx + 25;
    bumpers[4].y = mid + 10;
}

void resetBall() {
    ballX = playW() / 2;
    ballY = flipperY - 30;
    ballDX = random(0, 2) ? 2.0f : -2.0f;
    ballDY = -3.0f;
}

void drawFlipper(int x, bool right, bool active) {
    int w = 28;
    int h = 6;
    int y = flipperY;
    if (right) {
        int fx = active ? x - w + 8 : x;
        tft.fillTriangle(fx, y, fx + w, y, fx + w, y - h, bruceConfig.priColor);
    } else {
        int fx = active ? x - 8 : x - w;
        tft.fillTriangle(fx, y, fx + w, y, fx, y - h, bruceConfig.priColor);
    }
}

void render() {
    tft.fillRect(0, playTop, playW(), flipperY + 10 - playTop, bruceConfig.bgColor);
    for (int i = 0; i < 5; i++)
        tft.fillCircle(bumpers[i].x, bumpers[i].y, bumpers[i].r, bumpers[i].color);
    drawFlipper(24, false, leftFlip);
    drawFlipper(playW() - 24, true, rightFlip);
    tft.fillCircle((int)ballX, (int)ballY, 4, TFT_WHITE);
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Pinball %d L%d", score, lives);
    drawControlHint();
}

} // namespace

void game_pinball() {
    score = 0;
    lives = 3;
    playTop = topBar() + 18;
    flipperY = tftHeight - 18;
    layoutBumpers();
    tft.fillScreen(bruceConfig.bgColor);
    resetBall();

    while (true) {
        if (exitRequested()) break;

        leftFlip = pressedLeft() || pressedUp();
        rightFlip = pressedRight() || pressedAction();

        ballX += ballDX;
        ballY += ballDY;

        if (ballX <= 4 || ballX >= playW() - 4) ballDX = -ballDX;
        if (ballY <= playTop) ballDY = -ballDY;

        for (int i = 0; i < 5; i++) {
            float dx = ballX - bumpers[i].x;
            float dy = ballY - bumpers[i].y;
            float dist = dx * dx + dy * dy;
            int rr = bumpers[i].r + 4;
            if (dist < rr * rr) {
                ballDX = dx * 0.15f + (ballDX > 0 ? 2 : -2);
                ballDY = dy * 0.15f + (ballDY > 0 ? 2 : -2);
                score += 25;
            }
        }

        if (leftFlip && ballY >= flipperY - 12 && ballX < playW() / 2)
            ballDY = ballDY > -4.0f ? -4.0f : ballDY;
        if (rightFlip && ballY >= flipperY - 12 && ballX >= playW() / 2)
            ballDY = ballDY > -4.0f ? -4.0f : ballDY;

        if (ballY > tftHeight) {
            lives--;
            if (lives <= 0) {
                render();
                displayError("Game Over", true);
                break;
            }
            resetBall();
        }

        render();
        delay(16);
    }
}
