
#pragma once

#include <stdint.h>

#define RB_COLOR_BG          0x0861
#define RB_COLOR_PANEL       0x10A3
#define RB_COLOR_CYAN        0x07FF
#define RB_COLOR_PURPLE      0x781F
#define RB_COLOR_WHITE       0xFFFF
#define RB_COLOR_GRAY        0xBDF7
#define RB_COLOR_SELECTED    0x03EF
#define RB_COLOR_DARK        0x0000

#define RB_HEADER_HEIGHT     48
#define RB_SIDEBAR_WIDTH     135

#define RB_CARD_WIDTH        145
#define RB_CARD_HEIGHT       85

#define RB_CONTENT_X         150
#define RB_CONTENT_Y         65

struct DashboardCard {
    const char* title;
    const char* subtitle;
    uint16_t color;
    int x;
    int y;
};

static const DashboardCard RB_DASHBOARD_CARDS[] = {
    {"ALL GAMES", "Game library", RB_COLOR_CYAN, 150, 65},
    {"RETRO SYSTEMS", "Classic consoles", RB_COLOR_PURPLE, 310, 65},
    {"ARCADE", "Arcade games", 0xFD20, 150, 165},
    {"FAVORITES", "Your favorites", 0x07E0, 310, 165}
};

#define RB_DASHBOARD_CARD_COUNT 4

static const char* RB_SIDEBAR_ITEMS[] = {
    "Home",
    "All Games",
    "Retro Systems",
    "Arcade",
    "Action",
    "Adventure",
    "Puzzle",
    "Racing",
    "Favorites",
    "Settings"
};

#define RB_SIDEBAR_ITEM_COUNT 10

