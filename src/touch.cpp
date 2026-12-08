#include "touch.h"
#include "config.h"
#include "pins.h"
#include "screen.h"
#include <Arduino.h>
#include <Wire.h>
#include <lvgl.h>

// CST816T registers
static constexpr uint8_t REG_GESTURE = 0x01; // then finger count, X high/low, Y high/low
static constexpr uint8_t REG_CHIP_ID = 0xA7;
static constexpr uint8_t REG_DIS_AUTOSLEEP = 0xFE;

static int16_t lastX = 0;
static int16_t lastY = 0;

static void writeReg(uint8_t reg, uint8_t value)
{
    Wire.beginTransmission(TOUCH_ADDR);
    Wire.write(reg);
    Wire.write(value);
    Wire.endTransmission();
}

static bool readRegs(uint8_t reg, uint8_t* buf, uint8_t len)
{
    Wire.beginTransmission(TOUCH_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0)
    {
        return false;
    }
    if (Wire.requestFrom((uint8_t)TOUCH_ADDR, len) != len)
    {
        return false;
    }
    for (uint8_t i = 0; i < len; i++)
    {
        buf[i] = Wire.read();
    }
    return true;
}

static int16_t clampTo(int16_t v, int16_t max)
{
    return v < 0 ? 0 : (v > max ? max : v);
}

static bool readChip(int16_t& x, int16_t& y)
{
    uint8_t b[6];
    if (!readRegs(REG_GESTURE, b, sizeof(b)) || b[1] == 0)
    {
        return false;
    }

    int16_t tx = ((b[2] & 0x0F) << 8) | b[3];
    int16_t ty = ((b[4] & 0x0F) << 8) | b[5];
    if (TOUCH_SWAP_XY)
    {
        int16_t t = tx;
        tx = ty;
        ty = t;
    }
    if (TOUCH_MIRROR_X)
    {
        tx = LCD_WIDTH - 1 - tx;
    }
    if (TOUCH_MIRROR_Y)
    {
        ty = LCD_HEIGHT - 1 - ty;
    }

    x = clampTo(tx, LCD_WIDTH - 1);
    y = clampTo(ty, LCD_HEIGHT - 1);
    return true;
}

static void readCb(lv_indev_t*, lv_indev_data_t* data)
{
    // Debounce: the CST816T drops out for single reads while the finger is still down.
    static constexpr int RELEASE_READS = 3;
    static int emptyReads = RELEASE_READS;
    static bool wakeTouch = false;

    int16_t x, y;
    bool pressed = readChip(x, y);
    if (pressed)
    {
        emptyReads = 0;
        lastX = x;
        lastY = y;
    }
    else if (emptyReads < RELEASE_READS)
    {
        emptyReads++;
        pressed = emptyReads < RELEASE_READS;
    }

    if (pressed && !screenIsOn())
    {
        wakeTouch = true;
        screenWake();
    }
    if (!pressed)
    {
        wakeTouch = false;
    }

    data->point.x = lastX;
    data->point.y = lastY;
    data->state = pressed && !wakeTouch ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

void touchInit()
{
    pinMode(PIN_TP_INT, INPUT);
    pinMode(PIN_TP_RST, OUTPUT);
    digitalWrite(PIN_TP_RST, LOW);
    delay(10);
    digitalWrite(PIN_TP_RST, HIGH);
    delay(50);

    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 400000);

    uint8_t id;
    if (!readRegs(REG_CHIP_ID, &id, 1))
    {
        Serial.println("Touch chip NOT found on I2C");
    }

    // Otherwise the chip stops answering after a few seconds without touch
    writeReg(REG_DIS_AUTOSLEEP, 0x01);

    lv_indev_t* indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, readCb);
}
