#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int SIZE = 4;
uint8_t grid[SIZE][SIZE];
int score = 0;
int cell = 0;
int ox = 0;
int oy = 0;

bool canMerge(uint8_t a, uint8_t b) {
    if (!a || !b) return false;
    if (a == b && a >= 3) return true;
    return (a == 1 && b == 2) || (a == 2 && b == 1);
}

uint8_t mergeVal(uint8_t a, uint8_t b) {
    if (a == b) return a + b;
    return 3;
}

uint16_t tileColor(uint8_t v) {
    switch (v) {
    case 1: return 0xC618;
    case 2: return 0x4A69;
    case 3: return 0x07FF;
    case 6: return 0x07E0;
    case 12: return 0xFFE0;
    case 24: return 0xFD20;
    case 48: return 0xF800;
    default: return 0x632C;
    }
}

void spawnTile() {
    int empties[SIZE * SIZE];
    int n = 0;
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++)
            if (!grid[y][x]) empties[n++] = y * SIZE + x;
    if (!n) return;
    int pick = empties[random(n)];
    grid[pick / SIZE][pick % SIZE] = random(10) < 7 ? 1 : 2;
}

bool slideLeft() {
    bool moved = false;
    for (int y = 0; y < SIZE; y++) {
        int write = 0;
        uint8_t last = 0;
        bool merged = false;
        for (int x = 0; x < SIZE; x++) {
            if (!grid[y][x]) continue;
            if (!merged && last && canMerge(last, grid[y][x])) {
                grid[y][write - 1] = mergeVal(last, grid[y][x]);
                score += grid[y][write - 1];
                grid[y][x] = 0;
                moved = true;
                merged = true;
                last = 0;
            } else {
                merged = false;
                if (write != x) {
                    grid[y][write] = grid[y][x];
                    grid[y][x] = 0;
                    moved = true;
                }
                last = grid[y][write];
                write++;
            }
        }
    }
    return moved;
}

bool slideRight() {
    bool moved = false;
    for (int y = 0; y < SIZE; y++) {
        int write = SIZE - 1;
        uint8_t last = 0;
        bool merged = false;
        for (int x = SIZE - 1; x >= 0; x--) {
            if (!grid[y][x]) continue;
            if (!merged && last && canMerge(last, grid[y][x])) {
                grid[y][write + 1] = mergeVal(last, grid[y][x]);
                score += grid[y][write + 1];
                grid[y][x] = 0;
                moved = true;
                merged = true;
                last = 0;
            } else {
                merged = false;
                if (write != x) {
                    grid[y][write] = grid[y][x];
                    grid[y][x] = 0;
                    moved = true;
                }
                last = grid[y][write];
                write--;
            }
        }
    }
    return moved;
}

bool slideUp() {
    bool moved = false;
    for (int x = 0; x < SIZE; x++) {
        int write = 0;
        uint8_t last = 0;
        bool merged = false;
        for (int y = 0; y < SIZE; y++) {
            if (!grid[y][x]) continue;
            if (!merged && last && canMerge(last, grid[y][x])) {
                grid[write - 1][x] = mergeVal(last, grid[y][x]);
                score += grid[write - 1][x];
                grid[y][x] = 0;
                moved = true;
                merged = true;
                last = 0;
            } else {
                merged = false;
                if (write != y) {
                    grid[write][x] = grid[y][x];
                    grid[y][x] = 0;
                    moved = true;
                }
                last = grid[write][x];
                write++;
            }
        }
    }
    return moved;
}

bool slideDown() {
    bool moved = false;
    for (int x = 0; x < SIZE; x++) {
        int write = SIZE - 1;
        uint8_t last = 0;
        bool merged = false;
        for (int y = SIZE - 1; y >= 0; y--) {
            if (!grid[y][x]) continue;
            if (!merged && last && canMerge(last, grid[y][x])) {
                grid[write + 1][x] = mergeVal(last, grid[y][x]);
                score += grid[write + 1][x];
                grid[y][x] = 0;
                moved = true;
                merged = true;
                last = 0;
            } else {
                merged = false;
                if (write != y) {
                    grid[write][x] = grid[y][x];
                    grid[y][x] = 0;
                    moved = true;
                }
                last = grid[write][x];
                write--;
            }
        }
    }
    return moved;
}

void transpose() {
    uint8_t tmp[SIZE][SIZE];
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) tmp[x][y] = grid[y][x];
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) grid[y][x] = tmp[y][x];
}

void reverseRows() {
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE / 2; x++) {
            uint8_t t = grid[y][x];
            grid[y][x] = grid[y][SIZE - 1 - x];
            grid[y][SIZE - 1 - x] = t;
        }
}

bool move(bool up, bool down, bool left, bool right) {
    bool moved = false;
    if (left) moved = slideLeft();
    else if (right) {
        reverseRows();
        moved = slideLeft();
        reverseRows();
    } else if (up) {
        transpose();
        moved = slideLeft();
        transpose();
    } else if (down) {
        transpose();
        reverseRows();
        moved = slideLeft();
        reverseRows();
        transpose();
    }
    if (moved) spawnTile();
    return moved;
}

bool canMove() {
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) {
            if (!grid[y][x]) return true;
            uint8_t v = grid[y][x];
            if (x + 1 < SIZE && canMerge(v, grid[y][x + 1])) return true;
            if (y + 1 < SIZE && canMerge(v, grid[y + 1][x])) return true;
        }
    return false;
}

void render() {
    tft.fillRect(ox - 4, oy - 4, cell * SIZE + 8, cell * SIZE + 8, 0x4A69);
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) {
            int sx = ox + x * cell;
            int sy = oy + y * cell;
            tft.fillRect(sx + 1, sy + 1, cell - 2, cell - 2, 0x632C);
            if (!grid[y][x]) continue;
            uint16_t c = tileColor(grid[y][x]);
            tft.fillRoundRect(sx + 3, sy + 3, cell - 6, cell - 6, 4, c);
            tft.setTextColor(TFT_WHITE, c);
            tft.setTextSize(grid[y][x] >= 12 ? 1 : FP);
            int tw = grid[y][x] >= 10 ? 12 : 6;
            tft.setCursor(sx + cell / 2 - tw / 2, sy + cell / 2 - 4);
            tft.print(grid[y][x]);
        }
    drawHud("Threes!", score);
}

void initGrid() {
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) grid[y][x] = 0;
    spawnTile();
    spawnTile();
}

} // namespace

void game_threes() {
    score = 0;
    cell = min((playW() - 16) / SIZE, (playH() - 50) / SIZE);
    ox = (playW() - cell * SIZE) / 2;
    oy = topBar() + 22;

    initGrid();
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        bool acted = false;
        if (pressedLeft()) {
            acted = move(false, false, true, false);
            waitRelease();
        } else if (pressedRight()) {
            acted = move(false, false, false, true);
            waitRelease();
        } else if (pressedUp()) {
            acted = move(true, false, false, false);
            waitRelease();
        } else if (pressedDown()) {
            acted = move(false, true, false, false);
            waitRelease();
        }

        if (acted && !canMove()) {
            render();
            displayError("No moves!", true);
            break;
        }

        render();
        delay(16);
    }
}
