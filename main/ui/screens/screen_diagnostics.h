#ifndef SCREEN_DIAGNOSTICS_H
#define SCREEN_DIAGNOSTICS_H

#include "lvgl.h"
#include <stdbool.h>

// Callback for the back button
typedef void (*diag_back_cb_t)(void);

// Comprehensive Diagnostics State
typedef struct {
    // Motor Speeds (RPM or PWM)
    float carriage_rpm;
    float feed_rpm;
    float thick_rpm;
    float conv_rpm;
    float chain_rpm; // <-- THIS IS THE MISSING VARIABLE
    
    // Limit & Home Sensors
    bool carriage_home;
    bool carriage_end;
    bool thick_home;
    bool thick_end;
    bool feed_home;
    bool feed_end;
    
    // Safety & Relays
    bool blade_contactor;
    bool safety_loop_ok;
} diagnostics_state_t;

// Expose UI Functions
void screen_diagnostics_show(diag_back_cb_t back_fn);
void diagnostics_set_state(const diagnostics_state_t *st);

#endif // SCREEN_DIAGNOSTICS_H