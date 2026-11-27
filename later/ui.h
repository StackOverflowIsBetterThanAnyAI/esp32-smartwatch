#pragma once

void uiCreate();
void uiUpdateClock();              // every second (time, battery, connection, date)
void uiRefreshNotifications();
void uiShowNotificationPopup();
void uiRefreshWeather();
void uiRefreshMusic();
void uiRefreshSteps();
void uiRefreshAll();

void uiGoHome();                   // back to the watch face
void uiCloseOverlays();            // close popups and games
bool uiKeepAwake();                // true = don't turn the display off automatically
void uiToast(const char* text);
