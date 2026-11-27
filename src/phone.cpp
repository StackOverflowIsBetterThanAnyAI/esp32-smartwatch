#include "phone.h"
#include "config.h"
#include "rtc.h"
#include <ChronosESP32.h>

static ChronosESP32 watch(WATCH_NAME);

// Chronos callbacks run in the Bluetooth task, so they only set flags for phoneLoop()
static volatile bool timeReceived = false;
static volatile bool connectionChanged = false;

static void onConnection(bool)
{
    connectionChanged = true;
}

static void onConfig(Config config, uint32_t a, uint32_t)
{
    if (config == CF_TIME && a == 1)
    {
        timeReceived = true;
    }
}

void phoneInit()
{
    RtcTime t;
    if (rtcRead(t))
    {
        watch.setTime(t.second, t.minute, t.hour, t.day, t.month, t.year);
    }

    watch.setConnectionCallback(onConnection);
    watch.setConfigurationCallback(onConfig);
    watch.set24Hour(true);
    watch.begin();
}

void phoneLoop()
{
    watch.loop();

    if (connectionChanged)
    {
        connectionChanged = false;
        Serial.println(watch.isConnected() ? "Phone connected" : "Phone disconnected");
    }

    if (timeReceived)
    {
        timeReceived = false;
        RtcTime t;
        t.year = watch.getYear();
        t.month = watch.getMonth() + 1; // ESP32Time months are 0-based
        t.day = watch.getDay();
        t.hour = watch.getHour(true);
        t.minute = watch.getMinute();
        t.second = watch.getSecond();
        rtcWrite(t);
        Serial.printf("Time from phone: %02d:%02d:%02d %02d.%02d.%04d\n", t.hour, t.minute,
                      t.second, t.day, t.month, t.year);
    }
}

bool phoneConnected()
{
    return watch.isConnected();
}

void phoneSetBattery(int percent)
{
    watch.setBattery(percent);
}
