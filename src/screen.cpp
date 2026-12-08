#include "screen.h"
#include "config.h"
#include "lcd.h"
#include "notify.h"
#include <lvgl.h>

static bool on = true;

void screenLoop()
{
    if (on && !notifyPopupOpen() && lv_display_get_inactive_time(nullptr) >= SCREEN_TIMEOUT_MS)
    {
        screenOff();
    }
}

void screenWake()
{
    lv_display_trigger_activity(nullptr);
    if (!on)
    {
        on = true;
        lcdSetBrightness(BRIGHTNESS_PCT);
    }
}

void screenOff()
{
    on = false;
    lcdSetBrightness(0);
}

bool screenIsOn()
{
    return on;
}
