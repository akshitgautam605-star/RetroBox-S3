
#pragma once

#include <stdint.h>
#include <stdbool.h>

#include "screen_draw.h"

#define RB_TEXT_MAX_LENGTH 64

struct TextRendererState {
    bool initialized;
    uint16_t textColor;
    uint16_t backgroundColor;
    uint32_t renderedTextCount;
    char lastText[RB_TEXT_MAX_LENGTH];
    int cursorX;
    int cursorY;
    int fontScale;
};

static TextRendererState rbTextRenderer = {
    false, 0xFFFF, 0x0000, 0, {0}, 0, 0, 2
};

// Each character uses 7 rows of 5 pixels.
inline const uint8_t* textRendererGlyph(char c) {
    static const uint8_t blank[7] = {0,0,0,0,0,0,0};
    static const uint8_t question[7] = {14,17,1,2,4,0,4};

    #define RB_GLYPH(name, ...) \
        static const uint8_t name[7] = {__VA_ARGS__}

    RB_GLYPH(A,14,17,17,31,17,17,17);
    RB_GLYPH(B,30,17,17,30,17,17,30);
    RB_GLYPH(C,14,17,16,16,16,17,14);
    RB_GLYPH(D,30,17,17,17,17,17,30);
    RB_GLYPH(E,31,16,16,30,16,16,31);
    RB_GLYPH(F,31,16,16,30,16,16,16);
    RB_GLYPH(G,14,17,16,23,17,17,15);
    RB_GLYPH(H,17,17,17,31,17,17,17);
    RB_GLYPH(I,14,4,4,4,4,4,14);
    RB_GLYPH(J,7,2,2,2,18,18,12);
    RB_GLYPH(K,17,18,20,24,20,18,17);
    RB_GLYPH(L,16,16,16,16,16,16,31);
    RB_GLYPH(M,17,27,21,21,17,17,17);
    RB_GLYPH(N,17,25,21,19,17,17,17);
    RB_GLYPH(O,14,17,17,17,17,17,14);
    RB_GLYPH(P,30,17,17,30,16,16,16);
    RB_GLYPH(Q,14,17,17,17,21,18,13);
    RB_GLYPH(R,30,17,17,30,20,18,17);
    RB_GLYPH(S,15,16,16,14,1,1,30);
    RB_GLYPH(T,31,4,4,4,4,4,4);
    RB_GLYPH(U,17,17,17,17,17,17,14);
    RB_GLYPH(V,17,17,17,17,17,10,4);
    RB_GLYPH(W,17,17,17,21,21,21,10);
    RB_GLYPH(X,17,17,10,4,10,17,17);
    RB_GLYPH(Y,17,17,10,4,4,4,4);
    RB_GLYPH(Z,31,1,2,4,8,16,31);

    RB_GLYPH(N0,14,17,19,21,25,17,14);
    RB_GLYPH(N1,4,12,4,4,4,4,14);
    RB_GLYPH(N2,14,17,1,2,4,8,31);
    RB_GLYPH(N3,30,1,1,14,1,1,30);
    RB_GLYPH(N4,2,6,10,18,31,2,2);
    RB_GLYPH(N5,31,16,16,30,1,1,30);
    RB_GLYPH(N6,14,16,16,30,17,17,14);
    RB_GLYPH(N7,31,1,2,4,8,8,8);
    RB_GLYPH(N8,14,17,17,14,17,17,14);
    RB_GLYPH(N9,14,17,17,15,1,1,14);

    RB_GLYPH(DASH,0,0,0,31,0,0,0);
    RB_GLYPH(PERIOD,0,0,0,0,0,12,12);
    RB_GLYPH(COLON,0,12,12,0,12,12,0);
    RB_GLYPH(EXCL,4,4,4,4,4,0,4);
    RB_GLYPH(PLUS,0,4,4,31,4,4,0);
    RB_GLYPH(SLASH,1,2,2,4,8,8,16);

    switch (c) {
        case 'A': return A; case 'B': return B;
        case 'C': return C; case 'D': return D;
        case 'E': return E; case 'F': return F;
        case 'G': return G; case 'H': return H;
        case 'I': return I; case 'J': return J;
        case 'K': return K; case 'L': return L;
        case 'M': return M; case 'N': return N;
        case 'O': return O; case 'P': return P;
        case 'Q': return Q; case 'R': return R;
        case 'S': return S; case 'T': return T;
        case 'U': return U; case 'V': return V;
        case 'W': return W; case 'X': return X;
        case 'Y': return Y; case 'Z': return Z;

        case '0': return N0; case '1': return N1;
        case '2': return N2; case '3': return N3;
        case '4': return N4; case '5': return N5;
        case '6': return N6; case '7': return N7;
        case '8': return N8; case '9': return N9;

        case '-': return DASH;
        case '.': return PERIOD;
        case ':': return COLON;
        case '!': return EXCL;
        case '+': return PLUS;
        case '/': return SLASH;
        case ' ': return blank;
        default: return question;
    }

    #undef RB_GLYPH
}

inline void textRendererInit() {
    rbTextRenderer.initialized = true;
    rbTextRenderer.textColor = 0xFFFF;
    rbTextRenderer.backgroundColor = 0x0000;
    rbTextRenderer.renderedTextCount = 0;
    rbTextRenderer.lastText[0] = '\0';
    rbTextRenderer.cursorX = 0;
    rbTextRenderer.cursorY = 0;
    rbTextRenderer.fontScale = 2;
}

inline void textRendererSetColors(
    uint16_t textColor,
    uint16_t backgroundColor
) {
    rbTextRenderer.textColor = textColor;
    rbTextRenderer.backgroundColor = backgroundColor;
}

inline void textRendererSetScale(int scale) {
    if (scale < 1) scale = 1;
    if (scale > 5) scale = 5;
    rbTextRenderer.fontScale = scale;
}

inline void textRendererSetCursor(int x, int y) {
    rbTextRenderer.cursorX = x;
    rbTextRenderer.cursorY = y;
}

inline void textRendererDrawAt(
    const char* text,
    int x,
    int y,
    uint16_t color,
    int scale
) {
    if (!rbTextRenderer.initialized ||
        !screenDrawReady() ||
        text == nullptr) {
        return;
    }

    if (scale < 1) scale = 1;
    if (scale > 5) scale = 5;

    int startX = x;
    int i = 0;

    while (text[i] != '\0' && i < RB_TEXT_MAX_LENGTH - 1) {
        char c = text[i];

        if (c >= 'a' && c <= 'z') {
            c = (char)(c - 'a' + 'A');
        }

        const uint8_t* glyph = textRendererGlyph(c);

        for (int row = 0; row < 7; row++) {
            for (int col = 0; col < 5; col++) {
                if (glyph[row] & (1 << (4 - col))) {
                    screenDrawFillRect(
                        x + col * scale,
                        y + row * scale,
                        scale,
                        scale,
                        color
                    );
                }
            }
        }

        x += 6 * scale;
        i++;
    }

    rbTextRenderer.renderedTextCount++;
}

inline void textRendererDraw(const char* text) {
    if (!rbTextRenderer.initialized || text == nullptr) {
        return;
    }

    int i = 0;

    while (text[i] != '\0' && i < RB_TEXT_MAX_LENGTH - 1) {
        rbTextRenderer.lastText[i] = text[i];
        i++;
    }

    rbTextRenderer.lastText[i] = '\0';

    textRendererDrawAt(
        text,
        rbTextRenderer.cursorX,
        rbTextRenderer.cursorY,
        rbTextRenderer.textColor,
        rbTextRenderer.fontScale
    );

    rbTextRenderer.cursorY += 9 * rbTextRenderer.fontScale;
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
