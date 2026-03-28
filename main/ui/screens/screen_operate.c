#include "screen_operate.h"
#include "rumba_comms.h" 
#include <stdio.h>
#include <stdlib.h>
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"

static const char *NVS_NAMESPACE = "slicer_cfg";

// Hardware UART hook
extern void rumba_uart_send(const char * str);

static operate_back_cb_t g_back = NULL;

// UI Object Pointers
static lv_obj_t *lbl_thickness;
static lv_obj_t *sld_thickness;
static lv_obj_t *lbl_conveyor;
static lv_obj_t *sld_conveyor;
static lv_obj_t *lbl_carriage;
static lv_obj_t *sld_carriage;
static lv_obj_t *lbl_chain;
static lv_obj_t *sld_chain;
static lv_obj_t *lbl_feed;
static lv_obj_t *sld_feed;

static lv_obj_t *btn_start;
static lv_obj_t *btn_stop;
static lv_obj_t *lbl_status;

// Current State (Matching your existing .h file)
operate_state_t st = {
    .thickness_tenths_mm = 15,
    .conveyor_pct = 35,
    .slice_count = 0,
    .batch_target = 0,
    .pattern = 0,
    .running = false,
    .thickness_scaling_factor = 1.0f 
};

static int local_carriage_pct = 50;
static int local_chain_pct = 50;
static int local_feed_pct = 50;

typedef struct {
    const char * motor;
    int dir;
    int speed;
} jog_data_t;

static jog_data_t j_th_o = {"THICKNESS", 1, 50};
static jog_data_t j_th_c = {"THICKNESS", -1, 50};
static jog_data_t j_fd_f = {"FEED", 1, 50};
static jog_data_t j_fd_r = {"FEED", -1, 50};

static void set_status(const char *txt) {
    lv_label_set_text(lbl_status, txt);
}

// --- CALLBACKS ---

static void jog_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    jog_data_t * data = (jog_data_t *)lv_event_get_user_data(e);
    char buf[128];

    if (code == LV_EVENT_PRESSED) {
        snprintf(buf, sizeof(buf), "{\"cmd\":\"JOG\",\"motor\":\"%s\",\"dir\":%d,\"speed\":%d}", 
                 data->motor, data->dir, data->speed);
        rumba_uart_send(buf);
    } 
    else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        snprintf(buf, sizeof(buf), "{\"cmd\":\"STOP\",\"motor\":\"%s\"}", data->motor);
        rumba_uart_send(buf);
    }
}

static void thickness_cb(lv_event_t *e) {
    st.thickness_tenths_mm = (uint16_t)lv_slider_get_value(sld_thickness);
    char buf[64];
    snprintf(buf, sizeof(buf), "Thickness: %.1f mm", st.thickness_tenths_mm / 10.0f);
    lv_label_set_text(lbl_thickness, buf);
}

static void motor_cb(lv_event_t *e) {
    lv_obj_t *slider = lv_event_get_target(e);
    lv_obj_t *label = (lv_obj_t *)lv_event_get_user_data(e);
    int val = lv_slider_get_value(slider);
    const char *name = "";

    if (slider == sld_conveyor) { st.conveyor_pct = val; name = "Conveyor"; }
    else if (slider == sld_carriage) { local_carriage_pct = val; name = "Carriage"; }
    else if (slider == sld_chain) { local_chain_pct = val; name = "Chain"; }
    else if (slider == sld_feed) { local_feed_pct = val; name = "Feed"; }

    char buf[64];
    snprintf(buf, sizeof(buf), "%s: %d%%", name, val);
    lv_label_set_text(label, buf);
}

static void start_cb(lv_event_t *e) {
    // --- DEBUG PRINTS ---
    printf("\n[UI] START Pressed\n");
    printf("DEBUG: Carriage=%d, Chain=%d, Feed=%d\n", local_carriage_pct, local_chain_pct, local_feed_pct);

    st.running = true;
    set_status("RUNNING");
    lv_obj_add_state(btn_start, LV_STATE_DISABLED);
    lv_obj_clear_state(btn_stop, LV_STATE_DISABLED);

    rumba_comms_send_start_recipe(
        st.batch_target, 
        st.thickness_tenths_mm, 
        (float)st.conveyor_pct / 100.0f,
        (float)local_carriage_pct / 100.0f,
        (float)local_chain_pct / 100.0f,
        (uint16_t)local_feed_pct
    );
}

static void stop_cb(lv_event_t *e) {
    printf("[UI] STOP Pressed\n");
    st.running = false;
    set_status("STOPPED");
    lv_obj_clear_state(btn_start, LV_STATE_DISABLED);
    lv_obj_add_state(btn_stop, LV_STATE_DISABLED);
    rumba_comms_send_stop();
}

static void back_cb(lv_event_t *e) {
    operate_save_to_nvs(); 
    if (g_back) g_back();
}

static void create_mini_jog(lv_obj_t * parent, int x, int y, jog_data_t * d1, jog_data_t * d2, const char * l1, const char * l2) {
    lv_obj_t * b1 = lv_btn_create(parent);
    lv_obj_set_size(b1, 90, 40);
    lv_obj_align(b1, LV_ALIGN_TOP_LEFT, x, y);
    lv_obj_set_style_bg_color(b1, lv_color_hex(0x2BA6FF), 0);
    lv_obj_add_event_cb(b1, jog_event_cb, LV_EVENT_ALL, d1);
    
    lv_obj_t * t1 = lv_label_create(b1);
    lv_label_set_text(t1, l1);
    lv_obj_set_style_text_font(t1, &lv_font_montserrat_22, 0);
    lv_obj_center(t1);

    lv_obj_t * b2 = lv_btn_create(parent);
    lv_obj_set_size(b2, 90, 40);
    lv_obj_align(b2, LV_ALIGN_TOP_LEFT, x + 100, y);
    lv_obj_set_style_bg_color(b2, lv_color_hex(0x60758A), 0);
    lv_obj_add_event_cb(b2, jog_event_cb, LV_EVENT_ALL, d2);
    
    lv_obj_t * t2 = lv_label_create(b2);
    lv_label_set_text(t2, l2);
    lv_obj_set_style_text_font(t2, &lv_font_montserrat_22, 0);
    lv_obj_center(t2);
}

void screen_operate_show(operate_back_cb_t back_fn) {
    g_back = back_fn;
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F14), 0);
    lv_scr_load(scr);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "OPERATE");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_26, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 15);

    lv_obj_t *btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 120, 55); 
    lv_obj_align(btn_back, LV_ALIGN_TOP_LEFT, 20, 15);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x18212C), 0);
    lv_obj_add_event_cb(btn_back, back_cb, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *lblb = lv_label_create(btn_back);
    lv_label_set_text(lblb, "BACK");
    lv_obj_set_style_text_font(lblb, &lv_font_montserrat_22, 0); 
    lv_obj_center(lblb);

    int col_l = 30;
    int col_r = 520;

    // --- LEFT COLUMN ---
    lbl_thickness = lv_label_create(scr);
    lv_obj_set_style_text_font(lbl_thickness, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(lbl_thickness, lv_color_hex(0xFFFFFF), 0); 
    lv_obj_align(lbl_thickness, LV_ALIGN_TOP_LEFT, col_l, 85);
    create_mini_jog(scr, col_l + 230, 75, &j_th_o, &j_th_c, "OPEN", "CLOSE");

    sld_thickness = lv_slider_create(scr);
    lv_slider_set_range(sld_thickness, 5, 80);
    lv_obj_set_size(sld_thickness, 380, 20);
    lv_obj_align(sld_thickness, LV_ALIGN_TOP_LEFT, col_l, 120);
    lv_obj_add_event_cb(sld_thickness, thickness_cb, LV_EVENT_VALUE_CHANGED, NULL);

    lbl_conveyor = lv_label_create(scr);
    lv_obj_set_style_text_font(lbl_conveyor, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(lbl_conveyor, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(lbl_conveyor, LV_ALIGN_TOP_LEFT, col_l, 170);
    sld_conveyor = lv_slider_create(scr);
    lv_obj_set_size(sld_conveyor, 380, 20);
    lv_obj_align(sld_conveyor, LV_ALIGN_TOP_LEFT, col_l, 205);
    lv_obj_add_event_cb(sld_conveyor, motor_cb, LV_EVENT_VALUE_CHANGED, lbl_conveyor);

    lbl_carriage = lv_label_create(scr);
    lv_obj_set_style_text_font(lbl_carriage, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(lbl_carriage, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(lbl_carriage, LV_ALIGN_TOP_LEFT, col_l, 255);
    sld_carriage = lv_slider_create(scr);
    lv_obj_set_size(sld_carriage, 380, 20);
    lv_obj_align(sld_carriage, LV_ALIGN_TOP_LEFT, col_l, 290);
    lv_obj_add_event_cb(sld_carriage, motor_cb, LV_EVENT_VALUE_CHANGED, lbl_carriage);

    // --- RIGHT COLUMN ---
    lbl_chain = lv_label_create(scr);
    lv_obj_set_style_text_font(lbl_chain, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(lbl_chain, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(lbl_chain, LV_ALIGN_TOP_LEFT, col_r, 85);
    sld_chain = lv_slider_create(scr);
    lv_obj_set_size(sld_chain, 380, 20);
    lv_obj_align(sld_chain, LV_ALIGN_TOP_LEFT, col_r, 120);
    lv_obj_add_event_cb(sld_chain, motor_cb, LV_EVENT_VALUE_CHANGED, lbl_chain);

    lbl_feed = lv_label_create(scr);
    lv_obj_set_style_text_font(lbl_feed, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(lbl_feed, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(lbl_feed, LV_ALIGN_TOP_LEFT, col_r, 170);
    create_mini_jog(scr, col_r + 180, 160, &j_fd_f, &j_fd_r, "FWD", "REV");
    sld_feed = lv_slider_create(scr);
    lv_obj_set_size(sld_feed, 380, 20);
    lv_obj_align(sld_feed, LV_ALIGN_TOP_LEFT, col_r, 205);
    lv_obj_add_event_cb(sld_feed, motor_cb, LV_EVENT_VALUE_CHANGED, lbl_feed);

    // --- BUTTONS ---
    btn_start = lv_btn_create(scr);
    lv_obj_set_size(btn_start, 280, 100);
    lv_obj_align(btn_start, LV_ALIGN_BOTTOM_LEFT, 30, -40);
    lv_obj_set_style_bg_color(btn_start, lv_color_hex(0x2ECC71), 0);
    lv_obj_add_event_cb(btn_start, start_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *ls = lv_label_create(btn_start);
    lv_label_set_text(ls, "START");
    lv_obj_set_style_text_font(ls, &lv_font_montserrat_26, 0);
    lv_obj_center(ls);

    btn_stop = lv_btn_create(scr);
    lv_obj_set_size(btn_stop, 280, 100);
    lv_obj_align(btn_stop, LV_ALIGN_BOTTOM_RIGHT, -30, -40);
    lv_obj_set_style_bg_color(btn_stop, lv_color_hex(0xE74C3C), 0);
    lv_obj_add_event_cb(btn_stop, stop_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lp = lv_label_create(btn_stop);
    lv_label_set_text(lp, "STOP");
    lv_obj_set_style_text_font(lp, &lv_font_montserrat_26, 0);
    lv_obj_center(lp);

    lbl_status = lv_label_create(scr);
    lv_obj_set_style_text_color(lbl_status, lv_color_hex(0xFFFFFF), 0); 
    lv_obj_align(lbl_status, LV_ALIGN_BOTTOM_MID, 0, -10);
    
    operate_set_state(&st);
}

void operate_set_state(const operate_state_t *s) {
    if (!s) return;
    st = *s;

    if (sld_thickness) lv_slider_set_value(sld_thickness, st.thickness_tenths_mm, LV_ANIM_OFF);
    if (sld_conveyor)  lv_slider_set_value(sld_conveyor,  st.conveyor_pct, LV_ANIM_OFF);
    if (sld_carriage)  lv_slider_set_value(sld_carriage,  local_carriage_pct, LV_ANIM_OFF);
    if (sld_chain)     lv_slider_set_value(sld_chain,     local_chain_pct, LV_ANIM_OFF);
    if (sld_feed)      lv_slider_set_value(sld_feed,      local_feed_pct, LV_ANIM_OFF);

    thickness_cb(NULL);
    lv_obj_send_event(sld_conveyor, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_send_event(sld_carriage, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_send_event(sld_chain,    LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_send_event(sld_feed,     LV_EVENT_VALUE_CHANGED, NULL);

    if (btn_start && btn_stop) {
        if (st.running) {
            lv_obj_add_state(btn_start, LV_STATE_DISABLED);
            lv_obj_clear_state(btn_stop, LV_STATE_DISABLED);
            set_status("RUNNING");
        } else {
            lv_obj_clear_state(btn_start, LV_STATE_DISABLED);
            lv_obj_add_state(btn_stop, LV_STATE_DISABLED);
            set_status("READY");
        }
    }
}

void operate_save_to_nvs(void) {
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &my_handle);
    if (err == ESP_OK) {
        nvs_set_blob(my_handle, "op_state", &st, sizeof(operate_state_t));
        nvs_commit(my_handle);
        nvs_close(my_handle);
    }
}

void operate_load_from_nvs(void) {
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &my_handle);
    if (err == ESP_OK) {
        size_t size = sizeof(operate_state_t);
        nvs_get_blob(my_handle, "op_state", &st, &size);
        nvs_close(my_handle);
    }
}