
// ========================================
// RetroBox S3 - Launcher Integration
// ========================================

#pragma once

// UI and graphics
#include "ui_layout.h"
#include "menu_data.h"
#include "graphics.h"

// Game systems
#include "game_library.h"
#include "game_search.h"
#include "favorites.h"
#include "recent_games.h"

// Settings and controls
#include "settings.h"
#include "control_map.h"

// Storage and saves
#include "sd_manager.h"
#include "save_manager.h"

// Audio and themes
#include "audio_manager.h"
#include "theme_manager.h"

// Navigation
#include "navigation.h"

// IMPORTANT: Declare launcher functions
void launcherInit();
void launcherHome();

// Initialize all launcher modules
inline void retroBoxInit() {

    launcherInit();

    favoritesInit();
    saveManagerInit();
    audioInit();
    navigationInit();

    graphicsInit();

    themeSet(RB_THEME_NEON);

    searchClear();
    recentClear();
    controlsClear();
    sdResetInfo();
}

// Return to launcher home
inline void retroBoxReturnHome() {

    launcherHome();
    navigationHome();

    graphicsSetSelection(0);
}
