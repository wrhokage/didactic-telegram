#include "rumba_comms.h"
#include "rumba_uart.h"
#include "esp_log.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static const char *TAG = "RUMBA_COMMS";

// Generic helper to send a formatted string over UART
void rumba_comms_send_string(const char *fmt, ...) {
    char buf[256];
    va_list args;
    va_start(args, fmt);
    int len = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    
    if (len > 0 && len < sizeof(buf)) {
        // Use ESP_LOGI instead of printf for thread-safety 
        // to prevent Watchdog timeouts during UART writes.
        ESP_LOGI(TAG, "TX_GENERIC: %s", buf);
        rumba_uart_send(buf);
    }
}

// Thread-safe recipe transmission
void rumba_comms_send_start_recipe(int target_slices, uint16_t thickness, float conv, float carriage, float chain, uint16_t feed_mm) {
    char tx_buffer[256];
    
    int len = snprintf(tx_buffer, sizeof(tx_buffer), 
             "{\"cmd\":\"START\", \"batch\":%d, \"thick\":%u, \"conv\":%.2f, \"car\":%.2f, \"chain\":%.2f, \"feed\":%u}\n", 
             target_slices, thickness, conv, carriage, chain, feed_mm);
    
    if (len > 0 && len < sizeof(tx_buffer)) {
        ESP_LOGI(TAG, "TX_START: %s", tx_buffer);
        rumba_uart_send(tx_buffer);
    }
}

void rumba_comms_send_stop(void) {
    const char *stop_json = "{\"cmd\":\"STOP\"}\n";
    ESP_LOGI(TAG, "TX_STOP");
    rumba_uart_send(stop_json);
}

void rumba_comms_send_heartbeat(void) {
    // Ping remains silent to avoid flooding the log
    rumba_uart_send("{\"cmd\":\"ping\"}\n");
}

void rumba_comms_send_jog_motor(const char *motor, const char *dir, float speed) {
    char buf[128];
    snprintf(buf, sizeof(buf), "{\"cmd\":\"JOG\", \"motor\":\"%s\", \"dir\":\"%s\", \"spd\":%.2f}\n", 
             motor, dir, speed);
    ESP_LOGI(TAG, "TX_JOG: %s", buf);
    rumba_uart_send(buf);
}

void rumba_comms_send_feed_position(uint16_t mm) {
    char buf[64];
    snprintf(buf, sizeof(buf), "{\"cmd\":\"feed_pos\", \"mm\":%u}\n", mm);
    rumba_uart_send(buf);
}