// ========================================
// RetroBox S3 - Audio Manager
// ========================================

#pragma once

struct AudioState {
    bool enabled;
    bool muted;
    int volume;
    bool initialized;
};

static AudioState rbAudio = {
    true,
    false,
    70,
    false
};

// Initialize audio state
inline void audioInit() {
    rbAudio.enabled = true;
    rbAudio.muted = false;
    rbAudio.volume = 70;
    rbAudio.initialized = false;
}

// Set volume (0-100)
inline void audioSetVolume(int value) {
    if (value < 0) value = 0;
    if (value > 100) value = 100;

    rbAudio.volume = value;
}

// Enable/disable sound
inline void audioEnable(bool enabled) {
    rbAudio.enabled = enabled;
}

// Mute/unmute
inline void audioMute(bool muted) {
    rbAudio.muted = muted;
}

// Is audio allowed?
inline bool audioIsActive() {
    return rbAudio.enabled &&
           !rbAudio.muted &&
           rbAudio.volume > 0;
}

// Volume up
inline void audioVolumeUp() {
    audioSetVolume(rbAudio.volume + 5);
}

// Volume down
inline void audioVolumeDown() {
    audioSetVolume(rbAudio.volume - 5);
}
