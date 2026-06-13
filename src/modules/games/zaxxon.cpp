#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

struct Obstacle {
    int x, y, w, h;
};

constexpr int MAX_OBS = 8;
Obstacle obs[MAX_OBS];
float shipX = 0, shipY = 0;
float shipZ = 0;
int score = 0;
int obsCount = 0;
int ox = 0, oy = 0;
int playBottom = 0;

void initCourse() {
    obsCount = 6;
    obs[0] = {40, 60, 30, 40};
    obs[1] = {120, 90, 25, 35};
    obs[2] = {200, 50, 35, 45};
    obs[3] = {80, 130, 40, 20};
    obs[4] = {160, 140, 30, 30};
    obs[5] = {240, 110, 25, 50};
}

int scaleX(float z, int x) {
    float t = z / 100.0f;
    return ox + (int)(x * (0.4f + t * 0.6f));
}

int scaleY(float z, int y) {
    float t = z / 100.0f;
    return oy + (int)(y * (0.4f + t * 0.6f));
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
    for (int i = 0; i < obsCount; i++) {
        int sx = scaleX(shipZ + obs[i].y, obs[i].x);
        int sy = scaleY(shipZ + obs[i].y, obs[i].y);
        int sw = obs[i].w / 2 + (int)(shipZ / 10);
        int sh = obs[i].h / 2 + (int)(shipZ / 10);
        tft.fillRect(sx, sy, sw, sh, TFT_DARKGREY);
    }
    int px = scaleX(shipZ, (int)shipX);
    int py = scaleY(shipZ, (int)shipY);
    tft.fillTriangle(px, py, px - 6, py + 10, px + 6, py + 10, TFT_CYAN);
    drawHud("Zaxxon", score);
}

} // namespace

void game_zaxxon() {
    score = 0;
    shipX = playW() / 2;
    shipY = playBottom = topBar() + playH() - 30;
    shipZ = 0;
    ox = 10;
    oy = topBar() + 30;

    tft.fillScreen(bruceConfig.bgColor);
    initCourse();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) shipX = max(20.0f, shipX - 4);
        if (pressedRight()) shipX = min((float)playW() - 20, shipX + 4);
        if (pressedUp()) shipY = max((float)topBar() + 40, shipY - 3);
        if (pressedDown()) shipY = min((float)playBottom, shipY + 3);
        shipZ += 0.8f;

        for (int i = 0; i < obsCount; i++) {
            float dz = obs[i].y - shipZ;
            if (dz > -5 && dz < 15) {
                float dx = abs(obs[i].x - shipX);
                float dy = abs(obs[i].y - shipY);
                if (dx < obs[i].w / 2 + 10 && dy < obs[i].h / 2 + 10) {
                    displayError("Crash!", true);
                    shipZ = 0;
                    shipX = playW() / 2;
                    shipY = playBottom;
                }
            }
        }

        score = (int)shipZ;
        if (shipZ >= 200) {
            render();
            displaySuccess("You win!", true);
            break;
        }

        render();
        delay(16);
    }
}
