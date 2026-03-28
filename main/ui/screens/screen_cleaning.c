#include "screen_cleaning.h"

static clean_back_cb_t g_back = NULL;

static void back_btn_cb(lv_event_t *e)
{
    (void)e;
    if (g_back) g_back();
}

static void stub_btn_cb(lv_event_t *e)
{
    (void)e;
    // UI only placeholder
}

static lv_obj_t *make_btn(lv_obj_t *parent, const char *txt, int x, int y, int w, int h)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, w, h);
    lv_obj_set_pos(btn, x, y);
    lv_obj_set_style_radius(btn, 18, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x18212C), 0);
    lv_obj_add_event_cb(btn, stub_btn_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, txt);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_22, 0);
    lv_obj_center(lbl);
    return btn;
}

void screen_cleaning_show(clean_back_cb_t back_cb)
{
    g_back = back_cb;

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F14), 0);
    lv_scr_load(scr);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "SERVICE: CLEANING MODE");
    lv_obj_set_style_text_color(title, lv_color_hex(0xE6EEF7), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_26, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    // Back
    lv_obj_t *btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 120, 55);
    lv_obj_align(btn_back, LV_ALIGN_TOP_LEFT, 20, 15);
    lv_obj_set_style_radius(btn_back, 14, 0);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x18212C), 0);
    lv_obj_add_event_cb(btn_back, back_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lblb = lv_label_create(btn_back);
    lv_label_set_text(lblb, "BACK");
    lv_obj_center(lblb);

    lv_obj_t *inst = lv_label_create(scr);
    lv_label_set_text(inst,
        "Cleaning mode disables normal operation.\n"
        "Use jog buttons to move mechanisms for washdown.\n"
        "NOTE: UI-only now. GPIO + safety interlocks later.");
    lv_obj_set_style_text_color(inst, lv_color_hex(0x8FA3B8), 0);
    lv_obj_align(inst, LV_ALIGN_TOP_LEFT, 20, 95);

    // Big “Enable Cleaning” (stub)
    make_btn(scr, "ENABLE CLEANING (stub)", 20, 190, 420, 90);

    // Jog buttons (stubs)
    make_btn(scr, "JOG CARRIAGE +", 20, 300, 320, 90);
    make_btn(scr, "JOG CARRIAGE -", 20, 400, 320, 90);

    make_btn(scr, "JOG CONVEYOR", 380, 300, 320, 90);

    make_btn(scr, "JOG DEPOSIT ARM", 380, 400, 320, 90);

    // Knife (stub)
    make_btn(scr, "KNIFE ON/OFF (stub)", 720, 300, 280, 190);
}
