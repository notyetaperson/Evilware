#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int BRICK_ROWS = 5;
constexpr int BRICK_COLS = 10;

uint8_t bricks[BRICK_ROWS][BRICK_COLS];
int paddleW = 36;
int paddleH = 6;
int paddleX = 0;
float ballX = 0, ballY = 0;
float ballDX = 2.2f, ballDY = -2.2f;
int score = 0;
int playTop = 0;
int brickW = 0;
int brickH = 8;

const uint16_t ROW_COLORS[BRICK_ROWS] = {
    TFT_RED, TFT_ORANGE, TFT_YELLOW, TFT_GREEN, TFT_CYAN
};

void initBricks() {
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++) bricks[r][c] = 1;
}

void resetBall() {
    ballX = playW() / 2;
    ballY = playTop + 80;
    ballDX = random(0, 2) ? 2.2f : -2.2f;
    ballDY = -2.2f;
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), bruceConfig.bgColor);
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++)
            if (bricks[r][c])
                tft.fillRect(c * brickW + 1, playTop + r * brickH, brickW - 2, brickH - 2, ROW_COLORS[r]);
    tft.fillRoundRect(paddleX, tftHeight - paddleH - 4, paddleW, paddleH, 2, TFT_WHITE);
    tft.fillCircle((int)ballX, (int)ballY, 3, TFT_WHITE);
    drawHud("Breakout", score);
}

bool bricksLeft() {
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++)
            if (bricks[r][c]) return true;
    return false;
}

} // namespace

void game_breakout() {
    score = 0;
    playTop = topBar() + 18;
    brickW = playW() / BRICK_COLS;
    paddleX = playW() / 2 - paddleW / 2;
    initBricks();
    tft.fillScreen(bruceConfig.bgColor);
    resetBall();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) paddleX = max(0, paddleX - 7);
        if (pressedRight()) paddleX = min(playW() - paddleW, paddleX + 7);

        ballX += ballDX;
        ballY += ballDY;

        if (ballX <= 3 || ballX >= playW() - 3) ballDX = -ballDX;
        if (ballY <= playTop) ballDY = -ballDY;

        if (ballY >= tftHeight - paddleH - 8 && ballX >= paddleX && ballX <= paddleX + paddleW) {
            ballDY = -2.2f;
            ballDX += (ballX - (paddleX + paddleW / 2)) * 0.06f;
        } else if (ballY > tftHeight) {
            displayError("Game Over", true);
            break;
        }

        if (ballY >= playTop && ballY < playTop + BRICK_ROWS * brickH) {
            int c = (int)ballX / brickW;
            int r = ((int)ballY - playTop) / brickH;
            if (r >= 0 && r < BRICK_ROWS && c >= 0 && c < BRICK_COLS && bricks[r][c]) {
                bricks[r][c] = 0;
                score += (BRICK_ROWS - r) * 10;
                ballDY = -ballDY;
            }
        }

        if (!bricksLeft()) {
            render();
            displaySuccess("You win!", true);
            break;
        }

        render();
        delay(16);
    }
}
