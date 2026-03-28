#include "lvgl.h"
#include "motor_logic.h"
#include <stdio.h>

static lv_obj_t * create_cali_row(lv_obj_t * parent, const char * name, int * val, int min, int max, int step);

void screen_calibration_show(void (*back_cb)(void)) {
    lv_obj_t * scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F19), 0);

    // Header
    lv_obj_t * header = lv_obj_create(scr);
    lv_obj_set_size(header, 1024, 70);
    lv_obj_set_style_bg_color(header, lv_color_hex(0x161C24), 0);
    
    lv_obj_t * lbl_title = lv_label_create(header);
    lv_label_set_text(lbl_title, "SYSTEM CALIBRATION & TUNING");
    lv_obj_center(lbl_title);

    // List Container
    lv_obj_t * list = lv_obj_create(scr);
    lv_obj_set_size(list, 900, 450);
    lv_obj_align(list, LV_ALIGN_CENTER, 0, 20);
    lv_obj_set_style_bg_color(list, lv_color_hex(0x161C24), 0);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);

    // Calibration Rows
    create_cali_row(list, "Approach Duration (ms)", &cali_approach_ms, 50, 500, 10);
    create_cali_row(list, "Cutting Duration (ms)", &cali_slice_ms, 100, 1000, 10);
    create_cali_row(list, "Return Speed (%)", &cali_return_speed, 50, 100, 5);

    // Back Button
    lv_obj_t * btn_back = lv_btn_create(scr);
    lv_obj_align(btn_back, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    lv_obj_add_event_cb(btn_back, (lv_event_cb_t)back_cb, LV_EVENT_CLICKED, NULL);
    lv_label_set_text(lv_label_create(btn_back), "SAVE & EXIT");
    
    lv_screen_load(scr);
}

static void value_changed_cb(lv_event_t * e) {
    lv_obj_t * spinbox = lv_event_get_target(e);
    int * target_val = lv_event_get_user_data(e);
    *target_val = lv_spinbox_get_value(spinbox);
}

static lv_obj_t * create_cali_row(lv_obj_t * parent, const char * name, int * val, int min, int max, int step) {
    lv_obj_t * cont = lv_obj_create(parent);
    lv_obj_set_size(cont, 850, 80);
    lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t * lbl = lv_label_create(cont);
    lv_label_set_text(lbl, name);

    lv_obj_t * spinbox = lv_spinbox_create(cont);
    lv_spinbox_set_range(spinbox, min, max);
    lv_spinbox_set_digit_format(spinbox, 4, 0);
    lv_spinbox_set_value(spinbox, *val);
    lv_obj_set_width(spinbox, 100);
    lv_obj_add_event_cb(spinbox, value_changed_cb, LV_EVENT_VALUE_CHANGED, val);

    return cont;
}