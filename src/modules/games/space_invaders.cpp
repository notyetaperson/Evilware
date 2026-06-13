#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int COLS = 8;
constexpr int ROWS = 4;

struct Alien {
    int x, y;
    bool alive;
};

Alien aliens[ROWS * COLS];
int playerX = 0;
int playerW = 18;
int bulletX = -1;
int bulletY = 0;
int alienDir = 1;
int score = 0;
int cellW = 0;
int oy = 0;
unsigned long lastStep = 0;
unsigned long lastShot = 0;

void initAliens() {
    int i = 0;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            aliens[i].x = c;
            aliens[i].y = r;
            aliens[i].alive = true;
            i++;
        }
}

int aliveCount() {
    int n = 0;
    for (int i = 0; i < ROWS * COLS; i++)
        if (aliens[i].alive) n++;
    return n;
}

bool aliensAtEdge() {
    for (int i = 0; i < ROWS * COLS; i++) {
        if (!aliens[i].alive) continue;
        int px = aliens[i].x * cellW + cellW / 4;
        if ((alienDir < 0 && px <= 2) || (alienDir > 0 && px + cellW / 2 >= playW() - 2)) return true;
    }
    return false;
}

void drawAliens() {
    for (int i = 0; i < ROWS * COLS; i++) {
        if (!aliens[i].alive) continue;
        int x = aliens[i].x * cellW + cellW / 4;
        int y = oy + aliens[i].y * (cellW / 2 + 2);
        tft.fillRect(x, y, cellW / 2, cellW / 3, TFT_GREEN);
        tft.fillRect(x + 2, y - 2, cellW / 2 - 4, 3, TFT_DARKGREEN);
    }
}

void drawPlayer() {
    int y = oy + ROWS * (cellW / 2 + 2) + 12;
    tft.fillTriangle(
        playerX + playerW / 2, y, playerX, y + playerW / 2, playerX + playerW, y + playerW / 2, TFT_CYAN
    );
}

void drawBullet() {
    if (bulletX >= 0) tft.fillRect(bulletX, bulletY, 2, 8, TFT_WHITE);
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
    drawAliens();
    drawPlayer();
    drawBullet();
    drawHud("Invaders", score);
}

} // namespace

void game_space_invaders() {
    score = 0;
    bulletX = -1;
    alienDir = 1;
    cellW = playW() / COLS;
    oy = topBar() + 20;
    playerX = playW() / 2 - playerW / 2;
    initAliens();

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) playerX = max(0, playerX - 6);
        if (pressedRight()) playerX = min(playW() - playerW, playerX + 6);
        if ((pressedAction() || pressedUp()) && bulletX < 0 && millis() - lastShot > 250) {
            bulletX = playerX + playerW / 2;
            bulletY = oy + ROWS * (cellW / 2 + 2) + 8;
            lastShot = millis();
        }

        if (millis() - lastStep > max(120UL, 400UL - (ROWS * COLS - aliveCount()) * 8UL)) {
            if (aliensAtEdge()) {
                alienDir = -alienDir;
                for (int i = 0; i < ROWS * COLS; i++)
                    if (aliens[i].alive) aliens[i].y++;
            } else {
                for (int i = 0; i < ROWS * COLS; i++)
                    if (aliens[i].alive) aliens[i].x += alienDir;
            }
            lastStep = millis();

            for (int i = 0; i < ROWS * COLS; i++) {
                if (!aliens[i].alive) continue;
                int ay = oy + aliens[i].y * (cellW / 2 + 2) + cellW / 3;
                if (ay > oy + ROWS * (cellW / 2 + 2) + 8) {
                    displayError("Game Over", true);
                    return;
                }
            }
        }

        if (bulletX >= 0) {
            bulletY -= 4;
            if (bulletY < oy) bulletX = -1;
            else {
                for (int i = 0; i < ROWS * COLS; i++) {
                    if (!aliens[i].alive) continue;
                    int ax = aliens[i].x * cellW + cellW / 4;
                    int ay = oy + aliens[i].y * (cellW / 2 + 2);
                    if (bulletX >= ax && bulletX <= ax + cellW / 2 && bulletY >= ay && bulletY <= ay + cellW / 3) {
                        aliens[i].alive = false;
                        bulletX = -1;
                        score += 100;
                        break;
                    }
                }
            }
        }

        if (aliveCount() == 0) {
            render();
            displaySuccess("You win!", true);
            break;
        }

        render();
        delay(16);
    }
}
