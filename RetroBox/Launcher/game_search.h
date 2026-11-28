// ========================================
// RetroBox S3 - Game Search
// ========================================

#pragma once

#include "game_library.h"

struct SearchState {
    char query[32];
    int resultCount;
    int results[50];
};

static SearchState searchState = {
    "", 0, {0}
};

// Clear search
inline void searchClear() {
    searchState.query[0] = '\0';
    searchState.resultCount = 0;
}

// Add character
inline bool searchAddChar(char c) {
    int len = 0;

    while (searchState.query[len] != '\0') {
        len++;
    }

    if (len >= 30) return false;

    searchState.query[len] = c;
    searchState.query[len + 1] = '\0';

    return true;
}

// Remove last character
inline void searchBackspace() {
    int len = 0;

    while (searchState.query[len] != '\0') {
        len++;
    }

    if (len > 0) {
        searchState.query[len - 1] = '\0';
    }
}

// Search sample game titles
inline void searchGames() {
    searchState.resultCount = 0;

    if (searchState.query[0] == '\0') return;

    for (int i = 0; i < SAMPLE_GAME_COUNT; i++) {
        const char* title = SAMPLE_GAMES[i].title;
        const char* query = searchState.query;

        int a = 0;
        int b = 0;
        bool match = true;

        while (query[b] != '\0') {
            char t = title[a];
            char q = query[b];

            // Convert lowercase to uppercase
            if (t >= 'a' && t <= 'z') t -= 32;
            if (q >= 'a' && q <= 'z') q -= 32;

            if (t != q) {
                match = false;
                break;
            }

            a++;
            b++;
        }

        if (match && searchState.resultCount < 50) {
            searchState.results[searchState.resultCount] = i;
            searchState.resultCount++;
        }
    }
}
