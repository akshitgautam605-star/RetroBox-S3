
#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "screen_draw.h"

#define RB_TEXT_MAX_LENGTH 64

struct TextRendererState {
    bool initialized;
    uint16_t textColor;
    uint16_t backgroundColor;
    uint32_t renderedTextCount;
    char lastText[RB_TEXT_MAX_LENGTH];
};

static TextRendererState rbTextRenderer = {
    false,
    0xFFFF,
    0x0000,
    0,
    {0}
};

inline void textRendererInit() {
    rbTextRenderer.initialized = true;
    rbTextRenderer.textColor = 0xFFFF;
    rbTextRenderer.backgroundColor = 0x0000;
    rbTextRenderer.renderedTextCount = 0;
    rbTextRenderer.lastText[0] = '\0';
}

inline void textRendererSetColors(
    uint16_t textColor,
    uint16_t backgroundColor
) {
    rbTextRenderer.textColor = textColor;
    rbTextRenderer.backgroundColor = backgroundColor;
}

inline void textRendererDraw(const char* text) {
    if (!rbTextRenderer.initialized ||
        !screenDrawReady() ||
        text == nullptr) {
        return;
    }

    size_t i = 0;

    while (text[i] != '\0' &&
           i < RB_TEXT_MAX_LENGTH - 1) {
        rbTextRenderer.lastText[i] = text[i];
        i++;
    }

    rbTextRenderer.lastText[i] = '\0';

    rbTextRenderer.renderedTextCount++;

    screenDrawRecordOperation();
}

inline uint32_t textRendererCount() {
    return rbTextRenderer.renderedTextCount;
}

inline const char* textRendererLastText() {
    return rbTextRenderer.lastText;
}

inline bool textRendererReady() {
    return rbTextRenderer.initialized;
}

