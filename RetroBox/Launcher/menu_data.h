// ========================================
// RetroBox S3 - Menu Data
// ========================================

#pragma once

struct MenuItem {
    const char* title;
    const char* description;
};

// Main launcher menu
static const MenuItem MAIN_MENU[] = {
    {"All Games", "Browse every installed game"},
    {"Retro Systems", "Browse games by console"},
    {"Arcade", "Classic arcade games"},
    {"Action", "Action games"},
    {"Adventure", "Adventure games"},
    {"Puzzle", "Puzzle games"},
    {"Racing", "Racing games"},
    {"Favorites", "Your favorite games"},
    {"Settings", "Configure RetroBox"}
};

// Number of menu items
static const int MAIN_MENU_COUNT =
    sizeof(MAIN_MENU) / sizeof(MAIN_MENU[0]);
