#pragma once
// Pin map for the Waveshare ESP32-S3-Touch-LCD-1.69
// https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.69

// Display ST7789V2 (SPI)
#define PIN_LCD_MOSI 7
#define PIN_LCD_SCLK 6
#define PIN_LCD_CS 5
#define PIN_LCD_DC 4
#define PIN_LCD_RST 8
#define PIN_LCD_BL 15

// I2C bus (shared by touch, IMU and RTC)
#define PIN_I2C_SDA 11
#define PIN_I2C_SCL 10

// Touch CST816T
#define PIN_TP_RST 13
#define PIN_TP_INT 14
#define TOUCH_ADDR 0x15

// Motion sensor QMI8658
#define IMU_ADDR 0x6B
#define PIN_IMU_INT 38

// Real-time clock PCF85063
#define RTC_ADDR 0x51
#define PIN_RTC_INT 39

// Misc
#define PIN_BUZZER 42
#define PIN_BAT_ADC 1  // VBAT = VADC * 3
#define PIN_SYS_OUT 40 // PWR button, LOW = pressed
#define PIN_SYS_EN 41  // HIGH = keep battery power on, LOW = power off
#define PIN_BOOT 0     // BOOT button, LOW = pressed

#define LCD_WIDTH 240
#define LCD_HEIGHT 280
