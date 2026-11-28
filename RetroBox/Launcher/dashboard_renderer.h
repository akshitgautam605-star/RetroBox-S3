

#pragma once

#include <stdint.h>
#include <stdbool.h>

#include "text_renderer.h"
#include "dashboard.h"
#include "theme_manager.h"

struct DashboardRendererState {
    bool initialized;
    uint32_t renderCount;
    int selectedItem;
};

static DashboardRendererState rbDashboardRenderer = {
    false,
    0,
    0
};

inline void dashboardRendererInit() {
    rbDashboardRenderer.initialized = true;
    rbDashboardRenderer.renderCount = 0;
    rbDashboardRenderer.selectedItem = 0;
}

inline void dashboardRendererDraw() {
    if (!rbDashboardRenderer.initialized ||
        !textRendererReady()) {
        return;
    }

    screenDrawClear();

    textRendererDraw(dashboardGetTitle());

    rbDashboardRenderer.selectedItem =
        dashboardGetSelection();

    for (int i = 0; i < dashboardGetMenuCount(); i++) {
        textRendererDraw(dashboardGetMenuTitle(i));
    }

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
