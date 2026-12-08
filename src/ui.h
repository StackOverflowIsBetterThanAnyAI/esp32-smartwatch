#pragma once
#include <lvgl.h>

// Empty full-screen page: black, vertical list layout, scrolls when it gets long.
lv_obj_t* uiCreatePage();

// Big, easy to hit button (52 px high).
lv_obj_t* uiButton(lv_obj_t* parent, const char* text, lv_event_cb_t cb, void* data = nullptr);

// Full-width "Back" button that returns to the screen the page was opened from.
void uiAddBackButton(lv_obj_t* page);

void uiOpenPage(lv_obj_t* page);

// Grey highlight while a clickable object that is not a button is pressed.
void uiPressFeedback(lv_obj_t* obj);

// Short message at the bottom of the screen. Without an action taps go through it.
void uiToast(const char* text, uint32_t ms, const char* action = nullptr,
             lv_event_cb_t onAction = nullptr);

// Yes/Cancel dialog for actions that cannot be undone.
void uiConfirm(const char* text, const char* yesText, lv_event_cb_t onYes);
