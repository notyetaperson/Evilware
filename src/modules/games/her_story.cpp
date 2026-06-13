#include "games.h"
#include "game_common.h"
#include <string.h>

using namespace game;

namespace {

const char *clips[] = {
    "murder basement 00:12",
    "argument kitchen 00:34",
    "window break 01:02",
    "phone call 01:45",
    "car leave 02:10",
    "mirror blood 02:33",
};

constexpr int CLIPS = 6;
bool found[CLIPS];
int searchCol = 0;
char query[12] = "murder";
int qLen = 6;
int selClip = 0;
bool viewing = false;

void renderSearch() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, 0x2104);
    tft.setTextColor(TFT_GREEN, 0x2104);
    tft.setTextSize(FP);
    tft.setCursor(4, topBar() + 22);
    tft.print("SEARCH:");
    tft.setCursor(4, topBar() + 36);
    tft.print(query);

    for (int i = 0; i < CLIPS; i++) {
        if (strstr(clips[i], query) == nullptr) continue;
        int y = topBar() + 56 + selClip * 16;
        (void)y;
    }

    int shown = 0;
    for (int i = 0; i < CLIPS; i++) {
        if (strstr(clips[i], query) == nullptr) continue;
        int y = topBar() + 56 + shown * 16;
        uint16_t bg = shown == selClip ? TFT_GREEN : 0x4208;
        tft.fillRect(4, y, playW() - 8, 14, bg);
        tft.setTextColor(TFT_BLACK, bg);
        tft.setCursor(8, y + 3);
        tft.print(clips[i]);
        if (shown == selClip) {
            tft.setCursor(4, topBar() + 56 + CLIPS * 16 + 10);
            tft.print("Select to view clip");
        }
        shown++;
    }

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_GREEN, bruceConfig.bgColor);
    tft.setCursor(2, topBar() + 2);
    int n = 0;
    for (int i = 0; i < CLIPS; i++)
        if (found[i]) n++;
    tft.printf("Her Story %d/%d", n, CLIPS);
    drawControlHint();
}

void renderView(int idx) {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, TFT_BLACK);
    tft.fillRect(20, topBar() + 40, playW() - 40, playH() - 80, 0x4208);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setCursor(4, topBar() + 24);
    tft.print(clips[idx]);
    tft.setCursor(4, topBar() + playH() - 30);
    tft.print("[static] ...she denies everything");
}

int matchCount() {
    int n = 0;
    for (int i = 0; i < CLIPS; i++)
        if (strstr(clips[i], query)) n++;
    return n;
}

int clipAt(int s) {
    int n = 0;
    for (int i = 0; i < CLIPS; i++) {
        if (!strstr(clips[i], query)) continue;
        if (n == s) return i;
        n++;
    }
    return 0;
}

} // namespace

void game_her_story() {
    memset(found, 0, sizeof(found));
    selClip = 0;
    viewing = false;
    strcpy(query, "murder");
    qLen = 6;

    tft.fillScreen(bruceConfig.bgColor);
    renderSearch();

    while (true) {
        if (exitRequested()) break;

        if (!viewing) {
            if (pressedLeft() && qLen > 0) query[--qLen] = 0;
            if (pressedRight() && qLen < 10) {
                const char *add[] = {"a", "e", "r", " "};
                strncat(query, add[random(4)], 11 - qLen);
                qLen = strlen(query);
            }
            if (pressedUp()) selClip = max(0, selClip - 1);
            if (pressedDown()) selClip = min(max(0, matchCount() - 1), selClip + 1);

            if (pressedAction() && matchCount() > 0) {
                viewing = true;
                found[clipAt(selClip)] = true;
                waitRelease();
            }
        } else if (pressedAction()) {
            viewing = false;
            waitRelease();
        }

        int n = 0;
        for (int i = 0; i < CLIPS; i++)
            if (found[i]) n++;
        if (n >= CLIPS) {
            displaySuccess("Truth found!", true);
            break;
        }

        if (viewing) renderView(clipAt(selClip));
        else renderSearch();
        delay(16);
    }
}
