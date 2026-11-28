// ========================================
// RetroBox S3 - Launcher Foundation
// Version 0.1
// ========================================

#include <stdint.h>

// Launcher screen modes
enum LauncherScreen {
    SCREEN_HOME,
    SCREEN_GAMES,
    SCREEN_SYSTEMS,
    SCREEN_SETTINGS,
    SCREEN_SEARCH
};

// Main launcher state
struct LauncherState {
    LauncherScreen screen;
    int selectedItem;
    int totalItems;
    bool soundEnabled;
    bool sdCardAvailable;
};

// Create launcher state
LauncherState launcher = {
    SCREEN_HOME,
    0,
    9,
    true,
    false
};

// Initialize launcher
void launcherInit() {
    launcher.screen = SCREEN_HOME;
    launcher.selectedItem = 0;
    launcher.totalItems = 9;
    launcher.soundEnabled = true;
    launcher.sdCardAvailable = false;
}

// Move selection down
void launcherNext() {
    if (launcher.totalItems <= 0) return;

    launcher.selectedItem++;

    if (launcher.selectedItem >= launcher.totalItems) {
        launcher.selectedItem = 0;
    }
}

// Move selection up
void launcherPrevious() {
    if (launcher.totalItems <= 0) return;

    launcher.selectedItem--;

    if (launcher.selectedItem < 0) {
        launcher.selectedItem = launcher.totalItems - 1;
    }
}

// Open a screen
void launcherOpenScreen(LauncherScreen screen) {
    launcher.screen = screen;
    launcher.selectedItem = 0;
}

// Return to home
void launcherHome() {
    launcher.screen = SCREEN_HOME;
    launcher.selectedItem = 0;
}
