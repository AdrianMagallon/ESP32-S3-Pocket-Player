// =====================================================================
//  config.h - pins, things to tweak, colors, fonts
// =====================================================================
#pragma once
#include <Arduino.h>

// ---------------- Pins (from the LCDwiki ES3C40P pin table) ----------------
#define PIN_LCD_CS    10
#define PIN_LCD_DC    46
#define PIN_LCD_SCK   12
#define PIN_LCD_MOSI  11
#define PIN_LCD_MISO  13
#define PIN_LCD_BL    45      // HIGH = backlight on
#define PIN_TP_SDA    16      // I2C bus: touch + audio codec
#define PIN_TP_SCL    15
#define PIN_TP_RST    18
#define PIN_SD_CLK    38
#define PIN_SD_CMD    40
#define PIN_SD_D0     39
#define PIN_SD_D1     41
#define PIN_SD_D2     48
#define PIN_SD_D3     47
#define PIN_AMP_EN     1      // LOW = speaker amp on
#define PIN_I2S_MCK    4
#define PIN_I2S_BCK    5
#define PIN_I2S_DOUT   8      // ESP32 -> codec. LCDwiki says 6, but boards in this family are wired to 8 (6 is the mic)
#define PIN_I2S_LRC    7
#define PIN_I2S_DIN    6      // codec -> ESP32 (microphone)
#define PIN_BAT_ADC    9
#define PIN_BOOT       0

// ---------------- Things you may need to tweak ----------------
#define LCD_INVERT    true    // colors look negative? set false
#define TOUCH_FLIP_X  false   // touches mirrored left/right? set true
#define TOUCH_FLIP_Y  false   // touches mirrored up/down?   set true
#define BAT_DIVIDER   2.0f    // guess (divider not documented) - check with a multimeter
#define AP_SSID       "ESP32-Player"
#define AP_PASS       "12345678"
#define MAX_TRACKS    300
#define SCREEN_OFF_SEC 60     // backlight turns off after this many seconds without a touch

#define ADDR_TOUCH    0x38    // FT6336
#define ADDR_CODEC    0x18    // ES8311

static const int SLEEP_MIN[4] = {0, 1, 5, 15};   // auto-sleep choices, minutes of no touch (0 = off)
