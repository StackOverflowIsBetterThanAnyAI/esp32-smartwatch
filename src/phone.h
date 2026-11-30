#pragma once
#include <Arduino.h>

struct PhoneNotification
{
    String app;
    String title;
    String message;
};

struct WeatherDay
{
    uint8_t weekday; // 0 = Sunday
    uint8_t icon;    // Chronos weather code 0..7
    int temp;
    int high;
    int low;
};

struct PhoneWeather
{
    String city;
    String updated; // "HH:MM"
    int count = 0;  // 0 = no weather yet, [0] is today
    WeatherDay days[7];
};

// Call after rtcInit(), the phone link starts with the time from the clock chip.
void phoneInit();

// Call in every loop(). Writes the time to the clock chip when the phone sends it.
void phoneLoop();

// Returns true once for each new notification from the phone.
bool phonePollNotification(PhoneNotification& out);

// Returns true when the phone sent new weather data.
bool phonePollWeather(PhoneWeather& out);

bool phoneConnected();
void phoneSetBattery(int percent);
