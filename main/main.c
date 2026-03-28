/*
 * SPDX-FileCopyrightText: 2025 Espressif Systems (Shanghai) CO LTD
 * SPDX-License-Identifier: Apache-2.0
 */

#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h" 
#include "cJSON.h"             
#include <string.h>

#include "driver/gpio.h"
#include "lvgl.h"
#include "bsp/esp-bsp.h"
#include "bsp/display.h"
#include "bsp_board_extra.h"

// UI Screen Headers
#include "ui/screens/screen_startup.h"
#include "ui/screens/screen_menu.h"
#include "ui/screens/screen_diagnostics.h" 
#include "ui/screens/screen_operate.h"   
#include "ui/screens/screen_service.h"

/* --- RUMBA32 COMMS HEADERS --- */
#include "rumba_uart.h"
#include "rumba_comms.h"

static const char *TAG = "A400";

// --- Hardware Output Pins ---
#define PIN_CATCHER_EXTEND  4  
#define PIN_CONVEYOR_RUN    5  
#define PIN_CONVEYOR_SENSOR 6  

// --- State Variables ---
int current_batch_count = 0;
bool is_conveyor_full = false;

/* ======== HARDWARE INIT & TASKS ======== */

void init_sync_hardware(void) {
    gpio_config_t io_out_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << PIN_CATCHER_EXTEND) | (1ULL << PIN_CONVEYOR_RUN),
        .pull_down_en = 0,
        .pull_up_en = 0
    };
    gpio_config(&io_out_conf);

    gpio_config_t io_in_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_INPUT,
        .pin_bit_mask = (1ULL << PIN_CONVEYOR_SENSOR),
        .pull_down_en = 0,
        .pull_up_en = 1
    };
    gpio_config(&io_in_conf);

    gpio_set_level(PIN_CATCHER_EXTEND, 0);
    gpio_set_level(PIN_CONVEYOR_RUN, 0);
}

void task_conveyor_monitor(void *arg) {
    while(1) {
        bool sensor_blocked = (gpio_get_level(PIN_CONVEYOR_SENSOR) == 0);
        
        if (sensor_blocked && !is_conveyor_full) {
            is_conveyor_full = true;
            ESP_LOGW(TAG, "CONVEYOR FULL - Sending Pause");
            // rumba_comms_send_string("{\"cmd\":\"PAUSE\"}\n"); 
        } 
        else if (!sensor_blocked && is_conveyor_full) {
            is_conveyor_full = false;
            ESP_LOGI(TAG, "CONVEYOR CLEAR - Sending Resume");
            // rumba_comms_send_string("{\"cmd\":\"RESUME\"}\n"); 
        }
        
        vTaskDelay(pdMS_TO_TICKS(100)); // Increased delay slightly for stability
    }
}

/* ======== RUMBA32 INCOMING DATA PARSER ======== */

void rumba_parse_incoming_json(const char* json_str) {
    // Only log if it's not a heartbeat to keep the serial buffer clear
    if (strstr(json_str, "ping") == NULL) {
        ESP_LOGI("RUMBA_RX", "%s", json_str);
    }

    if (strncmp(json_str, "<SYNC:", 6) == 0) {
        if (strstr(json_str, "CUT_START"))      gpio_set_level(PIN_CATCHER_EXTEND, 1);
        else if (strstr(json_str, "CUT_END"))   gpio_set_level(PIN_CATCHER_EXTEND, 0);
        else if (strstr(json_str, "SYS_START")) gpio_set_level(PIN_CONVEYOR_RUN, 1);
        else if (strstr(json_str, "SYS_STOP")) {
            gpio_set_level(PIN_CONVEYOR_RUN, 0);
            gpio_set_level(PIN_CATCHER_EXTEND, 0);
        }
        return; 
    }

    cJSON *root = cJSON_Parse(json_str);
    if (root == NULL) return;

    cJSON *cmd = cJSON_GetObjectItem(root, "cmd");
    if (cJSON_IsString(cmd)) {
        if (strcmp(cmd->valuestring, "DIAG_DATA") == 0) {
            diagnostics_state_t st_diag = {0};
            
            cJSON *c_rpm = cJSON_GetObjectItem(root, "c_rpm");
            st_diag.carriage_rpm = c_rpm ? (float)c_rpm->valuedouble : 0.0f;
            cJSON *f_rpm = cJSON_GetObjectItem(root, "f_rpm");
            st_diag.feed_rpm = f_rpm ? (float)f_rpm->valuedouble : 0.0f;
            cJSON *t_rpm = cJSON_GetObjectItem(root, "t_rpm");
            st_diag.thick_rpm = t_rpm ? (float)t_rpm->valuedouble : 0.0f;
            cJSON *conv_rpm = cJSON_GetObjectItem(root, "conv_rpm");
            st_diag.conv_rpm = conv_rpm ? (float)conv_rpm->valuedouble : 0.0f;
            
            st_diag.carriage_home = cJSON_IsTrue(cJSON_GetObjectItem(root, "h_pos"));
            st_diag.carriage_end  = cJSON_IsTrue(cJSON_GetObjectItem(root, "c_end"));
            st_diag.thick_home    = cJSON_IsTrue(cJSON_GetObjectItem(root, "t_home"));
            st_diag.thick_end     = cJSON_IsTrue(cJSON_GetObjectItem(root, "t_end"));
            st_diag.feed_home     = cJSON_IsTrue(cJSON_GetObjectItem(root, "f_home"));
            st_diag.feed_end      = cJSON_IsTrue(cJSON_GetObjectItem(root, "f_end"));
            st_diag.blade_contactor = cJSON_IsTrue(cJSON_GetObjectItem(root, "blade"));
            st_diag.safety_loop_ok  = cJSON_IsTrue(cJSON_GetObjectItem(root, "safe"));

            if (bsp_display_lock(0)) {
                diagnostics_set_state(&st_diag);
                bsp_display_unlock();
            }
        }
    }
    cJSON_Delete(root);
}

/* ======== UI FLOW CALLBACKS ======== */

static void menu_cb(menu_action_t action);

static void show_menu_again(void) {
    screen_menu_show(menu_cb);
}

static void service_action_cb(service_action_t action) {
    ESP_LOGI(TAG, "Service Action: %d", action);
}

static void menu_cb(menu_action_t action) {
    switch(action) {
        case MENU_DIAGNOSTICS: screen_diagnostics_show(show_menu_again); break;
        case MENU_OPERATE:     screen_operate_show(show_menu_again);     break;
        case MENU_SERVICE:     screen_service_show(service_action_cb, show_menu_again); break;
        default:               screen_menu_show(menu_cb);                break;
    }
}

static void startup_done(void) {
    screen_menu_show(menu_cb);
}

/* ======== APP MAIN ======== */

void app_main(void) {
    // 1. Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // 2. Load Calibration Data
    operate_load_from_nvs();

    // 3. Hardware Init (Critical: Setup GPIO before tasks)
    init_sync_hardware();
    rumba_uart_init(); 

    // 4. BSP Display Initialization
    bsp_display_cfg_t cfg = {
        .lvgl_port_cfg = ESP_LVGL_PORT_INIT_CONFIG(),
        .buffer_size = BSP_LCD_DRAW_BUFF_SIZE,
        .double_buffer = BSP_LCD_DRAW_BUFF_DOUBLE,
        .flags = {.buff_dma = true, .buff_spiram = true, .sw_rotate = true}
    };

    lv_display_t *disp = bsp_display_start_with_config(&cfg);
    bsp_display_backlight_on();
    if (disp) bsp_display_rotate(disp, LV_DISPLAY_ROTATION_180);

    // 5. Start Display Content
    if (bsp_display_lock(0)) {
        screen_startup_show(startup_done);
        bsp_display_unlock();
    }

    // 6. Start Background Tasks LAST (Prevent initialization collisions)
    
    /* --- DISABLED TO STOP CONSTANT HEARTBEAT PINGS ---
    TimerHandle_t heartbeat_timer = xTimerCreate(
        "HB", pdMS_TO_TICKS(1000), pdTRUE, (void *)0, 
        (TimerCallbackFunction_t)rumba_comms_send_heartbeat
    );
    if (heartbeat_timer) xTimerStart(heartbeat_timer, 0);
    ---------------------------------------------------- */

    // Increased stack size to 4096 for monitoring task
    xTaskCreate(task_conveyor_monitor, "conv_mon", 4096, NULL, 5, NULL);

    ESP_LOGI(TAG, "System Ready.");
}