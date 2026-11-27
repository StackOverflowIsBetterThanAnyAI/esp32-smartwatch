#include "rtc.h"
#include "pins.h"
#include <Wire.h>

// PCF85063: time registers 0x04..0x0A (seconds .. years), BCD encoded
static constexpr uint8_t REG_SECONDS = 0x04;
static constexpr uint8_t OS_FLAG = 0x80; // set when the clock lost power

static uint8_t bcd2dec(uint8_t v)
{
    return (v >> 4) * 10 + (v & 0x0F);
}

static uint8_t dec2bcd(uint8_t v)
{
    return ((v / 10) << 4) | (v % 10);
}

static uint8_t weekdayOf(int y, int m, int d)
{
    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3)
    {
        y--;
    }
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

static bool readRaw(uint8_t* b)
{
    Wire.beginTransmission(RTC_ADDR);
    Wire.write(REG_SECONDS);
    if (Wire.endTransmission(false) != 0)
    {
        return false;
    }
    if (Wire.requestFrom((uint8_t)RTC_ADDR, (uint8_t)7) != 7)
    {
        return false;
    }
    for (int i = 0; i < 7; i++)
    {
        b[i] = Wire.read();
    }
    return true;
}

bool rtcRead(RtcTime& t)
{
    uint8_t b[7];
    if (!readRaw(b))
    {
        return false;
    }
    t.second = bcd2dec(b[0] & 0x7F);
    t.minute = bcd2dec(b[1] & 0x7F);
    t.hour = bcd2dec(b[2] & 0x3F);
    t.day = bcd2dec(b[3] & 0x3F);
    t.weekday = b[4] & 0x07;
    t.month = bcd2dec(b[5] & 0x1F);
    t.year = 2000 + bcd2dec(b[6]);
    return true;
}

void rtcWrite(const RtcTime& t)
{
    Wire.beginTransmission(RTC_ADDR);
    Wire.write(REG_SECONDS);
    Wire.write(dec2bcd(t.second)); // also clears the OS flag
    Wire.write(dec2bcd(t.minute));
    Wire.write(dec2bcd(t.hour));
    Wire.write(dec2bcd(t.day));
    Wire.write(weekdayOf(t.year, t.month, t.day));
    Wire.write(dec2bcd(t.month));
    Wire.write(dec2bcd(t.year % 100));
    Wire.endTransmission();
}

static RtcTime parseBuildTime(const char* date, const char* time)
{
    // date: "Nov 27 2026", time: "16:23:35"
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    RtcTime t = {};
    t.month = (strstr(months, String(date).substring(0, 3).c_str()) - months) / 3 + 1;
    t.day = atoi(date + 4);
    t.year = atoi(date + 7);
    t.hour = atoi(time);
    t.minute = atoi(time + 3);
    t.second = atoi(time + 6);
    return t;
}

void rtcInit(const char* buildDate, const char* buildTime)
{
    uint8_t b[7];
    if (!readRaw(b))
    {
        Serial.println("RTC NOT found on I2C");
        return;
    }
    if (b[0] & OS_FLAG)
    {
        Serial.println("RTC lost power, setting build time");
        rtcWrite(parseBuildTime(buildDate, buildTime));
    }
}
