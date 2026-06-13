#pragma once

#include "core/display.h"
#include "core/mykeyboard.h"
#include "game_scores.h"
#include <globals.h>

namespace game {

#if defined(HAS_ENCODER) && !defined(HAS_KEYBOARD)
#define GAME_ENCODER_INPUT 1
#endif

inline int topBar() { return STATUS_BAR_HEIGHT; }
inline int playH() {
    int h = tftHeight - topBar();
#if defined(GAME_ENCODER_INPUT)
    h -= 10;
#endif
    return h;
}
inline int playW() { return tftWidth; }

inline int hudHeight() { return 14; }

#if defined(GAME_ENCODER_INPUT)

inline bool selHeld() { return digitalRead(SEL_BTN) == BTN_ACT; }

struct InputSnap {
    bool up;
    bool down;
    bool left;
    bool right;
    bool action;
    bool exit;
    unsigned long ms;
};

inline InputSnap &inputSnap() {
    static InputSnap s = {};
    unsigned long now = millis();
    if (s.ms == now) return s;

    s.ms = now;
    s.up = s.down = s.left = s.right = s.action = s.exit = false;
    s.exit = check(EscPress);

    bool hold = selHeld();
    bool prev = check(PrevPress);
    bool next = check(NextPress);
    bool sel = check(SelPress);

    if (prev) {
        if (hold) s.up = true;
        else s.left = true;
    }
    if (next) {
        if (hold) s.down = true;
        else s.right = true;
    }
    if (sel && !prev && !next) s.action = true;

    return s;
}

inline bool pressedUp() { return inputSnap().up; }
inline bool pressedDown() { return inputSnap().down; }
inline bool pressedLeft() { return inputSnap().left; }
inline bool pressedRight() { return inputSnap().right; }
inline bool pressedAction() { return inputSnap().action; }

#else

inline bool pressedUp() { return check(UpPress); }
inline bool pressedDown() { return check(DownPress); }
inline bool pressedLeft() { return check(PrevPress); }
inline bool pressedRight() { return check(NextPress); }
inline bool pressedAction() { return check(SelPress); }

#endif

inline void waitRelease() {
#if defined(GAME_ENCODER_INPUT)
    while (selHeld()
#ifdef T_EMBED_1101
           || digitalRead(BK_BTN) == BTN_ACT
#endif
    ) {
        yield();
    }
    delay(40);
#else
    while (pressedUp() || pressedDown() || pressedLeft() || pressedRight() || pressedAction() || pressedExit()) {
        yield();
    }
#endif
}

inline bool pressedExit() { return check(EscPress); }

inline bool exitRequested() { return pressedExit(); }

inline void drawControlHint() {
#if defined(GAME_ENCODER_INPUT)
    tft.fillRect(0, tftHeight - 10, playW(), 10, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, tftHeight - 9);
    tft.print("Enc:L/R Sel+Enc:U/D Sel act Back:quit");
#endif
}

inline void drawHud(const char *title, int score) {
    tft.fillRect(0, topBar(), playW(), hudHeight(), bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("%s  %d", title, score);
    drawControlHint();
}

inline void reportBest(const char *gameId, int score) { gameScores::reportBest(gameId, score); }

} // namespace game
