#ifndef DASHBOARD_H
#define DASHBOARD_H

#include <stdint.h>
#include "esp_lcd_panel_ops.h"

#define DASHBOARD_ITEMS 6

void dashboard_init(
    esp_lcd_panel_handle_t panel,
    uint16_t *framebuffer
);

void dashboard_set_selection(int selection);

void dashboard_open_selected(void);

void dashboard_go_back(void);

void dashboard_page_move(int direction);

void dashboard_show(void);

#endif
