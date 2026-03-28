#include "screen_sharpen.h"
#include "rumba_comms.h" 
#include <stdio.h>
#include "esp_log.h"

static sharpen_back_cb_t g_back = NULL;
static lv_obj_t *lbl_state;

static bool knife_running = false;
static bool pos1_active = false; // Instruction state
static bool pos2_active = false; // Instruction state

static void update_hardware_and_ui(void)
{
    if (!lbl_state) return;

    if (!knife_running) {
        lv_label_set_text(lbl_state, "STATUS: SYSTEM IDLE");
        // Turn off the Knife Motor (Heater 2)
        rumba_comms_send_jog_motor("HEATER2", "FWD", 0.0f); 
    } else {
        // Engage Knife Motor (Heater 2 Contactors) at full power
        rumba_comms_send_jog_motor("HEATER2", "FWD", 1.0f);

        if (pos1_active) {
            lv_label_set_text(lbl_state, "STATUS: SHARPENING (POS 1)");
        } else if (pos2_active) {
            lv_label_set_text(lbl_state, "STATUS: DEBURRING (POS 2)");
        } else {
            lv_label_set_text(lbl_state, "STATUS: BLADE SPINNING");
        }
    }
}

// --- CALLBACKS ---

static void hold_knife_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_PRESSED) knife_running = true;
    else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        knife_running = false;
        pos1_active = false;
        pos2_active = false;
    }
    update_hardware_and_ui();
}

static void hold_pos1_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_PRESSED && knife_running) pos1_active = true;
    else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) pos1_active = false;
    update_hardware_and_ui();
}

static void hold_pos2_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_PRESSED && knife_running) pos2_active = true;
    else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) pos2_active = false;
    update_hardware_and_ui();
}

void screen_sharpen_show(sharpen_back_cb_t back_cb) {
    g_back = back_cb;
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F14), 0);
    lv_scr_load(scr);

    // Title
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "KNIFE SHARPENING SERVICE");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_26, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    // Back Button
    lv_obj_t *btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 120, 55);
    lv_obj_align(btn_back, LV_ALIGN_TOP_LEFT, 20, 15);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x18212C), 0);
    lv_obj_add_event_cb(btn_back, (lv_event_cb_t)back_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lblb = lv_label_create(btn_back);
    lv_label_set_text(lblb, "BACK");
    lv_obj_center(lblb);

    // Instruction Manual Text
    lv_obj_t *inst = lv_label_create(scr);
    lv_label_set_text(inst,
        "MANUFACTURER INSTRUCTIONS:\n"
        "1. Hold KNIFE RUN to engage motor (Heater 2).\n"
        "2. Pull tool to POSITION 1 for 3 seconds.\n"
        "3. Push tool to POSITION 2 for 1 second.");
    lv_obj_set_style_text_font(inst, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(inst, lv_color_hex(0x8FA3B8), 0);
    lv_obj_align(inst, LV_ALIGN_TOP_LEFT, 40, 90);

    // Status Display
    lbl_state = lv_label_create(scr);
    lv_obj_set_style_text_font(lbl_state, &lv_font_montserrat_26, 0);
    lv_obj_set_style_text_color(lbl_state, lv_color_hex(0xF1C40F), 0);
    lv_obj_align(lbl_state, LV_ALIGN_TOP_LEFT, 40, 215);

    // Interaction Buttons
    const char *labels[] = {"HOLD\nKNIFE RUN", "AT\nPOSITION 1", "AT\nPOSITION 2"};
    lv_color_t colors[] = {lv_color_hex(0x2ECC71), lv_color_hex(0x2BA6FF), lv_color_hex(0x9B59B6)};
    lv_event_cb_t cbs[] = {hold_knife_cb, hold_pos1_cb, hold_pos2_cb};
    int x_pos[] = {40, 360, 680};

    for(int i = 0; i < 3; i++) {
        lv_obj_t *btn = lv_btn_create(scr);
        lv_obj_set_size(btn, 280, 160);
        lv_obj_align(btn, LV_ALIGN_BOTTOM_LEFT, x_pos[i], -40);
        lv_obj_set_style_bg_color(btn, colors[i], 0);
        lv_obj_add_event_cb(btn, cbs[i], LV_EVENT_ALL, NULL);
        
        lv_obj_t *l = lv_label_create(btn);
        lv_label_set_text(l, labels[i]);
        lv_obj_set_style_text_font(l, &lv_font_montserrat_26, 0);
        lv_obj_center(l);
    }

    update_hardware_and_ui();
}