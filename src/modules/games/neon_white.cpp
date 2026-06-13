#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

float px = 0, py = 0;
float vx = 0, vy = 0;
int face = 1;
int souls = 0;
int cardSel = 0;
bool dashing = false;
unsigned long dashMs = 0;
int playTop = 0;

struct Demon {
    float x, y;
    bool active;
};

constexpr int MAX_D = 8;
Demon demons[MAX_D];
unsigned long lastSpawn = 0;

const char *cards[] = {"Dash", "Jump", "Slash"};

void spawn() {
    for (int i = 0; i < MAX_D; i++) {
        if (demons[i].active) continue;
        demons[i] = {(float)(playW() + 10), (float)(playTop + random(20, playH() - 40)), true};
        return;
    }
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), 0x0841);

    for (int i = 0; i < MAX_D; i++) {
        if (!demons[i].active) continue;
        tft.fillRect((int)demons[i].x, (int)demons[i].y, 12, 16, TFT_WHITE);
    }

    tft.fillRect((int)px - 5, (int)py - 10, 10, 18, TFT_CYAN);
    if (dashing) tft.drawRect((int)px - 7, (int)py - 12, 14, 22, TFT_YELLOW);

    for (int i = 0; i < 3; i++) {
        int x = 4 + i * 36;
        uint16_t bg = i == cardSel ? TFT_YELLOW : 0x4208;
        tft.fillRect(x, tftHeight - 18, 32, 14, bg);
        tft.setTextColor(i == cardSel ? TFT_BLACK : TFT_WHITE, bg);
        tft.setTextSize(FP);
        tft.setCursor(x + 2, tftHeight - 16);
        tft.print(cards[i]);
    }

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Neon %d souls", souls);
    drawControlHint();
}

} // namespace

void game_neon_white() {
    souls = 0;
    cardSel = 0;
    playTop = topBar() + 18;
    px = 40;
    py = playTop + playH() / 2;

    for (int i = 0; i < MAX_D; i++) demons[i].active = false;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) {
            cardSel = max(0, cardSel - 1);
            vx = -3.0f;
            face = 0;
        }
        if (pressedRight()) {
            cardSel = min(2, cardSel + 1);
            vx = 3.0f;
            face = 1;
        }

        if (pressedAction()) {
            if (cardSel == 0) {
                dashing = true;
                dashMs = millis();
                vx = face ? 8.0f : -8.0f;
            } else if (cardSel == 1) vy = -6.0f;
            waitRelease();
        }

        if (dashing && millis() - dashMs > 100) dashing = false;

        vy += 0.4f;
        py += vy;
        px += vx;
        vx *= 0.9f;

        if (py > playTop + playH() - 20) {
            py = playTop + playH() - 20;
            vy = 0;
        }

        if (millis() - lastSpawn > max(400UL, 900UL - souls * 20)) {
            spawn();
            lastSpawn = millis();
        }

        for (int i = 0; i < MAX_D; i++) {
            if (!demons[i].active) continue;
            demons[i].x -= 2.5f + souls * 0.05f;
            if (demons[i].x < -20) demons[i].active = false;
            if (fabs(demons[i].x - px) < 14 && fabs(demons[i].y - py) < 16) {
                if (dashing) {
                    demons[i].active = false;
                    souls++;
                } else {
                    displayError("Tagged!", true);
                    px = 40;
                    py = playTop + playH() / 2;
                }
            }
        }

        if (souls >= 15) {
            displaySuccess("Heaven!", true);
            break;
        }

        render();
        delay(14);
    }
}
