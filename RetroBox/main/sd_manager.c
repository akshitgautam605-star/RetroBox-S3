
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/stat.h>

#include "esp_log.h"
#include "esp_err.h"
#include "esp_vfs_fat.h"

#include "driver/spi_master.h"
#include "driver/sdspi_host.h"

#include "sdmmc_cmd.h"
#include "sd_manager.h"

#define SD_MOUNT_POINT "/sdcard"

#define SD_PIN_SCK  14
#define SD_PIN_MOSI 15
#define SD_PIN_MISO 16
#define SD_PIN_CS   17

static const char *TAG = "RETROBOX_SD";

static sdmmc_card_t *sd_card = NULL;
static bool sd_mounted = false;
static bool sd_bus_initialized = false;

esp_err_t sd_manager_init(void)
{
    if (sd_mounted) {
        ESP_LOGI(TAG, "SD card already mounted");
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Starting SD card system");

    spi_bus_config_t bus_config = {
        .mosi_io_num = SD_PIN_MOSI,
        .miso_io_num = SD_PIN_MISO,
        .sclk_io_num = SD_PIN_SCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096
    };

    esp_err_t ret = spi_bus_initialize(
        SPI3_HOST,
        &bus_config,
        SPI_DMA_CH_AUTO
    );

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SPI3 initialization failed: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    sd_bus_initialized = true;

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SPI3_HOST;

    sdspi_device_config_t slot_config =
        SDSPI_DEVICE_CONFIG_DEFAULT();

    slot_config.host_id = SPI3_HOST;
    slot_config.gpio_cs = SD_PIN_CS;

    esp_vfs_fat_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 8,
        .allocation_unit_size = 16 * 1024
    };

    ret = esp_vfs_fat_sdspi_mount(
        SD_MOUNT_POINT,
        &host,
        &slot_config,
        &mount_config,
        &sd_card
    );

    if (ret != ESP_OK) {
        ESP_LOGW(TAG,
                 "SD card unavailable: %s",
                 esp_err_to_name(ret));

        spi_bus_free(SPI3_HOST);
        sd_bus_initialized = false;
        sd_card = NULL;

        return ret;
    }

    sd_mounted = true;

    ESP_LOGI(TAG, "SD card mounted successfully");

    sdmmc_card_print_info(stdout, sd_card);

    mkdir("/sdcard/ROMs", 0775);
    mkdir("/sdcard/Saves", 0775);
    mkdir("/sdcard/BIOS", 0775);
    mkdir("/sdcard/Media", 0775);

    ESP_LOGI(TAG, "RetroBox folders ready");

    return ESP_OK;
}

void sd_manager_deinit(void)
{
    if (sd_mounted) {
        esp_vfs_fat_sdcard_unmount(
            SD_MOUNT_POINT,
            sd_card
        );

        sd_card = NULL;
        sd_mounted = false;
    }

    if (sd_bus_initialized) {
        spi_bus_free(SPI3_HOST);
        sd_bus_initialized = false;
    }

    ESP_LOGI(TAG, "SD card stopped");
}

bool sd_manager_is_mounted(void)
{
    return sd_mounted;
}

uint32_t sd_manager_get_size_mb(void)
{
    if (!sd_mounted || sd_card == NULL) {
        return 0;
    }

    uint64_t bytes =
        (uint64_t)sd_card->csd.capacity *
        sd_card->csd.sector_size;

    return (uint32_t)(bytes / (1024 * 1024));
}
