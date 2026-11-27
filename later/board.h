#pragma once
#include <Arduino.h>

enum class ButtonEvent { None, PowerShort, PowerLong, BootShort };

struct RtcTime {
  int year, month, day;      // month 1..12
  int hour, minute, second;
};

void boardInit();                  // hold power, I2C, buttons, buzzer
ButtonEvent boardPollButtons();

void batteryUpdate();              // call every few seconds
float batteryVoltage();
int batteryPercent();

void beep(uint16_t freq, uint16_t ms);
void beepNotification();
void powerOff();

bool rtcRead(RtcTime& t);          // false if the RTC has no valid time
void rtcWrite(const RtcTime& t);
