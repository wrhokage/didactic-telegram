#include "screen_menu.h"

static menu_select_cb_t g_cb = NULL;

static void btn_cb(lv_event_t *e) {
    menu_action_t act = (menu_action_t)(uintptr_t)lv_event_get_user_data(e);
    if (g_cb) g_cb(act);
}

static lv_obj_t* make_big_button(lv_obj_t *parent, const char *txt, int y, menu_action_t act) {
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 520, 90);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, y);
    lv_obj_set_style_radius(btn, 18, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x18212C), 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x243244), LV_STATE_PRESSED);
    lv_obj_set_style_border_width(btn, 2, 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(0x2BA6FF), 0);

    lv_obj_add_event_cb(btn, btn_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)act);

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, txt);
    lv_obj_set_style_text_color(lbl, lv_color_hex(0xE6EEF7), 0);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_24, 0);
    lv_obj_center(lbl);

    return btn;
}

void screen_menu_show(menu_select_cb_t cb) {
    g_cb = cb;

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F14), 0);
    lv_scr_load(scr);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "A400 MAIN MENU");
    lv_obj_set_style_text_color(title, lv_color_hex(0xE6EEF7), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_26, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 25);

    lv_obj_t *sub = lv_label_create(scr);
    lv_label_set_text(sub, "Select mode");
    lv_obj_set_style_text_color(sub, lv_color_hex(0x8FA3B8), 0);
    lv_obj_align(sub, LV_ALIGN_TOP_MID, 0, 65);

    make_big_button(scr, "OPERATE",      -90, MENU_OPERATE);
    make_big_button(scr, "DIAGNOSTICS",    20, MENU_DIAGNOSTICS);
    make_big_button(scr, "SERVICE",       130, MENU_SERVICE);

    lv_obj_t *footer = lv_label_create(scr);
    lv_label_set_text(footer, "E-STOP must be released • Guard closed • Knife disabled until Start");
    lv_obj_set_style_text_color(footer, lv_color_hex(0x60758A), 0);
    lv_obj_align(footer, LV_ALIGN_BOTTOM_MID, 0, -18);
}
