#include "ui.h"

static lv_obj_t* returnScreen = nullptr;

static void loadScreen(lv_obj_t* scr)
{
    lv_indev_wait_release(lv_indev_active());
    lv_screen_load(scr);
}

static void onBack(lv_event_t*)
{
    loadScreen(returnScreen);
}

lv_obj_t* uiCreatePage()
{
    lv_obj_t* page = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(page, lv_color_black(), 0);
    lv_obj_set_flex_flow(page, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(page, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_top(page, 24, 0);
    lv_obj_set_style_pad_bottom(page, 30, 0);
    lv_obj_set_style_pad_hor(page, 12, 0);
    lv_obj_set_style_pad_row(page, 8, 0);
    lv_obj_set_scroll_dir(page, LV_DIR_VER);
    return page;
}

lv_obj_t* uiButton(lv_obj_t* parent, const char* text, lv_event_cb_t cb, void* data)
{
    lv_obj_t* btn = lv_button_create(parent);
    lv_obj_set_height(btn, 52);
    lv_obj_set_ext_click_area(btn, 6);
    lv_obj_set_style_transform_width(btn, 1, LV_STATE_PRESSED);
    lv_obj_set_style_transform_height(btn, 1, LV_STATE_PRESSED);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, data);
    lv_obj_t* l = lv_label_create(btn);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_20, 0);
    lv_obj_center(l);
    return btn;
}

void uiAddBackButton(lv_obj_t* page)
{
    lv_obj_t* back = uiButton(page, LV_SYMBOL_LEFT " Back", onBack);
    lv_obj_set_width(back, lv_pct(100));
}

void uiOpenPage(lv_obj_t* page)
{
    returnScreen = lv_screen_active();
    loadScreen(page);
}
