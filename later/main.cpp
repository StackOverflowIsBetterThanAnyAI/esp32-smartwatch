// ESP32 smartwatch for the Waveshare ESP32-S3-Touch-LCD-1.69
// Phone link via the Android app "Chronos" (Bluetooth LE).

#include <Arduino.h>
#include <lvgl.h>
#include "app.h"
#include "board.h"
#include "config.h"
#include "lcd.h"
#include "motion.h"
#include "timeutil.h"
#include "ui.h"

ChronosESP32 watch(WATCH_NAME);

// The Chronos callbacks run in the Bluetooth task. Only set flags there;
// the UI is touched exclusively from loop().
static volatile bool evNotif = false, evWeather = false, evMusic = false;
static volatile bool evTime = false, evConn = false, evFind = false;

static void onConnection(bool) { evConn = true; }
static void onNotification(Notification) { evNotif = true; }
static void onConfig(Config config, uint32_t a, uint32_t) {
  switch (config) {
    case CF_TIME: if (a) evTime = true; break;
    case CF_WEATHER: evWeather = true; break;
    case CF_MUSIC: evMusic = true; break;
    case CF_FIND: evFind = true; break;
    default: break;
  }
}

static bool timeValid() { return watch.getYear() >= 2024; }

static void screenOn() {
  lv_display_trigger_activity(nullptr);
  if (lcdIsAwake()) return;
  uiUpdateClock();
  uiRefreshSteps();
  lcdSetAwake(true);
}

static void screenOff() {
  uiCloseOverlays();
  uiGoHome();  // show the time right away on the next wake-up
  lcdSetAwake(false);
}

static void saveTimeToRtc() {
  RtcTime t{watch.getYear(), watch.getMonth() + 1, watch.getDay(),
            watch.getHour(true), watch.getMinute(), watch.getSecond()};
  rtcWrite(t);
}

void setup() {
  boardInit();  // must come first (holds battery power)
  Serial.begin(115200);

  RtcTime t;
  if (rtcRead(t)) watch.setTime(t.second, t.minute, t.hour, t.day, t.month, t.year);

  motionInit();
  lcdInit();
  uiCreate();

  watch.setConnectionCallback(onConnection);
  watch.setNotificationCallback(onNotification);
  watch.setConfigurationCallback(onConfig);
  watch.set24Hour(true);
  watch.begin();
  watch.setBattery(batteryPercent());

  uiRefreshAll();
  lv_display_trigger_activity(nullptr);
  beep(2200, 40);
}

void loop() {
  const uint32_t now = millis();
  watch.loop();
  motionUpdate();

  // ----- Buttons -----
  switch (boardPollButtons()) {
    case ButtonEvent::PowerShort:
      if (lcdIsAwake()) screenOff();
      else screenOn();
      break;
    case ButtonEvent::PowerLong:  // hold 2 s = power off
      stepsSave();
      beep(600, 300);
      delay(300);
      lcdSetAwake(false);
      powerOff();
      break;
    case ButtonEvent::BootShort:
      screenOn();
      uiCloseOverlays();
      uiGoHome();
      break;
    default: break;
  }

  // ----- Events from the phone -----
  if (evTime) {
    evTime = false;
    saveTimeToRtc();
    uiUpdateClock();
  }
  if (evConn) {
    evConn = false;
    uiUpdateClock();
    uiRefreshMusic();
  }
  if (evWeather) {
    evWeather = false;
    uiRefreshWeather();
  }
  if (evMusic) {
    evMusic = false;
    uiRefreshMusic();
  }
  if (evNotif) {
    evNotif = false;
    uiRefreshNotifications();
    screenOn();
    uiShowNotificationPopup();
    beepNotification();
  }
  if (evFind) {
    evFind = false;
    screenOn();
    uiToast("Here I am!");
    for (int i = 0; i < 3; i++) {
      beep(2400, 120);
      delay(200);
    }
  }

  // ----- Wrist raise -----
  if (motionTakeWristRaise() && !lcdIsAwake()) screenOn();

  // ----- Battery, day change -----
  static uint32_t lastSlow = 0;
  if (now - lastSlow > 5000) {
    lastSlow = now;
    batteryUpdate();
    if (timeValid()) stepsDayTick(daysFromCivil(watch.getYear(), watch.getMonth() + 1, watch.getDay()));
    static uint32_t lastBatSend = 0;
    if (now - lastBatSend > 60000) {
      lastBatSend = now;
      watch.setBattery(batteryPercent());
    }
  }

  // ----- Display -----
  if (lcdIsAwake()) {
    static uint32_t lastClock = 0, lastSteps = 0;
    if (now - lastClock >= 1000) {
      lastClock = now;
      uiUpdateClock();
    }
    if (now - lastSteps >= 3000) {
      lastSteps = now;
      uiRefreshSteps();
    }
    lv_timer_handler();
    if (lv_display_get_inactive_time(nullptr) > SCREEN_TIMEOUT_MS && !uiKeepAwake()) screenOff();
    delay(2);
  } else {
    static uint32_t lastTouchPoll = 0;
    if (now - lastTouchPoll >= 100) {
      lastTouchPoll = now;
      if (touchIsPressed()) screenOn();  // tap to wake
    }
    delay(10);
  }
}
