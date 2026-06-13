#include "AdvisorMenu.h"
#include "core/ui_style.h"
#include "modules/ai/attack_advisor.h"
#include <math.h>

void AdvisorMenu::optionsMenu() { advisorMenu(); }

void AdvisorMenu::drawIcon(float scale) {
    clearIconArea();
    const int cx = iconCenterX;
    const int cy = iconCenterY;
    const int r = scale * 10;

    tft.drawCircle(cx, cy, r, bruceConfig.priColor);
    tft.drawCircle(cx, cy, r - 2, UI_GLOW_COLOR);

    for (int i = 0; i < 6; i++) {
        const float a = i * 1.047198f;
        tft.drawLine(
            cx + (int)(cosf(a) * (r - 4)),
            cy + (int)(sinf(a) * (r - 4)),
            cx + (int)(cosf(a) * (r - 7)),
            cy + (int)(sinf(a) * (r - 7)),
            (i & 1) ? bruceConfig.secColor : UI_PANEL_EDGE
        );
    }

    tft.fillCircle(cx - 3, cy - 2, 2, bruceConfig.secColor);
    tft.fillCircle(cx + 3, cy - 2, 2, bruceConfig.secColor);
    tft.drawFastHLine(cx - 4, cy + 4, 9, bruceConfig.priColor);
}
