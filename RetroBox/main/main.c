
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_err.h"
#include "esp_heap_caps.h"

#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_ili9488.h"

#define TFT_WIDTH   480
#define TFT_HEIGHT  320

// PROVISIONAL GPIO PLAN — verify before wiring.
#define TFT_SCLK  12
#define TFT_MOSI  11
#define TFT_MISO  13
#define TFT_CS    10
#define TFT_DC     9
#define TFT_RST    8

#define TFT_SPI_HOST SPI2_HOST

static const char *TAG = "RETROBOX";

static esp_lcd_panel_handle_t panel = NULL;
static uint16_t *framebuffer = NULL;

static void display_init(void)
{
    spi_bus_config_t bus_config = {
        .sclk_io_num = TFT_SCLK,
        .mosi_io_num = TFT_MOSI,
        .miso_io_num = TFT_MISO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = TFT_WIDTH * 40 * 3
    };

    ESP_ERROR_CHECK(
        spi_bus_initialize(
            TFT_SPI_HOST,
            &bus_config,
            SPI_DMA_CH_AUTO
        )
    );

    esp_lcd_panel_io_handle_t io = NULL;

    esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = TFT_CS,
        .dc_gpio_num = TFT_DC,
        .spi_mode = 0,
        .pclk_hz = 4 * 1000 * 1000,
        .trans_queue_depth = 10,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8
    };

    ESP_ERROR_CHECK(
        esp_lcd_new_panel_io_spi(
            (esp_lcd_spi_bus_handle_t)TFT_SPI_HOST,
            &io_config,
            &io
        )
    );

    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = TFT_RST,
        .bits_per_pixel = 18,
        .color_space = ESP_LCD_COLOR_SPACE_BGR
    };

    ESP_ERROR_CHECK(
        esp_lcd_new_panel_ili9488(
            io,
            &panel_config,
            TFT_WIDTH * 40,
            &panel
        )
    );

    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));

    ESP_LOGI(TAG, "ILI9488 initialized");
}

static void draw_test_screen(void)
{
    framebuffer = heap_caps_malloc(
        TFT_WIDTH * TFT_HEIGHT * sizeof(uint16_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT
    );

    if (framebuffer == NULL) {
        ESP_LOGE(TAG, "PSRAM framebuffer allocation failed");
        return;
    }

    for (int y = 0; y < TFT_HEIGHT; y++) {
        uint16_t color;

        if (y < 64) {
            color = 0xF800; // Red
        } else if (y < 128) {
            color = 0x07E0; // Green
        } else if (y < 192) {
            color = 0x001F; // Blue
        } else if (y < 256) {
            color = 0xFFFF; // White
        } else {
            color = 0x0000; // Black
        }

        for (int x = 0; x < TFT_WIDTH; x++) {
            framebuffer[y * TFT_WIDTH + x] = color;
        }
    }

    ESP_ERROR_CHECK(
        esp_lcd_panel_draw_bitmap(
            panel,
            0, 0,
            TFT_WIDTH, TFT_HEIGHT,
            framebuffer
        )
    );

    ESP_LOGI(TAG, "Display test pattern sent");
}

void app_main(void)
{
    ESP_LOGI(TAG, "Starting RetroBox S3");

    display_init();
    draw_test_screen();

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
