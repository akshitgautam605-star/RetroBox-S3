#ifndef SNAKE_GAME_H
#define SNAKE_GAME_H

#include "esp_lcd_panel_ops.h"
#include "esp_adc/adc_oneshot.h"
#include "driver/i2c_master.h"
#include "driver/adc.h"
#include <stdint.h>

void snake_game_run(
    esp_lcd_panel_handle_t panel,
    uint16_t *framebuffer,
    adc_oneshot_unit_handle_t adc,
    adc_channel_t x_channel,
    adc_channel_t y_channel,
    int x_center,
    int y_center,
    i2c_master_dev_handle_t pcf
);

#endif
