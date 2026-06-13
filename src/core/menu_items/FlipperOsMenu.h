#ifndef __FLIPPEROS_MENU_H__
#define __FLIPPEROS_MENU_H__

#include <MenuItemInterface.h>

class FlipperOsMenu : public MenuItemInterface {
public:
    FlipperOsMenu() : MenuItemInterface("Flipper Zero") {}

    void optionsMenu(void);
    void drawIcon(float scale);
};

#endif
