#pragma once
#include <lvgl.h>

// Empty full-screen page: black, vertical list layout, scrolls when it gets long.
lv_obj_t* uiCreatePage();

// Big, easy to hit button (52 px high).
lv_obj_t* uiButton(lv_obj_t* parent, const char* text, lv_event_cb_t cb, void* data = nullptr);

// Full-width "Back" button that returns to the screen the page was opened from.
void uiAddBackButton(lv_obj_t* page);

void uiOpenPage(lv_obj_t* page);
