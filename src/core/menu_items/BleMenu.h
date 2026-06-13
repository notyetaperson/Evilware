#ifndef __BLE_MENU_H__
#define __BLE_MENU_H__

#include <MenuItemInterface.h>

class BleMenu : public MenuItemInterface {
public:
    BleMenu() : MenuItemInterface("BLE") {}

    void optionsMenu(void);
    void drawIcon(float scale);

private:
    void spamArsenalMenu(void);
    void applePopupMenu(void);
    void attackSuiteMenu(void);
    void hidInjectMenu(void);
    void reconMenu(void);
    void configMenu(void);
    void setBleNameMenu(void);
};

#endif
