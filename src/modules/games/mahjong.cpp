#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int COLS = 6;
constexpr int ROWS = 4;
constexpr int COUNT = COLS * ROWS;

struct Tile {
    int type;
    bool removed;
};

Tile tiles[COUNT];
int cursor = 0;
int selA = -1;
int score = 0;
int cell = 0;
int ox = 0, oy = 0;

uint16_t tileColor(int t) {
    static const uint16_t colors[] = {
        TFT_RED, TFT_GREEN, TFT_BLUE, TFT_YELLOW, TFT_CYAN, TFT_MAGENTA,
        TFT_ORANGE, TFT_WHITE, TFT_PINK, TFT_BROWN, TFT_DARKGREY, TFT_LIGHTGREY
    };
    if (t >= 0 && t < 12) return colors[t];
    return TFT_WHITE;
}

void layoutTiles() {
    int types[COUNT];
    for (int i = 0; i < COUNT / 2; i++) {
        types[i * 2] = i % 12;
        types[i * 2 + 1] = i % 12;
    }
    for (int i = COUNT - 1; i > 0; i--) {
        int j = random(i + 1);
        int t = types[i];
        types[i] = types[j];
        types[j] = t;
    }
    for (int i = 0; i < COUNT; i++) {
        tiles[i].type = types[i];
        tiles[i].removed = false;
    }
}

int remaining() {
    int n = 0;
    for (int i = 0; i < COUNT; i++)
        if (!tiles[i].removed) n++;
    return n;
}

void render() {
    for (int i = 0; i < COUNT; i++) {
        if (tiles[i].removed) continue;
        int x = i % COLS;
        int y = i / COLS;
        int sx = ox + x * cell;
        int sy = oy + y * cell;
        uint16_t c = tileColor(tiles[i].type);
        tft.fillRoundRect(sx, sy, cell - 2, cell - 2, 3, c);
        if (i == cursor) tft.drawRoundRect(sx, sy, cell - 2, cell - 2, 3, TFT_WHITE);
        if (i == selA) tft.drawRoundRect(sx + 1, sy + 1, cell - 4, cell - 4, 2, TFT_YELLOW);
    }
    drawHud("Mahjong", score);
}

} // namespace

void game_mahjong() {
    score = 0;
    selA = -1;
    cursor = 0;
    cell = min((playW() - 8) / COLS, (playH() - 24) / ROWS);
    if (cell < 14) cell = 14;
    ox = (playW() - COLS * cell) / 2;
    oy = topBar() + 20 + (playH() - 24 - ROWS * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    layoutTiles();
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) {
            do { cursor = (cursor - 1 + COUNT) % COUNT; } while (tiles[cursor].removed);
        }
        if (pressedRight()) {
            do { cursor = (cursor + 1) % COUNT; } while (tiles[cursor].removed);
        }
        if (pressedUp()) {
            int c = cursor % COLS;
            int r = cursor / COLS;
            if (r > 0) {
                cursor = (r - 1) * COLS + c;
                if (tiles[cursor].removed) cursor = (r)*COLS + c;
            }
        }
        if (pressedDown()) {
            int c = cursor % COLS;
            int r = cursor / COLS;
            if (r < ROWS - 1) {
                cursor = (r + 1) * COLS + c;
                if (tiles[cursor].removed) cursor = (r)*COLS + c;
            }
        }

        if (pressedAction()) {
            if (selA < 0) selA = cursor;
            else if (selA == cursor) selA = -1;
            else if (tiles[selA].type == tiles[cursor].type) {
                tiles[selA].removed = true;
                tiles[cursor].removed = true;
                selA = -1;
                score += 20;
                while (cursor < COUNT && tiles[cursor].removed) cursor++;
            } else selA = cursor;
            waitRelease();

            if (remaining() == 0) {
                render();
                displaySuccess("Cleared!", true);
                break;
            }
        }

        render();
        delay(16);
    }
}
