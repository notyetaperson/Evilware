#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

float playerX = 0;
float playerY = 0;
float playerVY = 0;
float scrollX = 0;
float groundAt(float wx) {
    return sin(wx * 0.018f) * 28 + cos(wx * 0.009f) * 18;
}

struct Coin {
    float x, y;
    bool active;
};

struct Rock {
    float x;
    float w;
    bool active;
};

constexpr int MAX_COINS = 12;
constexpr int MAX_ROCKS = 8;

Coin coins[MAX_COINS];
Rock rocks[MAX_ROCKS];

int score = 0;
int tricks = 0;
bool airborne = false;
bool flipping = false;
unsigned long flipMs = 0;
unsigned long lastSpawn = 0;
int playTop = 0;
int groundBase = 0;
int playerScreenX = 0;

void spawnCoin() {
    for (int i = 0; i < MAX_COINS; i++) {
        if (coins[i].active) continue;
        float wx = scrollX + playW() + random(20, 80);
        coins[i] = {wx, groundBase + groundAt(wx) - 30 - random(0, 40), true};
        return;
    }
}

void spawnRock() {
    for (int i = 0; i < MAX_ROCKS; i++) {
        if (rocks[i].active) continue;
        float wx = scrollX + playW() + random(40, 100);
        rocks[i] = {wx, (float)random(16, 28), true};
        return;
    }
}

void drawBackground() {
    for (int y = playTop; y < tftHeight - 10; y++) {
        uint8_t r = 180 - (y - playTop) / 3;
        uint8_t g = 100 - (y - playTop) / 6;
        uint8_t b = 60;
        tft.drawFastHLine(0, y, playW(), tft.color565(r, g, b));
    }
    int moonX = playW() - 30;
    tft.fillCircle(moonX, playTop + 24, 14, 0xFFDA);
}

void drawGround() {
    for (int sx = 0; sx < playW(); sx += 2) {
        float wx = scrollX + sx;
        int gy = groundBase + (int)groundAt(wx);
        tft.drawLine(sx, gy, sx + 2, groundBase + (int)groundAt(wx + 2), 0xFD20);
        tft.drawLine(sx, gy + 1, sx + 2, groundBase + (int)groundAt(wx + 2) + 1, 0xC260);
    }
}

void drawPlayer() {
    float wx = scrollX + playerScreenX;
    int gy = groundBase + (int)groundAt(wx);
    playerY = gy + (airborne ? playerVY : 0);

    int px = playerScreenX;
    int py = (int)playerY;

    if (flipping && airborne) {
        int s = (millis() - flipMs) / 60;
        tft.fillCircle(px, py - 10 - s % 8, 8, TFT_WHITE);
    } else {
        tft.fillRect(px - 10, py - 18, 20, 6, TFT_WHITE);
        tft.fillRect(px - 6, py - 12, 12, 10, TFT_NAVY);
        tft.fillRect(px - 12, py - 4, 24, 4, TFT_BROWN);
    }
}

void render() {
    drawBackground();
    drawGround();

    for (int i = 0; i < MAX_COINS; i++) {
        if (!coins[i].active) continue;
        int sx = (int)(coins[i].x - scrollX);
        if (sx < -10 || sx > playW() + 10) continue;
        int gy = groundBase + (int)groundAt(coins[i].x);
        tft.fillCircle(sx, (int)coins[i].y, 5, TFT_YELLOW);
    }

    for (int i = 0; i < MAX_ROCKS; i++) {
        if (!rocks[i].active) continue;
        int sx = (int)(rocks[i].x - scrollX);
        if (sx < -20 || sx > playW() + 10) continue;
        int gy = groundBase + (int)groundAt(rocks[i].x);
        tft.fillCircle(sx, gy - 4, (int)rocks[i].w / 2, 0x8410);
    }

    drawPlayer();

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Alto %d T%d", score, tricks);
    drawControlHint();
}

} // namespace

void game_altos_odyssey() {
    score = tricks = 0;
    scrollX = 0;
    playerVY = 0;
    airborne = flipping = false;
    playTop = topBar() + 18;
    groundBase = playTop + playH() - 70;
    playerScreenX = playW() / 4;
    playerY = groundBase + (int)groundAt(0);

    for (int i = 0; i < MAX_COINS; i++) coins[i].active = false;
    for (int i = 0; i < MAX_ROCKS; i++) rocks[i].active = false;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        float wx = scrollX + playerScreenX;
        int gy = groundBase + (int)groundAt(wx);
        bool onGround = !airborne && playerY >= gy - 2;

        if (pressedAction()) {
            if (onGround) {
                playerVY = -9.0f;
                airborne = true;
                flipping = false;
            } else if (airborne) {
                flipping = true;
                flipMs = millis();
            }
        }

        scrollX += 2.4f + score / 600.0f;
        score++;

        if (airborne) {
            playerVY += 0.42f;
            playerY += playerVY;
            if (playerY >= gy) {
                playerY = gy;
                playerVY = 0;
                airborne = false;
                if (flipping) {
                    tricks++;
                    score += 50;
                }
                flipping = false;
            }
        } else {
            playerY = gy;
        }

        for (int i = 0; i < MAX_COINS; i++) {
            if (!coins[i].active) continue;
            int sx = (int)(coins[i].x - scrollX);
            if (sx > -10 && sx < playW() + 10 && abs(sx - playerScreenX) < 14 &&
                abs(coins[i].y - (playerY - 10)) < 16) {
                coins[i].active = false;
                score += 30;
            }
            if (coins[i].x < scrollX - 20) coins[i].active = false;
        }

        for (int i = 0; i < MAX_ROCKS; i++) {
            if (!rocks[i].active) continue;
            int sx = (int)(rocks[i].x - scrollX);
            int rgy = groundBase + (int)groundAt(rocks[i].x);
            if (sx > -10 && sx < playW() + 10 && abs(sx - playerScreenX) < 12 &&
                playerY > rgy - 8 && !airborne) {
                render();
                displayError("Crash!", true);
                return;
            }
            if (rocks[i].x < scrollX - 20) rocks[i].active = false;
        }

        if (millis() - lastSpawn > max(500UL, 1100UL - score / 8)) {
            if (random(2)) spawnCoin();
            else spawnRock();
            lastSpawn = millis();
        }

        render();
        delay(14);
    }
}
