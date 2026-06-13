#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

struct Block {
    int x, y, w, h;
    bool alive;
};

struct Pig {
    float x, y;
    int r;
    bool alive;
};

constexpr int MAX_BLOCKS = 12;
constexpr int MAX_PIGS = 4;

Block blocks[MAX_BLOCKS];
Pig pigs[MAX_PIGS];
int blockCount = 0;
int pigCount = 0;

float slingX = 0, slingY = 0;
float angle = 35.0f;
float power = 55.0f;
int score = 0;
int birdsLeft = 3;
int playTop = 0;

struct Bird {
    float x, y, vx, vy;
    bool active;
};

Bird bird = {0, 0, 0, 0, false};

void setupLevel() {
    blockCount = pigCount = 0;
    int baseX = playW() * 2 / 3;
    int ground = playTop + playH() - 20;

    blocks[blockCount++] = {baseX, ground - 20, 40, 20, true};
    blocks[blockCount++] = {baseX + 10, ground - 40, 20, 20, true};
    blocks[blockCount++] = {baseX + 30, ground - 40, 20, 20, true};
    blocks[blockCount++] = {baseX + 10, ground - 60, 40, 20, true};
    blocks[blockCount++] = {baseX - 20, ground - 20, 20, 30, true};
    blocks[blockCount++] = {baseX + 50, ground - 20, 20, 30, true};

    pigs[pigCount++] = {(float)(baseX + 30), (float)(ground - 70), 8, true};
    pigs[pigCount++] = {(float)(baseX + 20), (float)(ground - 30), 7, true};
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), TFT_SKYBLUE);
    int ground = playTop + playH() - 16;
    tft.fillRect(0, ground, playW(), 16, TFT_GREEN);

    tft.drawLine((int)slingX, (int)slingY, (int)slingX - 15, (int)slingY + 10, TFT_BROWN);
    tft.drawLine((int)slingX, (int)slingY, (int)slingX + 15, (int)slingY + 10, TFT_BROWN);

    for (int i = 0; i < blockCount; i++) {
        if (!blocks[i].alive) continue;
        tft.fillRect(blocks[i].x, blocks[i].y, blocks[i].w, blocks[i].h, TFT_MAROON);
    }
    for (int i = 0; i < pigCount; i++) {
        if (!pigs[i].alive) continue;
        tft.fillCircle((int)pigs[i].x, (int)pigs[i].y, pigs[i].r, TFT_GREEN);
        tft.fillCircle((int)pigs[i].x - 2, (int)pigs[i].y - 2, 2, TFT_WHITE);
    }

    if (!bird.active)
        tft.fillCircle((int)slingX, (int)slingY - 6, 7, TFT_RED);
    else
        tft.fillCircle((int)bird.x, (int)bird.y, 7, TFT_RED);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("AngryBirds %d B%d", score, birdsLeft);
    tft.setCursor(2, playTop + 2);
    tft.printf("A:%d P:%d", (int)angle, (int)power);
    drawControlHint();
}

void launch() {
    float rad = angle * PI / 180.0f;
    bird.x = slingX;
    bird.y = slingY - 6;
    bird.vx = cos(rad) * power * 0.12f;
    bird.vy = -sin(rad) * power * 0.12f;
    bird.active = true;
    birdsLeft--;
}

bool pigsLeft() {
    for (int i = 0; i < pigCount; i++)
        if (pigs[i].alive) return true;
    return false;
}

void updateBird() {
    if (!bird.active) return;
    bird.x += bird.vx;
    bird.vy += 0.18f;
    bird.y += bird.vy;

    int ground = playTop + playH() - 16;
    if (bird.y > ground - 4) {
        bird.y = ground - 4;
        bird.vy = -bird.vy * 0.4f;
        bird.vx *= 0.7f;
        if (fabs(bird.vy) < 0.5f) bird.active = false;
    }

    for (int i = 0; i < blockCount; i++) {
        if (!blocks[i].alive) continue;
        Block &b = blocks[i];
        if (bird.x > b.x && bird.x < b.x + b.w && bird.y > b.y && bird.y < b.y + b.h) {
            b.alive = false;
            score += 20;
            bird.vx *= -0.5f;
            bird.vy *= -0.5f;
        }
    }

    for (int i = 0; i < pigCount; i++) {
        if (!pigs[i].alive) continue;
        float dx = bird.x - pigs[i].x;
        float dy = bird.y - pigs[i].y;
        if (dx * dx + dy * dy < (pigs[i].r + 6) * (pigs[i].r + 6)) {
            pigs[i].alive = false;
            score += 100;
        }
    }

    if (bird.x > playW() + 10 || bird.x < -10) bird.active = false;
}

} // namespace

void game_angry_birds() {
    score = 0;
    birdsLeft = 3;
    playTop = topBar() + 18;
    slingX = playW() / 5;
    slingY = playTop + playH() - 30;
    angle = 35;
    power = 55;
    bird.active = false;

    setupLevel();
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (!bird.active && birdsLeft > 0) {
            if (pressedUp()) angle = min(80.0f, angle + 2);
            if (pressedDown()) angle = max(10.0f, angle - 2);
            if (pressedLeft()) power = max(20.0f, power - 2);
            if (pressedRight()) power = min(100.0f, power + 2);
            if (pressedAction()) {
                launch();
                waitRelease();
            }
        }

        updateBird();

        if (!pigsLeft()) {
            render();
            displaySuccess("Pigs cleared!", true);
            setupLevel();
            birdsLeft = 3;
            bird.active = false;
        }

        if (birdsLeft <= 0 && !bird.active && pigsLeft()) {
            render();
            displayError("Out of birds", true);
            break;
        }

        render();
        delay(bird.active ? 12 : 16);
    }
}
