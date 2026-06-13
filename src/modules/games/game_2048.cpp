#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int SIZE = 4;
uint16_t grid[SIZE][SIZE];
int score = 0;
int cell = 0;
int ox = 0;
int oy = 0;

bool slideLeft() {
    bool moved = false;
    for (int y = 0; y < SIZE; y++) {
        int write = 0;
        uint16_t last = 0;
        for (int x = 0; x < SIZE; x++) {
            if (!grid[y][x]) continue;
            if (last && last == grid[y][x]) {
                grid[y][write - 1] *= 2;
                score += grid[y][write - 1];
                grid[y][x] = 0;
                moved = true;
            } else {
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
        uint16_t last = 0;
        for (int x = SIZE - 1; x >= 0; x--) {
            if (!grid[y][x]) continue;
            if (last && last == grid[y][x]) {
                grid[y][write + 1] *= 2;
                score += grid[y][write + 1];
                grid[y][x] = 0;
                moved = true;
            } else {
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
        uint16_t last = 0;
        for (int y = 0; y < SIZE; y++) {
            if (!grid[y][x]) continue;
            if (last && last == grid[y][x]) {
                grid[write - 1][x] *= 2;
                score += grid[write - 1][x];
                grid[y][x] = 0;
                moved = true;
            } else {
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
        uint16_t last = 0;
        for (int y = SIZE - 1; y >= 0; y--) {
            if (!grid[y][x]) continue;
            if (last && last == grid[y][x]) {
                grid[write + 1][x] *= 2;
                score += grid[write + 1][x];
                grid[y][x] = 0;
                moved = true;
            } else {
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
    uint16_t tmp[SIZE][SIZE];
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) tmp[x][y] = grid[y][x];
    memcpy(grid, tmp, sizeof(grid));
}

void reverseRows() {
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE / 2; x++) {
            uint16_t t = grid[y][x];
            grid[y][x] = grid[y][SIZE - 1 - x];
            grid[y][SIZE - 1 - x] = t;
        }
}

void reverseCols() {
    for (int x = 0; x < SIZE; x++)
        for (int y = 0; y < SIZE / 2; y++) {
            uint16_t t = grid[y][x];
            grid[y][x] = grid[SIZE - 1 - y][x];
            grid[SIZE - 1 - y][x] = t;
        }
}

bool moveLeft() { return slideLeft(); }
bool moveRight() { return slideRight(); }
bool moveUp() { return slideUp(); }
bool moveDown() { return slideDown(); }

uint16_t tileColor(uint16_t v) {
    switch (v) {
        case 2: return TFT_DARKGREY;
        case 4: return TFT_LIGHTGREY;
        case 8: return TFT_ORANGE;
        case 16: return TFT_YELLOW;
        case 32: return TFT_GREEN;
        case 64: return TFT_CYAN;
        case 128: return TFT_BLUE;
        case 256: return TFT_MAGENTA;
        case 512: return TFT_RED;
        default: return bruceConfig.priColor;
    }
}

void spawnTile() {
    int empty[SIZE * SIZE];
    int count = 0;
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++)
            if (!grid[y][x]) empty[count++] = y * SIZE + x;
    if (!count) return;
    int pick = empty[random(count)];
    grid[pick / SIZE][pick % SIZE] = random(10) < 9 ? 2 : 4;
}

bool canMove() {
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) {
            if (!grid[y][x]) return true;
            if (x + 1 < SIZE && grid[y][x] == grid[y][x + 1]) return true;
            if (y + 1 < SIZE && grid[y][x] == grid[y + 1][x]) return true;
        }
    return false;
}

bool won() {
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++)
            if (grid[y][x] >= 2048) return true;
    return false;
}

void drawTile(int x, int y, uint16_t v) {
    int px = ox + x * cell;
    int py = oy + y * cell;
    tft.fillRoundRect(px, py, cell - 2, cell - 2, 4, tileColor(v));
    if (v) {
        tft.setTextColor(TFT_WHITE, tileColor(v));
        tft.setTextSize(v >= 1000 ? FP : FM);
        tft.setCursor(px + cell / 4, py + cell / 3);
        tft.print(v);
    }
}

void render() {
    tft.fillRect(0, topBar(), playW(), playH(), bruceConfig.bgColor);
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) drawTile(x, y, grid[y][x]);
    drawHud("2048", score);
}

} // namespace

void game_2048() {
    memset(grid, 0, sizeof(grid));
    score = 0;
    cell = min((playW() - 8) / SIZE, (playH() - 24) / SIZE);
    if (cell < 20) cell = 20;
    ox = (playW() - SIZE * cell) / 2;
    oy = topBar() + 18 + (playH() - 18 - SIZE * cell) / 2;

    tft.fillScreen(bruceConfig.bgColor);
    spawnTile();
    spawnTile();
    render();

    while (true) {
        if (exitRequested()) break;

        bool moved = false;
        if (pressedLeft()) moved = moveLeft();
        else if (pressedRight()) moved = moveRight();
        else if (pressedUp()) moved = moveUp();
        else if (pressedDown()) moved = moveDown();

        if (moved) {
            spawnTile();
            render();
            waitRelease();
            if (won()) {
                displaySuccess("You win!", true);
                break;
            }
            if (!canMove()) {
                displayError("Game Over", true);
                break;
            }
        }
        delay(16);
    }
}
