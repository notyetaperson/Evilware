#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

struct Obstacle {
    float x, lane;
    bool active;
};

constexpr int MAX_OBS = 8;
Obstacle obs[MAX_OBS];
float playerLane = 1.0f;
float roadScroll = 0;
int score = 0;
int timeLeft = 60;
int playTop = 0;
int roadCenter = 0;
int roadW = 0;
unsigned long lastFrame = 0;
unsigned long lastSpawn = 0;
unsigned long lastSecond = 0;

void spawnObstacle() {
    for (int i = 0; i < MAX_OBS; i++) {
        if (obs[i].active) continue;
        obs[i].x = 1.2f;
        obs[i].lane = random(3);
        obs[i].active = true;
        return;
    }
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), TFT_GREEN);

    int horizon = playTop + playH() / 3;
    for (int y = playTop; y < tftHeight; y++) {
        float t = (float)(y - horizon) / (tftHeight - horizon);
        if (t < 0) t = 0;
        int halfW = (int)(roadW * t * 0.5f);
        int cx = roadCenter;
        tft.drawFastHLine(cx - halfW, y, halfW * 2, TFT_DARKGREY);
        if (y % 12 == 0 && t > 0.2f) {
            int dashW = max(4, halfW / 4);
            tft.fillRect(cx - dashW / 2, y, dashW, 4, TFT_YELLOW);
        }
    }

    for (int i = 0; i < MAX_OBS; i++) {
        if (!obs[i].active) continue;
        float t = obs[i].x;
        if (t <= 0 || t > 1) continue;
        int y = horizon + (int)(t * (tftHeight - horizon));
        float laneOffset = (obs[i].lane - 1.0f) * 0.35f;
        int halfW = (int)(roadW * t * 0.5f);
        int ox = roadCenter + (int)(laneOffset * halfW);
        int carW = max(8, halfW / 2);
        int carH = max(6, (int)(12 * t));
        tft.fillRect(ox - carW / 2, y - carH, carW, carH, TFT_RED);
    }

    float t = 0.85f;
    int y = horizon + (int)(t * (tftHeight - horizon));
    int halfW = (int)(roadW * t * 0.5f);
    int laneOffset = (int)((playerLane - 1.0f) * halfW * 0.35f);
    int px = roadCenter + laneOffset;
    tft.fillRect(px - 10, y - 14, 20, 14, TFT_CYAN);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Out Run %d T%d", score, timeLeft);
    drawControlHint();
}

} // namespace

void game_out_run() {
    score = 0;
    timeLeft = 60;
    playerLane = 1.0f;
    roadScroll = 0;
    playTop = topBar() + 18;
    roadCenter = playW() / 2;
    roadW = playW() - 20;

    for (int i = 0; i < MAX_OBS; i++) obs[i].active = false;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) playerLane = max(0.0f, playerLane - 0.08f);
        if (pressedRight()) playerLane = min(2.0f, playerLane + 0.08f);

        if (millis() - lastFrame > 30) {
            roadScroll += 0.015f;
            score += 1;
            for (int i = 0; i < MAX_OBS; i++) {
                if (!obs[i].active) continue;
                obs[i].x -= 0.018f + score / 5000.0f;
                if (obs[i].x < 0.75f && obs[i].x > 0.72f) {
                    if (abs(obs[i].lane - playerLane) < 0.4f) {
                        displayError("Crash!", true);
                        obs[i].active = false;
                        timeLeft = max(0, timeLeft - 5);
                    }
                }
                if (obs[i].x <= 0) obs[i].active = false;
            }
            lastFrame = millis();
        }

        if (millis() - lastSpawn > max(400UL, 1200UL - score / 10)) {
            spawnObstacle();
            lastSpawn = millis();
        }

        if (millis() - lastSecond > 1000) {
            timeLeft--;
            lastSecond = millis();
            if (timeLeft <= 0) {
                render();
                displaySuccess("Finished!", true);
                break;
            }
        }

        render();
        delay(16);
    }
}
