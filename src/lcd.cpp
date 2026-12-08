#include "lcd.h"
#include "config.h"
#include "pins.h"
#include <SPI.h>
#include <esp_heap_caps.h>
#include <initializer_list>
#include <lvgl.h>

static const SPISettings lcdSpiSettings(LCD_SPI_HZ, MSBFIRST, SPI_MODE0);
static constexpr int BUF_LINES = 40;

static void spiBegin()
{
    SPI.beginTransaction(lcdSpiSettings);
    digitalWrite(PIN_LCD_CS, LOW);
}

static void spiEnd()
{
    digitalWrite(PIN_LCD_CS, HIGH);
    SPI.endTransaction();
}

static void sendCmd(uint8_t cmd)
{
    digitalWrite(PIN_LCD_DC, LOW);
    SPI.write(cmd);
    digitalWrite(PIN_LCD_DC, HIGH);
}

static void sendData(const uint8_t* data, size_t len)
{
    digitalWrite(PIN_LCD_DC, HIGH);
    SPI.writeBytes(data, len);
}

static void command(uint8_t cmd, std::initializer_list<uint8_t> data = {})
{
    spiBegin();
    sendCmd(cmd);
    if (data.size())
        sendData(data.begin(), data.size());
    spiEnd();
}

static void rawWindow(int x1, int y1, int x2, int y2)
{
    const uint8_t ca[4] = {uint8_t(x1 >> 8), uint8_t(x1), uint8_t(x2 >> 8), uint8_t(x2)};
    const uint8_t ra[4] = {uint8_t(y1 >> 8), uint8_t(y1), uint8_t(y2 >> 8), uint8_t(y2)};
    sendCmd(0x2A);
    sendData(ca, 4);
    sendCmd(0x2B);
    sendData(ra, 4);
    sendCmd(0x2C);
}

static void panelInit()
{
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

    command(0x01); // software reset
    delay(150);
    command(0x11); // sleep out
    delay(120);
    command(0x3A, {0x55});                           // 16-bit RGB565
    command(0x36, {uint8_t(LCD_BGR ? 0x08 : 0x00)}); // orientation / color order
    command(LCD_INVERT ? 0x21 : 0x20);               // color inversion (IPS panel)
    command(0x13);                                   // normal mode

    // Clear the whole frame memory (240x320) to black
    static uint8_t zeros[LCD_WIDTH * 2] = {0};
    spiBegin();
    rawWindow(0, 0, LCD_WIDTH - 1, 319);
    for (int y = 0; y < 320; y++)
        sendData(zeros, sizeof(zeros));
    spiEnd();

    command(0x29); // display on
}

static void flushCb(lv_display_t* d, const lv_area_t* a, uint8_t* px)
{
    const uint32_t w = a->x2 - a->x1 + 1;
    const uint32_t h = a->y2 - a->y1 + 1;
    // LVGL renders little-endian, the ST7789 expects big-endian
    uint16_t* p = (uint16_t*)px;
    for (uint32_t i = 0; i < w * h; i++)
        p[i] = (uint16_t)((p[i] << 8) | (p[i] >> 8));

    spiBegin();
    rawWindow(a->x1 + LCD_X_OFFSET, a->y1 + LCD_Y_OFFSET, a->x2 + LCD_X_OFFSET,
              a->y2 + LCD_Y_OFFSET);
    sendData(px, w * h * 2);
    spiEnd();
    lv_display_flush_ready(d);
}

static uint32_t tickCb()
{
    return millis();
}

void lcdInit()
{
    pinMode(PIN_LCD_BL, OUTPUT);
    analogWrite(PIN_LCD_BL, 0);
    SPI.begin(PIN_LCD_SCLK, -1, PIN_LCD_MOSI, PIN_LCD_CS);
    panelInit();

    lv_init();
    lv_tick_set_cb(tickCb);

    lv_display_t* disp = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
    lv_display_set_flush_cb(disp, flushCb);
    const size_t bufBytes = LCD_WIDTH * BUF_LINES * 2;
    void* buf = heap_caps_malloc(bufBytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    lv_display_set_buffers(disp, buf, nullptr, bufBytes, LV_DISPLAY_RENDER_MODE_PARTIAL);

    lv_theme_t* th =
        lv_theme_default_init(disp, lv_palette_darken(LV_PALETTE_BLUE, 3),
                              lv_palette_main(LV_PALETTE_TEAL), true, &lv_font_montserrat_16);
    lv_display_set_theme(disp, th);

    lcdSetBrightness(BRIGHTNESS_PCT);
}

void lcdSetBrightness(uint8_t pct)
{
    if (pct > 100)
        pct = 100;
    analogWrite(PIN_LCD_BL, (int)pct * 255 / 100);
}
