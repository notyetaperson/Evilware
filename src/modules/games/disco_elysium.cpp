#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

struct Choice {
    const char *text;
    int skill;
    int next;
};

struct Node {
    const char *line;
    Choice opts[3];
    int optCount;
};

const Node nodes[] = {
    {"You wake with no memory. A hangover skill screams.", {{"Investigate body", 0, 1}, {"Ignore it", 1, 2}, {"Ask around", 2, 3}}, 3},
    {"The corpse lies behind the tree. Logic says examine.", {{"Check pockets", 0, 4}, {"Look for witnesses", 2, 5}}, 2},
    {"You stumble into a bar. The bartender squints.", {{"Order water", 1, 5}, {"Flash badge", 2, 5}}, 2},
    {"A passerby mentions a red scarf near the pier.", {{"Go to pier", 2, 5}, {"Doubts everything", 1, 4}}, 2},
    {"Clue: torn ticket stub. Drama feels guilty.", {{"Confront suspect", 0, 5}, {"Collect more", 2, 5}}, 2},
    {"Case closed: tragic accident, not murder.", {{"Reflect", 1, -1}}, 1},
};

int nodeIdx = 0;
int sel = 0;
int logic = 2, drama = 2, encyclopedia = 2;
bool done = false;

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, 0x3186);

    const Node &n = nodes[nodeIdx];
    tft.setTextColor(TFT_WHITE, 0x3186);
    tft.setTextSize(FP);
    tft.setCursor(4, topBar() + 20);
    tft.print(n.line);

    for (int i = 0; i < n.optCount; i++) {
        int y = topBar() + 60 + i * 18;
        uint16_t bg = i == sel ? TFT_YELLOW : 0x4208;
        uint16_t fg = i == sel ? TFT_BLACK : TFT_WHITE;
        tft.fillRect(4, y, playW() - 8, 16, bg);
        tft.setTextColor(fg, bg);
        tft.setCursor(8, y + 4);
        tft.print(n.opts[i].text);
    }

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Disco L%d D%d E%d", logic, drama, encyclopedia);
    drawControlHint();
}

} // namespace

void game_disco_elysium() {
    nodeIdx = 0;
    sel = 0;
    logic = drama = encyclopedia = 2;
    done = false;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        const Node &n = nodes[nodeIdx];
        if (pressedUp()) sel = max(0, sel - 1);
        if (pressedDown()) sel = min(n.optCount - 1, sel + 1);

        if (pressedAction()) {
            Choice c = n.opts[sel];
            if (c.skill == 0) logic++;
            else if (c.skill == 1) drama++;
            else encyclopedia++;

            if (c.next < 0) {
                done = true;
                displaySuccess("Thought complete", true);
                break;
            }
            nodeIdx = c.next;
            sel = 0;
            waitRelease();
        }

        render();
        delay(16);
    }
}
