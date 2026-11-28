// ========================================
// RetroBox S3 - Launcher Test Program
// ========================================

#include "launcher.h"
#include <assert.h>
#include <stdio.h>

int main() {
    // Initialize all launcher modules
    retroBoxInit();

    // Test initial navigation
    assert(navigationGetScreen() == RB_NAV_HOME);

    // Test menu movement
    navigationNext();
    assert(rbNavigation.selectedItem == 1);

    navigationPrevious();
    assert(rbNavigation.selectedItem == 0);

    // Test opening a menu
    navigationOpenSelected();
    assert(navigationGetScreen() == RB_NAV_GAMES);

    // Test returning home
    navigationHome();
    assert(navigationGetScreen() == RB_NAV_HOME);

    // Test favorites
    assert(favoritesCount() == 2);

    // Test recently played
    recentAdd(1);
    recentAdd(2);
    assert(recentGet(0) == 2);
    assert(recentGet(1) == 1);

    // Test game search
    searchClear();
    searchAddChar('S');
    searchAddChar('u');
    searchAddChar('p');
    searchAddChar('e');
    searchAddChar('r');
    searchGames();
    assert(searchState.resultCount >= 1);

    // Test save slots
    assert(saveRegister(0, 0, 123));
    assert(saveSlotOccupied(0));
    assert(saveCount() == 1);

    // Test audio
    audioSetVolume(50);
    assert(rbAudio.volume == 50);
    audioMute(true);
    assert(!audioIsActive());

    // Test theme
    themeSet(RB_THEME_CLASSIC);
    assert(themeGet() == RB_THEME_CLASSIC);

    printf("RetroBox S3 launcher tests passed!\\n");
    return 0;
}
