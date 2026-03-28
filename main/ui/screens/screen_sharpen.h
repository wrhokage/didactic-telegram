#ifndef SCREEN_SHARPEN_H
#define SCREEN_SHARPEN_H

#include "lvgl.h"

typedef void (*sharpen_back_cb_t)(void);

/**
 * Loads the sharpening service screen.
 * @param back_cb Function to return to the previous menu.
 */
void screen_sharpen_show(sharpen_back_cb_t back_cb);

#endif