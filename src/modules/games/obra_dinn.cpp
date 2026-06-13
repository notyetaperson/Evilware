#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

struct Crew {
    const char *name;
    int deathScene;
};

Crew crew[] = {
    {"Captain Witterel", 1},
    {"First Mate", 2},
    {"Surgeon", 3},
    {"Cook", 4},
    {"Passenger", 5},
};

constexpr int CREW_N = 5;
int solved = 0;
int sel = 0;
int scene = 0;
bool watching = false;

int solvedCount() {
    int n = 0;
    for (int i = 0; i < CREW_N; i++)
        if (solved & (1 << i)) n++;
    return n;
}

void renderList() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, TFT_BLACK);
    tft.setTextColor(0xEF5D, TFT_BLACK);
    tft.setTextSize(FP);
    tft.setCursor(4, topBar() + 20);
    tft.print("Obra Dinn - Fates");

    for (int i = 0; i < CREW_N; i++) {
        int y = topBar() + 40 + i * 16;
        uint16_t bg = i == sel ? TFT_WHITE : 0x2104;
        tft.fillRect(4, y, playW() - 8, 14, bg);
        tft.setTextColor(TFT_BLACK, bg);
        tft.setCursor(8, y + 3);
        tft.print(crew[i].name);
        if (solved & (1 << i)) {
            tft.setCursor(playW() - 40, y + 3);
            tft.print("OK");
        }
    }

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Obra Dinn %d/%d", solvedCount(), CREW_N);
    drawControlHint();
}

void renderScene() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, TFT_WHITE);
    tft.setTextColor(TFT_BLACK, TFT_WHITE);
    tft.setTextSize(FP);
    tft.setCursor(4, topBar() + 30);
    tft.printf("Scene %d...", scene);
    tft.setCursor(4, topBar() + 50);
    tft.print("A moment frozen in time.");
    tft.setCursor(4, topBar() + 70);
    tft.print(crew[sel].name);
    tft.setCursor(4, topBar() + 90);
    tft.print("Sel: mark fate");
}

} // namespace

void game_obra_dinn() {
    solved = 0;
    sel = 0;
    watching = false;

    tft.fillScreen(TFT_BLACK);
    renderList();

    while (true) {
        if (exitRequested()) break;

        if (!watching) {
            if (pressedUp()) sel = max(0, sel - 1);
            if (pressedDown()) sel = min(CREW_N - 1, sel + 1);
            if (pressedAction()) {
                watching = true;
                scene = crew[sel].deathScene;
                waitRelease();
            }
        } else if (pressedAction()) {
            solved |= (1 << sel);
            watching = false;
            waitRelease();
        }

        if (solvedCount() >= CREW_N) {
            displaySuccess("All fates known!", true);
            break;
        }

        if (watching) renderScene();
        else renderList();
        delay(16);
    }
}
