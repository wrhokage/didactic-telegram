#ifndef RUMBA_COMMS_H
#define RUMBA_COMMS_H

#include <stdint.h>

// Generic formatted string sender
void rumba_comms_send_string(const char *fmt, ...);

// Main recipe command (Updated to include target_slices)
void rumba_comms_send_start_recipe(int target_slices, uint16_t thickness, float conv, float carriage, float chain, uint16_t feed_mm);

// Emergency Stop
void rumba_comms_send_stop(void);

// Keep-alive ping (Currently bypassed in main.c to prevent collisions)
void rumba_comms_send_heartbeat(void);

// Manual motor jogging (used for sharpening/cleaning)
void rumba_comms_send_jog_motor(const char *motor, const char *dir, float speed);

// Live Feed Jog (triggers the pusher block to advance instantly)
void rumba_comms_send_feed_position(uint16_t mm);

#endif // RUMBA_COMMS_H