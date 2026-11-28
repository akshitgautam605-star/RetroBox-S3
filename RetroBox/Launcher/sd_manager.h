// ========================================
// RetroBox S3 - SD Card Manager
// ========================================

#pragma once

enum SDStatus {
    SD_NOT_CHECKED,
    SD_READY,
    SD_ERROR,
    SD_MISSING
};

struct SDCardInfo {
    SDStatus status;
    unsigned long capacityMB;
    unsigned long usedMB;
    unsigned long freeMB;
    int gameCount;
};

static SDCardInfo rbSD = {
    SD_NOT_CHECKED,
    0,
    0,
    0,
    0
};

// RetroBox SD card folder structure
static const char RB_SD_GAMES[]     = "/games";
static const char RB_SD_SAVES[]     = "/saves";
static const char RB_SD_ARTWORK[]   = "/artwork";
static const char RB_SD_CONFIG[]    = "/config";

// Set SD card status
inline void sdSetStatus(SDStatus status) {
    rbSD.status = status;
}

// Check if SD card is ready
inline bool sdIsReady() {
    return rbSD.status == SD_READY;
}

// Update storage information
inline void sdUpdateInfo(
    unsigned long capacity,
    unsigned long used,
    unsigned long freeSpace,
    int games
) {
    rbSD.capacityMB = capacity;
    rbSD.usedMB = used;
    rbSD.freeMB = freeSpace;
    rbSD.gameCount = games;
}

// Reset SD card information
inline void sdResetInfo() {
    rbSD.status = SD_NOT_CHECKED;
    rbSD.capacityMB = 0;
    rbSD.usedMB = 0;
    rbSD.freeMB = 0;
    rbSD.gameCount = 0;
}
