
#include "launcher.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main() {

    // Initialize RetroBox
    retroBoxInit();

    // Test graphics
    assert(rbGraphics.initialized);
    assert(graphicsGetSelection() == 0);

    // Test dashboard
    assert(rbDashboard.initialized);
    assert(strcmp(dashboardGetTitle(), "RetroBox S3") == 0);
    assert(dashboardGetMenuCount() == 9);

    // Test menu titles
    assert(strcmp(dashboardGetMenuTitle(0), "All Games") == 0);
    assert(strcmp(dashboardGetMenuTitle(8), "Settings") == 0);

    // Test dashboard selection
    navigationNext();
    dashboardSyncSelection();

    assert(dashboardGetSelection() == 1);
    assert(graphicsGetSelection() == 1);

    // Test navigation
    navigationPrevious();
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

    // Test themes
    themeSet(RB_THEME_CLASSIC);
    assert(themeGet() == RB_THEME_CLASSIC);

    printf("All RetroBox S3 tests passed!\n");

    return 0;
}
