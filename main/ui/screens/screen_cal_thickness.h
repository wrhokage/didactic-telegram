#pragma once
#include "lvgl.h"
#include <stdint.h>

typedef void (*cal_back_cb_t)(void);

void screen_cal_thickness_show(cal_back_cb_t back_cb);
