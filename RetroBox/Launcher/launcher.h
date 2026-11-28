
#pragma once

#include "ui_layout.h"
#include "menu_data.h"
#include "graphics.h"
#include "dashboard.h"
#include "display_renderer.h"
#include "screen_draw.h"
#include "text_renderer.h"
#include "dashboard_layout.h"
#include "dashboard_renderer.h"
#include "game_library.h"
#include "game_search.h"
#include "favorites.h"
#include "recent_games.h"
#include "settings.h"
#include "control_map.h"
#include "sd_manager.h"
#include "save_manager.h"
#include "audio_manager.h"
#include "theme_manager.h"
#include "navigation.h"

void launcherInit();
void launcherHome();

inline void retroBoxInit() {
    launcherInit();

    favoritesInit();
    saveManagerInit();
    audioInit();
    navigationInit();

    graphicsInit();
    dashboardInit();

    displayRendererInit();
    screenDrawInit();
    textRendererInit();
    dashboardRendererInit();

    themeSet(RB_THEME_NEON);

    searchClear();
    recentClear();
    controlsClear();
    sdResetInfo();

    dashboardRendererDraw();
}

inline void retroBoxReturnHome() {
    launcherHome();
    navigationHome();
    graphicsSetSelection(0);
    dashboardSyncSelection();
    dashboardRendererDraw();
}
