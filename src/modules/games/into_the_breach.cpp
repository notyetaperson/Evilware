#include "games.h"
#include "game_common.h"

using namespace game;

namespace {

constexpr int GW = 8;
constexpr int GH = 8;

enum : uint8_t { EMPTY = 0, MECH, BUILD, ENEMY, ATTACK };

uint8_t grid[GH][GW];
int mx = 1, my = 6;
int turn = 1;
int cityHp = 5;
int cell = 0, ox = 0, oy = 0;

void loadTurn() {
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) grid[y][x] = EMPTY;
    grid[my][mx] = MECH;
    grid[2][6] = ATTACK;
    grid[3][6] = ATTACK;
    grid[4][5] = ENEMY;
    grid[1][7] = BUILD;
}

void render() {
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) {
            int sx = ox + x * cell, sy = oy + y * cell;
            uint16_t bg = grid[y][x] == BUILD ? TFT_RED : 0x3186;
            if (grid[y][x] == ATTACK) bg = 0xF800;
            tft.fillRect(sx, sy, cell, cell, bg);
            if (grid[y][x] == MECH) tft.fillRect(sx + 2, sy + 2, cell - 4, cell - 4, TFT_CYAN);
            if (grid[y][x] == ENEMY) tft.fillRect(sx + 2, sy + 2, cell - 4, cell - 4, TFT_GREEN);
        }

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Breach T%d City %d", turn, cityHp);
    drawControlHint();
}

bool tryMove(int dx, int dy) {
    int nx = mx + dx, ny = my + dy;
    if (nx < 0 || ny < 0 || nx >= GW || ny >= GH) return false;
    if (grid[ny][nx] == BUILD || grid[ny][nx] == ENEMY) return false;
    grid[my][mx] = EMPTY;
    mx = nx;
    my = ny;
    grid[my][mx] = MECH;
    return true;
}

void enemyTurn() {
    if (grid[4][5] == ENEMY) grid[3][5] = ATTACK;
    if (grid[3][6] == ATTACK && mx == 3 && my == 6) cityHp--;
    if (grid[2][6] == ATTACK && mx == 2 && my == 6) cityHp--;
    if (mx == 4 && my == 5 && grid[4][5] == ENEMY) grid[4][5] = EMPTY;
    turn++;
}

} // namespace

void game_into_the_breach() {
    turn = 1;
    cityHp = 5;
    cell = min((playW() - 8) / GW, (playH() - 30) / GH);
    if (cell < 10) cell = 10;
    ox = (playW() - GW * cell) / 2;
    oy = topBar() + 24;

    loadTurn();
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        bool moved = false;
        if (pressedLeft()) moved = tryMove(-1, 0);
        else if (pressedRight()) moved = tryMove(1, 0);
        else if (pressedUp()) moved = tryMove(0, -1);
        else if (pressedDown()) moved = tryMove(0, 1);

        if (moved) {
            enemyTurn();
            waitRelease();
        }

        if (cityHp <= 0) {
            displayError("City lost!", true);
            return;
        }
        if (turn > 6) {
            displaySuccess("Perfect!", true);
            break;
        }

        render();
        delay(16);
    }
}
