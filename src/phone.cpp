#include "phone.h"
#include "config.h"
#include "rtc.h"
#include <ChronosESP32.h>

static ChronosESP32 watch(WATCH_NAME);

// Chronos callbacks run in the Bluetooth task, so they only hand data over to loop()
static volatile bool timeReceived = false;
static volatile bool connectionChanged = false;
static volatile bool weatherReceived = false;
static volatile bool musicReceived = false;
static SemaphoreHandle_t notifyMutex;
static Notification pendingNotification;
static bool notificationPending = false;

static void onNotification(Notification n)
{
    xSemaphoreTake(notifyMutex, portMAX_DELAY);
    pendingNotification = n;
    notificationPending = true;
    xSemaphoreGive(notifyMutex);
}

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
    if (config == CF_WEATHER)
    {
        weatherReceived = true;
    }
    if (config == CF_MUSIC)
    {
        musicReceived = true;
    }
}

void phoneInit()
{
    RtcTime t;
    if (rtcRead(t))
    {
        watch.setTime(t.second, t.minute, t.hour, t.day, t.month, t.year);
    }

    notifyMutex = xSemaphoreCreateMutex();
    watch.setConnectionCallback(onConnection);
    watch.setConfigurationCallback(onConfig);
    watch.setNotificationCallback(onNotification);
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

bool phonePollNotification(PhoneNotification& out)
{
    bool got = false;
    xSemaphoreTake(notifyMutex, portMAX_DELAY);
    if (notificationPending)
    {
        out.app = pendingNotification.app;
        out.title = pendingNotification.title;
        out.message = pendingNotification.message;
        notificationPending = false;
        got = true;
    }
    xSemaphoreGive(notifyMutex);
    return got;
}

bool phonePollWeather(PhoneWeather& out)
{
    if (!weatherReceived)
    {
        return false;
    }
    weatherReceived = false;

    out.city = watch.getWeatherCity();
    out.updated = watch.getWeatherTime();
    out.count = min(watch.getWeatherCount(), 7);
    for (int i = 0; i < out.count; i++)
    {
        Weather& w = watch.getWeatherAt(i);
        out.days[i] = {(uint8_t)w.day, (uint8_t)w.icon, w.temp, w.high, w.low};
    }
    return true;
}

bool phonePollMusic(PhoneMusic& out)
{
    if (!musicReceived)
    {
        return false;
    }
    musicReceived = false;

    MusicInfo& m = watch.getMusicInfo();
    out.playing = m.state == 1;
    out.title = m.title;
    out.artist = m.artist;
    out.app = m.appName;
    return true;
}

void phoneMusicControl(MusicCommand cmd)
{
    static const Control CONTROLS[] = {MUSIC_TOGGLE, MUSIC_PREVIOUS, MUSIC_NEXT, VOLUME_UP,
                                       VOLUME_DOWN};
    if (watch.isConnected())
    {
        watch.musicControl(CONTROLS[(int)cmd]);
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
