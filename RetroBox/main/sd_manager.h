#ifndef SD_MANAGER_H
#define SD_MANAGER_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

esp_err_t sd_manager_init(void);
void sd_manager_deinit(void);

bool sd_manager_is_mounted(void);
uint32_t sd_manager_get_size_mb(void);

#endif
