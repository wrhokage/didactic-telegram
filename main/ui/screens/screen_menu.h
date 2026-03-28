#pragma once
#include "lvgl.h"

typedef enum {
    MENU_OPERATE = 0,
    MENU_DIAGNOSTICS,
    MENU_SERVICE
} menu_action_t;

typedef void (*menu_select_cb_t)(menu_action_t action);

void screen_menu_show(menu_select_cb_t cb);