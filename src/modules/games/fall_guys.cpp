#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

constexpr float GRAVITY = 0.38f;
constexpr float JUMP_V = -6.8f;
constexpr float RUN_SPEED = 3.2f;
constexpr float COURSE_END = 1450.0f;
constexpr int TIME_LIMIT = 55;

enum SegType : uint8_t { SEG_FLOOR = 0, SEG_GAP, SEG_MOVING, SEG_LOW };

struct Segment {
    float x, w;
    float y;
    SegType type;
    float phase;
};

struct Hammer {
    float x;
    float pivotY;
    float len;
    float speed;
    float phase;
};

struct Rival {
    float x, y;
    float vx;
    bool active;
};

constexpr int MAX_SEG = 18;
constexpr int MAX_HAM = 5;
constexpr int MAX_RIVAL = 3;

Segment segs[MAX_SEG];
int segN = 0;
Hammer hams[MAX_HAM];
int hamN = 0;
Rival rivals[MAX_RIVAL];

float playerX = 0;
float playerY = 0;
float playerVY = 0;
float scroll = 0;
float wobble = 0;
int score = 0;
int playTop = 0;
int groundY = 0;
bool onGround = false;
unsigned long startMs = 0;

void addSeg(float x, float w, float y, SegType type, float phase = 0) {
    if (segN >= MAX_SEG) return;
    segs[segN++] = {x, w, y, type, phase};
}

void addHam(float x, float pivotY, float len, float speed, float phase) {
    if (hamN >= MAX_HAM) return;
    hams[hamN++] = {x, pivotY, len, speed, phase};
}

void buildCourse() {
    segN = 0;
    hamN = 0;
    float gy = (float)groundY;

    addSeg(0, 220, gy, SEG_FLOOR);
    addSeg(280, 140, gy, SEG_FLOOR);
    addSeg(240, 40, 0, SEG_GAP);
    addHam(310, playTop + 18, 55, 0.07f, 0);

    addSeg(460, 100, gy - 36, SEG_FLOOR);
    addSeg(580, 80, gy, SEG_FLOOR);
    addSeg(560, 20, 0, SEG_GAP);
    addHam(620, playTop + 22, 48, -0.09f, 1.2f);

    addSeg(700, 120, gy, SEG_MOVING, 0);
    addSeg(860, 60, gy - 50, SEG_LOW);
    addSeg(940, 100, gy, SEG_FLOOR);
    addHam(980, playTop + 16, 60, 0.11f, 2.0f);

    addSeg(1060, 50, 0, SEG_GAP);
    addSeg(1120, 90, gy, SEG_MOVING, 1.7f);
    addSeg(1240, 160, gy, SEG_FLOOR);
    addSeg(1200, 40, 0, SEG_GAP);
    addHam(1280, playTop + 20, 52, -0.08f, 0.5f);
    addSeg(1420, 80, gy, SEG_FLOOR);

    for (int i = 0; i < MAX_RIVAL; i++) {
        rivals[i].active = true;
        rivals[i].x = 350.0f + i * 280.0f;
        rivals[i].y = gy - 8;
        rivals[i].vx = (i & 1) ? 1.2f : -1.4f;
    }
}

float segFloorY(const Segment &s, float t) {
    if (s.type == SEG_GAP) return -999;
    float y = s.y;
    if (s.type == SEG_MOVING) y += sin(t * 0.004f + s.phase) * 14.0f;
    return y - 8.0f;
}

bool findFloor(float worldX, float &outY) {
    bool found = false;
    float best = -999;
    unsigned long t = millis();
    for (int i = 0; i < segN; i++) {
        if (segs[i].type == SEG_GAP) continue;
        if (worldX < segs[i].x || worldX >= segs[i].x + segs[i].w) continue;
        float fy = segFloorY(segs[i], (float)t);
        if (fy > best) {
            best = fy;
            found = true;
        }
    }
    if (found) outY = best;
    return found;
}

void drawBean(int sx, int sy, uint16_t body, uint16_t trim, float lean) {
    int bob = (int)(sin(wobble + lean) * 2);
    tft.fillEllipse(sx, sy + bob, 9, 10, body);
    tft.fillCircle(sx - 3, sy - 2 + bob, 2, TFT_WHITE);
    tft.fillCircle(sx + 3, sy - 2 + bob, 2, TFT_WHITE);
    tft.fillCircle(sx - 3, sy - 2 + bob, 1, TFT_BLACK);
    tft.fillCircle(sx + 3, sy - 2 + bob, 1, TFT_BLACK);
    int leg = (int)(sin(wobble * 2) * 3);
    tft.fillRect(sx - 5, sy + 8 + bob, 4, 4 + leg, trim);
    tft.fillRect(sx + 1, sy + 8 + bob, 4, 4 - leg, trim);
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), 0xF81F);

    for (int layer = 0; layer < 3; layer++) {
        for (int i = -1; i < 8; i++) {
            int px = (int)(scroll * (0.3f + layer * 0.2f) + i * 70) % (playW() + 50) - 25;
            int py = playTop + 12 + layer * 8;
            tft.fillCircle(px, py, 6 - layer, 0xFFDF);
        }
    }

    unsigned long t = millis();
    for (int i = 0; i < segN; i++) {
        if (segs[i].type == SEG_GAP) continue;
        int sx = (int)(segs[i].x - scroll);
        if (sx + segs[i].w < -10 || sx > playW() + 10) continue;
        float fy = segFloorY(segs[i], (float)t);
        int sh = (int)(groundY - fy + 8);
        uint16_t col = (segs[i].type == SEG_MOVING) ? 0x07FF : 0x07E0;
        tft.fillRect(sx, (int)fy, (int)segs[i].w, sh, col);
        tft.drawFastHLine(sx, (int)fy, (int)segs[i].w, TFT_WHITE);
        if (segs[i].type == SEG_LOW)
            tft.fillRect(sx + 4, (int)fy - 4, (int)segs[i].w - 8, 4, 0xFD20);
    }

    for (int i = 0; i < hamN; i++) {
        float ang = sin(t * hams[i].speed + hams[i].phase) * 1.1f;
        int hx = (int)(hams[i].x - scroll);
        int px = hx + (int)(cos(ang) * 8);
        int py = (int)hams[i].pivotY;
        int bx = hx + (int)(sin(ang) * hams[i].len);
        int by = py + (int)(cos(ang) * hams[i].len * 0.3f);
        tft.drawLine(px, py, bx, by, TFT_WHITE);
        tft.fillCircle(bx, by, 11, TFT_YELLOW);
        tft.fillCircle(bx, by, 7, 0xFD20);
    }

    for (int i = 0; i < MAX_RIVAL; i++) {
        if (!rivals[i].active) continue;
        int sx = (int)(rivals[i].x - scroll);
        if (sx < -20 || sx > playW() + 20) continue;
        drawBean(sx, (int)rivals[i].y, TFT_CYAN, TFT_BLUE, i * 0.7f);
    }

    int finX = (int)(COURSE_END - scroll);
    if (finX > -10 && finX < playW() + 30) {
        tft.fillRect(finX, groundY - 42, 8, 42, 0xC618);
        tft.fillTriangle(finX + 4, groundY - 50, finX - 6, groundY - 38, finX + 14, groundY - 38, TFT_YELLOW);
    }

    float worldX = scroll + playerX;
    drawBean((int)playerX, (int)playerY, TFT_MAGENTA, 0xF800, 0);

    int barW = playW() - 8;
    int prog = (int)(worldX / COURSE_END * barW);
    tft.fillRect(4, playTop + 2, barW, 4, 0x8410);
    tft.fillRect(4, playTop + 2, prog, 4, TFT_YELLOW);

    int secs = max(0, TIME_LIMIT - (int)((millis() - startMs) / 1000));
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("FallGuys %ds", secs);
    tft.setCursor(playW() - 36, topBar() + 2);
    tft.printf("%dm", score);
    drawControlHint();
}

bool hammerHit(float worldX, float py) {
    unsigned long t = millis();
    for (int i = 0; i < hamN; i++) {
        float ang = sin(t * hams[i].speed + hams[i].phase) * 1.1f;
        float bx = hams[i].x + sin(ang) * hams[i].len;
        float by = hams[i].pivotY + cos(ang) * hams[i].len * 0.3f;
        if (fabs(worldX - bx) < 16 && fabs(py - by) < 16) return true;
    }
    return false;
}

} // namespace

void game_fall_guys() {
    score = 0;
    scroll = 0;
    playTop = topBar() + 18;
    groundY = playTop + playH() - 28;
    playerX = playW() / 4.0f;
    playerY = groundY - 8;
    playerVY = 0;
    onGround = true;
    wobble = 0;
    startMs = millis();

    buildCourse();
    tft.fillScreen(bruceConfig.bgColor);
    render();

    while (true) {
        if (exitRequested()) break;

        wobble += 0.14f;

        if (pressedLeft()) playerX = max(18.0f, playerX - RUN_SPEED);
        if (pressedRight()) playerX = min(playW() - 18.0f, playerX + RUN_SPEED);
        if (pressedAction() && onGround) {
            playerVY = JUMP_V;
            onGround = false;
            waitRelease();
        }

        scroll += 1.6f;
        score = (int)(scroll + playerX) / 10;

        playerVY += GRAVITY;
        playerY += playerVY;

        float worldX = scroll + playerX;
        float floorY = 0;
        if (findFloor(worldX, floorY)) {
            if (playerY >= floorY) {
                playerY = floorY;
                playerVY = 0;
                onGround = true;
            }
        } else {
            onGround = false;
        }

        if (playerY > groundY + 40) {
            displayError("Fallen!", true);
            return;
        }

        if (hammerHit(worldX, playerY)) {
            playerVY = -4.0f;
            playerX = max(18.0f, playerX - 20.0f);
            scroll = max(0.0f, scroll - 25.0f);
        }

        for (int i = 0; i < MAX_RIVAL; i++) {
            if (!rivals[i].active) continue;
            rivals[i].x += rivals[i].vx;
            float ry = groundY - 8;
            findFloor(rivals[i].x, ry);
            rivals[i].y = ry;
            if (rivals[i].x < 200 || rivals[i].x > COURSE_END - 50) rivals[i].vx = -rivals[i].vx;
            if (fabs(worldX - rivals[i].x) < 14 && fabs(playerY - rivals[i].y) < 14) {
                displayError("Grabbed!", true);
                return;
            }
        }

        if (millis() - startMs > TIME_LIMIT * 1000UL) {
            displayError("Too slow!", true);
            return;
        }

        if (worldX >= COURSE_END) {
            render();
            displaySuccess("Qualified!", true);
            break;
        }

        render();
        delay(14);
    }
}
