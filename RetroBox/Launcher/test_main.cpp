
#include "launcher.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main() {
    retroBoxInit();

    // Launcher tests
    assert(rbGraphics.initialized);
    assert(graphicsGetSelection() == 0);
    assert(rbDashboard.initialized);
    assert(strcmp(dashboardGetTitle(), "RetroBox S3") == 0);
    assert(dashboardGetMenuCount() == 9);

    // Display renderer tests
    assert(displayRendererReady());
    assert(displayRendererWidth() == 480);
    assert(displayRendererHeight() == 320);
    assert(displayRendererFrameCount() == 0);

    // Screen drawing tests
    assert(screenDrawReady());
    assert(screenDrawOperationCount() == 0);

    screenDrawClear();
    assert(screenDrawOperationCount() == 1);
    assert(displayRendererFrameCount() == 1);

    screenDrawRecordOperation();
    assert(screenDrawOperationCount() == 2);

    screenDrawSetColors(0x0000, 0xFFFF);

    // Navigation tests
    navigationNext();
    dashboardSyncSelection();
    assert(dashboardGetSelection() == 1);

    navigationPrevious();
    navigationHome();
    assert(navigationGetScreen() == RB_NAV_HOME);

    // Favorites tests
    assert(favoritesCount() == 2);

    // Recent games tests
    recentAdd(1);
    recentAdd(2);
    assert(recentGet(0) == 2);

    // Search tests
    searchClear();
    searchAddChar('S');
    searchGames();
    assert(searchState.resultCount >= 1);

    // Save tests
    assert(saveRegister(0, 0, 123));
    assert(saveSlotOccupied(0));
    assert(saveCount() == 1);

    // Audio tests
    audioSetVolume(50);
    assert(rbAudio.volume == 50);
    audioMute(true);
    assert(!audioIsActive());

    // Theme tests
    themeSet(RB_THEME_CLASSIC);
    assert(themeGet() == RB_THEME_CLASSIC);

    printf("All RetroBox S3 tests passed!\n");

    return 0;
}
