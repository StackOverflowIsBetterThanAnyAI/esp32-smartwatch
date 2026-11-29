#include "notify.h"
#include "pins.h"
#include "text_util.h"
#include <lvgl.h>

LV_FONT_DECLARE(font_latin_14);
LV_FONT_DECLARE(font_latin_16);

static constexpr uint32_t POPUP_TIMEOUT_MS = 10000;

static lv_obj_t* popup = nullptr;
static lv_timer_t* closeTimer = nullptr;
static int count = 0;

static void closePopup()
{
    if (closeTimer)
    {
        lv_timer_delete(closeTimer);
        closeTimer = nullptr;
    }
    if (popup)
    {
        lv_obj_delete_async(popup); // may be called from the popup's own click event
        popup = nullptr;
    }
}

static void onTimeout(lv_timer_t*)
{
    closeTimer = nullptr; // one-shot timer, LVGL deletes it itself
    closePopup();
}

static void onTap(lv_event_t*)
{
    closePopup();
}

static lv_obj_t* addLabel(lv_obj_t* parent, const String& text, const lv_font_t* font,
                          uint32_t color)
{
    lv_obj_t* l = lv_label_create(parent);
    lv_label_set_text(l, text.c_str());
    lv_obj_set_width(l, lv_pct(100));
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    return l;
}

void notifyShow(const PhoneNotification& n)
{
    closePopup();
    count++;

    popup = lv_obj_create(lv_layer_top());
    lv_obj_set_size(popup, LCD_WIDTH - 20, LCD_HEIGHT - 40);
    lv_obj_center(popup);
    lv_obj_set_style_bg_color(popup, lv_color_hex(0x1E1E1E), 0);
    lv_obj_set_style_border_color(popup, lv_color_hex(0x2196F3), 0);
    lv_obj_set_style_border_width(popup, 2, 0);
    lv_obj_set_style_radius(popup, 24, 0);
    lv_obj_set_style_pad_all(popup, 16, 0);
    lv_obj_set_flex_flow(popup, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(popup, 6, 0);
    lv_obj_remove_flag(popup, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(popup, onTap, LV_EVENT_CLICKED, nullptr);

    addLabel(popup, toDisplayText(n.app, 24), &font_latin_14, 0x2196F3);
    addLabel(popup, toDisplayText(n.title, 40), &font_latin_16, 0xFFFFFF);
    addLabel(popup, toDisplayText(n.message, 180), &font_latin_14, 0xBDBDBD);

    closeTimer = lv_timer_create(onTimeout, POPUP_TIMEOUT_MS, nullptr);
    lv_timer_set_repeat_count(closeTimer, 1);
}

int notifyCount()
{
    return count;
}
