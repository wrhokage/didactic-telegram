#include "ui/screens/screen_diagnostics.h"
#include <stdio.h>

extern void rumba_uart_send(const char * str);

static diag_back_cb_t g_back = NULL;
static diagnostics_state_t current_diag_st;

// --- UI Element Pointers ---
static lv_obj_t * val_c_rpm;
static lv_obj_t * val_f_rpm;
static lv_obj_t * val_t_rpm;
static lv_obj_t * val_conv_rpm;
static lv_obj_t * val_chain_rpm; 

static lv_obj_t * led_c_home;
static lv_obj_t * led_c_end;
static lv_obj_t * led_t_home;
static lv_obj_t * led_t_end;
static lv_obj_t * led_f_home;
static lv_obj_t * led_f_end;
static lv_obj_t * led_blade;
static lv_obj_t * led_safety;

// --- MOTOR JOG DATA ---
typedef struct {
    const char * motor;
    int dir;
} diag_jog_t;

static diag_jog_t j_car_f = {"CARRIAGE", 1};
static diag_jog_t j_car_r = {"CARRIAGE", -1};
static diag_jog_t j_fed_f = {"FEED", 1};
static diag_jog_t j_fed_r = {"FEED", -1};
static diag_jog_t j_thk_f = {"THICKNESS", 1};
static diag_jog_t j_thk_r = {"THICKNESS", -1};
static diag_jog_t j_cnv_f = {"CONVEYOR", 1};
static diag_jog_t j_cnv_r = {"CONVEYOR", -1};
static diag_jog_t j_chn_f = {"CHAIN", 1};    
static diag_jog_t j_chn_r = {"CHAIN", -1};   

// ==========================================
// CALLBACKS
// ==========================================

static void back_cb(lv_event_t *e) {
    if (g_back) g_back();
}

static void diag_jog_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    diag_jog_t * data = (diag_jog_t *)lv_event_get_user_data(e);
    char buf[128];
    int test_speed = 40; 

    if (code == LV_EVENT_PRESSED) {
        snprintf(buf, sizeof(buf), "{\"cmd\":\"JOG\",\"motor\":\"%s\",\"dir\":%d,\"speed\":%d}", 
                 data->motor, data->dir, test_speed);
        rumba_uart_send(buf);
    } 
    else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        snprintf(buf, sizeof(buf), "{\"cmd\":\"STOP\",\"motor\":\"%s\"}", data->motor);
        rumba_uart_send(buf);
    }
}

// --- UART CALLBACK FOR THE AIR SOLENOID ---
static void deflect_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    
    // 1 for Extend, -1 for Retract
    int dir = (int)lv_event_get_user_data(e); 
    char buf[64];

    if (code == LV_EVENT_PRESSED) {
        // Send command to fire the specific solenoid coil
        snprintf(buf, sizeof(buf), "{\"cmd\":\"DEFLECT\",\"dir\":%d}", dir);
        rumba_uart_send(buf);
    } 
    else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        // Send command to cut power to both coils when button is released
        snprintf(buf, sizeof(buf), "{\"cmd\":\"DEFLECT\",\"dir\":0}");
        rumba_uart_send(buf);
    }
}

// ==========================================
// UI BUILDER HELPERS
// ==========================================

static void create_motor_row(lv_obj_t * parent, int y_offset, const char * name, 
                             diag_jog_t * d_fwd, diag_jog_t * d_rev, lv_obj_t ** rpm_label) {
    
    lv_obj_t * lbl = lv_label_create(parent);
    lv_label_set_text(lbl, name);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 20, y_offset + 10);

    lv_obj_t * btn_fwd = lv_btn_create(parent);
    lv_obj_set_size(btn_fwd, 80, 45);
    lv_obj_align(btn_fwd, LV_ALIGN_TOP_LEFT, 180, y_offset);
    lv_obj_set_style_bg_color(btn_fwd, lv_color_hex(0x2ECC71), 0);
    lv_obj_add_event_cb(btn_fwd, diag_jog_cb, LV_EVENT_ALL, d_fwd);
    lv_obj_t * lbl_fwd = lv_label_create(btn_fwd);
    lv_label_set_text(lbl_fwd, "FWD");
    lv_obj_set_style_text_font(lbl_fwd, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl_fwd);

    lv_obj_t * btn_rev = lv_btn_create(parent);
    lv_obj_set_size(btn_rev, 80, 45);
    lv_obj_align(btn_rev, LV_ALIGN_TOP_LEFT, 270, y_offset);
    lv_obj_set_style_bg_color(btn_rev, lv_color_hex(0xE74C3C), 0);
    lv_obj_add_event_cb(btn_rev, diag_jog_cb, LV_EVENT_ALL, d_rev);
    lv_obj_t * lbl_rev = lv_label_create(btn_rev);
    lv_label_set_text(lbl_rev, "REV");
    lv_obj_set_style_text_font(lbl_rev, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl_rev);

    *rpm_label = lv_label_create(parent);
    lv_label_set_text(*rpm_label, "0.0 RPM");
    lv_obj_set_style_text_font(*rpm_label, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(*rpm_label, lv_color_hex(0x2BA6FF), 0);
    lv_obj_align(*rpm_label, LV_ALIGN_TOP_LEFT, 365, y_offset + 10);
}

static void create_catcher_row(lv_obj_t * parent, int y_offset) {
    lv_obj_t * lbl = lv_label_create(parent);
    lv_label_set_text(lbl, "Deflector"); 
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 20, y_offset + 10);

    // EXTEND BUTTON
    lv_obj_t * btn_ext = lv_btn_create(parent);
    lv_obj_set_size(btn_ext, 90, 45);
    lv_obj_align(btn_ext, LV_ALIGN_TOP_LEFT, 175, y_offset);
    lv_obj_set_style_bg_color(btn_ext, lv_color_hex(0x9B59B6), 0); 
    lv_obj_add_event_cb(btn_ext, deflect_event_cb, LV_EVENT_ALL, (void*)1); 
    lv_obj_t * lbl_ext = lv_label_create(btn_ext);
    lv_label_set_text(lbl_ext, "DOWN");
    lv_obj_set_style_text_font(lbl_ext, &lv_font_montserrat_16, 0);
    lv_obj_center(lbl_ext);

    // RETRACT BUTTON
    lv_obj_t * btn_ret = lv_btn_create(parent);
    lv_obj_set_size(btn_ret, 90, 45);
    lv_obj_align(btn_ret, LV_ALIGN_TOP_LEFT, 275, y_offset);
    lv_obj_set_style_bg_color(btn_ret, lv_color_hex(0x34495E), 0); 
    lv_obj_add_event_cb(btn_ret, deflect_event_cb, LV_EVENT_ALL, (void*)-1);
    lv_obj_t * lbl_ret = lv_label_create(btn_ret);
    lv_label_set_text(lbl_ret, "UP");
    lv_obj_set_style_text_font(lbl_ret, &lv_font_montserrat_16, 0);
    lv_obj_center(lbl_ret);
    
    lv_obj_t * lbl_act = lv_label_create(parent);
    lv_label_set_text(lbl_act, "SOLENOID");
    lv_obj_set_style_text_font(lbl_act, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(lbl_act, lv_color_hex(0x7F8C8D), 0);
    lv_obj_align(lbl_act, LV_ALIGN_TOP_LEFT, 385, y_offset + 10);
}

static void create_sensor_row(lv_obj_t * parent, int x_offset, int y_offset, const char * name, lv_obj_t ** led) {
    lv_obj_t * lbl = lv_label_create(parent);
    lv_label_set_text(lbl, name);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(0xAAAAAA), 0);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, x_offset, y_offset);

    *led = lv_led_create(parent);
    lv_obj_set_size(*led, 20, 20);
    lv_obj_align(*led, LV_ALIGN_TOP_LEFT, x_offset + 190, y_offset);
    lv_led_set_color(*led, lv_color_hex(0x2ECC71));
    lv_led_off(*led); 
}

// ==========================================
// MAIN UI RENDERER
// ==========================================

void screen_diagnostics_show(diag_back_cb_t back_fn) {
    g_back = back_fn;
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F14), 0);
    lv_scr_load(scr);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "SYSTEM DIAGNOSTICS");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_26, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 15);

    lv_obj_t *btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 120, 50); 
    lv_obj_align(btn_back, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x18212C), 0);
    lv_obj_add_event_cb(btn_back, back_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lblb = lv_label_create(btn_back);
    lv_label_set_text(lblb, "BACK");
    lv_obj_set_style_text_font(lblb, &lv_font_montserrat_22, 0); 
    lv_obj_set_style_text_color(lblb, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(lblb);

    // --- COLUMN 1: MOTORS & ACTUATORS ---
    int y_start = 80;
    int spacing = 55; 
    
    create_motor_row(scr, y_start,               "Carriage",  &j_car_f, &j_car_r, &val_c_rpm);
    create_motor_row(scr, y_start + spacing,     "Feed",      &j_fed_f, &j_fed_r, &val_f_rpm);
    create_motor_row(scr, y_start + spacing*2,   "Thickness", &j_thk_f, &j_thk_r, &val_t_rpm);
    create_motor_row(scr, y_start + spacing*3,   "Conveyor",  &j_cnv_f, &j_cnv_r, &val_conv_rpm);
    create_motor_row(scr, y_start + spacing*4,   "Chain",     &j_chn_f, &j_chn_r, &val_chain_rpm); 
    
    create_catcher_row(scr, y_start + spacing*5); 

    // --- COLUMN 2: SENSORS ---
    int sens_x = 520;
    int sens_y = 80;
    int s_spacing = 40;

    create_sensor_row(scr, sens_x, sens_y,               "Carriage Home", &led_c_home);
    create_sensor_row(scr, sens_x, sens_y + s_spacing,   "Carriage End",  &led_c_end);
    
    create_sensor_row(scr, sens_x, sens_y + (s_spacing*2) + 10, "Thick Home", &led_t_home);
    create_sensor_row(scr, sens_x, sens_y + (s_spacing*3) + 10, "Thick End",  &led_t_end);
    
    create_sensor_row(scr, sens_x, sens_y + (s_spacing*4) + 20, "Feed Home",  &led_f_home);
    create_sensor_row(scr, sens_x, sens_y + (s_spacing*5) + 20, "Feed End",   &led_f_end);

    create_sensor_row(scr, sens_x, sens_y + (s_spacing*6) + 30, "Blade Power", &led_blade);
    create_sensor_row(scr, sens_x, sens_y + (s_spacing*7) + 30, "Safety Loop", &led_safety);
    
    lv_led_set_color(led_safety, lv_color_hex(0xE74C3C));

    diagnostics_set_state(&current_diag_st);
}

// ==========================================
// STATE UPDATER
// ==========================================

void diagnostics_set_state(const diagnostics_state_t *st) {
    if (!st) return;
    current_diag_st = *st;

    char buf[32];

    if(val_c_rpm) { snprintf(buf, sizeof(buf), "%.1f RPM", st->carriage_rpm); lv_label_set_text(val_c_rpm, buf); }
    if(val_f_rpm) { snprintf(buf, sizeof(buf), "%.1f RPM", st->feed_rpm); lv_label_set_text(val_f_rpm, buf); }
    if(val_t_rpm) { snprintf(buf, sizeof(buf), "%.1f RPM", st->thick_rpm); lv_label_set_text(val_t_rpm, buf); }
    if(val_conv_rpm){ snprintf(buf, sizeof(buf), "%.1f RPM", st->conv_rpm); lv_label_set_text(val_conv_rpm, buf); }
    if(val_chain_rpm){ snprintf(buf, sizeof(buf), "%.1f RPM", st->chain_rpm); lv_label_set_text(val_chain_rpm, buf); }

    if(led_c_home) { st->carriage_home ? lv_led_on(led_c_home) : lv_led_off(led_c_home); }
    if(led_c_end)  { st->carriage_end  ? lv_led_on(led_c_end)  : lv_led_off(led_c_end); }
    if(led_t_home) { st->thick_home    ? lv_led_on(led_t_home) : lv_led_off(led_t_home); }
    if(led_t_end)  { st->thick_end     ? lv_led_on(led_t_end)  : lv_led_off(led_t_end); }
    if(led_f_home) { st->feed_home     ? lv_led_on(led_f_home) : lv_led_off(led_f_home); }
    if(led_f_end)  { st->feed_end      ? lv_led_on(led_f_end)  : lv_led_off(led_f_end); }
    if(led_blade)  { st->blade_contactor ? lv_led_on(led_blade) : lv_led_off(led_blade); }
    if(led_safety) { !st->safety_loop_ok ? lv_led_on(led_safety) : lv_led_off(led_safety); }
}