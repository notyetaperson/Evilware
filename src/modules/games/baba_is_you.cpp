#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int MW = 10;
constexpr int MH = 7;

enum Word : uint8_t {
    W_NONE = 0,
    W_BABA,
    W_IS,
    W_YOU,
    W_FLAG,
    W_WIN,
    W_WALL,
    W_STOP,
    W_ROCK,
    W_PUSH
};

enum Cell : uint8_t { C_EMPTY = 0, C_WALL, C_FLAG, C_BABA, C_ROCK };

uint8_t grid[MH][MW];
uint8_t words[MH][MW];
int cell = 0, ox = 0, oy = 0;
int level = 1;
int babaX = 0, babaY = 0;

bool babaIsYou = false;
bool flagIsWin = false;
bool wallIsStop = false;
bool rockIsPush = false;

const char *L1[MH] = {
    "..........",
    ".123......",
    "..........",
    ".4..5.....",
    ".6..6.....",
    ".7..8.....",
    "..........",
};

const char *L2[MH] = {
    "..........",
    ".9........",
    ".A........",
    "..........",
    "..b..c....",
    "..#..6....",
    ".....8....",
};

const char **levels[] = {L1, L2};
constexpr int NUM_LEVELS = 2;

Word mapWord(char c) {
    switch (c) {
    case '1': return W_BABA;
    case '2': return W_IS;
    case '3': return W_YOU;
    case '4': return W_WALL;
    case '5': return W_FLAG;
    case '6': return W_IS;
    case '7': return W_STOP;
    case '8': return W_WIN;
    case '9': return W_ROCK;
    case 'A': return W_PUSH;
    default: return W_NONE;
    }
}

void loadLevel(int idx) {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            words[y][x] = mapWord(levels[idx][y][x]);
            grid[y][x] = C_EMPTY;
        }

    if (idx == 0) {
        grid[5][2] = C_WALL;
        grid[5][3] = C_WALL;
        grid[4][6] = C_FLAG;
        grid[3][2] = C_BABA;
        babaX = 2;
        babaY = 3;
    } else {
        grid[5][2] = C_WALL;
        grid[4][2] = C_BABA;
        grid[4][6] = C_FLAG;
        grid[4][4] = C_ROCK;
        babaX = 2;
        babaY = 4;
    }
}

void parseRules() {
    babaIsYou = flagIsWin = wallIsStop = rockIsPush = false;
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW - 2; x++) {
            Word a = (Word)words[y][x], b = (Word)words[y][x + 1], c = (Word)words[y][x + 2];
            if (b != W_IS) continue;
            if (a == W_BABA && c == W_YOU) babaIsYou = true;
            if (a == W_FLAG && c == W_WIN) flagIsWin = true;
            if (a == W_WALL && c == W_STOP) wallIsStop = true;
            if (a == W_ROCK && c == W_PUSH) rockIsPush = true;
        }
}

bool isStop(uint8_t t) { return wallIsStop && t == C_WALL; }

bool blocked(int x, int y) {
    if (x < 0 || y < 0 || x >= MW || y >= MH) return true;
    uint8_t t = grid[y][x];
    if (t == C_EMPTY) return false;
    return isStop(t);
}

bool tryPush(int dx, int dy) {
    if (!babaIsYou) return false;
    int nx = babaX + dx, ny = babaY + dy;
    int rx = nx + dx, ry = ny + dy;
    if (blocked(nx, ny)) return false;

    if (grid[ny][nx] == C_ROCK && rockIsPush) {
        if (blocked(rx, ry)) return false;
        grid[ry][rx] = C_ROCK;
        grid[ny][nx] = C_EMPTY;
    } else if (grid[ny][nx] != C_EMPTY && grid[ny][nx] != C_FLAG) {
        return false;
    }

    grid[babaY][babaX] = C_EMPTY;
    grid[ny][nx] = C_BABA;
    babaX = nx;
    babaY = ny;
    return true;
}

void renderWord(int sx, int sy, Word w) {
    const char *txt = "??";
    uint16_t col = TFT_WHITE;
    switch (w) {
    case W_BABA: txt = "BA"; col = TFT_CYAN; break;
    case W_IS: txt = "IS"; break;
    case W_YOU: txt = "YU"; col = TFT_YELLOW; break;
    case W_FLAG: txt = "FL"; col = TFT_GREEN; break;
    case W_WIN: txt = "WN"; col = TFT_ORANGE; break;
    case W_WALL: txt = "WL"; break;
    case W_STOP: txt = "ST"; break;
    case W_ROCK: txt = "RK"; break;
    case W_PUSH: txt = "PS"; break;
    default: return;
    }
    tft.fillRect(sx, sy, cell, cell, 0x4208);
    tft.setTextColor(col, 0x4208);
    tft.setTextSize(1);
    tft.setCursor(sx + 2, sy + cell / 2 - 2);
    tft.print(txt);
}

void render() {
    parseRules();
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            int sx = ox + x * cell, sy = oy + y * cell;
            if (words[y][x]) {
                renderWord(sx, sy, (Word)words[y][x]);
                continue;
            }
            if (grid[y][x] == C_WALL) tft.fillRect(sx, sy, cell, cell, TFT_DARKGREY);
            else if (grid[y][x] == C_FLAG)
                tft.fillRect(sx + 4, sy + 4, cell - 8, cell - 8, TFT_GREEN);
            else if (grid[y][x] == C_ROCK)
                tft.fillCircle(sx + cell / 2, sy + cell / 2, cell / 3, 0x8410);
            else if (grid[y][x] == C_BABA)
                tft.fillRect(sx + 4, sy + 6, cell - 8, cell - 8, TFT_CYAN);
            else
                tft.fillRect(sx, sy, cell, cell, bruceConfig.bgColor);
        }
    drawHud("Baba", level);
}

} // namespace

void game_baba_is_you() {
    level = 1;
    cell = min((playW() - 4) / MW, (playH() - 30) / MH);
    if (cell < 12) cell = 12;
    ox = (playW() - MW * cell) / 2;
    oy = topBar() + 24;

    loadLevel(0);
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) tryPush(-1, 0);
        else if (pressedRight()) tryPush(1, 0);
        else if (pressedUp()) tryPush(0, -1);
        else if (pressedDown()) tryPush(0, 1);

        if (flagIsWin && grid[babaY][babaX] == C_FLAG) {
            if (level >= NUM_LEVELS) {
                render();
                displaySuccess("Baba win!", true);
                break;
            }
            level++;
            loadLevel(level - 1);
            displaySuccess("Level clear!", true);
        }

        render();
        delay(16);
    }
}
