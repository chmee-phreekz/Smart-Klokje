#pragma once
// Sunton/Guition ESP32-4848S040C: LovyanGFX-Gerätebeschreibung (nur von board_4848s040c.cpp benutzt)
//   ESP32-S3 (16 MB Flash, 8 MB OPI-PSRAM), 4,0" quadratisches IPS-Display 480x480
//   Display: ST7701S, Pixel über 16-Bit-RGB-Parallelbus (RGB565), Init-Befehle über 3-Draht-SPI
//   Touch:   GT911 (I2C 0x5D oder 0x14, ohne INT/RST)
//   Hintergrundbeleuchtung: GPIO 38
//
// Pins laut https://lcdultrapro.com/boards/sunton-esp32-4848s040-4-0 (stimmen mit der
// Sunton-Demo überein), Timing wie in der Sunton-Arduino_GFX-Demo, Init-Sequenz
// Panel_ST7701_guition_esp32_4848S040 aus LovyanGFX.

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>

// --- Pins ---
// RGB-Daten: B0..B4, G0..G5, R0..R4
#define PIN_LCD_B0   4
#define PIN_LCD_B1   5
#define PIN_LCD_B2   6
#define PIN_LCD_B3   7
#define PIN_LCD_B4  15
#define PIN_LCD_G0   8
#define PIN_LCD_G1  20
#define PIN_LCD_G2   3
#define PIN_LCD_G3  46
#define PIN_LCD_G4   9
#define PIN_LCD_G5  10
#define PIN_LCD_R0  11
#define PIN_LCD_R1  12
#define PIN_LCD_R2  13
#define PIN_LCD_R3  14
#define PIN_LCD_R4   0
#define PIN_LCD_DE    18
#define PIN_LCD_VSYNC 17
#define PIN_LCD_HSYNC 16
#define PIN_LCD_PCLK  21
// 3-Draht-SPI nur für die Init-Befehle des ST7701S
#define PIN_LCD_CS    39
#define PIN_LCD_SCK   48
#define PIN_LCD_MOSI  47
#define PIN_LCD_BL    38
#define PIN_TP_SDA    19
#define PIN_TP_SCL    45

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7701_guition_esp32_4848S040 _panel;
  lgfx::Bus_RGB     _bus;
  lgfx::Light_PWM   _light;
  lgfx::Touch_GT911 _touch;

public:
  // true, wenn der GT911 geantwortet hat (init() kehrt dann sofort zurück); I2C-Adresse für die Diagnose
  bool    touchReady() { return _touch.init(); }
  uint8_t touchAddr()  { return _touch.config().i2c_addr; }

  LGFX() {
    {
      auto cfg = _panel.config();
      cfg.memory_width  = 480;
      cfg.memory_height = 480;
      cfg.panel_width   = 480;
      cfg.panel_height  = 480;
      cfg.offset_x      = 0;
      cfg.offset_y      = 0;
      _panel.config(cfg);
    }
    {
      auto cfg = _panel.config_detail();
      cfg.pin_cs    = PIN_LCD_CS;
      cfg.pin_sclk  = PIN_LCD_SCK;
      cfg.pin_mosi  = PIN_LCD_MOSI;
      cfg.use_psram = 1;   // Bildspeicher des Panels (450 KB) liegt im PSRAM
      _panel.config_detail(cfg);
    }
    {
      auto cfg = _bus.config();
      cfg.panel   = &_panel;
      cfg.pin_d0  = PIN_LCD_B0;
      cfg.pin_d1  = PIN_LCD_B1;
      cfg.pin_d2  = PIN_LCD_B2;
      cfg.pin_d3  = PIN_LCD_B3;
      cfg.pin_d4  = PIN_LCD_B4;
      cfg.pin_d5  = PIN_LCD_G0;
      cfg.pin_d6  = PIN_LCD_G1;
      cfg.pin_d7  = PIN_LCD_G2;
      cfg.pin_d8  = PIN_LCD_G3;
      cfg.pin_d9  = PIN_LCD_G4;
      cfg.pin_d10 = PIN_LCD_G5;
      cfg.pin_d11 = PIN_LCD_R0;
      cfg.pin_d12 = PIN_LCD_R1;
      cfg.pin_d13 = PIN_LCD_R2;
      cfg.pin_d14 = PIN_LCD_R3;
      cfg.pin_d15 = PIN_LCD_R4;
      cfg.pin_henable = PIN_LCD_DE;
      cfg.pin_vsync   = PIN_LCD_VSYNC;
      cfg.pin_hsync   = PIN_LCD_HSYNC;
      cfg.pin_pclk    = PIN_LCD_PCLK;
      // 12 MHz Pixeltakt = gut 40 Bilder/s; höher wird bei WLAN-Last und PSRAM-Zugriffen unruhig
      cfg.freq_write  = 12000000;
      cfg.hsync_polarity    = 1;
      cfg.hsync_front_porch = 10;
      cfg.hsync_pulse_width = 8;
      cfg.hsync_back_porch  = 50;
      cfg.vsync_polarity    = 1;
      cfg.vsync_front_porch = 10;
      cfg.vsync_pulse_width = 8;
      cfg.vsync_back_porch  = 20;
      cfg.pclk_idle_high    = 0;
      cfg.de_idle_high      = 1;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {
      auto cfg = _light.config();
      cfg.pin_bl      = PIN_LCD_BL;
      cfg.invert      = false;
      cfg.freq        = 44100;
      cfg.pwm_channel = 1;
      _light.config(cfg);
      _panel.setLight(&_light);
    }
    {
      auto cfg = _touch.config();
      cfg.x_min = 0;   cfg.x_max = 479;
      cfg.y_min = 0;   cfg.y_max = 479;
      cfg.pin_int  = -1;
      cfg.pin_rst  = -1;
      cfg.bus_shared = false;
      cfg.offset_rotation = 0;
      cfg.i2c_port = 1;
      cfg.i2c_addr = 0x5D;   // LovyanGFX probiert bei Bedarf auch 0x14
      cfg.pin_sda  = PIN_TP_SDA;
      cfg.pin_scl  = PIN_TP_SCL;
      cfg.freq     = 400000;
      _touch.config(cfg);
      _panel.setTouch(&_touch);
    }
    setPanel(&_panel);
  }
};
