// ========================================
// RetroBox S3 - Control Mapping
// ========================================

#pragma once

enum RetroBoxButton {
    RB_BTN_NONE,
    RB_BTN_UP,
    RB_BTN_DOWN,
    RB_BTN_LEFT,
    RB_BTN_RIGHT,
    RB_BTN_A,
    RB_BTN_B,
    RB_BTN_X,
    RB_BTN_Y,
    RB_BTN_START,
    RB_BTN_SELECT,
    RB_BTN_BACK,
    RB_BTN_L1,
    RB_BTN_R1,
    RB_BTN_L2,
    RB_BTN_R2,
    RB_BTN_VOLUME_UP,
    RB_BTN_VOLUME_DOWN
};

struct RetroBoxControlState {
    bool up;
    bool down;
    bool left;
    bool right;

    bool a;
    bool b;
    bool x;
    bool y;

    bool start;
    bool select;
    bool back;

    bool l1;
    bool r1;
    bool l2;
    bool r2;

    bool volumeUp;
    bool volumeDown;
};

// All controls start released
static RetroBoxControlState rbControls = {false};

// Clear all button states
inline void controlsClear() {
    rbControls = {false};
}
