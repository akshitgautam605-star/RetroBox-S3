
#pragma once

#include <stdint.h>
#include <stdbool.h>

#include "display_renderer.h"

#define RB_SCREEN_WIDTH 480
#define RB_SCREEN_HEIGHT 320

static uint16_t rbFrameBuffer[
    RB_SCREEN_WIDTH * RB_SCREEN_HEIGHT
];

struct ScreenDrawState {
    bool initialized;
    uint16_t backgroundColor;
    uint16_t textColor;
    uint32_t drawOperations;
};

static ScreenDrawState rbScreenDraw = {
    false, 0x0000, 0xFFFF, 0
};

inline void screenDrawInit() {
    rbScreenDraw.initialized = true;
    rbScreenDraw.backgroundColor = 0x0000;
    rbScreenDraw.textColor = 0xFFFF;
    rbScreenDraw.drawOperations = 0;

    for (int i = 0;
         i < RB_SCREEN_WIDTH * RB_SCREEN_HEIGHT;
         i++) {
        rbFrameBuffer[i] = 0x0000;
    }
}

inline void screenDrawPixel(
    int x,
    int y,
    uint16_t color
) {
    if (!rbScreenDraw.initialized) return;

    if (x < 0 || x >= RB_SCREEN_WIDTH ||
        y < 0 || y >= RB_SCREEN_HEIGHT) {
        return;
    }

    rbFrameBuffer[y * RB_SCREEN_WIDTH + x] = color;
    rbScreenDraw.drawOperations++;
}

inline void screenDrawFillRect(
    int x,
    int y,
    int width,
    int height,
    uint16_t color
) {
    if (!rbScreenDraw.initialized ||
        width <= 0 || height <= 0) {
        return;
    }

    int xEnd = x + width;
    int yEnd = y + height;

    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (xEnd > RB_SCREEN_WIDTH) xEnd = RB_SCREEN_WIDTH;
    if (yEnd > RB_SCREEN_HEIGHT) yEnd = RB_SCREEN_HEIGHT;

    for (int py = y; py < yEnd; py++) {
        for (int px = x; px < xEnd; px++) {
            rbFrameBuffer[py * RB_SCREEN_WIDTH + px] = color;
        }
    }

    rbScreenDraw.drawOperations++;
}

inline void screenDrawRect(
    int x,
    int y,
    int width,
    int height,
    uint16_t color
) {
    if (width <= 0 || height <= 0) return;

    screenDrawFillRect(x, y, width, 1, color);
    screenDrawFillRect(x, y + height - 1, width, 1, color);
    screenDrawFillRect(x, y, 1, height, color);
    screenDrawFillRect(x + width - 1, y, 1, height, color);
}

inline void screenDrawClear() {
    if (!rbScreenDraw.initialized) return;

    screenDrawFillRect(
        0,
        0,
        RB_SCREEN_WIDTH,
        RB_SCREEN_HEIGHT,
        rbScreenDraw.backgroundColor
    );

    displayRendererBeginFrame();
}

inline void screenDrawSetColors(
    uint16_t background,
    uint16_t text
) {
    rbScreenDraw.backgroundColor = background;
    rbScreenDraw.textColor = text;
}

// Compatibility with the text renderer
inline void screenDrawRecordOperation() {
    if (!rbScreenDraw.initialized) {
        return;
    }

    rbScreenDraw.drawOperations++;
}

inline uint16_t screenDrawGetPixel(int x, int y) {
    if (x < 0 || x >= RB_SCREEN_WIDTH ||
        y < 0 || y >= RB_SCREEN_HEIGHT) {
        return 0;
    }

    return rbFrameBuffer[y * RB_SCREEN_WIDTH + x];
}

inline uint32_t screenDrawOperationCount() {
    return rbScreenDraw.drawOperations;
}

inline bool screenDrawReady() {
    return rbScreenDraw.initialized;
}
