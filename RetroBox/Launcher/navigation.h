// ========================================
// RetroBox S3 - Navigation System
// ========================================

#pragma once

#include "menu_data.h"

enum RBNavScreen {
    RB_NAV_HOME,
    RB_NAV_GAMES,
    RB_NAV_SYSTEMS,
    RB_NAV_ARCADE,
    RB_NAV_ACTION,
    RB_NAV_ADVENTURE,
    RB_NAV_PUZZLE,
    RB_NAV_RACING,
    RB_NAV_FAVORITES,
    RB_NAV_SETTINGS
};

struct NavigationState {
    RBNavScreen currentScreen;
    RBNavScreen previousScreen;
    int selectedItem;
    int itemCount;
};

static NavigationState rbNavigation = {
    RB_NAV_HOME,
    RB_NAV_HOME,
    0,
    MAIN_MENU_COUNT
};

// Initialize navigation
inline void navigationInit() {
    rbNavigation.currentScreen = RB_NAV_HOME;
    rbNavigation.previousScreen = RB_NAV_HOME;
    rbNavigation.selectedItem = 0;
    rbNavigation.itemCount = MAIN_MENU_COUNT;
}

// Move selection down
inline void navigationNext() {
    if (rbNavigation.itemCount <= 0) return;

    rbNavigation.selectedItem++;

    if (rbNavigation.selectedItem >= rbNavigation.itemCount) {
        rbNavigation.selectedItem = 0;
    }
}

// Move selection up
inline void navigationPrevious() {
    if (rbNavigation.itemCount <= 0) return;

    rbNavigation.selectedItem--;

    if (rbNavigation.selectedItem < 0) {
        rbNavigation.selectedItem = rbNavigation.itemCount - 1;
    }
}

// Open selected menu
inline void navigationOpenSelected() {
    int item = rbNavigation.selectedItem;

    if (item < 0 || item >= MAIN_MENU_COUNT) return;

    rbNavigation.previousScreen = rbNavigation.currentScreen;

    switch (item) {
        case 0: rbNavigation.currentScreen = RB_NAV_GAMES; break;
        case 1: rbNavigation.currentScreen = RB_NAV_SYSTEMS; break;
        case 2: rbNavigation.currentScreen = RB_NAV_ARCADE; break;
        case 3: rbNavigation.currentScreen = RB_NAV_ACTION; break;
        case 4: rbNavigation.currentScreen = RB_NAV_ADVENTURE; break;
        case 5: rbNavigation.currentScreen = RB_NAV_PUZZLE; break;
        case 6: rbNavigation.currentScreen = RB_NAV_RACING; break;
        case 7: rbNavigation.currentScreen = RB_NAV_FAVORITES; break;
        case 8: rbNavigation.currentScreen = RB_NAV_SETTINGS; break;
    }

    rbNavigation.selectedItem = 0;
}

// Go back
inline void navigationBack() {
    rbNavigation.currentScreen = rbNavigation.previousScreen;
    rbNavigation.previousScreen = RB_NAV_HOME;
    rbNavigation.selectedItem = 0;
}

// Return to home
inline void navigationHome() {
    rbNavigation.currentScreen = RB_NAV_HOME;
    rbNavigation.previousScreen = RB_NAV_HOME;
    rbNavigation.selectedItem = 0;
    rbNavigation.itemCount = MAIN_MENU_COUNT;
}

// Get current screen
inline RBNavScreen navigationGetScreen() {
    return rbNavigation.currentScreen;
}
