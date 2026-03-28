#include "rumba_uart.h"
#include "rumba_comms.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "RUMBA_UART";

// --- UART Hardware Configuration ---
// FIXED: Pins now match your physical IO4/IO5 wiring and the comments.
#define TXD_PIN         (GPIO_NUM_4)
#define RXD_PIN         (GPIO_NUM_5)

#define RUMBA_UART_PORT UART_NUM_2
#define UART_BAUD_RATE  115200
#define RX_BUF_SIZE     1024

/**
 * @brief Background Task: Continuously listens for JSON data from RUMBA32
 */
static void rumba_uart_rx_task(void *arg) {
    uint8_t* data = (uint8_t*) malloc(RX_BUF_SIZE);
    if (data == NULL) {
        ESP_LOGE(TAG, "Failed to allocate UART RX buffer!");
        vTaskDelete(NULL);
        return;
    }

    char line_buffer[512];
    int line_pos = 0;

    ESP_LOGI(TAG, "UART RX Task Started on RX Pin %d...", RXD_PIN);

    while (1) {
        // Read data from the UART hardware buffer
        int rxBytes = uart_read_bytes(RUMBA_UART_PORT, data, RX_BUF_SIZE, 10 / portTICK_PERIOD_MS);
        
        if (rxBytes > 0) {
            for (int i = 0; i < rxBytes; i++) {
                char c = (char)data[i];
                
                if (c == '\n' || c == '\r') {
                    if (line_pos > 0) {
                        line_buffer[line_pos] = '\0'; // Null-terminate
                        
                        // --- THE SPAM FILTER ---
                        // Only log to PC if it's NOT a routine diagnostic heartbeat
                        if (strstr(line_buffer, "\"DIAG_DATA\"") == NULL) {
                            ESP_LOGI(TAG, "RX <- %s", line_buffer);
                        }
                        
                        // Bridge to the JSON parser in main.c (updates the UI)
                        rumba_parse_incoming_json(line_buffer);
                        
                        line_pos = 0; 
                    }
                } else {
                    if (line_pos < sizeof(line_buffer) - 1) {
                        line_buffer[line_pos++] = c;
                    } else {
                        line_pos = 0; // Reset on overflow
                    }
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    free(data);
    vTaskDelete(NULL);
}

// --- Public Functions ---

void rumba_uart_init(void) {
    const uart_config_t uart_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    // 1. Configure UART parameters
    ESP_ERROR_CHECK(uart_param_config(RUMBA_UART_PORT, &uart_config));

    // 2. Set physical pins (TX: GPIO 4, RX: GPIO 5)
    ESP_ERROR_CHECK(uart_set_pin(RUMBA_UART_PORT, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    // 3. Install UART driver (Double buffer size for RX stability)
    ESP_ERROR_CHECK(uart_driver_install(RUMBA_UART_PORT, RX_BUF_SIZE * 2, 0, 0, NULL, 0));

    // 4. Start high-priority listening task
    xTaskCreate(rumba_uart_rx_task, "rumba_uart_rx_task", 4096, NULL, 10, NULL);
    
    ESP_LOGI(TAG, "RUMBA32 Bridge Online. TX:GPIO%d, RX:GPIO%d", TXD_PIN, RXD_PIN);
}

void rumba_uart_send(const char* data) {
    if (data != NULL) {
        uart_write_bytes(RUMBA_UART_PORT, data, strlen(data));
    }
}

void rumba_uart_send_string(const char* str) {
    if (str != NULL) {
        uart_write_bytes(RUMBA_UART_PORT, str, strlen(str));
        // Send newline so the RUMBA32 parser triggers
        uart_write_bytes(RUMBA_UART_PORT, "\n", 1);
    }
}