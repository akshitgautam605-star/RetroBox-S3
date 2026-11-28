
#ifndef SD_MANAGER_H
#define SD_MANAGER_H

#include <stdbool.h>
#include "esp_err.h"

esp_err_t sdManagerInit(void);
bool sdManagerReady(void);
void sdManagerListGames(void);

#endif
