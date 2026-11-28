
#pragma once

#include <stdint.h>
#include <stdbool.h>

#include "screen_draw.h"
#include "text_renderer.h"
#include "dashboard.h"
#include "dashboard_layout.h"

struct DashboardRendererState {
    bool initialized;
    uint32_t renderCount;
    int selectedItem;
};

static DashboardRendererState rbDashboardRenderer = {
    false, 0, 0
};

inline void dashboardRendererInit() {
    rbDashboardRenderer.initialized = true;
    rbDashboardRenderer.renderCount = 0;
    rbDashboardRenderer.selectedItem = 0;
}

inline void dashboardRendererDraw() {
    if (!rbDashboardRenderer.initialized ||
        !screenDrawReady() ||
        !textRendererReady()) {
        return;
    }

    screenDrawSetColors(RB_COLOR_BG, RB_COLOR_WHITE);
    screenDrawClear();

    // Header
    screenDrawFillRect(
        0, 0, RB_SCREEN_WIDTH, RB_HEADER_HEIGHT,
        RB_COLOR_PANEL
    );

    screenDrawFillRect(
        0, RB_HEADER_HEIGHT - 3,
        RB_SCREEN_WIDTH, 3,
        RB_COLOR_CYAN
    );

    textRendererDrawAt(
        "RETROBOX S3", 16, 13,
        RB_COLOR_CYAN, 3
    );

    // Sidebar
    screenDrawFillRect(
        0, RB_HEADER_HEIGHT,
        RB_SIDEBAR_WIDTH,
        RB_SCREEN_HEIGHT - RB_HEADER_HEIGHT,
        RB_COLOR_DARK
    );

    screenDrawFillRect(
        RB_SIDEBAR_WIDTH - 3,
        RB_HEADER_HEIGHT,
        3,
        RB_SCREEN_HEIGHT - RB_HEADER_HEIGHT,
        RB_COLOR_PURPLE
    );

    // Sidebar labels
    for (int i = 0; i < RB_SIDEBAR_ITEM_COUNT; i++) {
        int y = 58 + i * 25;

        if (i == dashboardGetSelection()) {
            screenDrawFillRect(
                5, y - 3,
                RB_SIDEBAR_WIDTH - 13, 21,
                RB_COLOR_SELECTED
            );

            screenDrawRect(
                5, y - 3,
                RB_SIDEBAR_WIDTH - 13, 21,
                RB_COLOR_CYAN
            );
        }

        textRendererDrawAt(
            RB_SIDEBAR_ITEMS[i],
            12, y,
            RB_COLOR_WHITE, 1
        );
    }

    // Main dashboard cards
    for (int i = 0; i < RB_DASHBOARD_CARD_COUNT; i++) {
        const DashboardCard& card = RB_DASHBOARD_CARDS[i];

        screenDrawFillRect(
            card.x, card.y,
            RB_CARD_WIDTH, RB_CARD_HEIGHT,
            RB_COLOR_PANEL
        );

        screenDrawFillRect(
            card.x, card.y,
            6, RB_CARD_HEIGHT,
            card.color
        );

        screenDrawRect(
            card.x, card.y,
            RB_CARD_WIDTH, RB_CARD_HEIGHT,
            card.color
        );

        textRendererDrawAt(
            card.title,
            card.x + 13,
            card.y + 22,
            RB_COLOR_WHITE, 1
        );

        textRendererDrawAt(
            card.subtitle,
            card.x + 13,
            card.y + 43,
            RB_COLOR_GRAY, 1
        );
    }

    // Bottom status panel
    screenDrawFillRect(
        RB_CONTENT_X, 270,
        300, 35,
        RB_COLOR_PANEL
    );

    screenDrawRect(
        RB_CONTENT_X, 270,
        300, 35,
        RB_COLOR_PURPLE
    );

    textRendererDrawAt(
        "SELECT A GAME",
        RB_CONTENT_X + 12,
        283,
        RB_COLOR_CYAN, 1
    );

    rbDashboardRenderer.selectedItem =
        dashboardGetSelection();

    rbDashboardRenderer.renderCount++;
}

inline uint32_t dashboardRendererCount() {
    return rbDashboardRenderer.renderCount;
}

inline int dashboardRendererSelection() {
    return rbDashboardRenderer.selectedItem;
}

inline bool dashboardRendererReady() {
    return rbDashboardRenderer.initialized;
}
