#include "games.h"
#include "game_common.h"
#include <string.h>

using namespace game;

namespace {

struct Station {
    int x, y;
    int wait;
};

constexpr int MAX_ST = 8;
Station stations[MAX_ST];
int stCount = 4;
int lines[3][2];
int lineCount = 1;
int passengers = 0;
int score = 0;
int selSt = 0;
bool drawing = false;
unsigned long lastSpawn = 0;

void initStations() {
    stCount = 4;
    for (int i = 0; i < stCount; i++)
        stations[i] = {20 + i * (playW() - 40) / 3, topBar() + 40 + (i % 2) * 60, random(5, 15)};
    lines[0][0] = 0;
    lines[0][1] = 1;
    lineCount = 1;
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, TFT_WHITE);

    for (int l = 0; l < lineCount; l++) {
        int a = lines[l][0], b = lines[l][1];
        if (a < stCount && b < stCount)
            tft.drawLine(stations[a].x, stations[a].y, stations[b].x, stations[b].y, TFT_CYAN);
    }

    for (int i = 0; i < stCount; i++) {
        uint16_t c = i == selSt ? TFT_RED : TFT_BLACK;
        tft.fillCircle(stations[i].x, stations[i].y, 6, c);
        if (stations[i].wait > 10)
            tft.fillCircle(stations[i].x, stations[i].y - 10, 4, TFT_ORANGE);
    }

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_BLACK, bruceConfig.bgColor);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Metro %d P%d", score, passengers);
    drawControlHint();
}

} // namespace

void game_mini_metro() {
    score = passengers = 0;
    selSt = 0;
    drawing = false;
    initStations();

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) selSt = max(0, selSt - 1);
        if (pressedRight()) selSt = min(stCount - 1, selSt + 1);

        if (pressedAction()) {
            if (!drawing) {
                drawing = true;
                lines[lineCount - 1][0] = selSt;
            } else if (lineCount < 3) {
                lines[lineCount - 1][1] = selSt;
                lineCount++;
                if (lineCount <= 3) {
                    lines[lineCount - 1][0] = selSt;
                }
                drawing = false;
            }
            waitRelease();
        }

        if (millis() - lastSpawn > 2000) {
            for (int i = 0; i < stCount; i++) {
                stations[i].wait++;
                if (stations[i].wait > 15) {
                    score = max(0, score - 2);
                    stations[i].wait = 0;
                }
            }
            passengers++;
            score += lineCount;
            if (passengers % 10 == 0 && stCount < MAX_ST) {
                stations[stCount++] = {random(20, playW() - 20), topBar() + 40 + random(40, 100), 0};
            }
            lastSpawn = millis();
        }

        if (score >= 100) {
            displaySuccess("Network stable!", true);
            break;
        }

        render();
        delay(16);
    }
}
