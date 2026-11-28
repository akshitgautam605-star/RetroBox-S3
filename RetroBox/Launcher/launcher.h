
// ========================================
// RetroBox S3 - Launcher Integration
// ========================================

#pragma once

// UI and graphics
#include "ui_layout.h"
#include "menu_data.h"
#include "graphics.h"
#include "dashboard.h"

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

// Launcher functions
void launcherInit();
void launcherHome();

// Initialize all modules
inline void retroBoxInit() {

    launcherInit();

    favoritesInit();
    saveManagerInit();
    audioInit();
    navigationInit();

    graphicsInit();
    dashboardInit();

    themeSet(RB_THEME_NEON);

    searchClear();
    recentClear();
    controlsClear();
    sdResetInfo();
}

// Return to home
inline void retroBoxReturnHome() {

    launcherHome();
    navigationHome();

    graphicsSetSelection(0);
    dashboardSyncSelection();
}
