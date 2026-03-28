#include "ui/screens/screen_service.h"
#include "ui/screens/screen_operate.h" 
#include "rumba_comms.h"
#include "esp_log.h"
#include <stdlib.h> 

static const char *TAG = "SERVICE_UI";

extern operate_state_t st; 
extern void operate_save_to_nvs(void);

static lv_obj_t * ui_input_actual;
static lv_obj_t * ui_keyboard; 

static void ta_event_cb(lv_event_t * e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * ta = lv_event_get_target(e);
    
    if (code == LV_EVENT_FOCUSED) {
        lv_obj_clear_flag(ui_keyboard, LV_OBJ_FLAG_HIDDEN);
        lv_keyboard_set_textarea(ui_keyboard, ta);
    } 
    else if (code == LV_EVENT_DEFOCUSED) {
        lv_obj_add_flag(ui_keyboard, LV_OBJ_FLAG_HIDDEN);
        lv_keyboard_set_textarea(ui_keyboard, NULL);
    } 
    else if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        lv_obj_add_flag(ui_keyboard, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_state(ta, LV_STATE_FOCUSED);
    }
}

static void btn_calibrate_save_cb(lv_event_t * e) {
    const char * input_txt = lv_textarea_get_text(ui_input_actual);
    float measured_mm = atof(input_txt);
    float target_mm = (float)st.thickness_tenths_mm / 10.0f;

    if (measured_mm > 0.01f) {
        st.thickness_scaling_factor *= (target_mm / measured_mm);
        operate_save_to_nvs(); 
        
        ESP_LOGI(TAG, "New Scaling Factor Saved: %.4f", st.thickness_scaling_factor);
        
        lv_textarea_set_text(ui_input_actual, "");
        lv_textarea_set_placeholder_text(ui_input_actual, "SAVED!");
        
        lv_obj_add_flag(ui_keyboard, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_state(ui_input_actual, LV_STATE_FOCUSED);
    }
}

static void btn_test_cb(lv_event_t * e) {
    ESP_LOGI(TAG, "Commanding test slice...");
    rumba_comms_send_start_recipe(1, st.thickness_tenths_mm, 0.35f, 0.5f, 0.5f, 50);
}

static void btn_back_wrapper_cb(lv_event_t * e) {
    service_back_cb_t back_fn = (service_back_cb_t)lv_event_get_user_data(e);
    if(back_fn) back_fn();
}

void screen_service_show(service_action_cb_t action_cb, service_back_cb_t back_fn) {
    lv_obj_t * scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F14), 0);

    lv_obj_t * title = lv_label_create(scr);
    lv_label_set_text(title, "CALIBRATION RECIPE");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_32, 0); 
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    lv_obj_t * step1 = lv_label_create(scr);
    lv_label_set_text(step1, "1. Run a test slice (Uses current slider setting)");
    lv_obj_set_style_text_font(step1, &lv_font_montserrat_22, 0); 
    lv_obj_set_style_text_color(step1, lv_color_hex(0xAAAAAA), 0);
    lv_obj_align(step1, LV_ALIGN_TOP_MID, 0, 90); 

    lv_obj_t * btn_test = lv_btn_create(scr);
    lv_obj_set_size(btn_test, 300, 70); 
    lv_obj_align(btn_test, LV_ALIGN_TOP_MID, 0, 130); 
    lv_obj_set_style_bg_color(btn_test, lv_color_hex(0x2BA6FF), 0);
    
    lv_obj_t * lbl_test = lv_label_create(btn_test);
    lv_label_set_text(lbl_test, "START TEST CUT");
    lv_obj_set_style_text_font(lbl_test, &lv_font_montserrat_22, 0); 
    lv_obj_set_style_text_color(lbl_test, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(lbl_test);
    
    lv_obj_add_event_cb(btn_test, btn_test_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * step2 = lv_label_create(scr);
    lv_label_set_text(step2, "2. Measure slice & enter actual width (mm)");
    lv_obj_set_style_text_font(step2, &lv_font_montserrat_22, 0); 
    lv_obj_set_style_text_color(step2, lv_color_hex(0xAAAAAA), 0);
    lv_obj_align(step2, LV_ALIGN_TOP_MID, 0, 230); 

    ui_input_actual = lv_textarea_create(scr);
    lv_obj_set_size(ui_input_actual, 220, 60); 
    lv_obj_set_style_text_font(ui_input_actual, &lv_font_montserrat_22, 0); 
    lv_obj_align(ui_input_actual, LV_ALIGN_TOP_MID, 0, 270); 
    lv_textarea_set_placeholder_text(ui_input_actual, "Ex: 9.5");
    lv_textarea_set_one_line(ui_input_actual, true);
    
    lv_obj_add_event_cb(ui_input_actual, ta_event_cb, LV_EVENT_ALL, NULL);

    lv_obj_t * btn_save = lv_btn_create(scr);
    lv_obj_set_size(btn_save, 300, 70); 
    lv_obj_align(btn_save, LV_ALIGN_TOP_MID, 0, 360); 
    lv_obj_set_style_bg_color(btn_save, lv_color_hex(0x2ECC71), 0);
    
    lv_obj_t * lbl_save = lv_label_create(btn_save);
    lv_label_set_text(lbl_save, "SAVE TO MEMORY");
    lv_obj_set_style_text_font(lbl_save, &lv_font_montserrat_22, 0); 
    lv_obj_set_style_text_color(lbl_save, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(lbl_save);

    lv_obj_add_event_cb(btn_save, btn_calibrate_save_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 140, 60); 
    lv_obj_align(btn_back, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x18212C), 0);
    
    lv_obj_t * lbl_back = lv_label_create(btn_back);
    lv_label_set_text(lbl_back, "BACK");
    lv_obj_set_style_text_font(lbl_back, &lv_font_montserrat_22, 0); 
    lv_obj_set_style_text_color(lbl_back, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(lbl_back);

    lv_obj_add_event_cb(btn_back, btn_back_wrapper_cb, LV_EVENT_CLICKED, (void*)back_fn);

    ui_keyboard = lv_keyboard_create(scr);
    lv_keyboard_set_mode(ui_keyboard, LV_KEYBOARD_MODE_NUMBER);
    lv_obj_set_size(ui_keyboard, LV_PCT(100), LV_PCT(45)); 
    lv_obj_align(ui_keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(ui_keyboard, LV_OBJ_FLAG_HIDDEN);

    lv_scr_load(scr);
}