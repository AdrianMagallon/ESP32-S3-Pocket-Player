// =====================================================================
//  display.h - screen driver, colors and drawing helpers
// =====================================================================
#pragma once
#include "config.h"
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7796 _panel;
  lgfx::Bus_SPI      _bus;
  lgfx::Light_PWM    _light;
public:
  LGFX() {
    {
      auto cfg = _bus.config();
      cfg.spi_host    = SPI2_HOST;
      cfg.spi_mode    = 0;
      cfg.freq_write  = 40000000;
      cfg.freq_read   = 16000000;
      cfg.spi_3wire   = false;
      cfg.use_lock    = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk    = PIN_LCD_SCK;
      cfg.pin_mosi    = PIN_LCD_MOSI;
      cfg.pin_miso    = PIN_LCD_MISO;
      cfg.pin_dc      = PIN_LCD_DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {
      auto cfg = _panel.config();
      cfg.pin_cs       = PIN_LCD_CS;
      cfg.pin_rst      = -1;          // shared with the chip reset line
      cfg.pin_busy     = -1;
      cfg.panel_width  = 320;
      cfg.panel_height = 480;
      cfg.readable     = false;
      cfg.invert       = LCD_INVERT;
      cfg.rgb_order    = false;
      cfg.bus_shared   = false;
      _panel.config(cfg);
    }
    {
      auto cfg = _light.config();
      cfg.pin_bl      = PIN_LCD_BL;
      cfg.invert      = false;
      cfg.freq        = 5000;
      cfg.pwm_channel = 7;
      _light.config(cfg);
      _panel.setLight(&_light);
    }
    setPanel(&_panel);
  }
};

extern LGFX lcd;

// ---------------- Colors (RGB565) ----------------
constexpr uint16_t RGB(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
static const uint16_t C_BG     = RGB(0, 0, 0);
static const uint16_t C_BAR    = RGB(30, 34, 42);
static const uint16_t C_BTN    = RGB(60, 66, 80);
static const uint16_t C_TXT    = RGB(255, 255, 255);
static const uint16_t C_DIM    = RGB(150, 155, 165);
static const uint16_t C_BLUE   = RGB(40, 120, 255);
static const uint16_t C_GREEN  = RGB(40, 200, 90);
static const uint16_t C_ORANGE = RGB(255, 150, 30);
static const uint16_t C_PURPLE = RGB(160, 90, 255);
static const uint16_t C_RED    = RGB(230, 60, 60);

#define F_SMALL (&lgfx::fonts::Font2)
#define F_BIG   (&lgfx::fonts::Font4)
#define D_TL lgfx::textdatum_t::top_left
#define D_ML lgfx::textdatum_t::middle_left
#define D_MC lgfx::textdatum_t::middle_center
#define D_MR lgfx::textdatum_t::middle_right

struct Btn { int x, y, w, h; };
static const Btn B_BACK = {0, 0, 60, 36};          // back arrow, top-left of every screen but Home

void drawBtn(const Btn &b, const char *label, uint16_t col, const lgfx::IFont *font = F_BIG);
void drawBattery();
void drawTop(const char *title);
void drawScore(const String &s);                   // right part of the top bar
void centerMsg(const char *a, const char *b);
