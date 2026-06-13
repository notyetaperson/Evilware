#include "GamesMenu.h"
#include "core/display.h"
#include "core/ui_style.h"
#include "core/utils.h"
#include <math.h>
#include "modules/games/game_registry.h"
#include "modules/games/game_scores.h"
#include "modules/achievements/achievements_list.h"

void GamesMenu::categoryMenu(uint8_t cat, const char *title) {
    while (true) {
        returnToMenu = false;
        options = {};
        for (int i = 0; i < GAME_LIST_COUNT; i++) {
            if (GAME_LIST[i].category != cat) continue;
            const GameDef &g = GAME_LIST[i];
            options.push_back({gameScores::menuLabel(g.id, g.label), [g]() {
                                   achievementOnGamePlayed(g.id);
                                   g.launch();
                               }});
        }
        options.push_back({"Back", []() {}});

        int selected = loopOptions(options, MENU_TYPE_SUBMENU, title);
        if (selected == -1 || selected == (int)options.size() - 1) return;
    }
}

void GamesMenu::starCategoryMenu(uint8_t cat, const char *title) {
    while (true) {
        returnToMenu = false;
        options = {};
        for (int i = 0; i < GAME_LIST_COUNT; i++) {
            if (GAME_LIST[i].category != cat) continue;
            const GameDef &g = GAME_LIST[i];
            String prefix = gameScores::isFavorite(g.id) ? "[*] " : "[ ] ";
            options.push_back({prefix + g.label, [this, g, title]() {
                                   gameScores::toggleFavorite(g.id);
                                   starCategoryMenu(g.category, title);
                               }});
        }
        options.push_back({"Back", []() {}});

        int selected = loopOptions(options, MENU_TYPE_SUBMENU, title);
        if (selected == -1 || selected == (int)options.size() - 1) return;
    }
}

void GamesMenu::favoritesMenu() {
    while (true) {
        returnToMenu = false;
        gameScores::load();
        options = {};

        for (int i = 0; i < GAME_LIST_COUNT; i++) {
            const GameDef &g = GAME_LIST[i];
            if (!gameScores::isFavorite(g.id)) continue;
            options.push_back({gameScores::menuLabel(g.id, g.label), [g]() {
                                   achievementOnGamePlayed(g.id);
                                   g.launch();
                               }});
        }

        if (options.empty()) options.push_back({"(no favorites yet)", []() {}});

        options.push_back({"Back", []() {}});

        int selected = loopOptions(options, MENU_TYPE_SUBMENU, "Favorites");
        if (selected == -1 || selected == (int)options.size() - 1) return;
    }
}

void GamesMenu::starMenu() {
    while (true) {
        returnToMenu = false;
        options = {
            {"Arcade Classics",  [this]() { starCategoryMenu(CAT_ARCADE, "Star: Arcade"); }  },
            {"Puzzle & Board",   [this]() { starCategoryMenu(CAT_PUZZLE, "Star: Puzzle"); }   },
            {"Action & Platform", [this]() { starCategoryMenu(CAT_ACTION, "Star: Action"); } },
            {"Mobile & Endless", [this]() { starCategoryMenu(CAT_MOBILE, "Star: Mobile"); }  },
            {"Fun",              [this]() { starCategoryMenu(CAT_FUN, "Star: Fun"); }      },
            {"Back",             []() {}                                                      },
        };

        int selected = loopOptions(options, MENU_TYPE_SUBMENU, "Star Games");
        if (selected == -1 || selected == (int)options.size() - 1) return;
    }
}

void GamesMenu::optionsMenu() {
    while (true) {
        gameScores::load();

        options = {
            {"Favorites",        [this]() { favoritesMenu(); }                        },
            {"Star Games",       [this]() { starMenu(); }                            },
            {"Arcade Classics",  [this]() { categoryMenu(CAT_ARCADE, "Arcade Classics"); }  },
            {"Puzzle & Board",   [this]() { categoryMenu(CAT_PUZZLE, "Puzzle & Board"); }   },
            {"Action & Platform", [this]() { categoryMenu(CAT_ACTION, "Action & Platform"); } },
            {"Mobile & Endless", [this]() { categoryMenu(CAT_MOBILE, "Mobile & Endless"); }  },
            {"Fun",              [this]() { categoryMenu(CAT_FUN, "Fun"); }              },
        };

        addOptionToMainMenu();
        int selected = loopOptions(options, MENU_TYPE_SUBMENU, "Games");
        if (returnToMenu || selected == -1) return;
    }
}

void GamesMenu::drawIcon(float scale) {
    clearIconArea();

    const int s = max(1, (int)(scale * 3.69f));
    const int cx = iconCenterX;
    const int cy = iconCenterY;
    const uint16_t pri = bruceConfig.priColor;
    const uint16_t sec = bruceConfig.secColor;
    const uint16_t bg = bruceConfig.bgColor;

    const int bodyW = 30 * s;
    const int bodyH = 38 * s;
    const int x = cx - bodyW / 2;
    const int y = cy - bodyH / 2 + 2 * s;

    // Marquee canopy with predator tooth line
    const int marqueeW = bodyW + 8 * s;
    const int marqueeH = 9 * s;
    const int mx = cx - marqueeW / 2;
    const int my = y - marqueeH + 3 * s;

    tft.fillRect(mx + 2 * s, my + 2 * s, marqueeW - 4 * s, marqueeH - 4 * s, bg);
    tft.drawRect(mx, my, marqueeW, marqueeH, pri);
    tft.fillRect(mx + 3 * s, my + marqueeH - 3 * s, marqueeW - 6 * s, 2 * s, sec);

    for (int i = 0; i < 6; i++) {
        int tx = mx + 4 * s + i * ((marqueeW - 8 * s) / 5);
        tft.fillTriangle(tx, my + marqueeH, tx + 2 * s, my + marqueeH, tx + s, my + marqueeH + 3 * s, pri);
    }

    // Cabinet shell
    tft.fillRect(x + 2 * s, y + 2 * s, bodyW - 4 * s, bodyH - 4 * s, bg);
    tft.drawRect(x, y, bodyW, bodyH, pri);
    drawCornerBrackets(x - 2 * s, y - 2 * s, bodyW + 4 * s, bodyH + 4 * s, max(3, 4 * s), sec);

    // CRT bezel + screen
    const int pad = 5 * s;
    const int sx = x + pad;
    const int sy = y + pad;
    const int sw = bodyW - pad * 2;
    const int sh = 17 * s;

    tft.fillRect(sx, sy, sw, sh, bg);
    tft.drawRect(sx, sy, sw, sh, pri);
    tft.drawRect(sx + s, sy + s, sw - 2 * s, sh - 2 * s, UI_PANEL_EDGE);

    for (int ly = sy + 2 * s; ly < sy + sh - 2 * s; ly += max(2, 3 * s)) {
        tft.drawFastHLine(sx + 2, ly, sw - 4, UI_PANEL_EDGE);
    }

    // Pixel duel on screen (cyan vs amber)
    const int psz = max(2, 3 * s);
    const int px0 = sx + 3 * s;
    const int py0 = sy + 4 * s;
    tft.fillRect(px0, py0, psz, psz, pri);
    tft.fillRect(px0 + 5 * s, py0 + 2 * s, psz, psz, sec);
    tft.fillRect(px0 + 10 * s, py0, psz, psz, pri);
    tft.fillRect(px0 + 7 * s, py0 + 7 * s, psz, psz, sec);
    tft.fillRect(px0 + 2 * s, py0 + 8 * s, psz, psz, pri);

    // Play triangle overlay
    const int triX = sx + sw - 10 * s;
    const int triY = sy + sh / 2;
    const int triR = 4 * s;
    tft.fillTriangle(triX - triR, triY - triR, triX - triR, triY + triR, triX + triR, triY, sec);

    // Control deck
    const int deckY = y + bodyH - 11 * s;
    const int joyX = x + bodyW / 3;
    const int btnX = x + bodyW * 2 / 3;

    tft.fillCircle(joyX, deckY, max(3, 4 * s), pri);
    tft.fillCircle(joyX - 2 * s, deckY - 4 * s, max(2, 3 * s), sec);
    tft.drawWideLine(joyX, deckY, joyX - 2 * s, deckY - 4 * s, max(1, 2 * s), pri, bg);

    tft.fillCircle(btnX, deckY, max(2, 3 * s), sec);
    tft.drawCircle(btnX, deckY, max(2, 3 * s), pri);
    tft.drawLine(btnX - s, deckY, btnX + s, deckY, pri);
    tft.drawLine(btnX, deckY - s, btnX, deckY + s, pri);

    // Coin slot + vent slits
    tft.fillRect(cx - 5 * s, y + bodyH - 4 * s, 10 * s, max(1, 2 * s), sec);
    for (int i = 0; i < 3; i++) {
        tft.drawFastHLine(x + 4 * s, y + bodyH - 8 * s + i * 2 * s, 6 * s, UI_PANEL_EDGE);
        tft.drawFastHLine(x + bodyW - 10 * s, y + bodyH - 8 * s + i * 2 * s, 6 * s, UI_PANEL_EDGE);
    }

    // High-score star badge
    const int starX = x + bodyW - 6 * s;
    const int starY = y + 3 * s;
    const int starR = max(2, 3 * s);
    for (int i = 0; i < 5; i++) {
        float a0 = -1.5708f + i * 1.2566f;
        float a1 = a0 + 0.6283f;
        int x0 = starX + (int)(cos(a0) * starR);
        int y0 = starY + (int)(sin(a0) * starR);
        int x1 = starX + (int)(cos(a1) * starR);
        int y1 = starY + (int)(sin(a1) * starR);
        tft.drawLine(starX, starY, x0, y0, sec);
        tft.drawLine(starX, starY, x1, y1, sec);
    }
}
