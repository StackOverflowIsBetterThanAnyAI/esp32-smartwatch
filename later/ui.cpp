#include "ui.h"
#include <lvgl.h>
#include "app.h"
#include "board.h"
#include "config.h"
#include "games.h"
#include "motion.h"
#include "pins.h"
#include "text_util.h"
#include "timeutil.h"

// Pages you swipe through (left/right)
enum Tile { T_WATCH, T_NOTIF, T_WEATHER, T_MUSIC, T_STEPS, T_DATE, T_EXTRAS, T_COUNT };

static const char* WD_LONG[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
static const char* WD_SHORT[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
static const char* MONTHS[12] = {"January", "February", "March", "April", "May", "June",
                                 "July", "August", "September", "October", "November", "December"};
static const char* WEATHER_TXT[8] = {"Partly cloudy", "Sunny", "Snow", "Rain", "Cloudy", "Storm", "Windy", "Fog"};

#define COL_DIM lv_color_hex(0x9E9E9E)
#define COL_ACCENT lv_color_hex(0x4FC3F7)
#define COL_CARD lv_color_hex(0x1C1C1E)
#define COL_GREEN lv_color_hex(0x66BB6A)

static lv_obj_t* tv;
// Watch face
static lv_obj_t *wfStatus, *wfTime, *wfDate, *wfInfo;
// Notifications
static lv_obj_t* nfList;
// Weather
static lv_obj_t *wCity, *wTemp, *wCond, *wHiLo, *wDays;
// Music
static lv_obj_t *mApp, *mTitle, *mArtist, *mState;
// Steps
static lv_obj_t *sArc, *sCount, *sChart, *sAvg;
static lv_chart_series_t* sSer;
static lv_obj_t* sDayLbl[7];
// Date / events
static lv_obj_t *dWeekday, *dDate, *dWeek, *dList;
// Popups
static lv_obj_t* popup = nullptr;
static lv_timer_t* popupTimer = nullptr;

// ---------- Helpers ----------
static lv_obj_t* mkLabel(lv_obj_t* parent, const lv_font_t* font, lv_color_t color, const char* text = "") {
  lv_obj_t* l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, color, 0);
  lv_label_set_text(l, text);
  return l;
}

static lv_obj_t* mkButton(lv_obj_t* parent, const char* text, lv_event_cb_t cb, void* userData, int w, int h) {
  lv_obj_t* b = lv_button_create(parent);
  lv_obj_set_size(b, w, h);
  lv_obj_t* l = lv_label_create(b);
  lv_label_set_text(l, text);
  lv_obj_center(l);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, userData);
  return b;
}

static lv_obj_t* mkTile(int col, const char* title) {
  int dir = 0;
  if (col > 0) dir |= LV_DIR_LEFT;
  if (col < T_COUNT - 1) dir |= LV_DIR_RIGHT;
  lv_obj_t* t = lv_tileview_add_tile(tv, col, 0, (lv_dir_t)dir);
  lv_obj_set_scrollbar_mode(t, LV_SCROLLBAR_MODE_OFF);
  if (title) {
    lv_obj_t* l = mkLabel(t, &lv_font_montserrat_14, COL_DIM, title);
    lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 12);
  }
  return t;
}

static lv_obj_t* mkList(lv_obj_t* parent, int h) {
  lv_obj_t* list = lv_obj_create(parent);
  lv_obj_set_size(list, 220, h);
  lv_obj_set_style_bg_opa(list, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(list, 0, 0);
  lv_obj_set_style_pad_all(list, 2, 0);
  lv_obj_set_style_pad_row(list, 8, 0);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_scroll_dir(list, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF);
  return list;
}

static lv_obj_t* mkCard(lv_obj_t* parent) {
  lv_obj_t* card = lv_obj_create(parent);
  lv_obj_set_width(card, lv_pct(100));
  lv_obj_set_height(card, LV_SIZE_CONTENT);
  lv_obj_set_style_bg_color(card, COL_CARD, 0);
  lv_obj_set_style_radius(card, 14, 0);
  lv_obj_set_style_border_width(card, 0, 0);
  lv_obj_set_style_pad_all(card, 10, 0);
  lv_obj_set_style_pad_row(card, 2, 0);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
  return card;
}

static lv_obj_t* mkWrapLabel(lv_obj_t* parent, const lv_font_t* font, lv_color_t color, const String& text) {
  lv_obj_t* l = mkLabel(parent, font, color, text.c_str());
  lv_obj_set_width(l, lv_pct(100));
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  return l;
}

static const char* batterySymbol(int pct) {
  if (pct > 80) return LV_SYMBOL_BATTERY_FULL;
  if (pct > 55) return LV_SYMBOL_BATTERY_3;
  if (pct > 30) return LV_SYMBOL_BATTERY_2;
  if (pct > 10) return LV_SYMBOL_BATTERY_1;
  return LV_SYMBOL_BATTERY_EMPTY;
}

static bool timeValid() { return watch.getYear() >= 2024; }

static void goTile(int i) { lv_tileview_set_tile_by_index(tv, i, 0, LV_ANIM_OFF); }

// ---------- Watch face ----------
static void buildWatch(lv_obj_t* t) {
  wfStatus = mkLabel(t, &lv_font_montserrat_16, lv_color_white());
  lv_obj_align(wfStatus, LV_ALIGN_TOP_MID, 0, 14);

  wfTime = mkLabel(t, &lv_font_montserrat_48, lv_color_white(), "--:--");
  lv_obj_align(wfTime, LV_ALIGN_CENTER, 0, -30);

  wfDate = mkLabel(t, &lv_font_montserrat_20, COL_ACCENT);
  lv_obj_align(wfDate, LV_ALIGN_CENTER, 0, 20);

  wfInfo = mkLabel(t, &lv_font_montserrat_16, COL_DIM);
  lv_obj_set_style_text_align(wfInfo, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(wfInfo, LV_ALIGN_BOTTOM_MID, 0, -34);
}

static void updateWatchInfo() {
  String info;
  if (watch.getWeatherCount() > 0) {
    Weather& w = watch.getWeatherAt(0);
    info += String(w.temp) + "\xC2\xB0   ";
  }
  info += String((unsigned long)stepsToday()) + " steps";
  lv_label_set_text(wfInfo, info.c_str());
}

// ---------- Date / events ----------
static void buildDate(lv_obj_t* t) {
  dWeekday = mkLabel(t, &lv_font_montserrat_28, lv_color_white());
  lv_obj_align(dWeekday, LV_ALIGN_TOP_MID, 0, 34);
  dDate = mkLabel(t, &lv_font_montserrat_20, COL_ACCENT);
  lv_obj_align(dDate, LV_ALIGN_TOP_MID, 0, 72);
  dWeek = mkLabel(t, &lv_font_montserrat_14, COL_DIM);
  lv_obj_align(dWeek, LV_ALIGN_TOP_MID, 0, 100);
  dList = mkList(t, 150);
  lv_obj_align(dList, LV_ALIGN_BOTTOM_MID, 0, -6);
}

static void updateDateTile() {
  static int lastDay = -1;
  if (!timeValid()) {
    lv_label_set_text(dWeekday, "No time yet");
    lv_label_set_text(dDate, "Connect Chronos app");
    return;
  }
  const int day = watch.getDay();
  if (day == lastDay) return;
  lastDay = day;
  const int month = watch.getMonth() + 1;
  const int year = watch.getYear();
  lv_label_set_text(dWeekday, WD_LONG[watch.getDayofWeek() % 7]);
  lv_label_set_text_fmt(dDate, "%d %s %d", day, MONTHS[month - 1], year);
  lv_label_set_text_fmt(dWeek, "Week %d", isoWeek(year, month, day));
}

// Chronos does not sync a calendar. Reminders from the calendar app arrive as
// notifications though - they are collected here.
static void refreshDateEvents() {
  lv_obj_clean(dList);
  mkLabel(dList, &lv_font_montserrat_14, COL_DIM, "Event reminders");
  int found = 0;
  for (int i = 0; i < watch.getNotificationCount(); i++) {
    Notification& n = watch.getNotificationAt(i);
    // "kalender" catches the German app name on German phones
    if (!containsIgnoreCase(n.app, "kalender") && !containsIgnoreCase(n.app, "calendar")) continue;
    lv_obj_t* card = mkCard(dList);
    mkWrapLabel(card, &lv_font_montserrat_16, lv_color_white(), toDisplayText(n.title, 60));
    mkWrapLabel(card, &lv_font_montserrat_14, lv_color_hex(0xCCCCCC), toDisplayText(n.message, 120));
    found++;
  }
  if (!found) mkWrapLabel(dList, &lv_font_montserrat_14, COL_DIM, "No upcoming events");
}

void uiUpdateClock() {
  if (timeValid()) {
    lv_label_set_text_fmt(wfTime, "%02d:%02d", watch.getHour(true), watch.getMinute());
    lv_label_set_text_fmt(wfDate, "%s, %d %s", WD_SHORT[watch.getDayofWeek() % 7], watch.getDay(),
                          MONTHS[watch.getMonth() % 12]);
  } else {
    lv_label_set_text(wfTime, "--:--");
    lv_label_set_text(wfDate, "Connect your phone");
  }
  const int pct = batteryPercent();
  lv_label_set_text_fmt(wfStatus, "%s   %s %d%%", watch.isConnected() ? LV_SYMBOL_BLUETOOTH : "", batterySymbol(pct),
                        pct);
  updateWatchInfo();
  updateDateTile();
}

// ---------- Notifications ----------
static void clearNotifsCb(lv_event_t*) {
  watch.clearNotifications();
  uiRefreshNotifications();
}

static lv_color_t appColor(const String& app) {
  if (containsIgnoreCase(app, "whatsapp")) return lv_color_hex(0x25D366);
  if (containsIgnoreCase(app, "kalender") || containsIgnoreCase(app, "calendar")) return lv_color_hex(0xFFB74D);
  return COL_ACCENT;
}

static void buildNotif(lv_obj_t* t) {
  nfList = mkList(t, 240);
  lv_obj_align(nfList, LV_ALIGN_BOTTOM_MID, 0, -4);
}

void uiRefreshNotifications() {
  lv_obj_clean(nfList);
  const int count = watch.getNotificationCount();
  if (count == 0) {
    mkWrapLabel(nfList, &lv_font_montserrat_16, COL_DIM, "\n\nNo notifications");
  }
  for (int i = 0; i < count; i++) {
    Notification& n = watch.getNotificationAt(i);
    lv_obj_t* card = mkCard(nfList);
    mkWrapLabel(card, &lv_font_montserrat_14, appColor(n.app), toDisplayText(n.app + "  " + n.time, 40));
    if (n.title.length()) mkWrapLabel(card, &lv_font_montserrat_16, lv_color_white(), toDisplayText(n.title, 60));
    mkWrapLabel(card, &lv_font_montserrat_14, lv_color_hex(0xCCCCCC), toDisplayText(n.message, 240));
  }
  if (count > 0) mkButton(nfList, LV_SYMBOL_TRASH " Clear", clearNotifsCb, nullptr, 130, 40);
  refreshDateEvents();
}

static void closePopup() {
  if (popupTimer) {
    lv_timer_delete(popupTimer);
    popupTimer = nullptr;
  }
  if (popup) {
    lv_obj_delete(popup);
    popup = nullptr;
  }
}

static void popupTimerCb(lv_timer_t*) {
  popupTimer = nullptr;  // the timer deletes itself (repeat_count = 1)
  if (popup) {
    lv_obj_delete(popup);
    popup = nullptr;
  }
}

static void popupClickCb(lv_event_t*) {
  if (popupTimer) {
    lv_timer_delete(popupTimer);
    popupTimer = nullptr;
  }
  if (popup) {
    lv_obj_delete_async(popup);
    popup = nullptr;
  }
  goTile(T_NOTIF);
}

static void showPopup(lv_obj_t* content, uint32_t ms) {
  popup = content;
  lv_obj_add_event_cb(popup, popupClickCb, LV_EVENT_CLICKED, nullptr);
  popupTimer = lv_timer_create(popupTimerCb, ms, nullptr);
  lv_timer_set_repeat_count(popupTimer, 1);
}

static lv_obj_t* mkPopupBox(int h) {
  lv_obj_t* box = lv_obj_create(lv_layer_top());
  lv_obj_set_size(box, 224, h);
  lv_obj_align(box, LV_ALIGN_TOP_MID, 0, 24);
  lv_obj_set_style_bg_color(box, lv_color_hex(0x263238), 0);
  lv_obj_set_style_radius(box, 20, 0);
  lv_obj_set_style_border_width(box, 0, 0);
  lv_obj_set_style_pad_all(box, 12, 0);
  lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
  lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(box, LV_OBJ_FLAG_CLICKABLE);
  return box;
}

void uiShowNotificationPopup() {
  if (watch.getNotificationCount() == 0) return;
  closePopup();
  Notification& n = watch.getNotificationAt(0);
  lv_obj_t* box = mkPopupBox(160);
  mkWrapLabel(box, &lv_font_montserrat_14, appColor(n.app), toDisplayText(n.app, 30));
  if (n.title.length()) mkWrapLabel(box, &lv_font_montserrat_16, lv_color_white(), toDisplayText(n.title, 40));
  mkWrapLabel(box, &lv_font_montserrat_14, lv_color_hex(0xCCCCCC), toDisplayText(n.message, 90));
  showPopup(box, 6000);
}

void uiToast(const char* text) {
  closePopup();
  lv_obj_t* box = mkPopupBox(70);
  lv_obj_align(box, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_flex_align(box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  mkLabel(box, &lv_font_montserrat_16, lv_color_white(), text);
  showPopup(box, 2000);
}

// ---------- Weather ----------
static void buildWeather(lv_obj_t* t) {
  wCity = mkLabel(t, &lv_font_montserrat_16, COL_ACCENT);
  lv_obj_align(wCity, LV_ALIGN_TOP_MID, 0, 36);
  wTemp = mkLabel(t, &lv_font_montserrat_48, lv_color_white(), "--");
  lv_obj_align(wTemp, LV_ALIGN_TOP_MID, 0, 60);
  wCond = mkLabel(t, &lv_font_montserrat_20, lv_color_white());
  lv_obj_align(wCond, LV_ALIGN_TOP_MID, 0, 116);
  wHiLo = mkLabel(t, &lv_font_montserrat_14, COL_DIM);
  lv_obj_align(wHiLo, LV_ALIGN_TOP_MID, 0, 144);
  wDays = mkLabel(t, &lv_font_montserrat_16, lv_color_white());
  lv_obj_set_style_text_line_space(wDays, 6, 0);
  lv_obj_align(wDays, LV_ALIGN_TOP_MID, 0, 176);
}

void uiRefreshWeather() {
  const int count = watch.getWeatherCount();
  if (count == 0) {
    lv_label_set_text(wCity, "");
    lv_label_set_text(wTemp, "--");
    lv_label_set_text(wCond, "No weather data");
    lv_label_set_text(wHiLo, "Enable it in the Chronos app");
    lv_label_set_text(wDays, "");
    updateWatchInfo();
    return;
  }
  Weather& w = watch.getWeatherAt(0);
  lv_label_set_text(wCity, toDisplayText(watch.getWeatherCity(), 24).c_str());
  lv_label_set_text_fmt(wTemp, "%d\xC2\xB0", w.temp);
  lv_label_set_text(wCond, WEATHER_TXT[(w.icon >= 0 && w.icon < 8) ? w.icon : 0]);
  lv_label_set_text_fmt(wHiLo, "High %d\xC2\xB0   Low %d\xC2\xB0", w.high, w.low);

  String days;
  for (int i = 1; i < count && i <= 3; i++) {
    Weather& d = watch.getWeatherAt(i);
    char line[48];
    snprintf(line, sizeof(line), "%s   %d\xC2\xB0 / %d\xC2\xB0   %s\n", WD_SHORT[((d.day % 7) + 7) % 7], d.low, d.high,
             (d.icon >= 0 && d.icon < 8) ? WEATHER_TXT[d.icon] : "");
    days += line;
  }
  lv_label_set_text(wDays, days.c_str());
  updateWatchInfo();
}

// ---------- Music ----------
static void musicCb(lv_event_t* e) {
  if (!watch.isConnected()) {
    uiToast("Not connected");
    return;
  }
  watch.musicControl((Control)(uintptr_t)lv_event_get_user_data(e));
}

static void buildMusic(lv_obj_t* t) {
  mApp = mkLabel(t, &lv_font_montserrat_14, COL_DIM);
  lv_obj_align(mApp, LV_ALIGN_TOP_MID, 0, 34);

  mTitle = mkLabel(t, &lv_font_montserrat_20, lv_color_white());
  lv_obj_set_width(mTitle, 200);
  lv_obj_set_style_text_align(mTitle, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(mTitle, LV_LABEL_LONG_SCROLL_CIRCULAR);
  lv_obj_align(mTitle, LV_ALIGN_TOP_MID, 0, 64);

  mArtist = mkLabel(t, &lv_font_montserrat_16, COL_ACCENT);
  lv_obj_set_width(mArtist, 200);
  lv_obj_set_style_text_align(mArtist, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(mArtist, LV_LABEL_LONG_DOT);
  lv_obj_align(mArtist, LV_ALIGN_TOP_MID, 0, 94);

  lv_obj_t* prev = mkButton(t, LV_SYMBOL_PREV, musicCb, (void*)(uintptr_t)MUSIC_PREVIOUS, 56, 56);
  lv_obj_align(prev, LV_ALIGN_CENTER, -72, 30);
  lv_obj_t* play = mkButton(t, LV_SYMBOL_PLAY " " LV_SYMBOL_PAUSE, musicCb, (void*)(uintptr_t)MUSIC_TOGGLE, 76, 66);
  lv_obj_align(play, LV_ALIGN_CENTER, 0, 30);
  lv_obj_t* next = mkButton(t, LV_SYMBOL_NEXT, musicCb, (void*)(uintptr_t)MUSIC_NEXT, 56, 56);
  lv_obj_align(next, LV_ALIGN_CENTER, 72, 30);

  lv_obj_t* vDown = mkButton(t, LV_SYMBOL_VOLUME_MID " -", musicCb, (void*)(uintptr_t)VOLUME_DOWN, 84, 44);
  lv_obj_align(vDown, LV_ALIGN_BOTTOM_MID, -46, -22);
  lv_obj_t* vUp = mkButton(t, LV_SYMBOL_VOLUME_MAX " +", musicCb, (void*)(uintptr_t)VOLUME_UP, 84, 44);
  lv_obj_align(vUp, LV_ALIGN_BOTTOM_MID, 46, -22);

  mState = mkLabel(t, &lv_font_montserrat_14, COL_DIM);
  lv_obj_align(mState, LV_ALIGN_TOP_MID, 0, 120);
}

void uiRefreshMusic() {
  MusicInfo& m = watch.getMusicInfo();
  lv_label_set_text(mApp, m.appName.length() ? toDisplayText(m.appName, 24).c_str() : "Music");
  lv_label_set_text(mTitle, m.title.length() ? toDisplayText(m.title, 80).c_str() : "Nothing playing");
  lv_label_set_text(mArtist, toDisplayText(m.artist, 40).c_str());
  lv_label_set_text(mState, watch.isConnected() ? "" : "Not connected");
}

// ---------- Steps ----------
static void buildSteps(lv_obj_t* t) {
  sArc = lv_arc_create(t);
  lv_obj_set_size(sArc, 118, 118);
  lv_obj_align(sArc, LV_ALIGN_TOP_MID, 0, 32);
  lv_arc_set_rotation(sArc, 135);
  lv_arc_set_bg_angles(sArc, 0, 270);
  lv_arc_set_range(sArc, 0, STEP_GOAL);
  lv_obj_remove_style(sArc, nullptr, LV_PART_KNOB);
  lv_obj_remove_flag(sArc, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_width(sArc, 10, LV_PART_MAIN);
  lv_obj_set_style_arc_width(sArc, 10, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(sArc, COL_GREEN, LV_PART_INDICATOR);

  sCount = mkLabel(sArc, &lv_font_montserrat_28, lv_color_white(), "0");
  lv_obj_align(sCount, LV_ALIGN_CENTER, 0, -6);
  lv_obj_t* goal = mkLabel(sArc, &lv_font_montserrat_14, COL_DIM);
  lv_label_set_text_fmt(goal, "Goal %lu", (unsigned long)STEP_GOAL);
  lv_obj_align(goal, LV_ALIGN_CENTER, 0, 22);

  sChart = lv_chart_create(t);
  lv_obj_set_size(sChart, 196, 62);
  lv_obj_align(sChart, LV_ALIGN_TOP_MID, 0, 160);
  lv_chart_set_type(sChart, LV_CHART_TYPE_BAR);
  lv_chart_set_point_count(sChart, 7);
  lv_chart_set_div_line_count(sChart, 0, 0);
  lv_obj_set_style_bg_opa(sChart, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(sChart, 0, 0);
  lv_obj_set_style_pad_all(sChart, 0, 0);
  sSer = lv_chart_add_series(sChart, COL_GREEN, LV_CHART_AXIS_PRIMARY_Y);

  lv_obj_t* row = lv_obj_create(t);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, 196, 18);
  lv_obj_align(row, LV_ALIGN_TOP_MID, 0, 224);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_AROUND, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  for (int i = 0; i < 7; i++) sDayLbl[i] = mkLabel(row, &lv_font_montserrat_14, COL_DIM, "-");

  sAvg = mkLabel(t, &lv_font_montserrat_14, COL_DIM);
  lv_obj_align(sAvg, LV_ALIGN_TOP_MID, 0, 246);
}

void uiRefreshSteps() {
  const uint32_t today = stepsToday();
  lv_arc_set_value(sArc, today > STEP_GOAL ? STEP_GOAL : today);
  lv_label_set_text_fmt(sCount, "%lu", (unsigned long)today);

  uint32_t maxV = STEP_GOAL / 2, sum7 = 0;
  for (int i = 0; i < 7; i++) {
    const uint32_t v = stepsDaysAgo(6 - i);
    sum7 += v;
    if (v > maxV) maxV = v;
    lv_chart_set_value_by_id(sChart, sSer, i, (int32_t)v);
  }
  lv_chart_set_range(sChart, LV_CHART_AXIS_PRIMARY_Y, 0, (int32_t)maxV);
  lv_chart_refresh(sChart);

  uint32_t sum30 = 0;
  int days30 = 0;
  for (int i = 0; i < STEP_HISTORY_DAYS; i++) {
    const uint32_t v = stepsDaysAgo(i);
    if (v > 0 || i == 0) {
      sum30 += v;
      days30++;
    }
  }
  lv_label_set_text_fmt(sAvg, "Avg 7 d: %lu   30 d: %lu", (unsigned long)(sum7 / 7),
                        (unsigned long)(days30 ? sum30 / days30 : 0));

  if (timeValid()) {
    const int wd = watch.getDayofWeek();
    for (int i = 0; i < 7; i++) lv_label_set_text(sDayLbl[i], WD_SHORT[((wd - (6 - i)) % 7 + 7) % 7]);
  }
  updateWatchInfo();
}

// ---------- Extras / games ----------
static void extrasCb(lv_event_t* e) {
  switch ((int)(uintptr_t)lv_event_get_user_data(e)) {
    case 0: gameTiltStart(); break;
    case 1: gameTicTacToeStart(); break;
    case 2:
      if (watch.isConnected()) {
        watch.findPhone(true);
        uiToast("Phone is ringing...");
      } else {
        uiToast("Not connected");
      }
      break;
    case 3: flashlightStart(); break;
  }
}

static void buildExtras(lv_obj_t* t) {
  lv_obj_t* col = lv_obj_create(t);
  lv_obj_remove_style_all(col);
  lv_obj_set_size(col, 200, 230);
  lv_obj_align(col, LV_ALIGN_BOTTOM_MID, 0, -14);
  lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(col, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  mkButton(col, LV_SYMBOL_REFRESH " Tilt ball", extrasCb, (void*)0, 190, 44);
  mkButton(col, LV_SYMBOL_CLOSE " Tic-tac-toe", extrasCb, (void*)1, 190, 44);
  mkButton(col, LV_SYMBOL_CALL " Find phone", extrasCb, (void*)2, 190, 44);
  mkButton(col, LV_SYMBOL_EYE_OPEN " Flashlight", extrasCb, (void*)3, 190, 44);
}

// ---------- Setup ----------
void uiCreate() {
  lv_obj_t* scr = lv_screen_active();
  lv_obj_set_style_bg_color(scr, lv_color_black(), 0);

  tv = lv_tileview_create(scr);
  lv_obj_set_style_bg_color(tv, lv_color_black(), 0);
  lv_obj_set_scrollbar_mode(tv, LV_SCROLLBAR_MODE_OFF);

  buildWatch(mkTile(T_WATCH, nullptr));
  buildNotif(mkTile(T_NOTIF, "NOTIFICATIONS"));
  buildWeather(mkTile(T_WEATHER, "WEATHER"));
  buildMusic(mkTile(T_MUSIC, "MUSIC"));
  buildSteps(mkTile(T_STEPS, "STEPS"));
  buildDate(mkTile(T_DATE, "DATE"));
  buildExtras(mkTile(T_EXTRAS, "EXTRAS"));
}

void uiRefreshAll() {
  uiUpdateClock();
  uiRefreshNotifications();
  uiRefreshWeather();
  uiRefreshMusic();
  uiRefreshSteps();
}

void uiGoHome() { goTile(T_WATCH); }

void uiCloseOverlays() {
  closePopup();
  gamesClose();
}

bool uiKeepAwake() { return gamesKeepAwake(); }
