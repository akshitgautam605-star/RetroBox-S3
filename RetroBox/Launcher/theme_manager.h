// ========================================
// RetroBox S3 - Theme Manager
// ========================================

#pragma once

#include "ui_layout.h"

enum RetroBoxTheme {
    RB_THEME_NEON,
    RB_THEME_CLASSIC,
    RB_THEME_LIGHT
};

struct ThemeColors {
    unsigned short background;
    unsigned short panel;
    unsigned short accent;
    unsigned short secondary;
    unsigned short text;
    unsigned short muted;
    unsigned short success;
    unsigned short warning;
};

static ThemeColors rbThemeColors = {
    RB_COLOR_BACKGROUND,
    RB_COLOR_PANEL,
    RB_COLOR_CYAN,
    RB_COLOR_BLUE,
    RB_COLOR_WHITE,
    RB_COLOR_GRAY,
    RB_COLOR_GREEN,
    RB_COLOR_ORANGE
};

static RetroBoxTheme rbCurrentTheme = RB_THEME_NEON;

// Load theme
inline void themeSet(RetroBoxTheme theme) {
    rbCurrentTheme = theme;

    switch (theme) {
        case RB_THEME_NEON:
            rbThemeColors = {
                RB_COLOR_BACKGROUND,
                RB_COLOR_PANEL,
                RB_COLOR_CYAN,
                RB_COLOR_BLUE,
                RB_COLOR_WHITE,
                RB_COLOR_GRAY,
                RB_COLOR_GREEN,
                RB_COLOR_ORANGE
            };
            break;

        case RB_THEME_CLASSIC:
            rbThemeColors = {
                0x0000, 0x4208, 0xFFE0, 0xF800,
                0xFFFF, 0xC618, 0x07E0, 0xFD20
            };
            break;

        case RB_THEME_LIGHT:
            rbThemeColors = {
                0xFFFF, 0xDEFB, 0x001F, 0x07E0,
                0x0000, 0x8410, 0x07E0, 0xFD20
            };
            break;
    }
}

// Get current theme
inline RetroBoxTheme themeGet() {
    return rbCurrentTheme;
}
