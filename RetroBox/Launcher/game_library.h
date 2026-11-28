// ========================================
// RetroBox S3 - Game Library
// ========================================

#pragma once

struct GameEntry {
    const char* title;
    const char* system;
    const char* category;
    const char* filePath;
    bool favorite;
};

// Temporary sample games for development
static const GameEntry SAMPLE_GAMES[] = {
    {"Super Adventure", "NES", "Adventure", "/games/nes/adventure.nes", false},
    {"Pixel Racer", "NES", "Racing", "/games/nes/racer.nes", false},
    {"Space Battle", "Arcade", "Action", "/games/arcade/space.rom", true},
    {"Puzzle World", "Game Boy", "Puzzle", "/games/gb/puzzle.gb", false},
    {"Retro Quest", "Game Boy", "Adventure", "/games/gb/quest.gb", true}
};

// Sample game count
static const int SAMPLE_GAME_COUNT =
    sizeof(SAMPLE_GAMES) / sizeof(SAMPLE_GAMES[0]);
