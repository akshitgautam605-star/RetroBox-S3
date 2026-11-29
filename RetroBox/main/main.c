
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"

#include "driver/spi_master.h"
#include "driver/i2c_master.h"

#include "esp_adc/adc_oneshot.h"

#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_ili9488.h"

#include "dashboard.h"
#include "snake_game.h"
#include "sd_manager.h"

/* =========================================================
   HARDWARE CONFIGURATION
========================================================= */

#define TFT_WIDTH   480
#define TFT_HEIGHT  320

#define TFT_SCLK  12
#define TFT_MOSI  11
#define TFT_MISO  13
#define TFT_CS    10
#define TFT_DC     9
#define TFT_RST    8

#define I2C_SDA    6
#define I2C_SCL    7

#define PCF8574_ADDRESS 0x20

#define TFT_SPI_HOST SPI2_HOST

#define LEFT_X_CHANNEL  ADC_CHANNEL_0
#define LEFT_Y_CHANNEL  ADC_CHANNEL_1
#define RIGHT_X_CHANNEL ADC_CHANNEL_3
#define RIGHT_Y_CHANNEL ADC_CHANNEL_4

#define JOYSTICK_DEADZONE 600
#define CENTER_SAMPLES 32

#define CONTROL_DELAY_MS 20
#define DEBOUNCE_SAMPLES 2

static const char *TAG = "RETROBOX_OS40";

/* =========================================================
   HARDWARE HANDLES
========================================================= */

static esp_lcd_panel_handle_t panel = NULL;
static esp_lcd_panel_io_handle_t panel_io = NULL;

static uint16_t *framebuffer = NULL;

static i2c_master_bus_handle_t i2c_bus = NULL;
static i2c_master_dev_handle_t pcf_device = NULL;

static adc_oneshot_unit_handle_t adc_handle = NULL;

/* =========================================================
   CONTROLLER STATE
========================================================= */

static uint8_t button_state = 0xFF;
static uint8_t stable_buttons = 0xFF;
static uint8_t button_candidate = 0xFF;

static int button_counter = 0;

static int selected_index = 0;
static bool page_open = false;

static int joystick_center[4] = {
    2048, 2048, 2048, 2048
};

static int previous_direction[4] = {
    0, 0, 0, 0
};

static int direction_candidate[4] = {
    0, 0, 0, 0
};

static int direction_counter[4] = {
    0, 0, 0, 0
};

static uint8_t last_stable_buttons = 0xFF;

static const char *button_names[8] = {
    "A", "B", "X", "Y",
    "START", "SELECT", "BACK", "L1"
};

static const char *section_names[6] = {
    "GAMES",
    "SYSTEMS",
    "SEARCH",
    "FAVORITES",
    "SETTINGS",
    "SAVES"
};

/* =========================================================
   DISPLAY INITIALIZATION
========================================================= */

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
    ESP_ERROR_CHECK(
        esp_lcd_panel_disp_on_off(panel, true)
    );

    ESP_LOGI(TAG, "ILI9488 display ready");
}

/* =========================================================
   FRAMEBUFFER
========================================================= */

static void framebuffer_init(void)
{
    framebuffer = heap_caps_malloc(
        TFT_WIDTH * TFT_HEIGHT * sizeof(uint16_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT
    );

    if (framebuffer == NULL) {
        ESP_LOGE(TAG, "Framebuffer allocation failed");
        return;
    }

    for (int y = 0; y < TFT_HEIGHT; y++) {
        uint16_t color;

        if (y < 64)
            color = 0xF800;
        else if (y < 128)
            color = 0x07E0;
        else if (y < 192)
            color = 0x001F;
        else if (y < 256)
            color = 0xFFFF;
        else
            color = 0x0000;

        for (int x = 0; x < TFT_WIDTH; x++) {
            framebuffer[y * TFT_WIDTH + x] = color;
        }
    }

    ESP_ERROR_CHECK(
        esp_lcd_panel_draw_bitmap(
            panel,
            0,
            0,
            TFT_WIDTH,
            TFT_HEIGHT,
            framebuffer
        )
    );

    ESP_LOGI(TAG, "PSRAM framebuffer ready");
}

/* =========================================================
   PCF8574 INITIALIZATION
========================================================= */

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

    if (err != ESP_OK)
        return err;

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

    if (err != ESP_OK)
        return err;

    uint8_t release_pins = 0xFF;

    return i2c_master_transmit(
        pcf_device,
        &release_pins,
        1,
        100
    );
}

/* =========================================================
   BUTTON READING
========================================================= */

static bool pcf8574_read_buttons(void)
{
    if (pcf_device == NULL)
        return false;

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
    if (button > 7)
        return false;

    return (stable_buttons & (1U << button)) == 0;
}

/* =========================================================
   BUTTON DEBOUNCING
========================================================= */

static void update_button_debounce(void)
{
    if (button_state == button_candidate) {
        if (button_counter < DEBOUNCE_SAMPLES)
            button_counter++;
    } else {
        button_candidate = button_state;
        button_counter = 1;
    }

    if (button_counter >= DEBOUNCE_SAMPLES) {
        stable_buttons = button_candidate;
    }
}

/* =========================================================
   JOYSTICK INITIALIZATION
========================================================= */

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

    int total[4] = {0, 0, 0, 0};

    ESP_LOGI(
        TAG,
        "Keep both joysticks centered for calibration"
    );

    for (int sample = 0;
         sample < CENTER_SAMPLES;
         sample++) {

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
        joystick_center[i] =
            total[i] / CENTER_SAMPLES;
    }

    ESP_LOGI(TAG, "Joystick calibration complete");

    ESP_LOGI(
        TAG,
        "LX=%d LY=%d RX=%d RY=%d",
        joystick_center[0],
        joystick_center[1],
        joystick_center[2],
        joystick_center[3]
    );

    return ESP_OK;
}

/* =========================================================
   JOYSTICK DIRECTION
========================================================= */

static int joystick_direction(int value, int center)
{
    int difference = value - center;

    if (difference < -JOYSTICK_DEADZONE)
        return -1;

    if (difference > JOYSTICK_DEADZONE)
        return 1;

    return 0;
}

/* =========================================================
   HOME NAVIGATION
========================================================= */

static void move_dashboard(int axis, int direction)
{
    if (page_open)
        return;

    int row = selected_index / 3;
    int column = selected_index % 3;

    if (axis == 0) {
        column += direction;

        if (column < 0)
            column = 0;

        if (column > 2)
            column = 2;
    } else {
        row += direction;

        if (row < 0)
            row = 0;

        if (row > 1)
            row = 1;
    }

    int new_selection = row * 3 + column;

    if (new_selection != selected_index) {
        selected_index = new_selection;

        dashboard_set_selection(selected_index);

        ESP_LOGI(
            TAG,
            "Selected: %s",
            section_names[selected_index]
        );
    }
}

/* =========================================================
   PAGE NAVIGATION
========================================================= */

static void move_page(int direction)
{
    if (!page_open)
        return;

    dashboard_page_move(direction);
}

/* =========================================================
   JOYSTICK INPUT
========================================================= */

static void process_direction(int axis, int direction)
{
    if (direction == 0)
        return;

    if (!page_open) {
        if (axis == 0 || axis == 1) {
            move_dashboard(axis, direction);
        }

        return;
    }

    if (axis == 0) {
        if (selected_index == 2) {
            move_page(direction);
        }
    } else if (axis == 1) {
        move_page(direction);
    }
}

static void joystick_update(void)
{
    adc_channel_t channels[4] = {
        LEFT_X_CHANNEL,
        LEFT_Y_CHANNEL,
        RIGHT_X_CHANNEL,
        RIGHT_Y_CHANNEL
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

        if (direction != direction_candidate[i]) {
            direction_candidate[i] = direction;
            direction_counter[i] = 1;
        } else if (
            direction_counter[i] < DEBOUNCE_SAMPLES
        ) {
            direction_counter[i]++;
        }

        if (direction_counter[i] < DEBOUNCE_SAMPLES)
            continue;

        if (direction != previous_direction[i]) {
            if (direction != 0) {
                process_direction(i, direction);
            }

            previous_direction[i] = direction;
        }
    }
}

/* =========================================================
   BUTTON ACTIONS
========================================================= */

static void handle_button_press(int button)
{
    if (button == 0) {
        /* A BUTTON */

        if (!page_open) {
            dashboard_open_selected();

            page_open = true;

            ESP_LOGI(
                TAG,
                "Opened %s",
                section_names[selected_index]
            );

        } else if (selected_index == 0) {

            int game_index =
                dashboard_page_get_selection();

            if (game_index == 1) {
                ESP_LOGI(TAG, "Launching Snake");

                snake_game_run(
                    panel,
                    framebuffer,
                    adc_handle,
                    LEFT_X_CHANNEL,
                    LEFT_Y_CHANNEL,
                    joystick_center[0],
                    joystick_center[1],
                    pcf_device
                );

                dashboard_show();

                ESP_LOGI(TAG, "Snake exited");

            } else {
                dashboard_page_action();

                ESP_LOGI(
                    TAG,
                    "This game is not implemented yet"
                );
            }

        } else {
            dashboard_page_action();
        }

    } else if (button == 1) {
        /* B BUTTON */

        if (page_open) {
            dashboard_go_back();

            page_open = !dashboard_is_home();

            if (!page_open) {
                selected_index = 0;
                dashboard_set_selection(0);

                ESP_LOGI(TAG, "Returned to home");
            }
        } else {
            selected_index = 0;
            dashboard_set_selection(0);
        }

    } else if (button >= 2 && button < 8) {
        ESP_LOGI(
            TAG,
            "Button %s pressed",
            button_names[button]
        );
    }
}

/* =========================================================
   SYSTEM INFORMATION
========================================================= */

static void update_system_information(void)
{
    uint32_t heap =
        (uint32_t)heap_caps_get_free_size(
            MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT
        );

    uint32_t psram =
        (uint32_t)heap_caps_get_free_size(
            MALLOC_CAP_SPIRAM
        );

    uint32_t uptime =
        (uint32_t)(
            esp_timer_get_time() / 1000000ULL
        );

    dashboard_set_system_info(
        heap,
        psram,
        uptime
    );
}

/* =========================================================
   BUTTON EVENT PROCESSING
========================================================= */

static void process_button_events(void)
{
    for (int i = 0; i < 8; i++) {
        bool current_pressed = button_pressed(i);

        bool previous_pressed =
            (last_stable_buttons & (1U << i)) == 0;

        if (current_pressed && !previous_pressed) {
            handle_button_press(i);
        }
    }

    last_stable_buttons = stable_buttons;
}

/* =========================================================
   SD CARD INITIALIZATION
========================================================= */

static void retrobox_sd_init(void)
{
    ESP_LOGI(TAG, "Starting SD card manager");

    esp_err_t result = sd_manager_init();

    if (result == ESP_OK) {
        ESP_LOGI(
            TAG,
            "SD card ready: %lu MB",
            (unsigned long)sd_manager_get_size_mb()
        );
    } else {
        ESP_LOGW(
            TAG,
            "No SD card available. Continuing without SD."
        );
    }
}

/* =========================================================
   APPLICATION ENTRY
========================================================= */

/* =========================================================
   TEMPORARY DISPLAY-ONLY DIAGNOSTIC FIRMWARE
   This branch is isolated from main; normal console firmware
   on main remains unchanged.
========================================================= */

static void display_test_fill(uint16_t color)
{
    if (framebuffer == NULL) return;

    for (int i = 0; i < TFT_WIDTH * TFT_HEIGHT; i++) {
        framebuffer[i] = color;
    }

    ESP_ERROR_CHECK(
        esp_lcd_panel_draw_bitmap(
            panel, 0, 0, TFT_WIDTH, TFT_HEIGHT, framebuffer
        )
    );
}

static void display_test_bands(void)
{
    if (framebuffer == NULL) return;

    for (int y = 0; y < TFT_HEIGHT; y++) {
        uint16_t color;
        if (y < 64) color = 0xF800;       /* Red */
        else if (y < 128) color = 0x07E0; /* Green */
        else if (y < 192) color = 0x001F; /* Blue */
        else if (y < 256) color = 0xFFFF; /* White */
        else color = 0x0000;              /* Black */

        for (int x = 0; x < TFT_WIDTH; x++) {
            framebuffer[y * TFT_WIDTH + x] = color;
        }
    }

    ESP_ERROR_CHECK(
        esp_lcd_panel_draw_bitmap(
            panel, 0, 0, TFT_WIDTH, TFT_HEIGHT, framebuffer
        )
    );
}

void app_main(void)
{
    ESP_LOGI(TAG, "Starting ILI9488 display-only diagnostic");

    display_init();

    framebuffer = heap_caps_malloc(
        TFT_WIDTH * TFT_HEIGHT * sizeof(uint16_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT
    );

    if (framebuffer == NULL) {
        ESP_LOGE(TAG, "PSRAM framebuffer allocation failed");
        while (1) vTaskDelay(pdMS_TO_TICKS(1000));
    }

    ESP_LOGI(TAG, "Showing color bands: red/green/blue/white/black");
    display_test_bands();
    vTaskDelay(pdMS_TO_TICKS(4000));

    const uint16_t test_colors[] = {
        0xF800, 0x07E0, 0x001F, 0xFFFF, 0x0000, 0xFFE0, 0xF81F, 0x07FF
    };
    const char *test_names[] = {
        "RED", "GREEN", "BLUE", "WHITE", "BLACK", "YELLOW", "MAGENTA", "CYAN"
    };
    const size_t test_count = sizeof(test_colors) / sizeof(test_colors[0]);

    while (1) {
        for (size_t i = 0; i < test_count; i++) {
            ESP_LOGI(TAG, "Display color test: %s", test_names[i]);
            display_test_fill(test_colors[i]);
            vTaskDelay(pdMS_TO_TICKS(2500));
        }
    }
}
