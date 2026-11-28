
#ifndef PCF8574_MANAGER_H
#define PCF8574_MANAGER_H

#include <stdint.h>

#define RB_PCF8574_ADDRESS 0x20

enum RBButton {
    RB_BUTTON_A = 0,
    RB_BUTTON_B,
    RB_BUTTON_X,
    RB_BUTTON_Y,
    RB_BUTTON_START,
    RB_BUTTON_SELECT,
    RB_BUTTON_BACK,
    RB_BUTTON_L1,
    RB_BUTTON_COUNT
};

struct PCF8574State {
    uint8_t inputState;
    uint8_t buttonPin[RB_BUTTON_COUNT];
    bool initialized;
};

static PCF8574State rbPCF8574 = {
    0xFF,
    {0, 1, 2, 3, 4, 5, 6, 7},
    false
};

// Initialize the software button manager.
// This does not yet communicate with physical I2C hardware.
inline void pcf8574Init() {
    rbPCF8574.inputState = 0xFF;
    rbPCF8574.initialized = true;
}

inline void pcf8574SetInputState(uint8_t state) {
    rbPCF8574.inputState = state;
}

inline bool pcf8574ButtonPressed(RBButton button) {
    if (!rbPCF8574.initialized) return false;
    if (button >= RB_BUTTON_COUNT) return false;

    uint8_t pin = rbPCF8574.buttonPin[button];
    return (rbPCF8574.inputState & (1U << pin)) == 0;
}

inline void pcf8574SetButtonPin(
    RBButton button,
    uint8_t pin
) {
    if (button >= RB_BUTTON_COUNT || pin > 7) return;
    rbPCF8574.buttonPin[button] = pin;
}

inline bool pcf8574Ready() {
    return rbPCF8574.initialized;
}

#endif
