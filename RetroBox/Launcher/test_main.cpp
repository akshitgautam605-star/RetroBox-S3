
#include "launcher.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main() {
    retroBoxInit();

    // Launcher
    assert(rbGraphics.initialized);
    assert(rbDashboard.initialized);
    assert(strcmp(dashboardGetTitle(), "RetroBox S3") == 0);
    assert(dashboardGetMenuCount() == 9);

    // Display
    assert(displayRendererReady());
    assert(displayRendererWidth() == 480);
    assert(displayRendererHeight() == 320);

    // Graphics
    assert(screenDrawReady());
    assert(screenDrawGetPixel(0, 0) == RB_COLOR_PANEL);

    screenDrawPixel(10, 10, RB_COLOR_CYAN);
    assert(screenDrawGetPixel(10, 10) == RB_COLOR_CYAN);

    screenDrawFillRect(20, 20, 10, 10, RB_COLOR_PURPLE);
    assert(screenDrawGetPixel(25, 25) == RB_COLOR_PURPLE);

    // Text renderer
    assert(textRendererReady());
    assert(textRendererCount() > 0);

    // Dashboard renderer
    assert(dashboardRendererReady());
    assert(dashboardRendererCount() == 1);
    assert(dashboardRendererSelection() == 0);

    // Navigation and dashboard refresh
    navigationNext();
    dashboardSyncSelection();
    dashboardRendererDraw();

    assert(dashboardGetSelection() == 1);
    assert(dashboardRendererSelection() == 1);
    assert(dashboardRendererCount() == 2);

    navigationPrevious();
    dashboardSyncSelection();
    dashboardRendererDraw();

    assert(dashboardGetSelection() == 0);

    // Favorites
    assert(favoritesCount() == 2);

    // Recent games
    recentAdd(1);
    recentAdd(2);
    assert(recentGet(0) == 2);

    // Search
    searchClear();
    searchAddChar('S');
    searchGames();
    assert(searchState.resultCount >= 1);

    // Save manager
    assert(saveRegister(0, 0, 123));
    assert(saveSlotOccupied(0));
    assert(saveCount() == 1);

    // Audio
    audioSetVolume(50);
    assert(rbAudio.volume == 50);
    audioMute(true);
    assert(!audioIsActive());

    // Theme
    themeSet(RB_THEME_CLASSIC);
    assert(themeGet() == RB_THEME_CLASSIC);

    printf("All RetroBox S3 dashboard tests passed!\n");

    return 0;
}
