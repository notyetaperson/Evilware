#ifndef __WIFI_MENU_H__
#define __WIFI_MENU_H__

#include <MenuItemInterface.h>

class WifiMenu : public MenuItemInterface {
public:
    WifiMenu() : MenuItemInterface("WiFi") {}

    void optionsMenu(void);
    void drawIcon(float scale);

private:
    void connectionMenu(void);
    void deauthArsenalMenu(void);
    void credentialTrapMenu(void);
    void hostKillerMenu(void);
    void reconMenu(void);
    void harvestMenu(void);
    void tunnelMenu(void);
    void webPanelMenu(void);
    void configMenu(void);
};

#endif
