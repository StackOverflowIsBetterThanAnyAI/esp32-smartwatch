#pragma once
#include <Arduino.h>

struct PhoneNotification
{
    String app;
    String title;
    String message;
};

// Call after rtcInit(), the phone link starts with the time from the clock chip.
void phoneInit();

// Call in every loop(). Writes the time to the clock chip when the phone sends it.
void phoneLoop();

// Returns true once for each new notification from the phone.
bool phonePollNotification(PhoneNotification& out);

bool phoneConnected();
void phoneSetBattery(int percent);
