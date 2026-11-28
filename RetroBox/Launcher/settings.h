// ========================================
// RetroBox S3 - Settings System
// ========================================

#pragma once

struct RetroBoxSettings {
    int brightness;
    int volume;
    int displayRotation;

    bool soundEnabled;
    bool autoSaveEnabled;
    bool touchEnabled;

    int touchMinX;
    int touchMaxX;
    int touchMinY;
    int touchMaxY;
};

// Default settings
static RetroBoxSettings rbSettings = {
    80,     // Brightness: 80%
    70,     // Volume: 70%
    1,      // Display rotation

    true,   // Sound enabled
    true,   // Auto-save enabled
    true,   // Touch enabled

    200,    // Touch minimum X (placeholder)
    3800,   // Touch maximum X (placeholder)
    200,    // Touch minimum Y (placeholder)
    3800    // Touch maximum Y (placeholder)
};

// Set brightness (0-100)
inline void settingsSetBrightness(int value) {
    if (value < 0) value = 0;
    if (value > 100) value = 100;

    rbSettings.brightness = value;
}

// Set volume (0-100)
inline void settingsSetVolume(int value) {
    if (value < 0) value = 0;
    if (value > 100) value = 100;

    rbSettings.volume = value;
}

// Toggle sound
inline void settingsToggleSound() {
    rbSettings.soundEnabled = !rbSettings.soundEnabled;
}

// Toggle touch
inline void settingsToggleTouch() {
    rbSettings.touchEnabled = !rbSettings.touchEnabled;
}

// Change display rotation
inline void settingsSetRotation(int rotation) {
    if (rotation < 0 || rotation > 3) return;

    rbSettings.displayRotation = rotation;
}
