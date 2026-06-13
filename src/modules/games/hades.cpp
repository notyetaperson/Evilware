#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

float px = 0, py = 0;
float vx = 0, vy = 0;
int room = 1;
int kills = 0;
int hp = 3;
bool dashing = false;
unsigned long dashMs = 0;
int face = 1;
int playTop = 0;

struct Enemy {
    float x, y;
    int hp;
    bool active;
};

constexpr int MAX_E = 6;
Enemy enemies[MAX_E];

void spawnRoom() {
    for (int i = 0; i < MAX_E; i++) enemies[i].active = false;
    int n = min(room, MAX_E);
    for (int i = 0; i < n; i++)
        enemies[i] = {(float)(40 + i * 35), (float)(playTop + 40 + random(20, 80)), 2, true};
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), 0x6000);

    tft.drawRect(4, playTop + 4, playW() - 8, playH() - 12, 0xF800);

    for (int i = 0; i < MAX_E; i++) {
        if (!enemies[i].active) continue;
        tft.fillCircle((int)enemies[i].x, (int)enemies[i].y, 8, 0xF800);
        tft.fillCircle((int)enemies[i].x, (int)enemies[i].y - 4, 5, TFT_GREEN);
    }

    tft.fillRect((int)px - 6, (int)py - 8, 12, 16, TFT_RED);
    tft.fillRect((int)px - 4, (int)py - 12, 8, 6, 0xFBE0);
    if (dashing) tft.drawRect((int)px - 8, (int)py - 10, 16, 18, TFT_YELLOW);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_ORANGE, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Hades R%d HP%d", room, hp);
    drawControlHint();
}

bool attackHit(float ex, float ey) {
    int hx = face ? (int)px + 14 : (int)px - 14;
    return abs(hx - (int)ex) < 14 && abs((int)py - (int)ey) < 14;
}

} // namespace

void game_hades() {
    room = 1;
    kills = 0;
    hp = 3;
    playTop = topBar() + 18;
    px = playW() / 2;
    py = playTop + playH() - 40;

    spawnRoom();
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (!dashing) {
            vx = vy = 0;
            if (pressedLeft()) {
                vx = -2.5f;
                face = 0;
            }
            if (pressedRight()) {
                vx = 2.5f;
                face = 1;
            }
            if (pressedUp()) vy = -2.5f;
            if (pressedDown()) vy = 2.5f;

            if (pressedAction()) {
                dashing = true;
                dashMs = millis();
                vx = face ? 6.0f : -6.0f;
                waitRelease();
            }
        } else if (millis() - dashMs > 120) {
            dashing = false;
        }

        px += vx;
        py += vy;
        px = max(10.0f, min((float)playW() - 10, px));
        py = max(playTop + 10.0f, min((float)(playTop + playH() - 20), py));

        for (int i = 0; i < MAX_E; i++) {
            if (!enemies[i].active) continue;
            float dx = px - enemies[i].x, dy = py - enemies[i].y;
            float d = sqrt(dx * dx + dy * dy);
            if (d > 1) {
                enemies[i].x += dx / d * 0.9f;
                enemies[i].y += dy / d * 0.9f;
            }
            if (d < 12 && !dashing) hp--;
            if (dashing && attackHit(enemies[i].x, enemies[i].y)) {
                if (--enemies[i].hp <= 0) enemies[i].active = false;
            }
        }

        if (hp <= 0) {
            displayError("Returned...", true);
            hp = 3;
            room = 1;
            px = playW() / 2;
            py = playTop + playH() - 40;
            spawnRoom();
        }

        bool any = false;
        for (int i = 0; i < MAX_E; i++)
            if (enemies[i].active) any = true;
        if (!any) {
            room++;
            if (room > 8) {
                displaySuccess("Escaped!", true);
                break;
            }
            spawnRoom();
            displaySuccess("Next chamber", true);
        }

        render();
        delay(14);
    }
}
