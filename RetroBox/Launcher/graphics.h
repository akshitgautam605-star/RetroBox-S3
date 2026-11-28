// ========================================
// RetroBox S3 - Graphics Foundation
// ========================================

#pragma once

#include "ui_layout.h"
#include "theme_manager.h"

struct GraphicsState {
    bool initialized;
    int frameCount;
    int selectedMenuItem;
};

static GraphicsState rbGraphics = {
    false, 0, 0
};

// Initialize graphics state
inline void graphicsInit() {
    rbGraphics.initialized = true;
    rbGraphics.frameCount = 0;
    rbGraphics.selectedMenuItem = 0;
}

// Update selected menu item
inline void graphicsSetSelection(int item) {
    if (item < 0) return;

    rbGraphics.selectedMenuItem = item;
}

// Count rendered frames
inline void graphicsNextFrame() {
    rbGraphics.frameCount++;
}

// Get current selected item
inline int graphicsGetSelection() {
    return rbGraphics.selectedMenuItem;
}

// Reset graphics state
inline void graphicsReset() {
    rbGraphics.initialized = false;
    rbGraphics.frameCount = 0;
    rbGraphics.selectedMenuItem = 0;
}
