#include "lcd.h"
#include <SPI.h>
#include <Wire.h>
#include <lvgl.h>
#include <esp_heap_caps.h>
#include <initializer_list>
#include "pins.h"
#include "config.h"

static const SPISettings lcdSpiSettings(LCD_SPI_HZ, MSBFIRST, SPI_MODE0);
static lv_display_t* disp = nullptr;
static bool awake = true;
static uint8_t brightness = BRIGHTNESS_PCT;
static constexpr int BUF_LINES = 40;

// ---------- ST7789V2 ----------
static void spiBegin() {
  SPI.beginTransaction(lcdSpiSettings);
  digitalWrite(PIN_LCD_CS, LOW);
}

static void spiEnd() {
  digitalWrite(PIN_LCD_CS, HIGH);
  SPI.endTransaction();
}

static void sendCmd(uint8_t cmd) {
  digitalWrite(PIN_LCD_DC, LOW);
  SPI.write(cmd);
  digitalWrite(PIN_LCD_DC, HIGH);
}

static void sendData(const uint8_t* data, size_t len) {
  digitalWrite(PIN_LCD_DC, HIGH);
  SPI.writeBytes(data, len);
}

static void command(uint8_t cmd, std::initializer_list<uint8_t> data = {}) {
  spiBegin();
  sendCmd(cmd);
  if (data.size()) sendData(data.begin(), data.size());
  spiEnd();
}

static void rawWindow(int x1, int y1, int x2, int y2) {
  const uint8_t ca[4] = {uint8_t(x1 >> 8), uint8_t(x1), uint8_t(x2 >> 8), uint8_t(x2)};
  const uint8_t ra[4] = {uint8_t(y1 >> 8), uint8_t(y1), uint8_t(y2 >> 8), uint8_t(y2)};
  sendCmd(0x2A);
  sendData(ca, 4);
  sendCmd(0x2B);
  sendData(ra, 4);
  sendCmd(0x2C);
}

static void panelInit() {
  pinMode(PIN_LCD_CS, OUTPUT);
  pinMode(PIN_LCD_DC, OUTPUT);
  pinMode(PIN_LCD_RST, OUTPUT);
  digitalWrite(PIN_LCD_CS, HIGH);

  digitalWrite(PIN_LCD_RST, HIGH);
  delay(10);
  digitalWrite(PIN_LCD_RST, LOW);
  delay(20);
  digitalWrite(PIN_LCD_RST, HIGH);
  delay(120);

  command(0x01);  // software reset
  delay(150);
  command(0x11);  // sleep out
  delay(120);
  command(0x3A, {0x55});  // 16-bit RGB565
  command(0x36, {0x00});  // orientation
  command(0x21);          // color inversion (IPS panel)
  command(0x13);          // normal mode

  // Clear the whole frame memory (240x320) to black
  static uint8_t zeros[LCD_WIDTH * 2] = {0};
  spiBegin();
  rawWindow(0, 0, LCD_WIDTH - 1, 319);
  for (int y = 0; y < 320; y++) sendData(zeros, sizeof(zeros));
  spiEnd();

  command(0x29);  // display on
}

static void flushCb(lv_display_t* d, const lv_area_t* a, uint8_t* px) {
  const uint32_t w = a->x2 - a->x1 + 1;
  const uint32_t h = a->y2 - a->y1 + 1;
  // LVGL renders little-endian, the ST7789 expects big-endian
  uint16_t* p = (uint16_t*)px;
  for (uint32_t i = 0; i < w * h; i++) p[i] = (uint16_t)((p[i] << 8) | (p[i] >> 8));

  spiBegin();
  rawWindow(a->x1 + LCD_X_OFFSET, a->y1 + LCD_Y_OFFSET, a->x2 + LCD_X_OFFSET, a->y2 + LCD_Y_OFFSET);
  sendData(px, w * h * 2);
  spiEnd();
  lv_display_flush_ready(d);
}

// ---------- Touch CST816T ----------
static void touchInit() {
  pinMode(PIN_TP_INT, INPUT);
  pinMode(PIN_TP_RST, OUTPUT);
  digitalWrite(PIN_TP_RST, LOW);
  delay(10);
  digitalWrite(PIN_TP_RST, HIGH);
  delay(60);
  // Disable the touch chip's auto-sleep so a tap can wake the watch
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write(0xFE);
  Wire.write(0x01);
  Wire.endTransmission();
}

static bool touchRead(int16_t& x, int16_t& y) {
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write(0x01);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)TOUCH_ADDR, (uint8_t)6) != 6) return false;
  uint8_t b[6];
  for (int i = 0; i < 6; i++) b[i] = Wire.read();
  if ((b[1] & 0x0F) == 0) return false;

  int16_t tx = ((b[2] & 0x0F) << 8) | b[3];
  int16_t ty = ((b[4] & 0x0F) << 8) | b[5];
  if (TOUCH_SWAP_XY) {
    const int16_t t = tx;
    tx = ty;
    ty = t;
  }
  if (TOUCH_MIRROR_X) tx = LCD_WIDTH - 1 - tx;
  if (TOUCH_MIRROR_Y) ty = LCD_HEIGHT - 1 - ty;
  x = constrain(tx, 0, LCD_WIDTH - 1);
  y = constrain(ty, 0, LCD_HEIGHT - 1);
  return true;
}

static void touchCb(lv_indev_t*, lv_indev_data_t* data) {
  int16_t x, y;
  if (touchRead(x, y)) {
    data->point.x = x;
    data->point.y = y;
    data->state = LV_INDEV_STATE_PRESSED;
  } else {
    data->state = LV_INDEV_STATE_RELEASED;
  }
}

bool touchIsPressed() {
  int16_t x, y;
  return touchRead(x, y);
}

// ---------- LVGL ----------
static uint32_t tickCb() { return millis(); }

void lcdInit() {
  pinMode(PIN_LCD_BL, OUTPUT);
  analogWrite(PIN_LCD_BL, 0);
  SPI.begin(PIN_LCD_SCLK, -1, PIN_LCD_MOSI, PIN_LCD_CS);
  panelInit();
  touchInit();

  lv_init();
  lv_tick_set_cb(tickCb);

  disp = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
  lv_display_set_flush_cb(disp, flushCb);
  const size_t bufBytes = LCD_WIDTH * BUF_LINES * 2;
  void* buf = heap_caps_malloc(bufBytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  lv_display_set_buffers(disp, buf, nullptr, bufBytes, LV_DISPLAY_RENDER_MODE_PARTIAL);

  lv_indev_t* indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchCb);

  lv_theme_t* th = lv_theme_default_init(disp, lv_palette_main(LV_PALETTE_BLUE),
                                         lv_palette_main(LV_PALETTE_TEAL), true, &lv_font_montserrat_16);
  lv_display_set_theme(disp, th);

  awake = true;
  lcdSetBrightness(brightness);
}

void lcdSetBrightness(uint8_t pct) {
  if (pct > 100) pct = 100;
  brightness = pct;
  if (awake) analogWrite(PIN_LCD_BL, (int)pct * 255 / 100);
}

void lcdSetAwake(bool on) {
  if (on == awake) return;
  awake = on;
  if (on) {
    command(0x11);  // sleep out
    delay(10);
    command(0x29);  // display on
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(disp);  // draw the new frame first, then turn the backlight on
    analogWrite(PIN_LCD_BL, (int)brightness * 255 / 100);
  } else {
    analogWrite(PIN_LCD_BL, 0);
    command(0x28);  // display off
    command(0x10);  // sleep in
  }
}

bool lcdIsAwake() { return awake; }
