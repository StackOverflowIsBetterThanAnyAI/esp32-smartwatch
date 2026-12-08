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

void uiPressFeedback(lv_obj_t* obj)
{
    lv_obj_set_style_radius(obj, 12, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0x424242), LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_STATE_PRESSED);
}

// ---------- Toast ----------

static lv_obj_t* toast = nullptr;
static lv_timer_t* toastTimer = nullptr;

static void closeToast()
{
    if (toastTimer)
    {
        lv_timer_delete(toastTimer);
        toastTimer = nullptr;
    }
    if (toast)
    {
        lv_obj_delete_async(toast);
        toast = nullptr;
    }
}

static void onToastTimeout(lv_timer_t*)
{
    toastTimer = nullptr; // one-shot timer, LVGL deletes it itself
    closeToast();
}

void uiToast(const char* text, uint32_t ms, const char* action, lv_event_cb_t onAction)
{
    closeToast();

    toast = lv_obj_create(lv_layer_top());
    lv_obj_set_size(toast, action ? lv_pct(90) : LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(toast, LV_ALIGN_BOTTOM_MID, 0, -12);
    lv_obj_set_style_bg_color(toast, lv_color_hex(0x333333), 0);
    lv_obj_set_style_border_color(toast, lv_color_hex(0x9E9E9E), 0);
    lv_obj_set_style_border_width(toast, 2, 0);
    lv_obj_set_style_radius(toast, 32, 0);
    lv_obj_set_style_pad_ver(toast, action ? 4 : 12, 0);
    lv_obj_set_style_pad_left(toast, 18, 0);
    lv_obj_set_style_pad_right(toast, action ? 4 : 18, 0);
    lv_obj_set_flex_flow(toast, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(toast, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(toast, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* l = lv_label_create(toast);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_color(l, lv_color_white(), 0);

    if (action)
    {
        lv_obj_t* btn = uiButton(toast, action, onAction);
        lv_obj_set_style_radius(btn, 28, 0);
        lv_obj_add_event_cb(btn, [](lv_event_t*) { closeToast(); }, LV_EVENT_CLICKED, nullptr);
    }
    else
    {
        lv_obj_remove_flag(toast, LV_OBJ_FLAG_CLICKABLE);
    }

    toastTimer = lv_timer_create(onToastTimeout, ms, nullptr);
    lv_timer_set_repeat_count(toastTimer, 1);
}

// ---------- Confirm ----------

static lv_obj_t* dialog = nullptr;

static void closeDialog(lv_event_t* = nullptr)
{
    if (dialog)
    {
        lv_obj_delete_async(dialog);
        dialog = nullptr;
    }
}

void uiConfirm(const char* text, const char* yesText, lv_event_cb_t onYes)
{
    closeDialog();

    dialog = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(dialog); // stays clickable, so nothing below reacts
    lv_obj_set_size(dialog, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(dialog, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(dialog, LV_OPA_90, 0);
    lv_obj_set_style_pad_hor(dialog, 16, 0);
    lv_obj_set_style_pad_row(dialog, 24, 0);
    lv_obj_set_flex_flow(dialog, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(dialog, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t* l = lv_label_create(dialog);
    lv_label_set_text(l, text);
    lv_obj_set_width(l, lv_pct(100));
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(l, lv_color_white(), 0);

    lv_obj_t* row = lv_obj_create(dialog);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(row, 12, 0);

    lv_obj_t* cancel = uiButton(row, "Cancel", closeDialog);
    lv_obj_set_flex_grow(cancel, 1);
    lv_obj_set_style_bg_color(cancel, lv_color_hex(0x616161), 0);

    lv_obj_t* yes = uiButton(row, yesText, onYes);
    lv_obj_set_flex_grow(yes, 1);
    lv_obj_set_style_bg_color(yes, lv_color_hex(0xC62828), 0);
    lv_obj_add_event_cb(yes, closeDialog, LV_EVENT_CLICKED, nullptr);
}
