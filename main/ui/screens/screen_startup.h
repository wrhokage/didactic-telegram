#pragma once
#include "lvgl.h"

typedef void (*startup_done_cb_t)(void);

void screen_startup_show(startup_done_cb_t cb);
void screen_startup_set_status(const char *line1, const char *line2);
void screen_startup_set_progress(int pct);
