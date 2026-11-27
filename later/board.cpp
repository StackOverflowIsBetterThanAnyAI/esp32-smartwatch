#include "board.h"
#include <Wire.h>
#include "pins.h"
#include "timeutil.h"

static float vbatFiltered = 0;

void boardInit() {
  // Hold battery power right away, otherwise the watch turns off when PWR is released
  pinMode(PIN_SYS_EN, OUTPUT);
  digitalWrite(PIN_SYS_EN, HIGH);

  pinMode(PIN_SYS_OUT, INPUT);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  analogReadResolution(12);
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 400000);
  batteryUpdate();
}

// ---------- Buttons ----------
ButtonEvent boardPollButtons() {
  static bool pwrArmed = false;  // only evaluate after the first release (power-on press)
  static bool pwrDown = false, pwrLongSent = false;
  static uint32_t pwrSince = 0;
  static bool bootDown = false;
  static uint32_t bootSince = 0;

  const uint32_t now = millis();
  const bool pwr = digitalRead(PIN_SYS_OUT) == LOW;
  const bool boot = digitalRead(PIN_BOOT) == LOW;

  if (!pwrArmed) {
    if (!pwr) pwrArmed = true;
  } else if (pwr && !pwrDown) {
    pwrDown = true;
    pwrLongSent = false;
    pwrSince = now;
  } else if (pwr && pwrDown && !pwrLongSent && now - pwrSince > 2000) {
    pwrLongSent = true;
    return ButtonEvent::PowerLong;
  } else if (!pwr && pwrDown) {
    pwrDown = false;
    if (!pwrLongSent && now - pwrSince > 30) return ButtonEvent::PowerShort;
  }

  if (boot && !bootDown) {
    bootDown = true;
    bootSince = now;
  } else if (!boot && bootDown) {
    bootDown = false;
    if (now - bootSince > 30) return ButtonEvent::BootShort;
  }
  return ButtonEvent::None;
}

// ---------- Battery ----------
static float readVbat() {
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_BAT_ADC);
  return (mv / 8.0f) * 3.0f / 1000.0f;  // 200k/100k voltage divider
}

void batteryUpdate() {
  const float v = readVbat();
  vbatFiltered = (vbatFiltered < 1.0f) ? v : vbatFiltered * 0.8f + v * 0.2f;
}

float batteryVoltage() { return vbatFiltered; }

int batteryPercent() {
  // Typical LiPo discharge curve
  static const float volts[] = {3.40f, 3.55f, 3.65f, 3.70f, 3.75f, 3.80f, 3.86f, 3.92f, 4.00f, 4.10f, 4.20f};
  const float v = vbatFiltered;
  if (v <= volts[0]) return 0;
  if (v >= volts[10]) return 100;
  for (int i = 1; i <= 10; i++) {
    if (v < volts[i]) {
      const float f = (v - volts[i - 1]) / (volts[i] - volts[i - 1]);
      return (int)((i - 1) * 10 + f * 10 + 0.5f);
    }
  }
  return 100;
}

// ---------- Buzzer ----------
void beep(uint16_t freq, uint16_t ms) { tone(PIN_BUZZER, freq, ms); }

void beepNotification() {
  tone(PIN_BUZZER, 2000, 60);
  delay(110);
  tone(PIN_BUZZER, 2600, 60);
}

void powerOff() {
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_SYS_EN, LOW);  // disconnect the battery
  delay(2000);                    // on USB power the watch keeps running anyway
}

// ---------- RTC PCF85063 ----------
static uint8_t bcd2dec(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
static uint8_t dec2bcd(int v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }

bool rtcRead(RtcTime& t) {
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(0x04);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)RTC_ADDR, (uint8_t)7) != 7) return false;
  uint8_t b[7];
  for (int i = 0; i < 7; i++) b[i] = Wire.read();
  if (b[0] & 0x80) return false;  // OS flag: the clock lost power
  t.second = bcd2dec(b[0] & 0x7F);
  t.minute = bcd2dec(b[1] & 0x7F);
  t.hour = bcd2dec(b[2] & 0x3F);
  t.day = bcd2dec(b[3] & 0x3F);
  t.month = bcd2dec(b[5] & 0x1F);
  t.year = 2000 + bcd2dec(b[6]);
  return t.year >= 2024 && t.month >= 1 && t.month <= 12;
}

void rtcWrite(const RtcTime& t) {
  const int wd = weekdaySun0(daysFromCivil(t.year, t.month, t.day));
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(0x04);
  Wire.write(dec2bcd(t.second));  // also clears the OS flag
  Wire.write(dec2bcd(t.minute));
  Wire.write(dec2bcd(t.hour));
  Wire.write(dec2bcd(t.day));
  Wire.write((uint8_t)wd);
  Wire.write(dec2bcd(t.month));
  Wire.write(dec2bcd(t.year % 100));
  Wire.endTransmission();
}
