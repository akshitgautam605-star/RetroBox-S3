
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_err.h"
#include "esp_heap_caps.h"

#include "driver/spi_master.h"
#include "driver/i2c_master.h"
#include "esp_adc/adc_oneshot.h"

#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_ili9488.h"

#include "sd_manager.h"

#define TFT_WIDTH   480
#define TFT_HEIGHT  320

// Provisional TFT pins
#define TFT_SCLK  12
#define TFT_MOSI  11
#define TFT_MISO  13
#define TFT_CS    10
#define TFT_DC     9
#define TFT_RST    8

// Provisional I2C pins
#define I2C_SDA    6
#define I2C_SCL    7

#define PCF8574_ADDRESS 0x20
#define TFT_SPI_HOST SPI2_HOST

// Joystick ADC1 channels
#define LEFT_X_CHANNEL  ADC_CHANNEL_0
#define LEFT_Y_CHANNEL  ADC_CHANNEL_1
#define RIGHT_X_CHANNEL ADC_CHANNEL_3
#define RIGHT_Y_CHANNEL ADC_CHANNEL_4

#define JOYSTICK_DEADZONE 600
#define CENTER_SAMPLES 32

static const char *TAG = "RETROBOX";

static esp_lcd_panel_handle_t panel = NULL;
static esp_lcd_panel_io_handle_t panel_io = NULL;
static uint16_t *framebuffer = NULL;

static i2c_master_bus_handle_t i2c_bus = NULL;
static i2c_master_dev_handle_t pcf_device = NULL;

static adc_oneshot_unit_handle_t adc_handle = NULL;

static uint8_t button_state = 0xFF;

static const char *button_names[8] = {
    "A", "B", "X", "Y",
    "START", "SELECT", "BACK", "L1"
};

static int joystick_center[4] = {
    2048, 2048, 2048, 2048
};

static int previous_direction[4] = {
    0, 0, 0, 0
};

// ---------------- DISPLAY ----------------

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
            &panel_io
        )
    );

    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = TFT_RST,
        .bits_per_pixel = 18,
        .color_space = ESP_LCD_COLOR_SPACE_BGR
    };

    ESP_ERROR_CHECK(
        esp_lcd_new_panel_ili9488(
            panel_io,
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

// ---------------- TEST SCREEN ----------------

static void draw_test_screen(void)
{
    framebuffer = heap_caps_malloc(
        TFT_WIDTH * TFT_HEIGHT * sizeof(uint16_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT
    );

    if (framebuffer == NULL) {
        ESP_LOGE(TAG, "PSRAM allocation failed");
        return;
    }

    for (int y = 0; y < TFT_HEIGHT; y++) {
        uint16_t color;

        if (y < 64) color = 0xF800;
        else if (y < 128) color = 0x07E0;
        else if (y < 192) color = 0x001F;
        else if (y < 256) color = 0xFFFF;
        else color = 0x0000;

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

// ---------------- PCF8574 ----------------

static esp_err_t pcf8574_init(void)
{
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = I2C_SDA,
        .scl_io_num = I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true
    };

    esp_err_t err = i2c_new_master_bus(
        &bus_config,
        &i2c_bus
    );

    if (err != ESP_OK) return err;

    i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = PCF8574_ADDRESS,
        .scl_speed_hz = 100000
    };

    err = i2c_master_bus_add_device(
        i2c_bus,
        &device_config,
        &pcf_device
    );

    if (err != ESP_OK) return err;

    uint8_t release_pins = 0xFF;

    return i2c_master_transmit(
        pcf_device,
        &release_pins,
        1,
        100
    );
}

static bool pcf8574_read_buttons(void)
{
    if (pcf_device == NULL) return false;

    uint8_t value = 0xFF;

    if (i2c_master_receive(
        pcf_device,
        &value,
        1,
        100
    ) != ESP_OK) {
        return false;
    }

    button_state = value;
    return true;
}

static bool button_pressed(uint8_t button)
{
    if (button > 7) return false;

    return (button_state & (1U << button)) == 0;
}

// ---------------- JOYSTICKS ----------------

static esp_err_t joystick_init(void)
{
    adc_oneshot_unit_init_cfg_t unit_config = {
        .unit_id = ADC_UNIT_1,
        .ulp_mode = ADC_ULP_MODE_DISABLE
    };

    ESP_ERROR_CHECK(
        adc_oneshot_new_unit(
            &unit_config,
            &adc_handle
        )
    );

    adc_channel_t channels[4] = {
        LEFT_X_CHANNEL,
        LEFT_Y_CHANNEL,
        RIGHT_X_CHANNEL,
        RIGHT_Y_CHANNEL
    };

    adc_oneshot_chan_cfg_t channel_config = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT
    };

    for (int i = 0; i < 4; i++) {
        ESP_ERROR_CHECK(
            adc_oneshot_config_channel(
                adc_handle,
                channels[i],
                &channel_config
            )
        );
    }

    ESP_LOGI(TAG, "Four joystick axes configured");

    int total[4] = {0, 0, 0, 0};

    for (int sample = 0; sample < CENTER_SAMPLES; sample++) {
        for (int i = 0; i < 4; i++) {
            int raw = 0;

            ESP_ERROR_CHECK(
                adc_oneshot_read(
                    adc_handle,
                    channels[i],
                    &raw
                )
            );

            total[i] += raw;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }

    for (int i = 0; i < 4; i++) {
        joystick_center[i] = total[i] / CENTER_SAMPLES;
    }

    ESP_LOGI(TAG, "Joystick centers calibrated");

    return ESP_OK;
}

static int joystick_direction(int value, int center)
{
    int difference = value - center;

    if (difference < -JOYSTICK_DEADZONE) return -1;
    if (difference > JOYSTICK_DEADZONE) return 1;

    return 0;
}

static void joystick_update(void)
{
    adc_channel_t channels[4] = {
        LEFT_X_CHANNEL,
        LEFT_Y_CHANNEL,
        RIGHT_X_CHANNEL,
        RIGHT_Y_CHANNEL
    };

    const char *axis_names[4] = {
        "LEFT X",
        "LEFT Y",
        "RIGHT X",
        "RIGHT Y"
    };

    for (int i = 0; i < 4; i++) {
        int raw = 0;

        if (adc_oneshot_read(
            adc_handle,
            channels[i],
            &raw
        ) != ESP_OK) {
            continue;
        }

        int direction = joystick_direction(
            raw,
            joystick_center[i]
        );

        if (direction != previous_direction[i]) {
            if (i == 0 || i == 2) {
                const char *name =
                    direction < 0 ? "LEFT" :
                    direction > 0 ? "RIGHT" : "CENTER";

                ESP_LOGI(TAG, "%s: %s", axis_names[i], name);
            } else {
                const char *name =
                    direction < 0 ? "UP" :
                    direction > 0 ? "DOWN" : "CENTER";

                ESP_LOGI(TAG, "%s: %s", axis_names[i], name);
            }

            previous_direction[i] = direction;
        }
    }
}

// ---------------- MICROSD ----------------

static void sd_init(void)
{
    ESP_LOGI(TAG, "Initializing microSD card");

    esp_err_t err = sdManagerInit();

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "microSD card ready");
        sdManagerListGames();
    } else {
        ESP_LOGW(
            TAG,
            "microSD unavailable: %s",
            esp_err_to_name(err)
        );

        ESP_LOGW(TAG, "RetroBox will continue without SD");
    }
}

// ---------------- MAIN ----------------

void app_main(void)
{
    ESP_LOGI(TAG, "Starting RetroBox S3");

    ESP_LOGI(
        TAG,
        "Free PSRAM: %u bytes",
        (unsigned int)heap_caps_get_free_size(
            MALLOC_CAP_SPIRAM
        )
    );

    display_init();
    draw_test_screen();

    if (pcf8574_init() == ESP_OK) {
        ESP_LOGI(TAG, "PCF8574 initialized");
    } else {
        ESP_LOGW(TAG, "PCF8574 not detected");
    }

    ESP_ERROR_CHECK(joystick_init());

    // Initialize SD after the other peripherals
    sd_init();

    uint8_t previous_buttons = 0xFF;

    ESP_LOGI(TAG, "RetroBox input system ready");

    while (1) {
        if (pcf8574_read_buttons()) {
            for (int i = 0; i < 8; i++) {
                bool current_pressed = button_pressed(i);
                bool old_pressed =
                    (previous_buttons & (1U << i)) == 0;

                if (current_pressed && !old_pressed) {
                    ESP_LOGI(
                        TAG,
                        "%s pressed",
                        button_names[i]
                    );
                }
            }

            previous_buttons = button_state;
        }

        joystick_update();

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
