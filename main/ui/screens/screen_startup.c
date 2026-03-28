#include "screen_startup.h"

static lv_obj_t *scr;
static lv_obj_t *lbl_title;
static lv_obj_t *lbl_status1;
static lv_obj_t *lbl_status2;
static lv_obj_t *bar;
static startup_done_cb_t done_cb = NULL;
static lv_timer_t *t = NULL;

static void startup_timer_cb(lv_timer_t *timer) {
    static int p = 0;
    p += 5;

    // Example fake self-test progression
    if (p == 10)  screen_startup_set_status("Self-test", "Checking safety inputs...");
    if (p == 35)  screen_startup_set_status("Self-test", "Initializing display + touch...");
    if (p == 60)  screen_startup_set_status("Self-test", "Loading motor profiles...");
    if (p == 85)  screen_startup_set_status("Self-test", "Starting UI...");

    screen_startup_set_progress(p);

    if (p >= 100) {
        lv_timer_del(t);
        t = NULL;
        if (done_cb) done_cb();
    }
}

void screen_startup_show(startup_done_cb_t cb) {
    done_cb = cb;

    scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F14), 0);
    lv_scr_load(scr);

    lbl_title = lv_label_create(scr);
    lv_label_set_text(lbl_title, "BIZERBA A400 RETROFIT");
    lv_obj_set_style_text_color(lbl_title, lv_color_hex(0xE6EEF7), 0);
    lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_26, 0);
    lv_obj_align(lbl_title, LV_ALIGN_TOP_MID, 0, 35);

    lv_obj_t *lbl_fw = lv_label_create(scr);
    lv_label_set_text(lbl_fw, "FW v1.0.0  |  ESP32-P4");
    lv_obj_set_style_text_color(lbl_fw, lv_color_hex(0x8FA3B8), 0);
    lv_obj_align(lbl_fw, LV_ALIGN_TOP_MID, 0, 85);

    lbl_status1 = lv_label_create(scr);
    lv_label_set_text(lbl_status1, "Self-test");
    lv_obj_set_style_text_color(lbl_status1, lv_color_hex(0xE6EEF7), 0);
    lv_obj_set_style_text_font(lbl_status1, &lv_font_montserrat_20, 0);
    lv_obj_align(lbl_status1, LV_ALIGN_CENTER, 0, -30);

    lbl_status2 = lv_label_create(scr);
    lv_label_set_text(lbl_status2, "Starting...");
    lv_obj_set_style_text_color(lbl_status2, lv_color_hex(0x8FA3B8), 0);
    lv_obj_set_style_text_font(lbl_status2, &lv_font_montserrat_16, 0);
    lv_obj_align(lbl_status2, LV_ALIGN_CENTER, 0, 5);

    bar = lv_bar_create(scr);
    lv_bar_set_range(bar, 0, 100);
    lv_obj_set_size(bar, 720, 18);
    lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, -60);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0x1A2330), LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0x2BA6FF), LV_PART_INDICATOR);
    lv_bar_set_value(bar, 0, LV_ANIM_OFF);

    lv_obj_t *lbl_hint = lv_label_create(scr);
    lv_label_set_text(lbl_hint, "Service: hold top-left corner 5s");
    lv_obj_set_style_text_color(lbl_hint, lv_color_hex(0x60758A), 0);
    lv_obj_align(lbl_hint, LV_ALIGN_BOTTOM_MID, 0, -25);

    // run fake startup sequence
    t = lv_timer_create(startup_timer_cb, 120, NULL);
}

void screen_startup_set_status(const char *line1, const char *line2) {
    if (lbl_status1) lv_label_set_text(lbl_status1, line1);
    if (lbl_status2) lv_label_set_text(lbl_status2, line2);
}

void screen_startup_set_progress(int pct) {
    if (!bar) return;
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    lv_bar_set_value(bar, pct, LV_ANIM_ON);
}