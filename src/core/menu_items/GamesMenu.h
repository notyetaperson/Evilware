#ifndef __GAMES_MENU_H__
#define __GAMES_MENU_H__

#include <MenuItemInterface.h>

class GamesMenu : public MenuItemInterface {
public:
    GamesMenu() : MenuItemInterface("Games") {}

    void optionsMenu(void);
    void drawIcon(float scale);

private:
    void favoritesMenu();
    void starMenu();
    void starCategoryMenu(uint8_t cat, const char *title);
    void categoryMenu(uint8_t cat, const char *title);
};

#endif
