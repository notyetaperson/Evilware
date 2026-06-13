#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

enum ObsType : uint8_t { OBS_TREE = 0, OBS_GAP, OBS_FIRE, OBS_COIN, OBS_TURN };

struct Obstacle {
    float y;
    int lane;
    ObsType type;
    int turnDir;
    bool active;
};

constexpr int LANES = 3;
constexpr int MAX_OBS = 16;

Obstacle obs[MAX_OBS];
int playerLane = 1;
int laneW = 0;
int trackLeft = 0;
int laneX[LANES];
int playTop = 0;
int trackBottom = 0;
int playerY = 0;

float scrollSpeed = 3.0f;
int score = 0;
int coins = 0;
int demonDist = 100;
bool jumping = false;
bool sliding = false;
unsigned long jumpMs = 0;
unsigned long slideMs = 0;
unsigned long lastSpawn = 0;
unsigned long lastFrame = 0;
int requiredLane = 1;

void layoutLanes() {
    trackLeft = 12;
    laneW = (playW() - 24) / LANES;
    for (int i = 0; i < LANES; i++) laneX[i] = trackLeft + i * laneW + laneW / 2;
}

void spawnObs() {
    for (int i = 0; i < MAX_OBS; i++) {
        if (obs[i].active) continue;
        int r = random(100);
        ObsType t = OBS_TREE;
        int lane = random(LANES);
        int turn = 1;
        if (r < 25) t = OBS_TREE;
        else if (r < 40) t = OBS_GAP;
        else if (r < 52) t = OBS_FIRE;
        else if (r < 75) t = OBS_COIN;
        else {
            t = OBS_TURN;
            turn = random(2) ? 0 : 2;
            lane = 1;
        }
        obs[i] = {(float)(playTop - 10), lane, t, turn, true};
        return;
    }
}

void drawPath() {
    tft.fillRect(0, playTop, playW(), trackBottom - playTop, 0x4A69);
    for (int l = 0; l < LANES; l++) {
        int x = laneX[l] - laneW / 2 + 2;
        tft.fillRect(x, playTop, laneW - 4, trackBottom - playTop, 0x632C);
    }
    int off = (score * 3) % 20;
    for (int y = playTop + off; y < trackBottom; y += 20)
        for (int l = 0; l < LANES; l++)
            tft.fillRect(laneX[l] - 2, y, 4, 10, 0x528A);

    tft.fillRect(0, playTop, trackLeft - 2, trackBottom - playTop, 0x2124);
    tft.fillRect(trackLeft + LANES * laneW + 2, playTop, playW(), trackBottom - playTop, 0x2124);
}

void drawObs(const Obstacle &o) {
    int x = laneX[o.lane];
    int y = (int)o.y;
    switch (o.type) {
    case OBS_TREE:
        tft.fillRect(x - 4, y + 16, 8, 14, TFT_BROWN);
        tft.fillCircle(x, y + 10, 12, TFT_DARKGREEN);
        break;
    case OBS_GAP:
        tft.fillRect(x - laneW / 2 + 4, y + 20, laneW - 8, 16, 0x2124);
        break;
    case OBS_FIRE:
        tft.fillTriangle(x, y + 24, x - 10, y + 8, x + 10, y + 8, TFT_ORANGE);
        tft.fillTriangle(x, y + 20, x - 6, y + 10, x + 6, y + 10, TFT_YELLOW);
        break;
    case OBS_COIN:
        tft.fillCircle(x, y + 12, 6, TFT_YELLOW);
        break;
    case OBS_TURN:
        tft.fillRect(x - 20, y + 8, 40, 20, 0x738E);
        tft.setTextColor(TFT_WHITE, 0x738E);
        tft.setTextSize(1);
        tft.setCursor(x - (o.turnDir == 0 ? 14 : 2), y + 12);
        tft.print(o.turnDir == 0 ? "<<<" : ">>>");
        break;
    }
}

void drawDemon() {
    int barW = playW() - 8;
    tft.fillRect(4, playTop + 2, barW, 6, TFT_MAROON);
    int fill = demonDist * barW / 100;
    if (fill > 0) tft.fillRect(4, playTop + 2, fill, 6, TFT_GREEN);
    tft.fillCircle(4 + fill, playTop + 5, 5, TFT_RED);
}

void drawPlayer() {
    int x = laneX[playerLane];
    int y = playerY;
    if (jumping) y -= 20;
    if (sliding) {
        tft.fillRoundRect(x - 12, y + 6, 24, 14, 3, TFT_ORANGE);
        return;
    }
    tft.fillCircle(x, y, 8, 0xFBE0);
    tft.fillRect(x - 8, y + 2, 16, 16, TFT_ORANGE);
    tft.fillRect(x - 6, y + 18, 5, 10, TFT_BROWN);
    tft.fillRect(x + 1, y + 18, 5, 10, TFT_BROWN);
}

void render() {
    drawPath();
    drawDemon();
    for (int i = 0; i < MAX_OBS; i++)
        if (obs[i].active) drawObs(obs[i]);
    drawPlayer();

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_ORANGE, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Temple %d C%d", score, coins);
    drawControlHint();
}

bool hit(const Obstacle &o) {
    if (o.lane != playerLane) return false;
    if (o.y + 30 < playerY - 12 || o.y > playerY + 20) return false;
    switch (o.type) {
    case OBS_TREE:
    case OBS_FIRE:
        return !jumping && !sliding;
    case OBS_GAP:
        return !jumping;
    default:
        return false;
    }
}

} // namespace

void game_temple_run() {
    score = coins = 0;
    demonDist = 100;
    playerLane = requiredLane = 1;
    jumping = sliding = false;
    playTop = topBar() + 22;
    trackBottom = tftHeight - 10;
    playerY = trackBottom - 36;
    layoutLanes();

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
        if (pressedAction() && !jumping && !sliding) {
            jumping = true;
            jumpMs = millis();
            waitRelease();
        }
        if (pressedDown() && !jumping && !sliding) {
            sliding = true;
            slideMs = millis();
        }

        if (jumping && millis() - jumpMs > 500) jumping = false;
        if (sliding && millis() - slideMs > 450) sliding = false;

        if (millis() - lastFrame > 16) {
            scrollSpeed = min(6.5f, 3.0f + score / 900.0f);
            score++;
            demonDist = max(0, demonDist - 1);

            for (int i = 0; i < MAX_OBS; i++) {
                if (!obs[i].active) continue;
                obs[i].y += scrollSpeed;

                if (obs[i].type == OBS_COIN &&
                    obs[i].lane == playerLane && obs[i].y + 8 > playerY - 14 && obs[i].y < playerY + 8) {
                    obs[i].active = false;
                    coins++;
                    score += 25;
                    demonDist = min(100, demonDist + 8);
                }

                if (obs[i].type == OBS_TURN && obs[i].y > playerY - 20 && obs[i].y < playerY + 10) {
                    requiredLane = obs[i].turnDir;
                    obs[i].active = false;
                }

                if (hit(obs[i])) {
                    demonDist -= 25;
                    obs[i].active = false;
                }

                if (obs[i].y > trackBottom + 24) obs[i].active = false;
            }

            if (playerLane != requiredLane && score > 60) demonDist -= 2;

            if (demonDist <= 0) {
                render();
                displayError("Caught!", true);
                return;
            }

            lastFrame = millis();
        }

        if (millis() - lastSpawn > max(380UL, 950UL - score / 5)) {
            spawnObs();
            lastSpawn = millis();
        }

        render();
        delay(12);
    }
}
