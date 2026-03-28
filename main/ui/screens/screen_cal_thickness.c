#include "screen_cal_thickness.h"
#include <stdio.h>

static cal_back_cb_t g_back = NULL;

static lv_obj_t *lbl_info;
static lv_obj_t *lbl_vals;

static uint16_t cal_zero_raw = 0;
static uint16_t cal_max_raw  = 4095;
static bool have_zero = false;
static bool have_max  = false;

static void back_btn_cb(lv_event_t *e)
{
    (void)e;
    if (g_back) g_back();
}

static void set_zero_cb(lv_event_t *e)
{
    (void)e;
    // UI-only placeholder: pretend we read an ADC/encoder value
    cal_zero_raw = 120;
    have_zero = true;
    lv_label_set_text(lbl_info, "Zero captured. Now set to MAX thickness and press SET MAX.");
}

static void set_max_cb(lv_event_t *e)
{
    (void)e;
    cal_max_raw = 3870;
    have_max = true;
    lv_label_set_text(lbl_info, "Max captured. You can SAVE (NVS later).");
}

static void save_cb(lv_event_t *e)
{
    (void)e;
    if (!have_zero || !have_max) {
        lv_label_set_text(lbl_info, "ERROR: Capture ZERO and MAX first.");
        return;
    }
    lv_label_set_text(lbl_info, "Saved (stub). Next step: write to NVS + apply to thickness motor.");
}

static void tick_cb(lv_timer_t *t)
{
    (void)t;
    char buf[160];
    snprintf(buf, sizeof(buf),
        "ZERO: %s  (%u)\nMAX : %s  (%u)\nSPAN: %u",
        have_zero ? "OK" : "--", (unsigned)cal_zero_raw,
        have_max  ? "OK" : "--", (unsigned)cal_max_raw,
        (unsigned)(cal_max_raw - cal_zero_raw)
    );
    lv_label_set_text(lbl_vals, buf);
}

void screen_cal_thickness_show(cal_back_cb_t back_cb)
{
    g_back = back_cb;

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F14), 0);
    lv_scr_load(scr);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "CALIBRATE THICKNESS");
    lv_obj_set_style_text_color(title, lv_color_hex(0xE6EEF7), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_26, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    lv_obj_t *btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 120, 55);
    lv_obj_align(btn_back, LV_ALIGN_TOP_LEFT, 20, 15);
    lv_obj_set_style_radius(btn_back, 14, 0);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x18212C), 0);
    lv_obj_add_event_cb(btn_back, back_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lblb = lv_label_create(btn_back);
    lv_label_set_text(lblb, "BACK");
    lv_obj_center(lblb);

    lbl_info = lv_label_create(scr);
    lv_label_set_text(lbl_info,
        "Step 1: Set thickness to ZERO (fully closed).\n"
        "Press SET ZERO.\n"
        "Step 2: Set thickness to MAX.\n"
        "Press SET MAX.");
    lv_obj_set_style_text_color(lbl_info, lv_color_hex(0x8FA3B8), 0);
    lv_obj_align(lbl_info, LV_ALIGN_TOP_LEFT, 20, 95);

    // Buttons
    lv_obj_t *btn_zero = lv_btn_create(scr);
    lv_obj_set_size(btn_zero, 260, 90);
    lv_obj_align(btn_zero, LV_ALIGN_LEFT_MID, 60, -10);
    lv_obj_set_style_bg_color(btn_zero, lv_color_hex(0x2BA6FF), 0);
    lv_obj_add_event_cb(btn_zero, set_zero_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lz = lv_label_create(btn_zero);
    lv_label_set_text(lz, "SET ZERO");
    lv_obj_center(lz);

    lv_obj_t *btn_max = lv_btn_create(scr);
    lv_obj_set_size(btn_max, 260, 90);
    lv_obj_align(btn_max, LV_ALIGN_LEFT_MID, 60, 110);
    lv_obj_set_style_bg_color(btn_max, lv_color_hex(0x2BA6FF), 0);
    lv_obj_add_event_cb(btn_max, set_max_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lm = lv_label_create(btn_max);
    lv_label_set_text(lm, "SET MAX");
    lv_obj_center(lm);

    lv_obj_t *btn_save = lv_btn_create(scr);
    lv_obj_set_size(btn_save, 260, 90);
    lv_obj_align(btn_save, LV_ALIGN_RIGHT_MID, -60, 110);
    lv_obj_set_style_bg_color(btn_save, lv_color_hex(0x2ECC71), 0);
    lv_obj_add_event_cb(btn_save, save_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *ls = lv_label_create(btn_save);
    lv_label_set_text(ls, "SAVE");
    lv_obj_center(ls);

    lbl_vals = lv_label_create(scr);
    lv_label_set_text(lbl_vals, "");
    lv_obj_set_style_text_color(lbl_vals, lv_color_hex(0xE6EEF7), 0);
    lv_obj_align(lbl_vals, LV_ALIGN_RIGHT_MID, -60, -10);

    lv_timer_create(tick_cb, 250, NULL);
}
