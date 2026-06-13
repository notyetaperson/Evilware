#ifndef __ADVISOR_MENU_H__
#define __ADVISOR_MENU_H__

#include <MenuItemInterface.h>

class AdvisorMenu : public MenuItemInterface {
public:
    AdvisorMenu() : MenuItemInterface("Advisor") {}

    void optionsMenu(void);
    void drawIcon(float scale);
};

#endif
