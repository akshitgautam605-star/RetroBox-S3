// ========================================
// RetroBox S3 - Save Game Manager
// ========================================

#pragma once

#include "game_library.h"

#define RB_SAVE_SLOTS 3

struct GameSaveInfo {
    bool occupied;
    int gameIndex;
    int slotNumber;
    unsigned long saveTimestamp;
};

struct SaveManagerState {
    GameSaveInfo slots[RB_SAVE_SLOTS];
    int selectedSlot;
};

static SaveManagerState rbSaveManager = {};

// Initialize save slots
inline void saveManagerInit() {
    for (int i = 0; i < RB_SAVE_SLOTS; i++) {
        rbSaveManager.slots[i].occupied = false;
        rbSaveManager.slots[i].gameIndex = -1;
        rbSaveManager.slots[i].slotNumber = i + 1;
        rbSaveManager.slots[i].saveTimestamp = 0;
    }

    rbSaveManager.selectedSlot = 0;
}

// Select a save slot
inline bool saveSelectSlot(int slot) {
    if (slot < 0 || slot >= RB_SAVE_SLOTS) {
        return false;
    }

    rbSaveManager.selectedSlot = slot;
    return true;
}

// Check if slot is occupied
inline bool saveSlotOccupied(int slot) {
    if (slot < 0 || slot >= RB_SAVE_SLOTS) {
        return false;
    }

    return rbSaveManager.slots[slot].occupied;
}

// Register save metadata
inline bool saveRegister(
    int slot,
    int gameIndex,
    unsigned long timestamp
) {
    if (slot < 0 || slot >= RB_SAVE_SLOTS) {
        return false;
    }

    if (gameIndex < 0 || gameIndex >= SAMPLE_GAME_COUNT) {
        return false;
    }

    rbSaveManager.slots[slot].occupied = true;
    rbSaveManager.slots[slot].gameIndex = gameIndex;
    rbSaveManager.slots[slot].slotNumber = slot + 1;
    rbSaveManager.slots[slot].saveTimestamp = timestamp;

    return true;
}

// Delete save metadata
inline void saveDelete(int slot) {
    if (slot < 0 || slot >= RB_SAVE_SLOTS) {
        return;
    }

    rbSaveManager.slots[slot].occupied = false;
    rbSaveManager.slots[slot].gameIndex = -1;
    rbSaveManager.slots[slot].saveTimestamp = 0;
}

// Count occupied slots
inline int saveCount() {
    int count = 0;

    for (int i = 0; i < RB_SAVE_SLOTS; i++) {
        if (rbSaveManager.slots[i].occupied) {
            count++;
        }
    }

    return count;
}
