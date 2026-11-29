#include "power.h"
#include "config.h"
#include "pins.h"

static float vbatFiltered = 0;

void powerInit()
{
    pinMode(PIN_SYS_EN, OUTPUT);
    digitalWrite(PIN_SYS_EN, HIGH);

    pinMode(PIN_SYS_OUT, INPUT);
    pinMode(PIN_BOOT, INPUT_PULLUP);
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);

    analogReadResolution(12);
    batteryUpdate();
}

ButtonEvent powerPollButtons()
{
    // The press that switched the watch on is still held at boot, ignore it
    static bool pwrArmed = false;
    static bool pwrDown = false;
    static bool pwrLongSent = false;
    static uint32_t pwrSince = 0;
    static bool bootDown = false;
    static uint32_t bootSince = 0;

    const uint32_t now = millis();
    const bool pwr = digitalRead(PIN_SYS_OUT) == LOW;
    const bool boot = digitalRead(PIN_BOOT) == LOW;

    if (!pwrArmed)
    {
        if (!pwr)
        {
            pwrArmed = true;
        }
    }
    else if (pwr && !pwrDown)
    {
        pwrDown = true;
        pwrLongSent = false;
        pwrSince = now;
    }
    else if (pwr && !pwrLongSent && now - pwrSince >= POWER_OFF_HOLD_MS)
    {
        pwrLongSent = true;
        return ButtonEvent::PowerLong;
    }
    else if (!pwr && pwrDown)
    {
        pwrDown = false;
        if (!pwrLongSent && now - pwrSince > 30)
        {
            return ButtonEvent::PowerShort;
        }
    }

    if (boot && !bootDown)
    {
        bootDown = true;
        bootSince = now;
    }
    else if (!boot && bootDown)
    {
        bootDown = false;
        if (now - bootSince > 30)
        {
            return ButtonEvent::BootShort;
        }
    }
    return ButtonEvent::None;
}

void batteryUpdate()
{
    uint32_t mv = 0;
    for (int i = 0; i < 8; i++)
    {
        mv += analogReadMilliVolts(PIN_BAT_ADC);
    }
    const float v = (mv / 8.0f) * 3.0f / 1000.0f; // 1:3 voltage divider
    vbatFiltered = (vbatFiltered < 1.0f) ? v : vbatFiltered * 0.8f + v * 0.2f;
}

int batteryPercent()
{
    // Typical LiPo discharge curve, 0..100 % in steps of 10
    static const float volts[] = {3.40f, 3.55f, 3.65f, 3.70f, 3.75f, 3.80f,
                                  3.86f, 3.92f, 4.00f, 4.10f, 4.20f};
    const float v = vbatFiltered;
    if (v <= volts[0])
    {
        return 0;
    }
    for (int i = 1; i <= 10; i++)
    {
        if (v < volts[i])
        {
            const float f = (v - volts[i - 1]) / (volts[i] - volts[i - 1]);
            return (int)((i - 1) * 10 + f * 10 + 0.5f);
        }
    }
    return 100;
}

void beepNotification()
{
    tone(PIN_BUZZER, 2000, 60);
    delay(110);
    tone(PIN_BUZZER, 2600, 60);
}

void powerOff()
{
    digitalWrite(PIN_SYS_EN, LOW);
    delay(2000);
}
