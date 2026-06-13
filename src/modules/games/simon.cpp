#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MAX_SEQ = 32;
constexpr int NUM_PADS = 4;

uint8_t sequence[MAX_SEQ];
int seqLen = 1;
int step = 0;
int level = 1;
int phase = 0;
int litPad = -1;
unsigned long phaseStart = 0;
unsigned long litUntil = 0;
int cx = 0, cy = 0, padSize = 0;

const uint16_t COLORS[NUM_PADS] = {TFT_RED, TFT_GREEN, TFT_BLUE, TFT_YELLOW};
const uint16_t DIM[NUM_PADS] = {0x8800, 0x0400, 0x0010, 0x8400};

void layout() {
    padSize = min((playW() - 20) / 2, (playH() - 40) / 2);
    cx = playW() / 2;
    cy = topBar() + 18 + (playH() - 18) / 2;
}

void newSequence() {
    for (int i = 0; i < seqLen; i++) sequence[i] = random(NUM_PADS);
    step = 0;
    phase = 0;
    phaseStart = millis();
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);

    int positions[NUM_PADS][2] = {
        {cx, cy - padSize - 4},
        {cx + padSize + 4, cy},
        {cx, cy + padSize + 4},
        {cx - padSize - 4, cy},
    };

    for (int i = 0; i < NUM_PADS; i++) {
        int px = positions[i][0] - padSize / 2;
        int py = positions[i][1] - padSize / 2;
        uint16_t c = litPad == i ? COLORS[i] : DIM[i];
        tft.fillRoundRect(px, py, padSize, padSize, 6, c);
        tft.drawRoundRect(px, py, padSize, padSize, 6, TFT_DARKGREY);
    }

    drawHud("Simon", level);
}

int inputPad() {
    if (pressedUp()) return 0;
    if (pressedRight()) return 1;
    if (pressedDown()) return 2;
    if (pressedLeft()) return 3;
    return -1;
}

} // namespace

void game_simon() {
    level = 1;
    seqLen = 1;
    layout();
    tft.fillScreen(bruceConfig.bgColor);
    newSequence();
    render();

    while (true) {
        if (exitRequested()) break;

        unsigned long now = millis();

        if (phase == 0) {
            if (step < seqLen) {
                if (litPad < 0) {
                    litPad = sequence[step];
                    litUntil = now + 400;
                } else if (now > litUntil) {
                    litPad = -1;
                    step++;
                    phaseStart = now + 200;
                }
            } else if (now - phaseStart > 400) {
                step = 0;
                phase = 1;
            }
        } else {
            int pad = inputPad();
            if (pad >= 0) {
                litPad = pad;
                litUntil = now + 250;
                waitRelease();

                if (pad != sequence[step]) {
                    render();
                    displayError("Wrong!", true);
                    level = 1;
                    seqLen = 1;
                    newSequence();
                } else {
                    step++;
                    if (step >= seqLen) {
                        level++;
                        seqLen = min(MAX_SEQ, seqLen + 1);
                        newSequence();
                    }
                }
                litPad = -1;
            }
        }

        if (litPad >= 0 && phase == 0 && now > litUntil) litPad = -1;

        render();
        delay(16);
    }
}
