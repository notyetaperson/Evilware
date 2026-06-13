#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

struct Hazard {
    int x, w, speed;
    bool hole;
};

constexpr int MAX_H = 6;
Hazard hazards[MAX_H];
int playerX = 0;
int laneY = 0;
int scroll = 0;
int score = 0;
int lives = 3;
int playTop = 0;
unsigned long lastSpawn = 0;
unsigned long lastScroll = 0;

void spawnHazard() {
    for (int i = 0; i < MAX_H; i++) {
        if (hazards[i].x != -100) continue;
        hazards[i].hole = random(2) == 0;
        hazards[i].w = hazards[i].hole ? 28 : 20;
        hazards[i].speed = 2 + scroll / 200;
        hazards[i].x = playW() + 10;
        return;
    }
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), TFT_GREEN);
    tft.drawFastHLine(0, laneY + 14, playW(), TFT_BROWN);

    for (int i = 0; i < MAX_H; i++) {
        if (hazards[i].hole)
            tft.fillRect(hazards[i].x, laneY + 10, hazards[i].w, 8, TFT_BLACK);
        else {
            tft.fillRect(hazards[i].x, laneY + 2, hazards[i].w, 10, TFT_BROWN);
            tft.fillCircle(hazards[i].x + hazards[i].w / 2, laneY + 7, 4, TFT_DARKGREY);
        }
    }

    tft.fillRect(playerX, laneY - 8, 10, 14, TFT_YELLOW);
    tft.fillCircle(playerX + 5, laneY - 10, 4, TFT_ORANGE);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Pitfall %d L%d", score, lives);
    drawControlHint();
}

void die() {
    lives--;
    if (lives <= 0) {
        render();
        displayError("Game Over", true);
    }
}

} // namespace

void game_pitfall() {
    score = 0;
    lives = 3;
    scroll = 0;
    playTop = topBar() + 18;
    laneY = playTop + playH() / 2;
    playerX = playW() / 4;

    for (int i = 0; i < MAX_H; i++) hazards[i].x = -100;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;
        if (lives <= 0) break;

        if (pressedLeft()) playerX = max(4, playerX - 6);
        if (pressedRight()) playerX = min(playW() - 14, playerX + 6);

        if (millis() - lastSpawn > max(600UL, 1400UL - scroll)) {
            spawnHazard();
            lastSpawn = millis();
        }

        if (millis() - lastScroll > 80) {
            scroll++;
            score++;
            lastScroll = millis();
        }

        for (int i = 0; i < MAX_H; i++) {
            hazards[i].x -= hazards[i].speed;
            if (hazards[i].x < -60) hazards[i].x = -100;

            if (hazards[i].x > -40 && hazards[i].x < playW()) {
                if (hazards[i].hole) {
                    if (playerX + 8 > hazards[i].x && playerX < hazards[i].x + hazards[i].w)
                        die();
                } else if (playerX + 10 > hazards[i].x && playerX < hazards[i].x + hazards[i].w) {
                    if (pressedAction()) {
                        score += 50;
                        hazards[i].x = -100;
                        waitRelease();
                    } else die();
                }
            }
        }

        render();
        delay(16);
    }
}
