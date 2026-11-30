#pragma once
#include "phone.h"
#include <lvgl.h>

void weatherInit();

void weatherUpdate(const PhoneWeather& w);

bool weatherAvailable();

// Today's weather for the watch face, only valid if weatherAvailable()
const WeatherDay& weatherToday();

// Icon for a Chronos weather code, to be shown in font_weather_20 or font_weather_48
const char* weatherIcon(uint8_t code);
uint32_t weatherIconColor(uint8_t code);

void weatherOpen();
