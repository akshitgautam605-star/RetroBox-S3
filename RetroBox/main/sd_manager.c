
#include "sd_manager.h"

#include <stdio.h>
#include <dirent.h>
#include <string.h>

#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "driver/spi_master.h"
#include "driver/sdspi_host.h"
#include "sdmmc_cmd.h"

#define SD_MOUNT_POINT "/sdcard"

#define SD_MOSI 15
#define SD_MISO 16
#define SD_SCLK 17
#define SD_CS   14

static const char *TAG = "RETROBOX_SD";

static sdmmc_card_t *card = NULL;
static bool sd_ready = false;

esp_err_t sdManagerInit(void)
{
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SPI3_HOST;

    spi_bus_config_t bus_config = {
        .mosi_io_num = SD_MOSI,
        .miso_io_num = SD_MISO,
        .sclk_io_num = SD_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096
    };

    esp_err_t err = spi_bus_initialize(
        host.slot,
        &bus_config,
        SPI_DMA_CH_AUTO
    );

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "SD SPI bus failed: %s",
                 esp_err_to_name(err));
        return err;
    }

    sdspi_device_config_t slot_config =
        SDSPI_DEVICE_CONFIG_DEFAULT();

    slot_config.gpio_cs = SD_CS;
    slot_config.host_id = host.slot;

    esp_vfs_fat_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 8,
        .allocation_unit_size = 16 * 1024
    };

    err = esp_vfs_fat_sdspi_mount(
        SD_MOUNT_POINT,
        &host,
        &slot_config,
        &mount_config,
        &card
    );

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "SD mount failed: %s",
                 esp_err_to_name(err));
        return err;
    }

    sd_ready = true;

    sdmmc_card_print_info(stdout, card);

    ESP_LOGI(TAG, "SD card mounted successfully");

    return ESP_OK;
}

bool sdManagerReady(void)
{
    return sd_ready;
}

void sdManagerListGames(void)
{
    if (!sd_ready) {
        ESP_LOGW(TAG, "SD card unavailable");
        return;
    }

    DIR *directory = opendir(SD_MOUNT_POINT);

    if (directory == NULL) {
        ESP_LOGE(TAG, "Cannot open SD directory");
        return;
    }

    struct dirent *entry;

    while ((entry = readdir(directory)) != NULL) {
        if (entry->d_name[0] == '.') {
            continue;
        }

        ESP_LOGI(TAG, "SD file: %s", entry->d_name);
    }

    closedir(directory);
}
