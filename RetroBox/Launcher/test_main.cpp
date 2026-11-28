
#include "launcher.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main() {
    retroBoxInit();

    // Launcher tests
    assert(rbGraphics.initialized);
    assert(rbDashboard.initialized);
    assert(strcmp(dashboardGetTitle(), "RetroBox S3") == 0);
    assert(dashboardGetMenuCount() == 9);

    // Display tests
    assert(displayRendererReady());
    assert(displayRendererWidth() == 480);
    assert(displayRendererHeight() == 320);

    // Screen drawing tests
    assert(screenDrawReady());
    screenDrawClear();
    assert(screenDrawOperationCount() == 1);

    // Text renderer tests
    assert(textRendererReady());
    assert(textRendererCount() == 0);

    textRendererDraw("RetroBox S3");
    assert(textRendererCount() == 1);
    assert(strcmp(textRendererLastText(), "RetroBox S3") == 0);

    textRendererDraw("All Games");
    assert(textRendererCount() == 2);
    assert(strcmp(textRendererLastText(), "All Games") == 0);

    textRendererSetColors(0xFFFF, 0x0000);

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
