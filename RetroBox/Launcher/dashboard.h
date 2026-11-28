// ========================================
// RetroBox S3 - Dashboard System
// ========================================

#pragma once

#include "menu_data.h"
#include "navigation.h"
#include "graphics.h"

struct DashboardState {
    const char* title;
    int selectedItem;
    int menuCount;
    bool initialized;
};

static DashboardState rbDashboard = {
    "RetroBox S3",
    0,
    MAIN_MENU_COUNT,
    false
};

// Initialize dashboard
inline void dashboardInit() {
    rbDashboard.title = "RetroBox S3";
    rbDashboard.selectedItem = 0;
    rbDashboard.menuCount = MAIN_MENU_COUNT;
    rbDashboard.initialized = true;
}

// Get dashboard title
inline const char* dashboardGetTitle() {
    return rbDashboard.title;
}

// Get menu count
inline int dashboardGetMenuCount() {
    return rbDashboard.menuCount;
}

// Get menu item title
inline const char* dashboardGetMenuTitle(int index) {
    if (index < 0 || index >= MAIN_MENU_COUNT) {
        return "";
    }

    return MAIN_MENU[index].title;
}

// Synchronize selection
inline void dashboardSyncSelection() {
    rbDashboard.selectedItem =
        rbNavigation.selectedItem;

    graphicsSetSelection(
        rbDashboard.selectedItem
    );
}

// Get selected menu item
inline int dashboardGetSelection() {
    return rbDashboard.selectedItem;
}
