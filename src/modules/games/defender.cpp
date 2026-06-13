#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

struct Alien {
    float x, y;
    float dx;
    bool alive;
    bool carrying;
};

struct Human {
    int x;
    bool alive;
};

constexpr int MAX_ALIENS = 10;
constexpr int MAX_HUMANS = 6;

Alien aliens[MAX_ALIENS];
Human humans[MAX_HUMANS];
float shipX = 0;
int shipY = 0;
int bulletX = -1;
float bulletY = 0;
int score = 0;
int lives = 3;
int groundY = 0;
unsigned long lastSpawn = 0;
unsigned long lastShot = 0;

void initHumans() {
    for (int i = 0; i < MAX_HUMANS; i++) {
        humans[i].x = 20 + i * ((playW() - 40) / MAX_HUMANS);
        humans[i].alive = true;
    }
}

void spawnAlien() {
    for (int i = 0; i < MAX_ALIENS; i++) {
        if (aliens[i].alive) continue;
        aliens[i] = {playW() + 10.0f, (float)(shipY + random(-30, 30)), -1.5f - random(0, 10) / 10.0f, true, false};
        return;
    }
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
    tft.drawFastHLine(0, groundY, playW(), TFT_GREEN);
    for (int i = 0; i < MAX_HUMANS; i++) {
        if (!humans[i].alive) continue;
        tft.fillRect(humans[i].x, groundY - 6, 6, 6, TFT_CYAN);
    }
    for (int i = 0; i < MAX_ALIENS; i++) {
        if (!aliens[i].alive) continue;
        tft.fillTriangle((int)aliens[i].x, (int)aliens[i].y, (int)aliens[i].x + 10, (int)aliens[i].y + 5, (int)aliens[i].x, (int)aliens[i].y + 10, TFT_RED);
    }
    tft.fillRect((int)shipX - 8, shipY - 4, 16, 8, TFT_WHITE);
    if (bulletX >= 0) tft.fillRect(bulletX, (int)bulletY, 4, 2, TFT_YELLOW);
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Defender %d L%d", score, lives);
    drawControlHint();
}

} // namespace

void game_defender() {
    score = 0;
    lives = 3;
    shipY = topBar() + 20 + (playH() - 40) / 2;
    groundY = tftHeight - 12;
    shipX = playW() / 2;
    bulletX = -1;
    for (int i = 0; i < MAX_ALIENS; i++) aliens[i].alive = false;

    tft.fillScreen(bruceConfig.bgColor);
    initHumans();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) shipX = max(8.0f, shipX - 5.0f);
        if (pressedRight()) shipX = min((float)playW() - 8, shipX + 5.0f);
        if (pressedUp()) shipY = max(topBar() + 20, shipY - 4);
        if (pressedDown()) shipY = min(groundY - 16, shipY + 4);

        if ((pressedAction() || pressedUp()) && bulletX < 0 && millis() - lastShot > 200) {
            bulletX = (int)shipX;
            bulletY = shipY;
            lastShot = millis();
        }

        if (millis() - lastSpawn > 1500) {
            bool room = false;
            for (int i = 0; i < MAX_ALIENS; i++)
                if (!aliens[i].alive) room = true;
            if (room) spawnAlien();
            lastSpawn = millis();
        }

        for (int i = 0; i < MAX_ALIENS; i++) {
            if (!aliens[i].alive) continue;
            aliens[i].x += aliens[i].dx;
            if (aliens[i].x < -15) aliens[i].alive = false;
            if (!aliens[i].carrying && aliens[i].x < playW() / 2 && random(500) == 0) {
                for (int h = 0; h < MAX_HUMANS; h++) {
                    if (humans[h].alive && abs(humans[h].x - (int)aliens[i].x) < 15) {
                        humans[h].alive = false;
                        aliens[i].carrying = true;
                        break;
                    }
                }
            }
            if (aliens[i].carrying) aliens[i].y -= 0.5f;
        }

        if (bulletX >= 0) {
            bulletX += 6;
            if (bulletX > playW()) bulletX = -1;
            else {
                for (int i = 0; i < MAX_ALIENS; i++) {
                    if (!aliens[i].alive) continue;
                    if (bulletX >= aliens[i].x && bulletX <= aliens[i].x + 10 && bulletY >= aliens[i].y && bulletY <= aliens[i].y + 10) {
                        aliens[i].alive = false;
                        bulletX = -1;
                        score += aliens[i].carrying ? 500 : 150;
                        break;
                    }
                }
            }
        }

        bool humansLeft = false;
        for (int i = 0; i < MAX_HUMANS; i++)
            if (humans[i].alive) humansLeft = true;
        if (!humansLeft) {
            render();
            displayError("Game Over", true);
            break;
        }

        render();
        delay(16);
    }
}
