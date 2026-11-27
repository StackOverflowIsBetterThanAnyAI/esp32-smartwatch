#include "motion.h"
#include <Wire.h>
#include <Preferences.h>
#include "pins.h"
#include "config.h"

// ---------- QMI8658 ----------
static bool imuOk = false;
static float axF = 0, ayF = 0, azF = 1;

static bool writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool readRegs(uint8_t reg, uint8_t* buf, uint8_t len) {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)IMU_ADDR, len) != len) return false;
  for (uint8_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

// ---------- Step history (survives power-off) ----------
static Preferences prefs;
static uint32_t hist[STEP_HISTORY_DAYS];
static int32_t histDay = 0;
static bool dirty = false;
static uint32_t lastSave = 0;

bool motionInit() {
  prefs.begin("activity", false);
  histDay = prefs.getInt("day", 0);
  memset(hist, 0, sizeof(hist));
  prefs.getBytes("hist", hist, sizeof(hist));

  uint8_t id = 0;
  if (!readRegs(0x00, &id, 1) || id != 0x05) {
    Serial.printf("QMI8658 not found (WHO_AM_I=0x%02X)\n", id);
    imuOk = false;
    return false;
  }
  writeReg(0x02, 0x40);  // CTRL1: address auto-increment, little-endian
  writeReg(0x03, 0x17);  // CTRL2: accelerometer +-4 g, 62.5 Hz
  writeReg(0x08, 0x01);  // CTRL7: accelerometer only
  imuOk = true;
  return true;
}

void motionGetAccel(float& ax, float& ay, float& az) {
  ax = axF;
  ay = ayF;
  az = azF;
}

// ---------- Step counter ----------
// Detects peaks in the acceleration magnitude. Steps are only counted after 6 in a row,
// so single arm movements don't count as steps.
static constexpr int STEP_CONFIRM = 6;
static float magF = 1.0f, baseline = 1.0f;
static bool above = false;
static uint32_t lastStep = 0;
static int run = 0;

static void addSteps(uint32_t n) {
  hist[0] += n;
  dirty = true;
}

static void stepDetect(uint32_t now, float ax, float ay, float az) {
  const float mag = sqrtf(ax * ax + ay * ay + az * az);
  magF += (mag - magF) * 0.35f;
  baseline += (magF - baseline) * 0.02f;
  const float d = magF - baseline;

  if (!above && d > 0.12f) {
    above = true;
  } else if (above && d < 0.02f) {
    above = false;
    const uint32_t dt = now - lastStep;
    if (dt < 250) return;  // too fast, ignore
    if (dt > 2000) run = 0;
    lastStep = now;
    run++;
    if (run == STEP_CONFIRM) addSteps(STEP_CONFIRM);
    else if (run > STEP_CONFIRM) addSteps(1);
  }
}

// ---------- Wrist raise ----------
static uint32_t lastNotUp = 0, upSince = 0;
static bool raiseFired = false, raiseEvent = false;

static void wristDetect(uint32_t now) {
  const float z = azF * IMU_Z_SIGN;
  const float horiz = sqrtf(axF * axF + ayF * ayF);
  if (z < 0.35f) lastNotUp = now;
  const bool up = z > 0.80f && horiz < 0.55f;
  if (up) {
    if (upSince == 0) upSince = now;
    // Display faces up, and shortly before it didn't -> the arm was raised
    if (!raiseFired && lastNotUp != 0 && now - upSince > 120 && upSince - lastNotUp < 1500) {
      raiseFired = true;
      raiseEvent = true;
    }
  } else {
    upSince = 0;
    raiseFired = false;
  }
}

bool motionTakeWristRaise() {
  const bool r = raiseEvent;
  raiseEvent = false;
  return r;
}

void motionUpdate() {
  static uint32_t last = 0;
  const uint32_t now = millis();
  if (now - last < 20) return;
  last = now;

  if (dirty && now - lastSave > 10UL * 60UL * 1000UL) stepsSave();
  if (!imuOk) return;

  uint8_t b[6];
  if (!readRegs(0x35, b, 6)) return;
  const float ax = (int16_t)((b[1] << 8) | b[0]) / 8192.0f;
  const float ay = (int16_t)((b[3] << 8) | b[2]) / 8192.0f;
  const float az = (int16_t)((b[5] << 8) | b[4]) / 8192.0f;
  axF += (ax - axF) * 0.25f;
  ayF += (ay - ayF) * 0.25f;
  azF += (az - azF) * 0.25f;

  stepDetect(now, ax, ay, az);
  wristDetect(now);

  if (DEBUG_IMU) {
    static uint32_t lastPrint = 0;
    if (now - lastPrint > 500) {
      lastPrint = now;
      Serial.printf("IMU x=%.2f y=%.2f z=%.2f  steps=%lu\n", axF, ayF, azF, (unsigned long)hist[0]);
    }
  }
}

uint32_t stepsToday() { return hist[0]; }

uint32_t stepsDaysAgo(int n) {
  if (n < 0 || n >= STEP_HISTORY_DAYS) return 0;
  return hist[n];
}

void stepsDayTick(int32_t dayNumber) {
  if (histDay == 0) {
    histDay = dayNumber;
    stepsSave();
    return;
  }
  if (dayNumber <= histDay) return;  // same day, or clock was set back
  const int32_t diff = dayNumber - histDay;
  const int shift = diff > STEP_HISTORY_DAYS ? STEP_HISTORY_DAYS : (int)diff;
  memmove(hist + shift, hist, (STEP_HISTORY_DAYS - shift) * sizeof(uint32_t));
  for (int i = 0; i < shift; i++) hist[i] = 0;
  histDay = dayNumber;
  stepsSave();
}

void stepsSave() {
  prefs.putInt("day", histDay);
  prefs.putBytes("hist", hist, sizeof(hist));
  dirty = false;
  lastSave = millis();
}
