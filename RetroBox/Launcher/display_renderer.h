
#pragma once

#include <stdint.h>
#include <stdbool.h>

struct DisplayRenderer {
    bool initialized;
    uint16_t width;
    uint16_t height;
    uint32_t frameCount;
};

static DisplayRenderer rbDisplay = {
    false,
    480,
    320,
    0
};

inline void displayRendererInit() {
    rbDisplay.initialized = true;
    rbDisplay.width = 480;
    rbDisplay.height = 320;
    rbDisplay.frameCount = 0;
}

inline void displayRendererBeginFrame() {
    if (!rbDisplay.initialized) {
        return;
    }

    rbDisplay.frameCount++;
}

inline uint16_t displayRendererWidth() {
    return rbDisplay.width;
}

inline uint16_t displayRendererHeight() {
    return rbDisplay.height;
}

inline uint32_t displayRendererFrameCount() {
    return rbDisplay.frameCount;
}

inline bool displayRendererReady() {
    return rbDisplay.initialized;
}
