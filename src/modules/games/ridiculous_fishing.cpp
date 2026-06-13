#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

enum Phase : uint8_t { PH_DOWN = 0, PH_UP };

Phase phase = PH_DOWN;
float lineY = 0;
float depth = 0;
int money = 0;
int playTop = 0;
int hookX = 0;

struct Fish {
    float y;
    int x;
    bool active;
    bool caught;
};

constexpr int MAX_FISH = 12;
Fish fish[MAX_FISH];
unsigned long lastSpawn = 0;

void spawnFish() {
    for (int i = 0; i < MAX_FISH; i++) {
        if (fish[i].active) continue;
        fish[i] = {lineY + random(20, 80), random(20, playW() - 20), true, false};
        return;
    }
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), TFT_BLUE);

    for (int y = playTop; y < tftHeight - 10; y += 8)
        tft.drawFastHLine(0, y, playW(), 0x0410);

    for (int i = 0; i < MAX_FISH; i++) {
        if (!fish[i].active) continue;
        int fy = (int)(phase == PH_DOWN ? fish[i].y : playTop + playH() - (fish[i].y - playTop));
        if (phase == PH_UP && fish[i].caught)
            tft.fillCircle(fish[i].x, fy, 5, TFT_RED);
        else if (fish[i].active)
            tft.fillEllipse(fish[i].x, fy, 6, 4, TFT_ORANGE);
    }

    tft.drawLine(hookX, playTop + 10, hookX, (int)lineY, TFT_WHITE);
    tft.fillCircle(hookX, (int)lineY, 3, TFT_YELLOW);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Fish $%d D%d", money, (int)depth);
    drawControlHint();
}

} // namespace

void game_ridiculous_fishing() {
    money = 0;
    depth = 0;
    phase = PH_DOWN;
    playTop = topBar() + 18;
    hookX = playW() / 2;
    lineY = playTop + 30;

    for (int i = 0; i < MAX_FISH; i++) fish[i].active = false;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) hookX = max(10, hookX - 4);
        if (pressedRight()) hookX = min(playW() - 10, hookX + 4);

        if (phase == PH_DOWN) {
            lineY += 2.5f;
            depth = lineY - playTop;

            if (millis() - lastSpawn > 400) {
                spawnFish();
                lastSpawn = millis();
            }

            bool snag = false;
            for (int i = 0; i < MAX_FISH; i++) {
                if (!fish[i].active) continue;
                if (abs(fish[i].x - hookX) < 10 && abs(fish[i].y - lineY) < 10) {
                    snag = true;
                    break;
                }
            }
            if (snag) {
                displayError("Snagged!", true);
                lineY = playTop + 30;
                depth = 0;
                for (int j = 0; j < MAX_FISH; j++) fish[j].active = false;
            }

            if (lineY > playTop + playH() - 20) {
                phase = PH_UP;
                for (int i = 0; i < MAX_FISH; i++) fish[i].caught = fish[i].active;
            }
        } else {
            lineY -= 4.0f;
            if (pressedAction()) {
                for (int i = 0; i < MAX_FISH; i++) {
                    if (!fish[i].active || !fish[i].caught) continue;
                    if (abs(fish[i].x - hookX) < 18 && abs(fish[i].y - lineY) < 20) {
                        fish[i].active = false;
                        money += 5 + random(10);
                    }
                }
            }

            if (lineY <= playTop + 30) {
                phase = PH_DOWN;
                depth = 0;
                for (int j = 0; j < MAX_FISH; j++) fish[j].active = false;
            }
        }

        render();
        delay(14);
    }
}
