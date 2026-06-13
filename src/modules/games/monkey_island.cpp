#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

struct Duel {
    const char *insult;
    const char *correct;
    const char *wrong;
};

const Duel DUELS[] = {
    {"You fight like a dairy farmer!", "How appropriate. You fight like a cow!", "Your mother was a hamster."},
    {"I'm rubber, you're glue.", "Whatever you say bounces off me!", "I have a wooden leg named Smith."},
    {"You have the grace of a pig!", "At least I don't smell like one.", "My parrot knows more insults."},
    {"Never matched wits with me!", "Because yours are still in the box.", "I once owned a rubber chicken."},
    {"I'll skewer you like a kebab!", "Then I'll serve you with grog!", "My sword is made of cardboard."},
};
constexpr int NUM_DUELS = 5;

int duelRound = 0;
int wins = 0;
int lives = 3;
int choice = 0;
int duelIdx = 0;
bool swapped = false;
int playTop = 0;

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), bruceConfig.bgColor);

    tft.setTextColor(TFT_YELLOW, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(4, playTop + 4);
    tft.println("Insult Sword Fighting");

    tft.setTextColor(TFT_ORANGE, bruceConfig.bgColor);
    tft.setCursor(4, playTop + 22);
    tft.println("Pirate:");

    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setCursor(4, playTop + 36);
    tft.println(DUELS[duelIdx].insult);

    const char *opts[2] = {DUELS[duelIdx].correct, DUELS[duelIdx].wrong};
    if (swapped) {
        opts[0] = DUELS[duelIdx].wrong;
        opts[1] = DUELS[duelIdx].correct;
    }
    for (int i = 0; i < 2; i++) {
        int y = playTop + 70 + i * 28;
        uint16_t bg = i == choice ? TFT_NAVY : bruceConfig.bgColor;
        tft.fillRect(4, y, playW() - 8, 22, bg);
        tft.setTextColor(bruceConfig.priColor, bg);
        tft.setCursor(8, y + 6);
        tft.println(opts[i]);
    }

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Monkey %d/%d L%d", wins, NUM_DUELS, lives);
    drawControlHint();
}

} // namespace

void game_monkey_island() {
    wins = 0;
    lives = 3;
    duelRound = 0;
    choice = 0;
    duelIdx = 0;
    swapped = random(2) == 0;
    playTop = topBar() + 18;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedUp() && choice > 0) choice--;
        if (pressedDown() && choice < 1) choice++;

        if (pressedAction()) {
            bool correct = (choice == 0 && !swapped) || (choice == 1 && swapped);
            if (correct) {
                wins++;
                duelRound++;
                if (wins >= NUM_DUELS) {
                    render();
                    displayError("You Win!", true);
                    break;
                }
            } else {
                lives--;
                if (lives <= 0) {
                    render();
                    displayError("Game Over", true);
                    break;
                }
            }
            duelIdx = (duelIdx + 1) % NUM_DUELS;
            swapped = random(2) == 0;
            choice = 0;
            waitRelease();
        }

        render();
        delay(16);
    }
}
