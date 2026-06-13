#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

enum ObsType : uint8_t { OBS_TRAIN = 0, OBS_BARRIER, OBS_OVERHEAD, OBS_COIN };

struct Obstacle {
    float y;
    int lane;
    ObsType type;
    bool active;
};

constexpr int LANES = 3;
constexpr int MAX_OBS = 14;

Obstacle obs[MAX_OBS];
int playerLane = 1;
float laneX[LANES];
int laneW = 0;
int trackLeft = 0;
int playerY = 0;
int playTop = 0;
int trackBottom = 0;

float scrollSpeed = 3.2f;
int score = 0;
int coins = 0;
int combo = 0;
unsigned long lastSpawn = 0;
unsigned long lastFrame = 0;

bool jumping = false;
bool rolling = false;
unsigned long jumpMs = 0;
unsigned long rollMs = 0;
int runFrame = 0;
unsigned long lastRunAnim = 0;

void laneLayout() {
    int margin = 14;
    trackLeft = margin;
    laneW = (playW() - margin * 2) / LANES;
    for (int i = 0; i < LANES; i++) laneX[i] = trackLeft + i * laneW + laneW / 2;
}

void spawnObstacle() {
    for (int i = 0; i < MAX_OBS; i++) {
        if (obs[i].active) continue;
        int lane = random(LANES);
        ObsType t;
        int roll = random(100);
        if (roll < 35) t = OBS_TRAIN;
        else if (roll < 55) t = OBS_BARRIER;
        else if (roll < 70) t = OBS_OVERHEAD;
        else t = OBS_COIN;

        obs[i] = {(float)(playTop - 20), lane, t, true};

        if (t == OBS_COIN && random(2)) {
            for (int j = 0; j < MAX_OBS; j++) {
                if (obs[j].active) continue;
                obs[j] = {(float)(playTop - 20), random(LANES), OBS_COIN, true};
                break;
            }
        }
        return;
    }
}

int laneCenterX(int lane) { return laneX[lane]; }

void drawTracks() {
    tft.fillRect(0, playTop, playW(), trackBottom - playTop, 0x3186);
    for (int i = 0; i <= LANES; i++) {
        int x = trackLeft + i * laneW;
        tft.fillRect(x - 1, playTop, 3, trackBottom - playTop, TFT_YELLOW);
    }
    int off = ((int)(score * 2)) % 16;
    for (int y = playTop + off; y < trackBottom; y += 16) {
        for (int l = 0; l < LANES; l++) {
            int cx = laneCenterX(l);
            tft.fillRect(cx - 2, y, 4, 8, 0x4208);
        }
    }

    tft.fillRect(0, playTop, trackLeft - 2, trackBottom - playTop, 0x528A);
    tft.fillRect(trackLeft + LANES * laneW + 2, playTop, playW(), trackBottom - playTop, 0x528A);
}

void drawObstacle(const Obstacle &o) {
    int x = laneCenterX(o.lane);
    int y = (int)o.y;

    switch (o.type) {
    case OBS_TRAIN:
        tft.fillRoundRect(x - laneW / 2 + 4, y, laneW - 8, 36, 4, TFT_RED);
        tft.fillRect(x - laneW / 2 + 8, y + 8, laneW - 16, 10, TFT_CYAN);
        tft.fillRect(x - laneW / 2 + 8, y + 22, laneW - 16, 6, TFT_DARKGREY);
        break;
    case OBS_BARRIER:
        tft.fillRect(x - 12, y + 18, 24, 8, TFT_ORANGE);
        tft.fillRect(x - 2, y, 4, 26, TFT_WHITE);
        break;
    case OBS_OVERHEAD:
        tft.fillRect(x - 14, y, 28, 6, TFT_LIGHTGREY);
        tft.fillRect(x - 2, y, 4, 22, TFT_WHITE);
        break;
    case OBS_COIN:
        tft.fillCircle(x, y + 8, 6, TFT_YELLOW);
        tft.drawCircle(x, y + 8, 7, TFT_ORANGE);
        break;
    }
}

void drawPlayer() {
    int x = laneCenterX(playerLane);
    int y = playerY;
    int bob = (runFrame % 2) ? 0 : 2;

    if (rolling) {
        tft.fillRoundRect(x - 12, y + 8, 24, 14, 4, TFT_NAVY);
        tft.fillCircle(x + 8, y + 18, 5, 0xFBE0);
        return;
    }

    if (jumping) {
        y -= 18;
        bob = 0;
    }

    tft.fillRoundRect(x - 10, y - bob, 20, 26, 3, TFT_RED);
    tft.fillRect(x - 8, y + 4 - bob, 16, 10, TFT_BLUE);
    tft.fillCircle(x, y - 8 - bob, 8, 0xFBE0);
    tft.fillRect(x - 10, y + 18 - bob, 8, 10, TFT_NAVY);
    tft.fillRect(x + 2, y + 18 - bob, 8, 10, TFT_NAVY);
}

void render() {
    drawTracks();

    for (int i = 0; i < MAX_OBS; i++)
        if (obs[i].active) drawObstacle(obs[i]);

    drawPlayer();

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_YELLOW, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Subway %d", score);
    tft.setCursor(playW() / 2 - 16, topBar() + 2);
    tft.printf("C%d", coins);
    drawControlHint();
}

bool playerHitBox(int lane, float oy, ObsType type) {
    if (lane != playerLane) return false;

    int py = playerY;
    if (jumping) py -= 18;
    if (rolling) py += 6;

    int obsTop = (int)oy;
    int obsBot = obsTop + 36;
    int pTop = py - 10;
    int pBot = py + 26;

    switch (type) {
    case OBS_TRAIN:
        return oy + 36 > playerY - 8 && oy < playerY + 24;
    case OBS_BARRIER:
        if (jumping) return false;
        return oy + 26 > pTop && oy < pBot;
    case OBS_OVERHEAD:
        if (rolling) return false;
        return oy + 22 > pTop && oy < pTop + 14;
    default:
        return false;
    }
}

} // namespace

void game_subway_surfers() {
    score = 0;
    coins = 0;
    combo = 0;
    playerLane = 1;
    scrollSpeed = 3.2f;
    jumping = rolling = false;

    playTop = topBar() + 18;
    trackBottom = tftHeight - 10;
    playerY = trackBottom - 42;
    laneLayout();

    for (int i = 0; i < MAX_OBS; i++) obs[i].active = false;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) {
            playerLane = max(0, playerLane - 1);
            waitRelease();
        }
        if (pressedRight()) {
            playerLane = min(LANES - 1, playerLane + 1);
            waitRelease();
        }
        if (pressedAction() && !jumping && !rolling) {
            jumping = true;
            jumpMs = millis();
            waitRelease();
        }
        if (pressedDown() && !jumping && !rolling) {
            rolling = true;
            rollMs = millis();
        }

        if (jumping && millis() - jumpMs > 520) jumping = false;
        if (rolling && millis() - rollMs > 480) rolling = false;

        if (millis() - lastRunAnim > 120) {
            runFrame++;
            lastRunAnim = millis();
        }

        if (millis() - lastFrame > 16) {
            scrollSpeed = min(7.5f, 3.2f + score / 800.0f);
            score++;

            for (int i = 0; i < MAX_OBS; i++) {
                if (!obs[i].active) continue;
                obs[i].y += scrollSpeed;

                if (obs[i].type == OBS_COIN) {
                    if (playerHitBox(obs[i].lane, obs[i].y, obs[i].type) ||
                        (obs[i].lane == playerLane && obs[i].y + 12 > playerY - 12 && obs[i].y < playerY + 10)) {
                        obs[i].active = false;
                        coins++;
                        combo++;
                        score += 10 * min(combo, 5);
                    }
                } else if (playerHitBox(obs[i].lane, obs[i].y, obs[i].type)) {
                    render();
                    displayError("Caught!", true);
                    return;
                }

                if (obs[i].y > trackBottom + 20) obs[i].active = false;
            }

            lastFrame = millis();
        }

        if (millis() - lastSpawn > max(350UL, 900UL - score / 4)) {
            spawnObstacle();
            lastSpawn = millis();
        }

        render();
        delay(12);
    }
}
