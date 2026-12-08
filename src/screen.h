#pragma once

// Display on/off. Timeout counts from the last touch (see SCREEN_TIMEOUT_MS).
void screenLoop();
void screenWake();
void screenOff();
bool screenIsOn();
