

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "display_renderer.h"
#include "ui_layout.h"

struct ScreenDrawState {
    bool initialized;
    uint16_t backgroundColor;
    uint16_t textColor;
    uint32_t drawOperations;
};

static ScreenDrawState rbScreenDraw = {
    false,
    0x0000,
    0xFFFF,
    0
};

inline void screenDrawInit() {
    rbScreenDraw.initialized = true;
    rbScreenDraw.backgroundColor = 0x0000;
    rbScreenDraw.textColor = 0xFFFF;
    rbScreenDraw.drawOperations = 0;
}

inline void screenDrawSetColors(
    uint16_t background,
    uint16_t text
) {
    rbScreenDraw.backgroundColor = background;
    rbScreenDraw.textColor = text;
}

inline void screenDrawClear() {
    if (!rbScreenDraw.initialized ||
        !displayRendererReady()) {
        return;
    }

    displayRendererBeginFrame();
    rbScreenDraw.drawOperations++;
}

inline void screenDrawRecordOperation() {
    if (!rbScreenDraw.initialized) {
        return;
    }

    rbScreenDraw.drawOperations++;
}

inline uint32_t screenDrawOperationCount() {
    return rbScreenDraw.drawOperations;
}

inline bool screenDrawReady() {
    return rbScreenDraw.initialized;
}
