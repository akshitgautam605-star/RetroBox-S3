// ========================================
// RetroBox S3 - Recently Played
// ========================================

#pragma once

#include "game_library.h"

#define RB_RECENT_MAX 10

struct RecentGames {
    int gameIndices[RB_RECENT_MAX];
    int count;
};

static RecentGames recentGames = {
    {0}, 0
};

// Add a game to recently played
inline void recentAdd(int gameIndex) {
    if (gameIndex < 0 || gameIndex >= SAMPLE_GAME_COUNT) {
        return;
    }

    // Remove duplicate if already present
    int oldPosition = -1;

    for (int i = 0; i < recentGames.count; i++) {
        if (recentGames.gameIndices[i] == gameIndex) {
            oldPosition = i;
            break;
        }
    }

    if (oldPosition >= 0) {
        for (int i = oldPosition; i > 0; i--) {
            recentGames.gameIndices[i] =
                recentGames.gameIndices[i - 1];
        }

        recentGames.gameIndices[0] = gameIndex;
        return;
    }

    // Shift older games down
    int limit = recentGames.count;

    if (limit >= RB_RECENT_MAX) {
        limit = RB_RECENT_MAX - 1;
    }

    for (int i = limit; i > 0; i--) {
        recentGames.gameIndices[i] =
            recentGames.gameIndices[i - 1];
    }

    recentGames.gameIndices[0] = gameIndex;

    if (recentGames.count < RB_RECENT_MAX) {
        recentGames.count++;
    }
}

// Get recently played game index
inline int recentGet(int position) {
    if (position < 0 || position >= recentGames.count) {
        return -1;
    }

    return recentGames.gameIndices[position];
}

// Clear history
inline void recentClear() {
    recentGames.count = 0;
}
