#pragma once
#include <stdint.h>

// Bluetooth name shown in the Chronos app
#define WATCH_NAME "ESP32 Watch"

// Brightness in percent
constexpr uint8_t BRIGHTNESS_PCT = 60;

// Display
constexpr int LCD_X_OFFSET = 0;
constexpr int LCD_Y_OFFSET = 20; // frame memory is 240x320, 240x280 are visible
constexpr bool LCD_INVERT = true;
constexpr bool LCD_BGR = false;
constexpr uint32_t LCD_SPI_HZ = 40000000;

// Touch
constexpr bool TOUCH_SWAP_XY = false;
constexpr bool TOUCH_MIRROR_X = false;
constexpr bool TOUCH_MIRROR_Y = false;

// Notifications kept in flash, the oldest is dropped when full
constexpr int NOTIFY_MAX = 20;

// Display turns off this long after the last touch
constexpr uint32_t SCREEN_TIMEOUT_MS = 8000;

// Hold PWR this long to power off
constexpr uint32_t POWER_OFF_HOLD_MS = 2000;
