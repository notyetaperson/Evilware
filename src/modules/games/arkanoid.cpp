#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int BRICK_ROWS = 6;
constexpr int BRICK_COLS = 10;

uint8_t bricks[BRICK_ROWS][BRICK_COLS];
int paddleW = 34;
int paddleH = 6;
int paddleX = 0;
float ballX = 0, ballY = 0;
float ballDX = 2.0f, ballDY = -2.0f;
int score = 0;
int lives = 3;
int playTop = 0;
int brickW = 0;
int brickH = 7;
bool widePaddle = false;
unsigned long wideUntil = 0;

const uint16_t ROW_COLORS[BRICK_ROWS] = {
    TFT_RED, TFT_ORANGE, TFT_YELLOW, TFT_GREEN, TFT_CYAN, TFT_MAGENTA
};

void initBricks() {
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++)
            bricks[r][c] = (r == 0 && c % 3 == 0) ? 2 : 1;
}

void resetBall() {
    ballX = playW() / 2;
    ballY = playTop + 90;
    ballDX = random(0, 2) ? 2.0f : -2.0f;
    ballDY = -2.0f;
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), bruceConfig.bgColor);
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++) {
            if (!bricks[r][c]) continue;
            uint16_t col = bricks[r][c] == 2 ? TFT_SILVER : ROW_COLORS[r];
            tft.fillRect(c * brickW + 1, playTop + r * brickH, brickW - 2, brickH - 2, col);
        }
    int pw = widePaddle && millis() < wideUntil ? paddleW + 20 : paddleW;
    tft.fillRoundRect(paddleX, tftHeight - paddleH - 4, pw, paddleH, 2, TFT_WHITE);
    tft.fillCircle((int)ballX, (int)ballY, 3, TFT_WHITE);
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Arkanoid %d L%d", score, lives);
    drawControlHint();
}

bool bricksLeft() {
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++)
            if (bricks[r][c]) return true;
    return false;
}

} // namespace

void game_arkanoid() {
    score = 0;
    lives = 3;
    playTop = topBar() + 18;
    brickW = playW() / BRICK_COLS;
    paddleX = playW() / 2 - paddleW / 2;
    widePaddle = false;
    initBricks();
    tft.fillScreen(bruceConfig.bgColor);
    resetBall();

    while (true) {
        if (exitRequested()) break;

        int pw = widePaddle && millis() < wideUntil ? paddleW + 20 : paddleW;
        if (pressedLeft()) paddleX = max(0, paddleX - 7);
        if (pressedRight()) paddleX = min(playW() - pw, paddleX + 7);

        ballX += ballDX;
        ballY += ballDY;

        if (ballX <= 3 || ballX >= playW() - 3) ballDX = -ballDX;
        if (ballY <= playTop) ballDY = -ballDY;

        if (ballY >= tftHeight - paddleH - 8 && ballX >= paddleX && ballX <= paddleX + pw) {
            ballDY = -2.0f;
            ballDX = (ballX - (paddleX + pw / 2)) * 0.08f;
        }

        if (ballY > tftHeight) {
            lives--;
            if (lives <= 0) {
                render();
                displayError("Game Over", true);
                break;
            }
            resetBall();
        }

        int br = (int)((ballY - playTop) / brickH);
        int bc = (int)(ballX / brickW);
        if (br >= 0 && br < BRICK_ROWS && bc >= 0 && bc < BRICK_COLS && bricks[br][bc]) {
            if (bricks[br][bc] == 2) {
                bricks[br][bc] = 1;
                ballDY = -ballDY;
            } else {
                bricks[br][bc] = 0;
                score += 10;
                ballDY = -ballDY;
                if (random(6) == 0) {
                    widePaddle = true;
                    wideUntil = millis() + 8000;
                }
            }
        }

        if (!bricksLeft()) {
            render();
            displayError("You Win!", true);
            break;
        }

        render();
        delay(16);
    }
}
