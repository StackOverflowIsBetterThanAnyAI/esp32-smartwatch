#pragma once
#include <Arduino.h>

enum class ButtonEvent
{
    None,
    PowerShort,
    PowerLong,
    BootShort,
};

// Call first in setup(), otherwise the watch turns off when PWR is released on battery.
void powerInit();

ButtonEvent powerPollButtons();

void batteryUpdate();
int batteryPercent();

// Two short beeps, blocks for about 170 ms
void beepNotification();

// Cuts battery power. On USB power the watch keeps running.
void powerOff();
