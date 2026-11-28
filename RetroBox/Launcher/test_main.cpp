
#include "launcher.h"
#include <assert.h>
#include <stdio.h>

int main() {

    // Initialize launcher
    retroBoxInit();

    // Test graphics initialization
    assert(rbGraphics.initialized == true);
    assert(graphicsGetSelection() == 0);

    // Test graphics selection
    graphicsSetSelection(3);
    assert(graphicsGetSelection() == 3);

    // Test frame counter
    graphicsNextFrame();
    assert(rbGraphics.frameCount == 1);

    // Test navigation
    assert(navigationGetScreen() == RB_NAV_HOME);

    navigationNext();
    assert(rbNavigation.selectedItem == 1);

    navigationPrevious();
    assert(rbNavigation.selectedItem == 0);

    navigationOpenSelected();
    assert(navigationGetScreen() == RB_NAV_GAMES);

    navigationHome();
    assert(navigationGetScreen() == RB_NAV_HOME);

    // Test favorites
    assert(favoritesCount() == 2);

    // Test recently played
    recentAdd(1);
    recentAdd(2);
    assert(recentGet(0) == 2);
    assert(recentGet(1) == 1);

    // Test search
    searchClear();
    searchAddChar('S');
    searchAddChar('u');
    searchSearch:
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

    printf("RetroBox S3 tests passed!\n");

    return 0;
}
