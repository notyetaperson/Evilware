#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

enum Tile : uint8_t {
    T_EMPTY = 0,
    T_GROUND,
    T_BLOCK,
    T_SPIKE,
    T_SPIKE_CEIL,
    T_ORB,
    T_PLATFORM,
    T_GAP,
    T_PORTAL_SHIP,
    T_PORTAL_CUBE,
    T_FINISH,
};

enum Mode : uint8_t { MODE_CUBE = 0, MODE_SHIP };

constexpr int MAX_COLL = 72;
constexpr int MAX_PART = 16;
constexpr int MAX_TRAIL = 6;
constexpr int SEG_ROWS = 14;

struct Collider {
    float x, y, w, h;
    Tile type;
    bool active;
    bool used;
};

struct Particle {
    float x, y, vx, vy;
    uint8_t life;
    uint16_t color;
    bool active;
};

struct Trail {
    float x, y, rot;
    uint8_t alpha;
    bool active;
};

struct Segment {
    const char *rows[SEG_ROWS];
};

Collider coll[MAX_COLL];
Particle parts[MAX_PART];
Trail trail[MAX_TRAIL];

float scrollX = 0;
float playerY = 0;
float playerVY = 0;
float playerRot = 0;
float rotVel = 0;
int playerX = 0;
int tileSize = 12;
int playTop = 0;
int playBottom = 0;
int areaH = 0;

Mode mode = MODE_CUBE;
bool onGround = false;
bool dead = false;
bool levelDone = false;
int attempts = 1;
int progress = 0;
int levelLen = 0;
unsigned long lastGroundMs = 0;
unsigned long jumpBufMs = 0;
unsigned long beatMs = 0;
unsigned long readyMs = 0;
bool playing = false;

float segNextX = 0;
int segIdx = 0;
const int *levelOrder = nullptr;
int levelSegCount = 0;

// --- level segments (bottom row = index 0) ---
// . empty  G ground  g gap  # block  ^ spike  v ceiling spike
// - platform  o orb  > ship portal  < cube portal  F finish

const Segment segFlat = {
    {"GGGGGGGGGGGGGGGGGGGG", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", ".................."}};

const Segment segSpikes1 = {
    {"GGGGGGGGGGGGGGGGGGGG", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", "....^...^...^......"}};

const Segment segStairs = {
    {"GGGGGGGGGGGGGGGGGGGG", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", "..................", "............#.....", "...........##.....",
     "..........###.....", ".........####....."}};

const Segment segGap = {
    {"GGGggggGGGGGGGGGGGGG", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", ".................."}};

const Segment segOrbGap = {
    {"GGGgggggGGGGGGGGGGGG", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", "............o.....", "..................", "..................",
     "..................", ".................."}};

const Segment segTriple = {
    {"GGGGGGGGGGGGGGGGGGGG", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "....^^^...........", "...........^^^...."}};

const Segment segPillars = {
    {"GGGGGGGGGGGGGGGGGGGG", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", "..#............#..", "..#............#..", "..#....##......#..",
     "..#...####.....#..", "..#..######....#.."}};

const Segment segShipIn = {
    {"GGGGGGGGGGGGGGGGGGGG", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", "........>........."}};

const Segment segShip = {
    {"GGGGGGGGGGGGGGGGGGGG", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "v.................v", "##################"}};

const Segment segShipOut = {
    {"GGGGGGGGGGGGGGGGGGGG", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", "........<........."}};

const Segment segFinal = {
    {"GGGGGGGGGGGGGGGGGGGG", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..................", "..................", "..................", "..................",
     "..^...^...^...^....", "........F........."}};

const Segment segRunout = {
    {"GGGGGGGGGGGGGGGGGGGG", "GGGGGGGGGGGGGGGGGGGG", "GGGGGGGGGGGGGGGGGGGG", "GGGGGGGGGGGGGGGGGGGG",
     "GGGGGGGGGGGGGGGGGGGG", "GGGGGGGGGGGGGGGGGGGG", "GGGGGGGGGGGGGGGGGGGG", "GGGGGGGGGGGGGGGGGGGG",
     "GGGGGGGGGGGGGGGGGGGG", "GGGGGGGGGGGGGGGGGGGG", "GGGGGGGGGGGGGGGGGGGG", "GGGGGGGGGGGGGGGGGGGG",
     "GGGGGGGGGGGGGGGGGGGG", "GGGGGGGGGGGGGGGGGGGG"}};

const Segment *const kSegments[] = {
    &segFlat,    &segSpikes1, &segStairs,  &segGap,     &segOrbGap,
    &segTriple,  &segPillars, &segShipIn,  &segShip,    &segShipOut,
    &segFinal,   &segRunout,
};

const int kLevel1[] = {0, 1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 6, 0, 7, 8, 8, 9, 0, 10, 11};
constexpr int kLevel1Len = sizeof(kLevel1) / sizeof(kLevel1[0]);

uint16_t bgPulse() {
    float phase = (millis() - beatMs) / 500.0f;
    phase -= (int)phase;
    if (phase < 0.33f) return 0x0841;
    if (phase < 0.66f) return 0x3065;
    return 0x6015;
}

uint16_t neonGround() { return 0x07FF; }
uint16_t neonBlock() { return 0xF81F; }
uint16_t neonSpike() { return 0xFFFF; }

int segWidthTiles(const Segment &s) {
    int w = 0;
    for (int r = 0; r < SEG_ROWS; r++) {
        int len = (int)strlen(s.rows[r]);
        if (len > w) w = len;
    }
    return w;
}

float rowY(int row) { return playBottom - (row + 1) * tileSize; }

Tile charTile(char c) {
    switch (c) {
    case 'G': return T_GROUND;
    case 'g': return T_GAP;
    case '#': return T_BLOCK;
    case '^': return T_SPIKE;
    case 'v': return T_SPIKE_CEIL;
    case 'o': return T_ORB;
    case '-': return T_PLATFORM;
    case '>': return T_PORTAL_SHIP;
    case '<': return T_PORTAL_CUBE;
    case 'F': return T_FINISH;
    default: return T_EMPTY;
    }
}

bool addColl(float x, float y, float w, float h, Tile t) {
    for (int i = 0; i < MAX_COLL; i++) {
        if (coll[i].active) continue;
        coll[i] = {x, y, w, h, t, true, false};
        return true;
    }
    return false;
}

void buildSegment(const Segment &s, float baseX) {
    int w = segWidthTiles(s);
    for (int row = 0; row < SEG_ROWS; row++) {
        const char *line = s.rows[row];
        for (int col = 0; col < w; col++) {
            char c = line[col] ? line[col] : '.';
            Tile t = charTile(c);
            if (t == T_EMPTY) continue;

            float tx = baseX + col * tileSize;
            float ty = rowY(row);

            switch (t) {
            case T_GROUND:
                addColl(tx, ty, tileSize, tileSize, T_GROUND);
                break;
            case T_BLOCK:
            case T_PLATFORM:
                addColl(tx, ty, tileSize, tileSize, t);
                break;
            case T_SPIKE:
                addColl(tx + 2, ty + tileSize - 8, tileSize - 4, 8, T_SPIKE);
                break;
            case T_SPIKE_CEIL:
                addColl(tx + 2, ty + 2, tileSize - 4, 8, T_SPIKE_CEIL);
                break;
            case T_ORB:
                addColl(tx + tileSize / 2 - 5, ty + tileSize / 2 - 5, 10, 10, T_ORB);
                break;
            case T_PORTAL_SHIP:
            case T_PORTAL_CUBE:
            case T_FINISH:
                addColl(tx, ty, tileSize, tileSize, t);
                break;
            default:
                break;
            }
        }
    }
    segNextX = baseX + w * tileSize;
}

void computeLevelLength() {
    float x = 0;
    for (int i = 0; i < levelSegCount; i++)
        x += segWidthTiles(*kSegments[levelOrder[i]]) * tileSize;
    levelLen = (int)x;
}

void initLevelStream() {
    for (int i = 0; i < MAX_COLL; i++) {
        coll[i].active = false;
        coll[i].used = false;
    }
    computeLevelLength();
    segIdx = 0;
    segNextX = 0;
    if (levelSegCount > 0) {
        buildSegment(*kSegments[levelOrder[0]], 0);
        segIdx = 1;
    }
}

void spawnNextSegment() {
    if (segIdx >= levelSegCount) return;
    buildSegment(*kSegments[levelOrder[segIdx]], segNextX);
    segIdx++;
}

void spawnParticle(float x, float y, uint16_t color, float spread) {
    for (int i = 0; i < MAX_PART; i++) {
        if (parts[i].active) continue;
        parts[i].x = x;
        parts[i].y = y;
        parts[i].vx = random(-100, 101) / 100.0f * spread;
        parts[i].vy = random(-100, 101) / 100.0f * spread;
        parts[i].life = 18 + random(0, 12);
        parts[i].color = color;
        parts[i].active = true;
        return;
    }
}

void burstParticles(float x, float y, uint16_t color, int n) {
    for (int i = 0; i < n; i++) spawnParticle(x, y, color, 3.5f);
}

void addTrail(float x, float y, float rot) {
    for (int i = MAX_TRAIL - 1; i > 0; i--) trail[i] = trail[i - 1];
    trail[0] = {x, y, rot, 255, true};
}

float scrollSpeed() { return 3.1f + scrollX * 0.00035f; }

float playerCenterY() { return playerY - tileSize / 2.0f; }

bool aabbHit(float px, float py, float pw, float ph, const Collider &c) {
    return px + pw > c.x && px < c.x + c.w && py + ph > c.y && py < c.y + c.h;
}

bool spikeHit(float px, float py, float pw, float ph, const Collider &c) {
    float cx = px + pw / 2;
    float cy = py + ph / 2;
    return cx > c.x && cx < c.x + c.w && cy > c.y && cy < c.y + c.h;
}

void killPlayer() {
    if (dead) return;
    dead = true;
    burstParticles(playerX, playerY - tileSize / 2, neonBlock(), 12);
    tft.fillScreen(TFT_RED);
    delay(80);
}

void resetRun(bool instantRetry = false) {
    scrollX = 0;
    playerY = rowY(0) - tileSize + 2;
    playerVY = 0;
    playerRot = 0;
    rotVel = 0;
    mode = MODE_CUBE;
    onGround = true;
    dead = false;
    levelDone = false;
    progress = 0;
    playing = instantRetry;
    readyMs = millis();
    lastGroundMs = millis();

    for (int i = 0; i < MAX_PART; i++) parts[i].active = false;
    for (int i = 0; i < MAX_TRAIL; i++) trail[i].active = false;

    initLevelStream();
}

void drawGrid() {
    uint16_t gridCol = 0x2104;
    int off = (int)scrollX % tileSize;
    for (int x = -off; x < playW(); x += tileSize)
        tft.drawFastVLine(x, playTop, areaH, gridCol);
    for (int y = playTop; y < playBottom; y += tileSize)
        tft.drawFastHLine(0, y, playW(), gridCol);
}

void drawRotSquare(float cx, float cy, float size, float deg, uint16_t fill, uint16_t edge) {
    float rad = deg * PI / 180.0f;
    float c = cos(rad), s = sin(rad);
    float hs = size / 2;

    auto rot = [&](float lx, float ly, int &ox, int &oy) {
        ox = (int)(cx + lx * c - ly * s);
        oy = (int)(cy + lx * s + ly * c);
    };

    int x0, y0, x1, y1, x2, y2, x3, y3;
    rot(-hs, -hs, x0, y0);
    rot(hs, -hs, x1, y1);
    rot(hs, hs, x2, y2);
    rot(-hs, hs, x3, y3);

    tft.fillTriangle(x0, y0, x1, y1, x2, y2, fill);
    tft.fillTriangle(x0, y0, x2, y2, x3, y3, fill);
    tft.drawLine(x0, y0, x1, y1, edge);
    tft.drawLine(x1, y1, x2, y2, edge);
    tft.drawLine(x2, y2, x3, y3, edge);
    tft.drawLine(x3, y3, x0, y0, edge);

    int ix, iy;
    rot(-hs / 3, -hs / 3, ix, iy);
    tft.fillRect(ix, iy, (int)(size / 3), (int)(size / 3), edge);
}

void drawShip(float cx, float cy, float deg, uint16_t color) {
    float rad = (deg + 90) * PI / 180.0f;
    int x0 = (int)(cx + cos(rad) * 10);
    int y0 = (int)(cy + sin(rad) * 10);
    int x1 = (int)(cx + cos(rad + 2.4f) * 8);
    int y1 = (int)(cy + sin(rad + 2.4f) * 8);
    int x2 = (int)(cx + cos(rad - 2.4f) * 8);
    int y2 = (int)(cy + sin(rad - 2.4f) * 8);
    tft.fillTriangle(x0, y0, x1, y1, x2, y2, color);
    tft.drawTriangle(x0, y0, x1, y1, x2, y2, TFT_WHITE);
}

void drawTile(const Collider &c) {
    float sx = c.x - scrollX;
    if (sx + c.w < 0 || sx > playW()) return;

    switch (c.type) {
    case T_GROUND:
        tft.fillRect((int)sx, (int)c.y, (int)c.w, (int)c.h, 0x0320);
        tft.drawRect((int)sx, (int)c.y, (int)c.w, (int)c.h, neonGround());
        break;
    case T_BLOCK:
    case T_PLATFORM: {
        uint16_t fill = (c.type == T_PLATFORM) ? 0x2945 : 0x18C3;
        tft.fillRect((int)sx, (int)c.y, (int)c.w, (int)c.h, fill);
        tft.drawRect((int)sx, (int)c.y, (int)c.w, (int)c.h, neonBlock());
        break;
    }
    case T_SPIKE: {
        int x = (int)sx, y = (int)(c.y + c.h);
        tft.fillTriangle(x, y, x + (int)c.w / 2, (int)c.y, x + (int)c.w, y, neonSpike());
        break;
    }
    case T_SPIKE_CEIL: {
        int x = (int)sx, y = (int)c.y;
        tft.fillTriangle(x, y, x + (int)c.w / 2, (int)(c.y + c.h), x + (int)c.w, y, neonSpike());
        break;
    }
    case T_ORB: {
        int cx = (int)(sx + c.w / 2), cy = (int)(c.y + c.h / 2);
        uint16_t pulse = (millis() / 120) % 2 ? TFT_YELLOW : TFT_ORANGE;
        tft.fillCircle(cx, cy, 6, pulse);
        tft.drawCircle(cx, cy, 7, TFT_WHITE);
        break;
    }
    case T_PORTAL_SHIP:
        tft.fillRect((int)sx, (int)c.y, (int)c.w, (int)c.h, 0xF800);
        tft.drawRect((int)sx + 2, (int)c.y + 2, (int)c.w - 4, (int)c.h - 4, TFT_WHITE);
        break;
    case T_PORTAL_CUBE:
        tft.fillRect((int)sx, (int)c.y, (int)c.w, (int)c.h, 0x07FF);
        tft.drawRect((int)sx + 2, (int)c.y + 2, (int)c.w - 4, (int)c.h - 4, TFT_WHITE);
        break;
    case T_FINISH:
        tft.fillRect((int)sx, (int)c.y, (int)c.w, (int)c.h, 0x07E0);
        tft.drawRect((int)sx + 2, (int)c.y + 2, (int)c.w - 4, (int)c.h - 4, TFT_WHITE);
        break;
    default:
        break;
    }
}

void drawReady() {
    unsigned long t = millis() - readyMs;
    tft.fillRect(0, playTop, playW(), areaH, bgPulse());
    drawGrid();

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Stereo Dash  Try:%d", attempts);

    tft.setTextColor(TFT_WHITE, bgPulse());
    tft.setTextSize(2);
    const char *msg = "READY";
    if (t > 600) msg = "SET";
    if (t > 1200) msg = "GO!";
    int tw = (int)strlen(msg) * 12;
    tft.setCursor(playW() / 2 - tw / 2, playTop + areaH / 2 - 10);
    tft.print(msg);

    drawRotSquare(playerX, playerY - tileSize / 2, tileSize - 2, 0, TFT_CYAN, TFT_WHITE);
    drawControlHint();

    if (t > 1700) playing = true;
}

void render() {
    uint16_t bg = bgPulse();
    tft.fillRect(0, playTop, playW(), areaH, bg);
    drawGrid();

    for (int i = 0; i < MAX_COLL; i++)
        if (coll[i].active) drawTile(coll[i]);

    for (int i = MAX_TRAIL - 1; i >= 0; i--) {
        if (!trail[i].active) continue;
        uint16_t col = tft.color565(0, (uint8_t)(80 + trail[i].alpha / 2), (uint8_t)(120 + trail[i].alpha / 3));
        drawRotSquare(trail[i].x, trail[i].y, tileSize - 4, trail[i].rot, col, col);
    }

    for (int i = 0; i < MAX_PART; i++) {
        if (!parts[i].active) continue;
        tft.fillRect((int)parts[i].x, (int)parts[i].y, 3, 3, parts[i].color);
    }

    float cy = playerY - tileSize / 2;
    if (mode == MODE_CUBE)
        drawRotSquare(playerX, cy, tileSize - 2, playerRot, TFT_CYAN, TFT_WHITE);
    else
        drawShip(playerX, cy, playerRot, TFT_CYAN);

    int barW = playW() - 4;
    int fillW = levelLen > 0 ? (int)((scrollX / levelLen) * barW) : 0;
    if (fillW > barW) fillW = barW;
    tft.fillRect(2, playTop + 2, barW, 4, 0x2104);
    tft.fillRect(2, playTop + 2, fillW, 4, TFT_CYAN);

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("GD %d%%  #%d", progress, attempts);
    drawControlHint();
}

void handleJumpInput() {
    if (pressedAction()) {
        jumpBufMs = millis();
        waitRelease();
    }

    bool canJump = onGround || (millis() - lastGroundMs < 90);
    if (mode == MODE_CUBE && canJump && millis() - jumpBufMs < 120) {
        playerVY = -7.0f;
        onGround = false;
        rotVel = 8.5f;
        jumpBufMs = 0;
        spawnParticle(playerX, playerY - tileSize / 2, TFT_WHITE, 1.5f);
    }
}

void updatePhysics() {
    float pw = tileSize - 4;
    float ph = tileSize - 4;
    float px = playerX - pw / 2;
    float py = playerY - ph;

    if (mode == MODE_CUBE) {
        playerVY += 0.40f;
        if (playerVY > 9.5f) playerVY = 9.5f;
    } else {
        bool thrust = digitalRead(SEL_BTN) == BTN_ACT;
        if (thrust) playerVY += -0.42f;
        else playerVY += 0.38f;
        if (playerVY > 6.5f) playerVY = 6.5f;
        if (playerVY < -6.5f) playerVY = -6.5f;
        playerRot = playerVY * 4.0f;
    }

    playerY += playerVY;
    onGround = false;

    if (mode == MODE_CUBE) {
        playerRot += rotVel;
    }

    for (int i = 0; i < MAX_COLL; i++) {
        Collider &c = coll[i];
        if (!c.active) continue;

        float sx = c.x - scrollX;
        if (sx + c.w < -20 || sx > playW() + 40) continue;

        Collider sc = {sx, c.y, c.w, c.h, c.type, true, c.used};

        if (c.type == T_SPIKE || c.type == T_SPIKE_CEIL) {
            if (spikeHit(px, py, pw, ph, sc)) {
                killPlayer();
                return;
            }
            continue;
        }

        if (c.type == T_ORB && !c.used) {
            if (aabbHit(px, py, pw, ph, sc)) {
                c.used = true;
                playerVY = -8.2f;
                rotVel = 10.0f;
                burstParticles(playerX, playerY - tileSize / 2, TFT_YELLOW, 6);
            }
            continue;
        }

        if (c.type == T_PORTAL_SHIP && !c.used) {
            if (aabbHit(px, py, pw, ph, sc)) {
                c.used = true;
                mode = MODE_SHIP;
                playerVY = 0;
                burstParticles(playerX, playerCenterY(), TFT_MAGENTA, 8);
            }
            continue;
        }

        if (c.type == T_PORTAL_CUBE && !c.used) {
            if (aabbHit(px, py, pw, ph, sc)) {
                c.used = true;
                mode = MODE_CUBE;
                playerRot = 0;
                rotVel = 0;
                burstParticles(playerX, playerCenterY(), TFT_CYAN, 8);
            }
            continue;
        }

        if (c.type == T_FINISH && !c.used) {
            if (aabbHit(px, py, pw, ph, sc)) {
                c.used = true;
                levelDone = true;
                playing = false;
            }
            continue;
        }

        if (c.type != T_GROUND && c.type != T_BLOCK && c.type != T_PLATFORM) continue;

        if (!aabbHit(px, py, pw, ph, sc)) continue;

        float overlapTop = (py + ph) - sc.y;
        float overlapBot = (sc.y + sc.h) - py;
        float overlapLeft = (px + pw) - sc.x;
        float overlapRight = (sc.x + sc.w) - px;

        if (mode == MODE_CUBE && playerVY >= 0 && overlapTop < overlapBot && overlapTop < 14) {
            playerY = sc.y + ph;
            playerVY = 0;
            onGround = true;
            lastGroundMs = millis();
            rotVel = 0;
            float snap = round(playerRot / 90.0f) * 90.0f;
            if (fabs(playerRot - snap) < 8.0f) playerRot = snap;
        } else if (playerVY < 0 && overlapBot < overlapTop && overlapBot < 14) {
            playerY = sc.y + sc.h + ph;
            playerVY = 0;
        } else if (overlapLeft < overlapRight && overlapLeft < 12) {
            killPlayer();
            return;
        } else if (overlapRight <= overlapLeft && overlapRight < 12) {
            killPlayer();
            return;
        } else {
            killPlayer();
            return;
        }
    }

    if (playerY - ph > playBottom + 4) killPlayer();
}

void updateWorld() {
    scrollX += scrollSpeed();

    if (segIdx < levelSegCount && scrollX + playW() > segNextX - tileSize * 4)
        spawnNextSegment();

    for (int i = 0; i < MAX_COLL; i++)
        if (coll[i].active && coll[i].x + coll[i].w < scrollX - 30) coll[i].active = false;

    progress = levelLen > 0 ? min(99, (int)(scrollX * 100 / levelLen)) : 0;

    for (int i = 0; i < MAX_PART; i++) {
        if (!parts[i].active) continue;
        parts[i].x += parts[i].vx;
        parts[i].y += parts[i].vy;
        parts[i].vy += 0.15f;
        if (--parts[i].life == 0) parts[i].active = false;
    }

    for (int i = 0; i < MAX_TRAIL; i++) {
        if (!trail[i].active) continue;
        if (trail[i].alpha > 20) trail[i].alpha -= 18;
        else trail[i].active = false;
    }

    if (playing && !dead) addTrail(playerX, playerCenterY(), playerRot);
}

} // namespace

void game_geometry_dash() {
    playTop = topBar() + 16;
    playBottom = tftHeight - 10;
    areaH = playBottom - playTop;
    tileSize = max(10, areaH / SEG_ROWS);
    playerX = playW() / 4;

    levelOrder = kLevel1;
    levelSegCount = kLevel1Len;
    attempts = 1;
    beatMs = millis();

    resetRun();
    tft.fillScreen(bruceConfig.bgColor);

    while (true) {
        if (exitRequested()) break;

        if (!playing) {
            drawReady();
            if (playing) beatMs = millis();
            delay(16);
            continue;
        }

        if (!dead && !levelDone) {
            handleJumpInput();
            updatePhysics();
            updateWorld();
        }

        render();

        if (dead) {
            delay(200);
            attempts++;
            resetRun(true);
        }

        if (levelDone) {
            render();
            char msg[32];
            snprintf(msg, sizeof(msg), "Complete! #%d", attempts);
            displaySuccess(msg, true);
            break;
        }

        delay(14);
    }
}
