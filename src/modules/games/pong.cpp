#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

float ballX = 0, ballY = 0;
float ballDX = 2.5f, ballDY = 2.0f;
int paddleW = 40;
int paddleH = 6;
int playerY = 0;
int aiY = 0;
int playerX = 0;
int aiX = 0;
int scorePlayer = 0;
int scoreAi = 0;
int playTop = 0;

void resetBall(int towardPlayer) {
    ballX = playW() / 2;
    ballY = playTop + (playerY - playTop) / 2;
    ballDX = towardPlayer ? -2.5f : 2.5f;
    ballDY = random(0, 2) ? 2.0f : -2.0f;
}

void drawPaddle(int x, int y, uint16_t color) { tft.fillRoundRect(x, y, paddleW, paddleH, 3, color); }

void render() {
    tft.fillRect(0, playTop, playW(), playerY + paddleH + 4 - playTop, bruceConfig.bgColor);
    tft.drawFastHLine(0, playTop + (playerY - playTop) / 2, playW(), TFT_DARKGREY);
    drawPaddle(playerX, playerY, TFT_CYAN);
    drawPaddle(aiX, aiY, TFT_ORANGE);
    tft.fillCircle((int)ballX, (int)ballY, 4, TFT_WHITE);
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Pong  %d : %d", scorePlayer, scoreAi);
    drawControlHint();
}

} // namespace

void game_pong() {
    scorePlayer = 0;
    scoreAi = 0;
    playTop = topBar() + 16;
    playerY = tftHeight - paddleH - 4;
    aiY = playTop + 4;
    playerX = playW() / 2 - paddleW / 2;
    aiX = playW() / 2 - paddleW / 2;

    tft.fillScreen(bruceConfig.bgColor);
    resetBall(random(0, 2));

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) playerX = max(0, playerX - 8);
        if (pressedRight()) playerX = min(playW() - paddleW, playerX + 8);

        // Simple AI tracks the ball
        if (aiX + paddleW / 2 < (int)ballX - 2) aiX = min(playW() - paddleW, aiX + 5);
        else if (aiX + paddleW / 2 > (int)ballX + 2) aiX = max(0, aiX - 5);

        ballX += ballDX;
        ballY += ballDY;

        if (ballX <= 4 || ballX >= playW() - 4) ballDX = -ballDX;
        if (ballY <= playTop + 4) {
            if (ballX >= aiX && ballX <= aiX + paddleW) {
                ballDY = ballDY < 0 ? -ballDY : ballDY;
                ballDX += (ballX - (aiX + paddleW / 2)) * 0.08f;
            } else if (ballY <= playTop) {
                scorePlayer++;
                resetBall(1);
            }
        }
        if (ballY >= playerY - 4) {
            if (ballX >= playerX && ballX <= playerX + paddleW) {
                ballDY = ballDY > 0 ? -ballDY : ballDY;
                ballDX += (ballX - (playerX + paddleW / 2)) * 0.08f;
            } else if (ballY >= playerY + paddleH) {
                scoreAi++;
                resetBall(-1);
            }
        }

        if (scorePlayer >= 5) {
            render();
            displaySuccess("You win!", true);
            break;
        }
        if (scoreAi >= 5) {
            render();
            displayError("You lose", true);
            break;
        }

        render();
        delay(16);
    }
}
