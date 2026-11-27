#pragma once
#include <Arduino.h>

void lcdInit();                    // start display, touch and LVGL
void lcdSetBrightness(uint8_t pct);
void lcdSetAwake(bool on);         // display + backlight on/off
bool lcdIsAwake();
bool touchIsPressed();             // for "tap to wake"
