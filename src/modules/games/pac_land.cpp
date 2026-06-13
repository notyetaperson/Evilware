#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

struct Obstacle {
    float x;
    int h;
    bool active;
};

constexpr int MAX_OBS = 10;
Obstacle obs[MAX_OBS];
float px = 40;
float py = 0;
float pvy = 0;
bool onGround = false;
int scroll = 0;
int score = 0;
int playTop = 0;
int groundY = 0;
unsigned long lastSpawn = 0;
unsigned long lastScroll = 0;

void spawnObstacle() {
    for (int i = 0; i < MAX_OBS; i++) {
        if (obs[i].active) continue;
        obs[i].x = playW() + 10;
        obs[i].h = random(12, 28);
        obs[i].active = true;
        return;
    }
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), TFT_SKYBLUE);
    tft.fillRect(0, groundY, playW(), tftHeight - groundY, TFT_GREEN);
    tft.drawFastHLine(0, groundY, playW(), TFT_DARKGREEN);

    for (int i = 0; i < MAX_OBS; i++) {
        if (!obs[i].active) continue;
        tft.fillRect((int)obs[i].x, groundY - obs[i].h, 14, obs[i].h, TFT_RED);
    }

    tft.fillCircle((int)px, (int)py - 6, 8, TFT_YELLOW);
    tft.fillRect((int)px - 6, (int)py - 2, 12, 8, TFT_YELLOW);

    for (int i = 0; i < 5; i++) {
        int dx = ((scroll / 3 + i * 30) % playW());
        tft.fillRect(dx, groundY - 30 - (i % 2) * 10, 4, 4, TFT_WHITE);
    }

    drawHud("Pac-Land", score);
}

} // namespace

void game_pac_land() {
    score = 0;
    scroll = 0;
    playTop = topBar() + 18;
    groundY = playTop + playH() - 24;
    px = 30;
    py = groundY;
    pvy = 0;
    onGround = true;

    for (int i = 0; i < MAX_OBS; i++) obs[i].active = false;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedAction() && onGround) {
            pvy = -6.5f;
            onGround = false;
            waitRelease();
        }

        pvy += 0.35f;
        py += pvy;

        if (py >= groundY) {
            py = groundY;
            pvy = 0;
            onGround = true;
        }

        if (millis() - lastScroll > 40) {
            scroll++;
            score++;
            lastScroll = millis();
        }

        if (millis() - lastSpawn > max(500UL, 1200UL - score / 5)) {
            spawnObstacle();
            lastSpawn = millis();
        }

        for (int i = 0; i < MAX_OBS; i++) {
            if (!obs[i].active) continue;
            obs[i].x -= 2.5f + score / 800.0f;
            if (obs[i].x < -20) obs[i].active = false;

            if (px + 6 > obs[i].x && px - 6 < obs[i].x + 14 && py > groundY - obs[i].h) {
                displayError("Game Over", true);
                return;
            }
        }

        if (score >= 500) {
            render();
            displaySuccess("Stage clear!", true);
            break;
        }

        render();
        delay(16);
    }
}
