#pragma once
#include <Arduino.h>

constexpr int STEP_HISTORY_DAYS = 30;

bool motionInit();
void motionUpdate();               // call as often as possible (reads internally every 20 ms)
bool motionTakeWristRaise();       // true if the wrist was raised since the last call
void motionGetAccel(float& ax, float& ay, float& az);  // filtered, in g

uint32_t stepsToday();
uint32_t stepsDaysAgo(int n);      // 0 = today, 1 = yesterday, ...
void stepsDayTick(int32_t dayNumber);  // call with the current day (days since 1970)
void stepsSave();
