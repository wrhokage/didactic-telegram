#pragma once
#include "lvgl.h"

typedef void (*clean_back_cb_t)(void);
void screen_cleaning_show(clean_back_cb_t back_cb);
