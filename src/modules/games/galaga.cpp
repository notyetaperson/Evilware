#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

struct Enemy {
    float x, y;
    float dx, dy;
    bool alive;
    bool diving;
};

constexpr int ENEMY_ROWS = 4;
constexpr int ENEMY_COLS = 6;
Enemy enemies[ENEMY_ROWS * ENEMY_COLS];
int playerX = 0;
int playerW = 16;
int bulletX = -1;
int bulletY = 0;
int formationDir = 1;
int score = 0;
int cellW = 0;
int oy = 0;
unsigned long lastMove = 0;
unsigned long lastShot = 0;
unsigned long lastDive = 0;

void initEnemies() {
    int i = 0;
    for (int r = 0; r < ENEMY_ROWS; r++)
        for (int c = 0; c < ENEMY_COLS; c++) {
            enemies[i].x = c * cellW + cellW / 2;
            enemies[i].y = oy + r * 14;
            enemies[i].dx = 0;
            enemies[i].dy = 0;
            enemies[i].alive = true;
            enemies[i].diving = false;
            i++;
        }
}

int aliveCount() {
    int n = 0;
    for (int i = 0; i < ENEMY_ROWS * ENEMY_COLS; i++)
        if (enemies[i].alive) n++;
    return n;
}

bool formationAtEdge() {
    for (int i = 0; i < ENEMY_ROWS * ENEMY_COLS; i++) {
        if (!enemies[i].alive || enemies[i].diving) continue;
        if ((formationDir < 0 && enemies[i].x <= cellW / 2) ||
            (formationDir > 0 && enemies[i].x >= playW() - cellW / 2))
            return true;
    }
    return false;
}

void startDive() {
    for (int i = 0; i < ENEMY_ROWS * ENEMY_COLS; i++) {
        if (!enemies[i].alive || enemies[i].diving) continue;
        enemies[i].diving = true;
        enemies[i].dy = 2.0f;
        return;
    }
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
    for (int i = 0; i < ENEMY_ROWS * ENEMY_COLS; i++) {
        if (!enemies[i].alive) continue;
        uint16_t color = enemies[i].diving ? TFT_MAGENTA : TFT_YELLOW;
        tft.fillRect((int)enemies[i].x - 6, (int)enemies[i].y, 12, 10, color);
        tft.fillRect((int)enemies[i].x - 4, (int)enemies[i].y - 4, 8, 4, color);
    }
    int py = oy + ENEMY_ROWS * 14 + 20;
    tft.fillRect(playerX, py, playerW, 8, TFT_CYAN);
    if (bulletX >= 0) tft.fillRect(bulletX, bulletY, 2, 8, TFT_WHITE);
    drawHud("Galaga", score);
}

} // namespace

void game_galaga() {
    score = 0;
    bulletX = -1;
    formationDir = 1;
    cellW = playW() / ENEMY_COLS;
    oy = topBar() + 20;
    playerX = playW() / 2 - playerW / 2;
    initEnemies();
    tft.fillScreen(bruceConfig.bgColor);

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) playerX = max(0, playerX - 6);
        if (pressedRight()) playerX = min(playW() - playerW, playerX + 6);
        if ((pressedAction() || pressedUp()) && bulletX < 0 && millis() - lastShot > 220) {
            bulletX = playerX + playerW / 2;
            bulletY = oy + ENEMY_ROWS * 14 + 12;
            lastShot = millis();
        }

        if (millis() - lastMove > max(100UL, 350UL - (ENEMY_ROWS * ENEMY_COLS - aliveCount()) * 6UL)) {
            if (formationAtEdge()) {
                formationDir = -formationDir;
                for (int i = 0; i < ENEMY_ROWS * ENEMY_COLS; i++)
                    if (enemies[i].alive && !enemies[i].diving) enemies[i].y += 6;
            } else {
                for (int i = 0; i < ENEMY_ROWS * ENEMY_COLS; i++)
                    if (enemies[i].alive && !enemies[i].diving) enemies[i].x += formationDir * 3;
            }
            lastMove = millis();
        }

        if (millis() - lastDive > 1800 && aliveCount() > 0) {
            startDive();
            lastDive = millis();
        }

        int playerTop = oy + ENEMY_ROWS * 14 + 20;
        for (int i = 0; i < ENEMY_ROWS * ENEMY_COLS; i++) {
            if (!enemies[i].alive) continue;
            if (enemies[i].diving) {
                enemies[i].y += enemies[i].dy;
                if (enemies[i].y > playerTop - 8) {
                    displayError("Game Over", true);
                    return;
                }
            }
        }

        if (bulletX >= 0) {
            bulletY -= 4;
            if (bulletY < oy) bulletX = -1;
            else {
                for (int i = 0; i < ENEMY_ROWS * ENEMY_COLS; i++) {
                    if (!enemies[i].alive) continue;
                    if (bulletX >= enemies[i].x - 6 && bulletX <= enemies[i].x + 6 && bulletY >= enemies[i].y &&
                        bulletY <= enemies[i].y + 10) {
                        enemies[i].alive = false;
                        bulletX = -1;
                        score += enemies[i].diving ? 200 : 100;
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
