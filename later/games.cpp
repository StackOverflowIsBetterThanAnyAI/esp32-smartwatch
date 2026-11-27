#include "games.h"
#include <lvgl.h>
#include "board.h"
#include "config.h"
#include "lcd.h"
#include "motion.h"
#include "pins.h"

static lv_obj_t* overlay = nullptr;
static lv_timer_t* gameTimer = nullptr;
static bool flashlight = false;

static void closeOverlay(bool async) {
  if (gameTimer) {
    lv_timer_delete(gameTimer);
    gameTimer = nullptr;
  }
  if (overlay) {
    if (async) lv_obj_delete_async(overlay);
    else lv_obj_delete(overlay);
    overlay = nullptr;
  }
  if (flashlight) {
    flashlight = false;
    lcdSetBrightness(BRIGHTNESS_PCT);
  }
}

static void closeCb(lv_event_t*) { closeOverlay(true); }

// Full-screen layer above all pages, so swiping doesn't interfere with the games
static lv_obj_t* newOverlay(lv_color_t bg) {
  closeOverlay(true);
  overlay = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(overlay);
  lv_obj_set_size(overlay, LCD_WIDTH, LCD_HEIGHT);
  lv_obj_set_style_bg_color(overlay, bg, 0);
  lv_obj_set_style_bg_opa(overlay, LV_OPA_COVER, 0);
  lv_obj_add_flag(overlay, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(overlay, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* btn = lv_button_create(overlay);
  lv_obj_set_size(btn, 56, 34);
  lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, 8);
  lv_obj_t* l = lv_label_create(btn);
  lv_label_set_text(l, LV_SYMBOL_CLOSE);
  lv_obj_center(l);
  lv_obj_add_event_cb(btn, closeCb, LV_EVENT_CLICKED, nullptr);
  return overlay;
}

static lv_obj_t* mkText(lv_obj_t* parent, const lv_font_t* font, const char* text) {
  lv_obj_t* l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_white(), 0);
  lv_label_set_text(l, text);
  return l;
}

// =================== Tilt ball ===================
static constexpr int BALL = 22, TARGET = 16;
static constexpr int MIN_X = 18, MAX_X = LCD_WIDTH - 18 - BALL;
static constexpr int MIN_Y = 50, MAX_Y = LCD_HEIGHT - 24 - BALL;
static constexpr uint32_t TILT_DURATION_MS = 30000;
static lv_obj_t *ball, *target, *tiltInfo;
static float bx, by, vx, vy;
static int tx, ty, score;
static uint32_t endAt;

static void tiltRestartCb(lv_event_t*) { gameTiltStart(); }

static void placeTarget() {
  tx = random(MIN_X + 10, MAX_X - 10);
  ty = random(MIN_Y + 10, MAX_Y - 10);
  lv_obj_set_pos(target, tx, ty);
}

static void tiltTick(lv_timer_t* t) {
  lv_display_trigger_activity(nullptr);  // keep the display on while playing
  const int32_t left = (int32_t)(endAt - millis());
  if (left <= 0) {
    lv_timer_delete(t);
    gameTimer = nullptr;
    beep(880, 250);
    lv_label_set_text_fmt(tiltInfo, "Done! %d points", score);
    lv_obj_t* again = lv_button_create(overlay);
    lv_obj_set_size(again, 140, 44);
    lv_obj_center(again);
    lv_obj_t* l = lv_label_create(again);
    lv_label_set_text(l, LV_SYMBOL_REFRESH " Again");
    lv_obj_center(l);
    lv_obj_add_event_cb(again, tiltRestartCb, LV_EVENT_CLICKED, nullptr);
    return;
  }

  float ax, ay, az;
  motionGetAccel(ax, ay, az);
  vx = (vx + ax * IMU_X_SIGN * 1.6f) * 0.90f;
  vy = (vy + ay * IMU_Y_SIGN * 1.6f) * 0.90f;
  bx += vx;
  by += vy;
  if (bx < MIN_X) { bx = MIN_X; vx = -vx * 0.4f; }
  if (bx > MAX_X) { bx = MAX_X; vx = -vx * 0.4f; }
  if (by < MIN_Y) { by = MIN_Y; vy = -vy * 0.4f; }
  if (by > MAX_Y) { by = MAX_Y; vy = -vy * 0.4f; }
  lv_obj_set_pos(ball, (int)bx, (int)by);

  const float dx = (bx + BALL / 2) - (tx + TARGET / 2);
  const float dy = (by + BALL / 2) - (ty + TARGET / 2);
  const float r = (BALL + TARGET) / 2.0f;
  if (dx * dx + dy * dy < r * r) {
    score++;
    beep(1600, 30);
    placeTarget();
  }
  lv_label_set_text_fmt(tiltInfo, "%d points    %ld s", score, (long)((left + 999) / 1000));
}

static lv_obj_t* mkDot(lv_obj_t* parent, int size, lv_color_t color) {
  lv_obj_t* o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_size(o, size, size);
  lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(o, color, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

void gameTiltStart() {
  lv_obj_t* o = newOverlay(lv_color_hex(0x101820));
  tiltInfo = mkText(o, &lv_font_montserrat_16, "");
  lv_obj_align(tiltInfo, LV_ALIGN_BOTTOM_MID, 0, -10);
  target = mkDot(o, TARGET, lv_color_hex(0xFFB74D));
  ball = mkDot(o, BALL, lv_color_hex(0x4FC3F7));
  bx = (MIN_X + MAX_X) / 2.0f;
  by = (MIN_Y + MAX_Y) / 2.0f;
  vx = vy = 0;
  score = 0;
  placeTarget();
  endAt = millis() + TILT_DURATION_MS;
  gameTimer = lv_timer_create(tiltTick, 30, nullptr);
}

// =================== Tic-tac-toe ===================
static char cells[9];
static lv_obj_t* cellBtn[9];
static lv_obj_t* tttStatus;
static bool tttOver;

static char winner() {
  static const uint8_t L[8][3] = {{0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {0, 3, 6},
                                  {1, 4, 7}, {2, 5, 8}, {0, 4, 8}, {2, 4, 6}};
  for (auto& l : L)
    if (cells[l[0]] != ' ' && cells[l[0]] == cells[l[1]] && cells[l[1]] == cells[l[2]]) return cells[l[0]];
  for (char c : cells)
    if (c == ' ') return 0;
  return 'D';  // draw
}

static int findLineMove(char who) {
  for (int i = 0; i < 9; i++) {
    if (cells[i] != ' ') continue;
    cells[i] = who;
    const bool wins = winner() == who;
    cells[i] = ' ';
    if (wins) return i;
  }
  return -1;
}

static int aiMove() {
  int m = findLineMove('O');         // win if possible
  if (m < 0) m = findLineMove('X');  // block the player
  if (m < 0 && cells[4] == ' ') m = 4;
  if (m < 0) {
    static const int corners[4] = {0, 2, 6, 8};
    const int start = random(4);
    for (int k = 0; k < 4 && m < 0; k++)
      if (cells[corners[(start + k) % 4]] == ' ') m = corners[(start + k) % 4];
  }
  for (int i = 0; i < 9 && m < 0; i++)
    if (cells[i] == ' ') m = i;
  return m;
}

static void tttDraw() {
  for (int i = 0; i < 9; i++) {
    lv_obj_t* l = lv_obj_get_child(cellBtn[i], 0);
    lv_label_set_text(l, cells[i] == 'X' ? "X" : cells[i] == 'O' ? "O" : "");
    lv_obj_set_style_text_color(l, cells[i] == 'X' ? lv_color_hex(0x4FC3F7) : lv_color_hex(0xFFB74D), 0);
  }
}

static void tttCheckEnd() {
  const char w = winner();
  if (!w) return;
  tttOver = true;
  lv_label_set_text(tttStatus, w == 'X' ? "You win! Tap = new" : w == 'O' ? "You lose. Tap = new" : "Draw. Tap = new");
  beep(w == 'X' ? 1800 : 600, 200);
}

static void tttReset() {
  memset(cells, ' ', sizeof(cells));
  tttOver = false;
  lv_label_set_text(tttStatus, "You are X");
  tttDraw();
}

static void tttCellCb(lv_event_t* e) {
  lv_display_trigger_activity(nullptr);
  if (tttOver) {
    tttReset();
    return;
  }
  const int i = (int)(uintptr_t)lv_event_get_user_data(e);
  if (cells[i] != ' ') return;
  cells[i] = 'X';
  tttCheckEnd();
  if (!tttOver) {
    const int m = aiMove();
    if (m >= 0) cells[m] = 'O';
    tttCheckEnd();
  }
  tttDraw();
}

static void tttResetCb(lv_event_t*) {
  if (tttOver) tttReset();
}

void gameTicTacToeStart() {
  lv_obj_t* o = newOverlay(lv_color_hex(0x101820));
  static constexpr int SIZE = 60, GAP = 4;
  const int x0 = (LCD_WIDTH - (3 * SIZE + 2 * GAP)) / 2;
  const int y0 = 50;
  for (int i = 0; i < 9; i++) {
    lv_obj_t* b = lv_button_create(o);
    lv_obj_set_size(b, SIZE, SIZE);
    lv_obj_set_pos(b, x0 + (i % 3) * (SIZE + GAP), y0 + (i / 3) * (SIZE + GAP));
    lv_obj_set_style_bg_color(b, lv_color_hex(0x263238), 0);
    lv_obj_t* l = lv_label_create(b);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_28, 0);
    lv_obj_center(l);
    lv_obj_add_event_cb(b, tttCellCb, LV_EVENT_CLICKED, (void*)(uintptr_t)i);
    cellBtn[i] = b;
  }
  tttStatus = mkText(o, &lv_font_montserrat_14, "");
  lv_obj_align(tttStatus, LV_ALIGN_BOTTOM_MID, 0, -18);
  lv_obj_add_flag(tttStatus, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(tttStatus, tttResetCb, LV_EVENT_CLICKED, nullptr);
  tttReset();
}

// =================== Flashlight ===================
void flashlightStart() {
  lv_obj_t* o = newOverlay(lv_color_white());
  lv_obj_add_event_cb(o, closeCb, LV_EVENT_CLICKED, nullptr);  // tap = off
  flashlight = true;
  lcdSetBrightness(100);
}

void gamesClose() { closeOverlay(false); }

bool gamesKeepAwake() { return flashlight || gameTimer != nullptr; }
