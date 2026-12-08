#include "lcd.h"
#include "music.h"
#include "notify.h"
#include "phone.h"
#include "power.h"
#include "rtc.h"
#include "screen.h"
#include "touch.h"
#include "ui.h"
#include "weather.h"
#include <Arduino.h>
#include <lvgl.h>

LV_FONT_DECLARE(font_weather_20);

static lv_obj_t* timeLabel;
static lv_obj_t* secondsLabel;
static lv_obj_t* dateLabel;
static lv_obj_t* batteryLabel;
static lv_obj_t* bluetoothLabel;
static lv_obj_t* bluetoothOffLabel;
static lv_obj_t* notifyLabel;
static lv_obj_t* weatherRow;
static lv_obj_t* weatherIconLabel;
static lv_obj_t* weatherTempLabel;
static lv_obj_t* musicLabel;

static const char* const WEEKDAYS[] = {"Sunday",   "Monday", "Tuesday", "Wednesday",
                                       "Thursday", "Friday", "Saturday"};

static void buildWatchFace()
{
    lv_obj_t* scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    batteryLabel = lv_label_create(scr);
    lv_obj_set_style_text_font(batteryLabel, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(batteryLabel, lv_color_hex(0x9E9E9E), 0);
    lv_obj_align(batteryLabel, LV_ALIGN_TOP_RIGHT, -34, 16);

    bluetoothLabel = lv_label_create(scr);
    lv_label_set_text(bluetoothLabel, LV_SYMBOL_BLUETOOTH);
    lv_obj_set_style_text_font(bluetoothLabel, &lv_font_montserrat_20, 0);
    lv_obj_align(bluetoothLabel, LV_ALIGN_TOP_LEFT, 38, 14);

    bluetoothOffLabel = lv_label_create(scr);
    lv_label_set_text(bluetoothOffLabel, LV_SYMBOL_CLOSE);
    lv_obj_set_style_text_font(bluetoothOffLabel, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(bluetoothOffLabel, lv_color_hex(0xEF5350), 0);
    lv_obj_align_to(bluetoothOffLabel, bluetoothLabel, LV_ALIGN_OUT_RIGHT_BOTTOM, 1, 3);

    notifyLabel = lv_label_create(scr);
    lv_obj_set_style_text_font(notifyLabel, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(notifyLabel, lv_color_hex(0xBDBDBD), 0);
    lv_obj_align(notifyLabel, LV_ALIGN_TOP_MID, 0, 34);
    lv_obj_add_flag(notifyLabel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_pad_all(notifyLabel, 6, 0);
    lv_obj_set_ext_click_area(notifyLabel, 18);
    uiPressFeedback(notifyLabel);
    lv_obj_add_event_cb(
        notifyLabel, [](lv_event_t*) { notifyOpenList(); }, LV_EVENT_CLICKED, nullptr);

    timeLabel = lv_label_create(scr);
    lv_obj_set_style_text_font(timeLabel, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(timeLabel, lv_color_white(), 0);
    lv_obj_align(timeLabel, LV_ALIGN_CENTER, 0, -30);

    secondsLabel = lv_label_create(scr);
    lv_obj_set_style_text_font(secondsLabel, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(secondsLabel, lv_color_hex(0x4FC3F7), 0);
    lv_obj_align(secondsLabel, LV_ALIGN_CENTER, 0, 20);

    dateLabel = lv_label_create(scr);
    lv_obj_set_style_text_font(dateLabel, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(dateLabel, lv_color_hex(0x9E9E9E), 0);
    lv_obj_align(dateLabel, LV_ALIGN_CENTER, 0, 64);

    weatherRow = lv_obj_create(scr);
    lv_obj_remove_style_all(weatherRow);
    lv_obj_set_size(weatherRow, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(weatherRow, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(weatherRow, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(weatherRow, 8, 0);
    lv_obj_set_style_pad_all(weatherRow, 6, 0);
    lv_obj_align(weatherRow, LV_ALIGN_CENTER, -44, 100);
    lv_obj_set_ext_click_area(weatherRow, 14);
    uiPressFeedback(weatherRow);
    lv_obj_add_event_cb(weatherRow, [](lv_event_t*) { weatherOpen(); }, LV_EVENT_CLICKED, nullptr);

    weatherIconLabel = lv_label_create(weatherRow);
    lv_obj_set_style_text_font(weatherIconLabel, &font_weather_20, 0);

    weatherTempLabel = lv_label_create(weatherRow);
    lv_obj_set_style_text_font(weatherTempLabel, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(weatherTempLabel, lv_color_hex(0xBDBDBD), 0);

    musicLabel = lv_label_create(scr);
    lv_label_set_text(musicLabel, LV_SYMBOL_AUDIO);
    lv_obj_set_style_text_font(musicLabel, &lv_font_montserrat_28, 0);
    lv_obj_align(musicLabel, LV_ALIGN_CENTER, 60, 100);
    lv_obj_add_flag(musicLabel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_pad_all(musicLabel, 6, 0);
    lv_obj_set_ext_click_area(musicLabel, 16);
    uiPressFeedback(musicLabel);
    lv_obj_add_event_cb(musicLabel, [](lv_event_t*) { musicOpen(); }, LV_EVENT_CLICKED, nullptr);
}

static void showMusicState()
{
    const bool playing = musicPlaying();
    const char* text = playing ? LV_SYMBOL_AUDIO " " LV_SYMBOL_PLAY : LV_SYMBOL_AUDIO;
    if (strcmp(text, lv_label_get_text(musicLabel)) != 0)
    {
        lv_label_set_text(musicLabel, text);
    }
    lv_obj_set_style_text_color(musicLabel, lv_color_hex(playing ? 0x2196F3 : 0x9E9E9E), 0);
}

static void showBluetoothState()
{
    const bool connected = phoneConnected();
    lv_obj_set_style_text_color(bluetoothLabel, lv_color_hex(connected ? 0x2196F3 : 0x9E9E9E), 0);
    if (connected)
    {
        lv_obj_add_flag(bluetoothOffLabel, LV_OBJ_FLAG_HIDDEN);
    }
    else
    {
        lv_obj_remove_flag(bluetoothOffLabel, LV_OBJ_FLAG_HIDDEN);
    }
}

static void showWeather()
{
    if (!weatherAvailable())
    {
        lv_label_set_text(weatherIconLabel, weatherIcon(4));
        lv_obj_set_style_text_color(weatherIconLabel, lv_color_hex(0x9E9E9E), 0);
        lv_label_set_text(weatherTempLabel, "--°");
        return;
    }
    const WeatherDay& today = weatherToday();
    lv_label_set_text(weatherIconLabel, weatherIcon(today.icon));
    lv_obj_set_style_text_color(weatherIconLabel, lv_color_hex(weatherIconColor(today.icon)), 0);
    lv_label_set_text_fmt(weatherTempLabel, "%d°", today.temp);
}

static void showNotifyCount()
{
    const int count = notifyCount();
    if (count == 0)
    {
        lv_obj_add_flag(notifyLabel, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_label_set_text_fmt(notifyLabel, LV_SYMBOL_ENVELOPE " %d", count);
    lv_obj_remove_flag(notifyLabel, LV_OBJ_FLAG_HIDDEN);
}

static void showTime()
{
    static int lastSecond = -1;
    RtcTime t;
    if (!rtcRead(t))
    {
        if (lastSecond != -2)
        {
            lastSecond = -2;
            lv_label_set_text(timeLabel, "--:--");
            lv_label_set_text(secondsLabel, "");
            lv_label_set_text(dateLabel, "Connect phone");
        }
        return;
    }
    if (t.second == lastSecond)
    {
        return;
    }
    lastSecond = t.second;

    lv_label_set_text_fmt(timeLabel, "%02d:%02d", t.hour, t.minute);
    lv_label_set_text_fmt(secondsLabel, "%02d", t.second);
    lv_label_set_text_fmt(dateLabel, "%s, %02d.%02d.%04d", WEEKDAYS[t.weekday % 7], t.day, t.month,
                          t.year);
}

void setup()
{
    powerInit();

    Serial.begin(115200);
    Serial.println("ESP32 Watch starting");

    lcdInit();
    touchInit();
    rtcInit();
    phoneInit();
    notifyInit();
    weatherInit();
    musicInit();
    buildWatchFace();
    showNotifyCount();
    showWeather();
    showMusicState();
    showBluetoothState();
}

void loop()
{
    static uint32_t lastBattery = 0;
    if (millis() - lastBattery >= 1000)
    {
        lastBattery = millis();
        batteryUpdate();
        lv_label_set_text_fmt(batteryLabel, "%d %%", batteryPercent());
        phoneSetBattery(batteryPercent());
        showBluetoothState();
        showNotifyCount();
        musicRefresh();
        showMusicState();
    }

    phoneLoop();
    PhoneNotification n;
    if (phonePollNotification(n))
    {
        Serial.printf("Notification from %s: %s\n", n.app.c_str(), n.title.c_str());
        screenWake();
        notifyAdd(n);
        showNotifyCount();
        lv_timer_handler();
        beepNotification();
    }
    PhoneWeather w;
    if (phonePollWeather(w))
    {
        Serial.printf("Weather for %s: %d days\n", w.city.c_str(), w.count);
        weatherUpdate(w);
        showWeather();
    }
    PhoneMusic m;
    if (phonePollMusic(m))
    {
        Serial.printf("Music: %s - %s (%s)\n", m.artist.c_str(), m.title.c_str(),
                      m.playing ? "playing" : "paused");
        musicUpdate(m);
        showMusicState();
    }
    showTime();

    const ButtonEvent button = powerPollButtons();
    if (button == ButtonEvent::PowerLong)
    {
        powerOff();
    }
    else if (button == ButtonEvent::PowerShort)
    {
        if (screenIsOn())
        {
            screenOff();
        }
        else
        {
            screenWake();
        }
    }
    screenLoop();

    lv_timer_handler();
    delay(20);
}
