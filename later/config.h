#pragma once
#include <stdint.h>

// ======= Settings you can adjust =======

// Name shown for the watch in the Chronos app
#define WATCH_NAME "ESP32 Watch"

// Display turns off after this many ms without touch
constexpr uint32_t SCREEN_TIMEOUT_MS = 8000;
// Brightness in percent (lower = longer battery life)
constexpr uint8_t BRIGHTNESS_PCT = 60;

// Daily step goal
constexpr uint32_t STEP_GOAL = 8000;

// Display offset: the ST7789 has 240x320 pixels of memory, 240x280 are visible.
// If the image is shifted or cut off at the top/bottom, change this (0 or 20).
constexpr int LCD_X_OFFSET = 0;
constexpr int LCD_Y_OFFSET = 20;
constexpr uint32_t LCD_SPI_HZ = 40000000;

// Touch orientation, in case touches arrive mirrored
constexpr bool TOUCH_SWAP_XY  = false;
constexpr bool TOUCH_MIRROR_X = false;
constexpr bool TOUCH_MIRROR_Y = false;

// Orientation of the motion sensor. With DEBUG_IMU=true the values are printed to the
// serial monitor: lay the watch flat with the display facing up -> Z should be about +1.
// If Z is about -1, set IMU_Z_SIGN to -1. X/Y are used by the tilt game.
constexpr float IMU_X_SIGN = -1.0f;
constexpr float IMU_Y_SIGN = 1.0f;
constexpr float IMU_Z_SIGN = 1.0f;
constexpr bool DEBUG_IMU = false;
