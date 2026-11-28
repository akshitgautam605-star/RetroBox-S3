// ========================================
// RetroBox S3 - Favorites System
// ========================================

#pragma once

#include "game_library.h"

static bool gameFavorites[50] = {false};

// Initialize favorites from sample data
inline void favoritesInit() {
    for (int i = 0; i < SAMPLE_GAME_COUNT && i < 50; i++) {
        gameFavorites[i] = SAMPLE_GAMES[i].favorite;
    }
}

// Toggle favorite
inline void favoritesToggle(int gameIndex) {
    if (gameIndex < 0 || gameIndex >= SAMPLE_GAME_COUNT) return;
    if (gameIndex >= 50) return;

    gameFavorites[gameIndex] = !gameFavorites[gameIndex];
}

// Check favorite
inline bool favoritesIsFavorite(int gameIndex) {
    if (gameIndex < 0 || gameIndex >= SAMPLE_GAME_COUNT) return false;
    if (gameIndex >= 50) return false;

    return gameFavorites[gameIndex];
}

// Count favorites
inline int favoritesCount() {
    int count = 0;

    for (int i = 0; i < SAMPLE_GAME_COUNT && i < 50; i++) {
        if (gameFavorites[i]) count++;
    }

    return count;
}
