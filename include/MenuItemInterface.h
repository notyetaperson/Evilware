#ifndef __MENU_ITEM_INTERFACE_H__
#define __MENU_ITEM_INTERFACE_H__

#include "core/display.h"
#include "core/ui_style.h"
#include <globals.h>

class MenuItemInterface {
public:
    virtual ~MenuItemInterface() = default;
    virtual void optionsMenu(void) = 0;
    virtual void drawIcon(float scale = 1) = 0;

    String getName() const { return _name; }

    void draw(float scale = 1) {
        if (rotation != bruceConfigPins.rotation) resetCoordinates();

        const unsigned long phase = millis();
        drawEvilwareMainBackdrop(phase, iconCenterX, iconCenterY);
        drawEvilwareIconFrame(iconCenterX, iconCenterY, iconAreaW / 2 - 4, scale, phase);
        drawIcon(scale);
        drawEvilwareMainScanline(phase);
        drawArrows(scale, phase);
        drawTitle(scale, phase);
        drawStatusBar();
    }

    void drawArrows(float scale = 1, unsigned long phaseMs = 0) {
        tft.fillRect(arrowAreaX, iconAreaY, arrowAreaW, iconAreaH, bruceConfig.bgColor);
        tft.fillRect(
            tftWidth - arrowAreaX - arrowAreaW, iconAreaY, arrowAreaW, iconAreaH, bruceConfig.bgColor
        );
        drawEvilwareCarouselArrow(arrowAreaX + arrowAreaW / 2, iconCenterY, false, scale, phaseMs);
        drawEvilwareCarouselArrow(tftWidth - arrowAreaX - arrowAreaW / 2, iconCenterY, true, scale, phaseMs);
    }

    void drawTitle(float scale = 1, unsigned long phaseMs = 0) {
        (void)scale;
        const int titleY = iconCenterY + iconAreaH / 2 + FG;
        drawEvilwareTitleBar(getName(), titleY, phaseMs);
    }

protected:
    String _name = "";
    uint8_t rotation = ROTATION;

    int iconAreaH =
        ((tftHeight - 2 * BORDER_PAD_Y) % 2 == 0 ? tftHeight - 2 * BORDER_PAD_Y
                                                 : tftHeight - 2 * BORDER_PAD_Y + 1);
    int iconAreaW = iconAreaH;

    int iconCenterX = tftWidth / 2;
    int iconCenterY = tftHeight / 2 - 4;
    int imgCenterY = 13;

    int iconAreaX = iconCenterX - iconAreaW / 2;
    int iconAreaY = iconCenterY - iconAreaH / 2;

    int arrowAreaX = BORDER_PAD_X;
    int arrowAreaW = iconAreaX - arrowAreaX;

    MenuItemInterface(const String &name) : _name(name) {}

    void clearIconArea(void) {
        tft.fillRect(iconAreaX, iconAreaY, iconAreaW, iconAreaH, bruceConfig.bgColor);
    }
    void clearImgArea(void) { tft.fillRect(7, 27, tftWidth - 14, tftHeight - 34, bruceConfig.bgColor); }
    void resetCoordinates(void) {
        if (tftWidth > tftHeight) {
            iconAreaH =
                ((tftHeight - 2 * BORDER_PAD_Y) % 2 == 0 ? tftHeight - 2 * BORDER_PAD_Y
                                                         : tftHeight - 2 * BORDER_PAD_Y + 1);
        } else {
            iconAreaH =
                ((tftWidth - 2 * BORDER_PAD_Y) % 2 == 0 ? tftWidth - 2 * BORDER_PAD_Y
                                                        : tftWidth - 2 * BORDER_PAD_Y + 1);
        }

        iconAreaW = iconAreaH;
        iconCenterX = tftWidth / 2;
        iconCenterY = tftHeight / 2 - 4;
        iconAreaX = iconCenterX - iconAreaW / 2;
        iconAreaY = iconCenterY - iconAreaH / 2;
        arrowAreaX = BORDER_PAD_X;
        arrowAreaW = iconAreaX - arrowAreaX;
        rotation = bruceConfigPins.rotation;
    }

private:
};

#endif
