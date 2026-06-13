#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

float ballX = 0, ballY = 0;
float ballDX = 2.0f, ballDY = 1.8f;
int paddleLen = 36;
int paddleThick = 5;
int topPad = 0, botPad = 0, leftPad = 0, rightPad = 0;
int scorePlayer = 0;
int scoreAi = 0;
int playTop = 0;
int arenaL = 0, arenaR = 0, arenaT = 0, arenaB = 0;

void resetBall() {
    ballX = (arenaL + arenaR) / 2;
    ballY = (arenaT + arenaB) / 2;
    ballDX = random(0, 2) ? 2.0f : -2.0f;
    ballDY = random(0, 2) ? 1.8f : -1.8f;
}

void render() {
    tft.fillRect(arenaL, arenaT, arenaR - arenaL, arenaB - arenaT, bruceConfig.bgColor);
    tft.drawRect(arenaL - 1, arenaT - 1, arenaR - arenaL + 2, arenaB - arenaT + 2, TFT_DARKGREY);

    tft.fillRect(arenaL + leftPad, arenaT - 2, paddleThick, paddleLen, TFT_ORANGE);
    tft.fillRect(arenaR - rightPad - paddleThick, arenaT - 2, paddleThick, paddleLen, TFT_ORANGE);
    tft.fillRect(arenaL + topPad, arenaT - 2, paddleLen, paddleThick, TFT_ORANGE);
    tft.fillRect(arenaL + botPad, arenaB - paddleThick + 2, paddleLen, paddleThick, TFT_CYAN);

    tft.fillCircle((int)ballX, (int)ballY, 4, TFT_WHITE);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Super Pong %d:%d", scorePlayer, scoreAi);
    drawControlHint();
}

} // namespace

void game_super_pong() {
    scorePlayer = 0;
    scoreAi = 0;
    playTop = topBar() + 18;
    arenaL = 12;
    arenaR = playW() - 12;
    arenaT = playTop + 8;
    arenaB = tftHeight - 16;
    topPad = botPad = leftPad = rightPad = (arenaR - arenaL - paddleLen) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    resetBall();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) botPad = max(arenaL, botPad - 7);
        if (pressedRight()) botPad = min(arenaR - paddleLen, botPad + 7);

        if (topPad + paddleLen / 2 < (int)ballX - 2) topPad = min(arenaR - paddleLen, topPad + 4);
        else if (topPad + paddleLen / 2 > (int)ballX + 2) topPad = max(arenaL, topPad - 4);

        if (leftPad + paddleLen / 2 < (int)ballY - 2) leftPad = min(arenaB - arenaT - paddleLen, leftPad + 4);
        else if (leftPad + paddleLen / 2 > (int)ballY + 2) leftPad = max(0, leftPad - 4);

        if (rightPad + paddleLen / 2 < (int)ballY - 2) rightPad = min(arenaB - arenaT - paddleLen, rightPad + 4);
        else if (rightPad + paddleLen / 2 > (int)ballY + 2) rightPad = max(0, rightPad - 4);

        ballX += ballDX;
        ballY += ballDY;

        if (ballY <= arenaT + 4) {
            if (ballX >= arenaL + topPad && ballX <= arenaL + topPad + paddleLen) ballDY = -ballDY;
            else {
                scorePlayer++;
                resetBall();
            }
        }
        if (ballY >= arenaB - 4) {
            if (ballX >= arenaL + botPad && ballX <= arenaL + botPad + paddleLen) ballDY = -ballDY;
            else {
                scoreAi++;
                resetBall();
            }
        }
        if (ballX <= arenaL + 4) {
            if (ballY >= arenaT + leftPad && ballY <= arenaT + leftPad + paddleLen) ballDX = -ballDX;
            else {
                scorePlayer++;
                resetBall();
            }
        }
        if (ballX >= arenaR - 4) {
            if (ballY >= arenaT + rightPad && ballY <= arenaT + rightPad + paddleLen) ballDX = -ballDX;
            else {
                scorePlayer++;
                resetBall();
            }
        }

        if (scorePlayer >= 7) {
            render();
            displaySuccess("You win!", true);
            break;
        }
        if (scoreAi >= 7) {
            render();
            displayError("You lose", true);
            break;
        }

        render();
        delay(16);
    }
}
