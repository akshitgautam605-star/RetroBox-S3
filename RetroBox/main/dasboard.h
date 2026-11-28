
#ifndef RETROBOX_DASHBOARD_H
#define RETROBOX_DASHBOARD_H

#include <stdbool.h>

typedef enum {
    DASH_HOME,
    DASH_GAMES,
    DASH_SYSTEMS,
    DASH_FAVORITES,
    DASH_SETTINGS,
    DASH_SEARCH
} dashboard_page_t;

void dashboard_init(void);
void dashboard_show(dashboard_page_t page);
void dashboard_update(void);

#endif
