#ifndef SCREEN_SERVICE_H
#define SCREEN_SERVICE_H

#include "lvgl.h"

// Define the actions specific to the Service Screen
typedef enum {
    SERVICE_ACTION_CALIBRATE,
    SERVICE_ACTION_RESET,
} service_action_t;

// Define the callback signatures
typedef void (*service_action_cb_t)(service_action_t action);
typedef void (*service_back_cb_t)(void);

// Expose the show function
void screen_service_show(service_action_cb_t action_cb, service_back_cb_t back_fn);

#endif // SCREEN_SERVICE_H