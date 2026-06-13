#pragma once

#include <Arduino.h>

namespace gameScores {

constexpr int MAX_FAVORITES = 24;
constexpr int MAX_SCORES = 100;

void load();
void save();

bool isFavorite(const char *id);
void toggleFavorite(const char *id);
int favoriteCount();

int getBest(const char *id);
void reportBest(const char *id, int score);

String menuLabel(const char *id, const char *label);

} // namespace gameScores
