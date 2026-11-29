
#ifndef RETROBOX_DASHBOARD_H
#define RETROBOX_DASHBOARD_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_lcd_panel_ops.h"

#define DASHBOARD_WIDTH  480
#define DASHBOARD_HEIGHT 320
#define DASHBOARD_ITEMS  6

/* Dashboard initialization and display */
void dashboard_init(
    esp_lcd_panel_handle_t panel,
    uint16_t *framebuffer
);

void dashboard_show(void);
void dashboard_set_selection(int selection);
void dashboard_open_selected(void);
void dashboard_go_back(void);

/* Menu navigation */
void dashboard_page_move(int direction);
void dashboard_page_action(void);
int dashboard_page_get_selection(void);
bool dashboard_is_home(void);

/* Game and favorites */
bool dashboard_is_snake_favorite(void);
void dashboard_toggle_snake_favorite(void);

/* Search */
void dashboard_clear_search(void);
const char *dashboard_get_search_text(void);

/* Settings */
bool dashboard_sound_enabled(void);
bool dashboard_brightness_high(void);
bool dashboard_joystick_enabled(void);

/* System information */
void dashboard_set_system_info(
    uint32_t heap,
    uint32_t psram,
    uint32_t uptime_seconds
);

#endif
