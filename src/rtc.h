#pragma once
#include <Arduino.h>

struct RtcTime
{
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t weekday; // 0 = Sunday
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
};

// Call after touchInit(), which starts the I2C bus.
void rtcInit();

// Returns false while the time is unknown: (rtcWrite() makes it valid again).
bool rtcRead(RtcTime& t);
void rtcWrite(const RtcTime& t);
