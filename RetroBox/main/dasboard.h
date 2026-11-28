
#ifndef RETROBOX_DASHBOARD_H
#define RETROBOX_DASHBOARD_H

#include <stdint.h>
#include "esp_lcd_panel_ops.h"

#define DASHBOARD_WIDTH 480
#define DASHBOARD_HEIGHT 320

void dashboard_init(
    esp_lcd_panel_handle_t panel,
    uint16_t *framebuffer
);

void dashboard_show(void);

#endif
