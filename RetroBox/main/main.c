
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_heap_caps.h"

static const char *TAG = "RETROBOX";

void app_main(void)
{
    ESP_LOGI(TAG, "==========================");
    ESP_LOGI(TAG, "      RETROBOX S3");
    ESP_LOGI(TAG, "  ESP32-S3 Firmware Boot");
    ESP_LOGI(TAG, "==========================");

    size_t psram = heap_caps_get_free_size(
        MALLOC_CAP_SPIRAM
    );

    ESP_LOGI(TAG, "Free PSRAM: %u bytes",
             (unsigned int)psram);

    while (1) {
        ESP_LOGI(TAG, "RetroBox firmware is running!");
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}
