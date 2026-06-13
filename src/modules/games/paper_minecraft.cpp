#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

constexpr int MW = 64;
constexpr int MH = 14;

enum : uint8_t {
    AIR = 0,
    GRASS,
    DIRT,
    STONE,
    WOOD,
    LEAVES,
    PLANK,
    BEDROCK,
    NUM_BLOCKS
};

const uint16_t BLOCK_COL[NUM_BLOCKS] = {
    0, TFT_GREEN, TFT_BROWN, TFT_DARKGREY, TFT_MAROON, TFT_DARKGREEN, 0xFD20, TFT_NAVY
};

const char *BLOCK_NAME[] = {"", "Gr", "Di", "St", "Wd", "Lf", "Pl", ""};

uint8_t world[MH][MW];
int inventory[NUM_BLOCKS];
int hotbar = DIRT;
float px = 0, py = 0;
float vx = 0, vy = 0;
bool onGround = false;
bool facingRight = true;
int camX = 0;
int cell = 8;
int oy = 0;
int blocksMined = 0;

bool solid(int x, int y) {
    if (x < 0 || y < 0 || x >= MW || y >= MH) return y >= MH || y < 0;
    return world[y][x] != AIR && world[y][x] != LEAVES;
}

bool leaf(int x, int y) {
    if (x < 0 || y < 0 || x >= MW || y >= MH) return false;
    return world[y][x] == LEAVES;
}

void plantTree(int tx, int groundY) {
    if (tx < 2 || tx >= MW - 2 || groundY < 4) return;
    for (int h = 0; h < 4; h++)
        if (groundY - 1 - h >= 0) world[groundY - 1 - h][tx] = WOOD;
    for (int dy = -5; dy <= -2; dy++)
        for (int dx = -2; dx <= 2; dx++) {
            int x = tx + dx;
            int y = groundY + dy;
            if (x >= 0 && x < MW && y >= 0 && y < MH && world[y][x] == AIR) world[y][x] = LEAVES;
        }
}

void generateWorld() {
    memset(world, AIR, sizeof(world));
    for (int x = 0; x < MW; x++) {
        int surface = MH - 4 - (int)(2 * sin(x * 0.22f) + 1.5f * sin(x * 0.07f));
        if (surface < 4) surface = 4;
        if (surface > MH - 3) surface = MH - 3;
        for (int y = surface; y < MH; y++) {
            if (y == surface) world[y][x] = GRASS;
            else if (y < surface + 4) world[y][x] = DIRT;
            else if (y < MH - 1) world[y][x] = STONE;
            else world[y][x] = BEDROCK;
        }
        if (x > 4 && x < MW - 4 && random(100) < 8) plantTree(x, surface);
    }
    for (int y = 0; y < MH - 6; y++)
        for (int x = 0; x < 8; x++) world[y][x] = AIR;
}

void targetCell(int &tx, int &ty) {
    tx = (int)(px + cell / 2) / cell + (facingRight ? 1 : -1);
    ty = (int)(py + cell / 2) / cell;
    if (ty < 0) ty = 0;
    if (ty >= MH) ty = MH - 1;
}

void interact() {
    int tx, ty;
    targetCell(tx, ty);
    if (tx < 0 || tx >= MW) return;

    uint8_t b = world[ty][tx];
    if (b != AIR && b != BEDROCK) {
        world[ty][tx] = AIR;
        inventory[b]++;
        blocksMined++;
        return;
    }

    if (b == AIR && inventory[hotbar] > 0) {
        world[ty][tx] = (uint8_t)hotbar;
        inventory[hotbar]--;
    }
}

void cycleHotbar(int dir) {
    int slot = hotbar;
    for (int i = 0; i < NUM_BLOCKS; i++) {
        slot += dir;
        if (slot < GRASS) slot = PLANK;
        if (slot > PLANK) slot = GRASS;
        if (slot == GRASS || slot == DIRT || slot == STONE || slot == WOOD || slot == PLANK) {
            hotbar = slot;
            return;
        }
    }
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, TFT_SKYBLUE);

    int startCol = camX / cell;
    int endCol = startCol + playW() / cell + 2;
    for (int y = 0; y < MH; y++)
        for (int x = startCol; x <= endCol && x < MW; x++) {
            if (x < 0) continue;
            uint8_t b = world[y][x];
            if (b == AIR) continue;
            int sx = x * cell - camX;
            int sy = oy + y * cell;
            tft.fillRect(sx, sy, cell, cell, BLOCK_COL[b]);
            if (b == GRASS)
                tft.drawFastHLine(sx, sy, cell, TFT_DARKGREEN);
            else if (b == STONE)
                tft.drawPixel(sx + cell / 2, sy + cell / 2, TFT_LIGHTGREY);
        }

    int sx = (int)px - camX;
    int sy = oy + (int)py;
    uint16_t skin = 0xFDC4;
    tft.fillRect(sx + 2, sy - cell + 2, cell - 4, cell - 2, 0x0400);
    tft.fillRect(sx + 2, sy + 2, cell - 4, cell - 2, 0x001F);
    tft.fillRect(sx + (facingRight ? cell - 4 : 0), sy, 4, cell, skin);

    int tx, ty;
    targetCell(tx, ty);
    int hx = tx * cell - camX;
    int hy = oy + ty * cell;
    if (hx >= -cell && hx < playW()) tft.drawRect(hx, hy, cell, cell, TFT_WHITE);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("PaperMC %d", blocksMined);

    for (int i = 0; i < 5; i++) {
        int slots[] = {GRASS, DIRT, STONE, WOOD, PLANK};
        int bx = playW() - 58 + i * 11;
        int slot = slots[i];
        uint16_t bg = slot == hotbar ? TFT_WHITE : bruceConfig.bgColor;
        tft.fillRect(bx, topBar() + 2, 9, 9, bg);
        tft.fillRect(bx + 1, topBar() + 3, 7, 7, BLOCK_COL[slot]);
        if (inventory[slot] > 0) {
            tft.setTextColor(TFT_WHITE, bg);
            tft.setCursor(bx + 2, topBar() + 3);
            tft.print(inventory[slot] > 9 ? 9 : inventory[slot]);
        }
    }

#if defined(GAME_ENCODER_INPUT)
    tft.fillRect(0, tftHeight - 10, playW(), 10, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, tftHeight - 9);
    tft.print("Enc:walk Sel+Enc:jump/hotbar Sel:mine/plc");
#endif
}

bool collide(float nx, float ny) {
    int x0 = (int)nx / cell;
    int x1 = (int)(nx + cell - 1) / cell;
    int y0 = (int)ny / cell;
    int y1 = (int)(ny + cell - 1) / cell;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++)
            if (solid(x, y)) return true;
    return false;
}

} // namespace

void game_paper_minecraft() {
    cell = 8;
    oy = topBar() + 18;
    blocksMined = 0;
    memset(inventory, 0, sizeof(inventory));
    inventory[DIRT] = 8;
    inventory[WOOD] = 4;
    hotbar = DIRT;

    generateWorld();

    px = 3 * cell;
    py = 0;
    for (int y = 0; y < MH; y++)
        if (world[y][(int)px / cell] != AIR) {
            py = (y - 1) * cell;
            break;
        }
    vx = vy = 0;
    onGround = true;
    facingRight = true;
    camX = 0;

    tft.fillScreen(bruceConfig.bgColor);
    render();

    unsigned long lastMine = 0;

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) {
            vx = -1.8f;
            facingRight = false;
        } else if (pressedRight()) {
            vx = 1.8f;
            facingRight = true;
        } else {
            vx *= 0.6f;
        }

        if (pressedUp() && onGround) {
            vy = -5.2f;
            onGround = false;
        }

        if (pressedDown()) cycleHotbar(1);

        if (pressedAction()) {
            if (millis() - lastMine > 180) {
                interact();
                lastMine = millis();
                waitRelease();
            }
        }

        vy += 0.28f;
        float nx = px + vx;
        float ny = py + vy;

        if (!collide(nx, py)) px = nx;
        else vx = 0;

        if (!collide(px, ny)) {
            py = ny;
            onGround = false;
        } else if (vy > 0) {
            int footY = (int)(ny + cell) / cell;
            py = footY * cell - cell;
            vy = 0;
            onGround = true;
        } else {
            py = (int)(ny / cell + 1) * cell;
            vy = 0;
        }

        if (py > MH * cell) {
            px = 3 * cell;
            py = 0;
            for (int y = 0; y < MH; y++)
                if (world[y][3] != AIR) py = (y - 1) * cell;
            vy = 0;
        }

        int targetCam = (int)px - playW() / 3;
        if (targetCam < 0) targetCam = 0;
        if (targetCam > MW * cell - playW()) targetCam = MW * cell - playW();
        camX += (targetCam - camX) / 3;

        render();
        delay(16);
    }
}
