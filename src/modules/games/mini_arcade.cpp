#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

// --- Reaction -----------------------------------------------------------
void game_reaction_impl() {
    int best = 9999;
    int round = 0;
    const int maxRounds = 5;

    tft.fillScreen(bruceConfig.bgColor);
    drawHud("Reaction", 0);

    while (round < maxRounds) {
        if (exitRequested()) break;

        tft.fillRect(0, topBar() + 14, playW(), playH() - 14, TFT_RED);
        tft.setTextColor(TFT_WHITE, TFT_RED);
        tft.setTextSize(FM);
        tft.setCursor(playW() / 2 - 30, tftHeight / 2 - 8);
        tft.print("Wait...");

        unsigned long waitMs = 1500 + random(2500);
        unsigned long startWait = millis();
        bool early = false;
        while (millis() - startWait < waitMs) {
            if (exitRequested()) return;
            if (pressedAction() || pressedLeft() || pressedRight()) {
                early = true;
                break;
            }
            delay(10);
        }

        if (early) {
            tft.fillScreen(bruceConfig.bgColor);
            tft.setTextColor(TFT_RED, bruceConfig.bgColor);
            tft.setCursor(10, tftHeight / 2);
            tft.print("Too early!");
            waitRelease();
            delay(700);
            round++;
            drawHud("Reaction", best < 9999 ? best : 0);
            continue;
        }

        tft.fillRect(0, topBar() + 14, playW(), playH() - 14, TFT_GREEN);
        tft.setTextColor(TFT_BLACK, TFT_GREEN);
        tft.setCursor(playW() / 2 - 24, tftHeight / 2 - 8);
        tft.print("GO!");
        unsigned long go = millis();

        while (true) {
            if (exitRequested()) return;
            if (pressedAction() || pressedLeft() || pressedRight() || pressedUp() || pressedDown()) {
                int ms = (int)(millis() - go);
                if (ms < best) best = ms;
                tft.fillScreen(bruceConfig.bgColor);
                tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
                tft.setCursor(10, tftHeight / 2 - 10);
                tft.printf("%d ms", ms);
                waitRelease();
                delay(700);
                round++;
                break;
            }
            delay(1);
        }
        drawHud("Reaction", best < 9999 ? best : 0);
    }

    if (best < 9999) reportBest("reaction", 10000 - best);
}

// --- Whack-a-mole -------------------------------------------------------
constexpr int WHACK_HOLES = 9;

void game_whack_impl() {
    int score = 0;
    int lives = 3;
    int active = -1;
    unsigned long moleUntil = 0;
    unsigned long nextMole = millis() + 400;
    int cell = min((playW() - 16) / 3, (playH() - 40) / 3);
    if (cell < 14) cell = 14;
    int ox = (playW() - cell * 3) / 2;
    int oy = topBar() + 20 + (playH() - 30 - cell * 3) / 2;

    auto drawBoard = [&]() {
        tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
        for (int i = 0; i < WHACK_HOLES; i++) {
            int col = i % 3;
            int row = i / 3;
            int x = ox + col * cell;
            int y = oy + row * cell;
            tft.fillCircle(x + cell / 2, y + cell / 2, cell / 2 - 2, 0x3186);
            if (i == active) {
                tft.fillCircle(x + cell / 2, y + cell / 2 - 2, cell / 3, TFT_GREEN);
                tft.fillRect(x + cell / 2 - 4, y + cell / 2 + 2, 8, 6, TFT_GREEN);
            }
        }
        drawHud("Whack", score);
    };

    tft.fillScreen(bruceConfig.bgColor);
    drawBoard();

    while (lives > 0) {
        if (exitRequested()) break;
        unsigned long now = millis();

        if (now >= nextMole) {
            active = random(WHACK_HOLES);
            moleUntil = now + 550 + random(400);
            nextMole = moleUntil + 300 + random(500);
            drawBoard();
        }

        if (active >= 0 && now > moleUntil) {
            active = -1;
            lives--;
            drawBoard();
        }

        if (pressedAction() && active >= 0 && now <= moleUntil) {
            score += 10;
            active = -1;
            drawBoard();
            waitRelease();
        }
        delay(10);
    }

    reportBest("whack", score);
}

// --- 15-puzzle ----------------------------------------------------------
constexpr int SLIDE_N = 4;

void game_slide15_impl() {
    uint8_t tiles[SLIDE_N * SLIDE_N];
    int blank = SLIDE_N * SLIDE_N - 1;
    int moves = 0;
    int cell = min((playW() - 8) / SLIDE_N, (playH() - 30) / SLIDE_N);
    if (cell < 12) cell = 12;
    int ox = (playW() - cell * SLIDE_N) / 2;
    int oy = topBar() + 18 + (playH() - 24 - cell * SLIDE_N) / 2;

    for (int i = 0; i < SLIDE_N * SLIDE_N - 1; i++) tiles[i] = i + 1;
    tiles[blank] = 0;

    for (int s = 0; s < 120; s++) {
        int opts[4];
        int n = 0;
        int bx = blank % SLIDE_N;
        int by = blank / SLIDE_N;
        if (bx > 0) opts[n++] = blank - 1;
        if (bx < SLIDE_N - 1) opts[n++] = blank + 1;
        if (by > 0) opts[n++] = blank - SLIDE_N;
        if (by < SLIDE_N - 1) opts[n++] = blank + SLIDE_N;
        int pick = opts[random(n)];
        tiles[blank] = tiles[pick];
        tiles[pick] = 0;
        blank = pick;
    }

    auto solved = [&]() {
        for (int i = 0; i < SLIDE_N * SLIDE_N - 1; i++)
            if (tiles[i] != i + 1) return false;
        return tiles[blank] == 0;
    };

    auto render = [&]() {
        tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
        for (int i = 0; i < SLIDE_N * SLIDE_N; i++) {
            if (tiles[i] == 0) continue;
            int x = i % SLIDE_N;
            int y = i / SLIDE_N;
            tft.fillRoundRect(ox + x * cell + 2, oy + y * cell + 2, cell - 4, cell - 4, 4, bruceConfig.priColor);
            tft.setTextColor(bruceConfig.bgColor, bruceConfig.priColor);
            tft.setTextSize(cell > 28 ? FM : FP);
            tft.setCursor(ox + x * cell + cell / 2 - 4, oy + y * cell + cell / 2 - 4);
            tft.printf("%d", tiles[i]);
        }
        drawHud("Slide 15", moves);
    };

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        int dx = 0;
        int dy = 0;
        if (pressedLeft()) dx = -1;
        else if (pressedRight()) dx = 1;
        else if (pressedUp()) dy = -1;
        else if (pressedDown()) dy = 1;

        if (dx || dy) {
            int bx = blank % SLIDE_N;
            int by = blank / SLIDE_N;
            int tx = bx + dx;
            int ty = by + dy;
            if (tx >= 0 && tx < SLIDE_N && ty >= 0 && ty < SLIDE_N) {
                int ti = ty * SLIDE_N + tx;
                tiles[blank] = tiles[ti];
                tiles[ti] = 0;
                blank = ti;
                moves++;
                render();
                if (solved()) {
                    delay(400);
                    reportBest("slide15", 10000 - moves);
                    break;
                }
            }
            waitRelease();
        }
        delay(10);
    }
}

// --- Dodge rain ---------------------------------------------------------
void game_dodge_impl() {
    float px = playW() / 2.0f;
    int score = 0;
    constexpr int MAX_DROP = 10;
    struct Drop {
        float x, y;
        bool on;
    } drops[MAX_DROP];
    for (int i = 0; i < MAX_DROP; i++) drops[i].on = false;

    int ground = tftHeight - 22;
    unsigned long lastSpawn = 0;

    tft.fillScreen(bruceConfig.bgColor);

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) px -= 8;
        if (pressedRight()) px += 8;
        px = max(8.0f, min((float)playW() - 8, px));

        unsigned long now = millis();
        if (now - lastSpawn > 450) {
            lastSpawn = now;
            for (int i = 0; i < MAX_DROP; i++) {
                if (drops[i].on) continue;
                drops[i].x = random(playW() - 16) + 8;
                drops[i].y = topBar() + 16;
                drops[i].on = true;
                break;
            }
        }

        for (int i = 0; i < MAX_DROP; i++) {
            if (!drops[i].on) continue;
            drops[i].y += 4.5f;
            if (drops[i].y >= ground) {
                drops[i].on = false;
                score++;
            }
            if (abs((int)drops[i].x - (int)px) < 10 && drops[i].y >= ground - 12) {
                reportBest("dodge", score);
                tft.fillScreen(bruceConfig.bgColor);
                tft.setTextColor(TFT_RED, bruceConfig.bgColor);
                tft.setCursor(10, tftHeight / 2);
                tft.printf("Hit! %d", score);
                delay(1200);
                return;
            }
        }

        tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
        for (int i = 0; i < MAX_DROP; i++) {
            if (!drops[i].on) continue;
            tft.fillRect((int)drops[i].x - 4, (int)drops[i].y, 8, 12, TFT_ORANGE);
        }
        tft.fillTriangle((int)px - 10, ground, (int)px + 10, ground, (int)px, ground - 14, TFT_CYAN);
        drawHud("Dodge", score);
        delay(16);
    }
}

// --- Memory match -------------------------------------------------------
constexpr int MEM_PAIRS = 8;
constexpr int MEM_COLS = 4;
constexpr int MEM_ROWS = 4;

void game_memory_impl() {
    uint8_t cards[MEM_PAIRS * 2];
    bool shown[MEM_PAIRS * 2];
    int first = -1;
    int second = -1;
    int matched = 0;
    int tries = 0;
    int cursor = 0;
    unsigned long flipBack = 0;

    for (int i = 0; i < MEM_PAIRS; i++) {
        cards[i * 2] = (uint8_t)i;
        cards[i * 2 + 1] = (uint8_t)i;
    }
    for (int i = MEM_PAIRS * 2 - 1; i > 0; i--) {
        int j = random(i + 1);
        uint8_t t = cards[i];
        cards[i] = cards[j];
        cards[j] = t;
    }
    for (int i = 0; i < MEM_PAIRS * 2; i++) shown[i] = false;

    int cell = min((playW() - 8) / MEM_COLS, (playH() - 28) / MEM_ROWS);
    if (cell < 12) cell = 12;
    int ox = (playW() - cell * MEM_COLS) / 2;
    int oy = topBar() + 18;

    const uint16_t pairCol[MEM_PAIRS] = {
        TFT_RED, TFT_GREEN, TFT_BLUE, TFT_YELLOW, TFT_CYAN, TFT_MAGENTA, TFT_ORANGE, 0x7BE0
    };

    auto render = [&]() {
        tft.fillRect(0, topBar() + 14, playW(), playH() - 14, bruceConfig.bgColor);
        for (int i = 0; i < MEM_PAIRS * 2; i++) {
            int x = i % MEM_COLS;
            int y = i / MEM_COLS;
            int px = ox + x * cell;
            int py = oy + y * cell;
            bool faceUp = shown[i] || i == first || i == second;
            if (faceUp) {
                tft.fillRoundRect(px + 2, py + 2, cell - 4, cell - 4, 3, pairCol[cards[i] % MEM_PAIRS]);
            } else {
                tft.fillRoundRect(px + 2, py + 2, cell - 4, cell - 4, 3, bruceConfig.secColor);
                tft.drawRoundRect(px + 2, py + 2, cell - 4, cell - 4, 3, bruceConfig.priColor);
            }
            if (i == cursor) tft.drawRoundRect(px, py, cell, cell, 4, TFT_WHITE);
        }
        drawHud("Memory", tries);
    };

    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (matched < MEM_PAIRS) {
        if (exitRequested()) break;

        if (flipBack && millis() >= flipBack) {
            if (cards[first] != cards[second]) {
                shown[first] = false;
                shown[second] = false;
            } else {
                shown[first] = true;
                shown[second] = true;
                matched++;
            }
            first = -1;
            second = -1;
            flipBack = 0;
            render();
        }

        if (flipBack) {
            delay(10);
            continue;
        }

        if (pressedLeft() && cursor % MEM_COLS > 0) cursor--;
        else if (pressedRight() && cursor % MEM_COLS < MEM_COLS - 1) cursor++;
        else if (pressedUp() && cursor >= MEM_COLS) cursor -= MEM_COLS;
        else if (pressedDown() && cursor < MEM_PAIRS * 2 - MEM_COLS) cursor += MEM_COLS;

        if (pressedAction() && !shown[cursor] && cursor != first) {
            if (first < 0) {
                first = cursor;
                render();
            } else {
                second = cursor;
                tries++;
                render();
                flipBack = millis() + 650;
            }
            waitRelease();
        } else if (pressedLeft() || pressedRight() || pressedUp() || pressedDown()) {
            render();
            waitRelease();
        }
        delay(10);
    }

    if (matched >= MEM_PAIRS) reportBest("memory", 10000 - tries);
}

} // namespace

void game_reaction() { game_reaction_impl(); }
void game_whack() { game_whack_impl(); }
void game_slide15() { game_slide15_impl(); }
void game_dodge() { game_dodge_impl(); }
void game_memory() { game_memory_impl(); }
