#pragma once
#include <Arduino.h>

// Call after rtcInit(), the phone link starts with the time from the clock chip.
void phoneInit();

// Call in every loop(). Writes the time to the clock chip when the phone sends it.
void phoneLoop();

bool phoneConnected();
void phoneSetBattery(int percent);
