#include "games.h"
#include "game_common.h"
#include <math.h>

using namespace game;

namespace {

float px = 0, py = 0, pvx = 0, pvy = 0;
float ex = 0, ey = 0, evx = 0, evy = 0;
float starX = 0, starY = 0;
float bulletX = -1, bulletY = 0, bvx = 0, bvy = 0;
float eBulletX = -1, eBulletY = 0, ebvx = 0, ebvy = 0;
float pAngle = 0, eAngle = PI;
int score = 0;
int lives = 3;
int playTop = 0;
unsigned long lastEnemyShot = 0;

void resetShips() {
    px = playW() / 4;
    py = playTop + playH() / 2;
    ex = playW() * 3 / 4;
    ey = playTop + playH() / 2;
    pvx = 0;
    pvy = -1.5f;
    evx = 0;
    evy = 1.5f;
    bulletX = eBulletX = -1;
}

void applyGravity(float &x, float &y, float &vx, float &vy) {
    float dx = starX - x;
    float dy = starY - y;
    float distSq = dx * dx + dy * dy;
    if (distSq < 400) distSq = 400;
    float force = 120.0f / distSq;
    vx += dx * force;
    vy += dy * force;
    float speed = sqrt(vx * vx + vy * vy);
    if (speed > 4.0f) {
        vx = vx / speed * 4.0f;
        vy = vy / speed * 4.0f;
    }
}

void drawShip(float x, float y, float angle, uint16_t color) {
    int tx = (int)(x + cos(angle) * 10);
    int ty = (int)(y + sin(angle) * 10);
    int lx = (int)(x + cos(angle + 2.4f) * 7);
    int ly = (int)(y + sin(angle + 2.4f) * 7);
    int rx = (int)(x + cos(angle - 2.4f) * 7);
    int ry = (int)(y + sin(angle - 2.4f) * 7);
    tft.fillTriangle(tx, ty, lx, ly, rx, ry, color);
}

void render() {
    tft.fillRect(0, playTop, playW(), playH() - (playTop - topBar()), TFT_BLACK);
    tft.fillCircle((int)starX, (int)starY, 8, TFT_YELLOW);
    drawShip(px, py, pAngle, TFT_CYAN);
    drawShip(ex, ey, eAngle, TFT_RED);
    if (bulletX >= 0) tft.fillCircle((int)bulletX, (int)bulletY, 2, TFT_WHITE);
    if (eBulletX >= 0) tft.fillCircle((int)eBulletX, (int)eBulletY, 2, TFT_ORANGE);
    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    tft.printf("Space War %d L%d", score, lives);
    drawControlHint();
}

bool hit(float bx, float by, float sx, float sy) {
    float dx = bx - sx;
    float dy = by - sy;
    return dx * dx + dy * dy < 100;
}

} // namespace

void game_space_war() {
    score = 0;
    lives = 3;
    playTop = topBar() + 18;
    starX = playW() / 2;
    starY = playTop + playH() / 2;

    tft.fillScreen(bruceConfig.bgColor);
    resetShips();
    render();

    while (true) {
        if (exitRequested()) break;

        if (pressedLeft()) pAngle -= 0.12f;
        if (pressedRight()) pAngle += 0.12f;
        if (pressedUp()) {
            pvx += cos(pAngle) * 0.3f;
            pvy += sin(pAngle) * 0.3f;
        }
        if (pressedAction() && bulletX < 0) {
            bulletX = px;
            bulletY = py;
            bvx = cos(pAngle) * 5.0f;
            bvy = sin(pAngle) * 5.0f;
            waitRelease();
        }

        applyGravity(px, py, pvx, pvy);
        applyGravity(ex, ey, evx, evy);

        px += pvx;
        py += pvy;
        ex += evx;
        ey += evy;

        if (px < 4) px = 4;
        if (py < playTop + 4) py = playTop + 4;
        if (px > playW() - 4) px = playW() - 4;
        if (py > tftHeight - 4) py = tftHeight - 4;
        if (ex < 4) ex = 4;
        if (ey < playTop + 4) ey = playTop + 4;
        if (ex > playW() - 4) ex = playW() - 4;
        if (ey > tftHeight - 4) ey = tftHeight - 4;

        float dx = ex - px;
        float dy = ey - py;
        eAngle = atan2(dy, dx);

        if (millis() - lastEnemyShot > 1500 && eBulletX < 0) {
            eBulletX = ex;
            eBulletY = ey;
            ebvx = cos(eAngle) * 4.5f;
            ebvy = sin(eAngle) * 4.5f;
            lastEnemyShot = millis();
        }

        if (bulletX >= 0) {
            bulletX += bvx;
            bulletY += bvy;
            applyGravity(bulletX, bulletY, bvx, bvy);
            if (hit(bulletX, bulletY, ex, ey)) {
                score += 100;
                bulletX = -1;
                resetShips();
            }
            if (bulletX < 0 || bulletX > playW() || bulletY < playTop || bulletY > tftHeight) bulletX = -1;
        }

        if (eBulletX >= 0) {
            eBulletX += ebvx;
            eBulletY += ebvy;
            applyGravity(eBulletX, eBulletY, ebvx, ebvy);
            if (hit(eBulletX, eBulletY, px, py)) {
                lives--;
                eBulletX = -1;
                resetShips();
                if (lives <= 0) {
                    render();
                    displayError("Game Over", true);
                    break;
                }
            }
            if (eBulletX < 0 || eBulletX > playW() || eBulletY < playTop || eBulletY > tftHeight) eBulletX = -1;
        }

        if (hit(px, py, starX, starY) || hit(ex, ey, starX, starY)) {
            lives--;
            resetShips();
            if (lives <= 0) {
                render();
                displayError("Game Over", true);
                break;
            }
        }

        render();
        delay(16);
    }
}
