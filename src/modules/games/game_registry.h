#pragma once

#include <cstdint>
#include <functional>

enum GameCategory : uint8_t {
    CAT_ARCADE = 0,
    CAT_PUZZLE,
    CAT_ACTION,
    CAT_MOBILE,
    CAT_FUN,
};

struct GameDef {
    const char *id;
    const char *label;
    void (*launch)();
    GameCategory category;
};

extern const GameDef GAME_LIST[];
extern const int GAME_LIST_COUNT;
