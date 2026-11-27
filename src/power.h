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

// Cuts battery power. On USB power the watch keeps running.
void powerOff();
