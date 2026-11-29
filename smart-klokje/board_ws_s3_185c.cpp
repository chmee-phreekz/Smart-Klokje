// Board-Umsetzung Waveshare ESP32-S3-Touch-LCD-1.85C
//   ESP32-S3R8 (16 MB Flash, 8 MB PSRAM), 1,85" rundes IPS-Display 360x360
//   Display: ST77916 über QSPI (4 Datenleitungen), Reset über IO-Expander
//   Touch:   CST816 (I2C 0x15), Reset über IO-Expander
//   IO-Expander TCA9554 (I2C 0x20): EXIO1 = Touch-Reset, EXIO2 = LCD-Reset, EXIO3 = SD-CS
//   I2C (Touch, Expander, RTC, Audio-Codec): SDA 11, SCL 10
//
// Pins und Init-Sequenzen stammen aus Waveshares Arduino-Demo zum Board
// (github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85C, Arduino/examples/01_lvgl_example,
//  esp_lcd_st77916 von Espressif, Apache-2.0).
//
// Der ST77916 erwartet im QSPI-Modus vor jedem Zugriff einen 8-Bit-Opcode und eine
// 24-Bit-Adresse (= Registernummer << 8), beides einadrig:
//   0x02  Register schreiben (Daten einadrig)
//   0x0B  Register lesen
//   0x32  Pixel schreiben (Daten über alle 4 Leitungen)
// Ab v2.15 übernimmt das Schreiben der QSPI-Bus von Arduino_GFX (statt eigenem Treiber).
#include "board.h"
#ifdef BOARD_WS_S3_TOUCH_LCD_185C
#include <Wire.h>
#include <driver/spi_master.h>
#include <Arduino_GFX_Library.h>
#include <esp_heap_caps.h>

namespace board {

const char *const NAME   = "Waveshare ESP32-S3-Touch-LCD-1.85C (ESP32-S3, 1,85\" 360x360)";
const char *const FW_TAG = "ESP32-S3-Touch-LCD-1.85C";

// --- Pins ---
static constexpr int PIN_LCD_CS   = 21;
static constexpr int PIN_LCD_SCK  = 40;
static constexpr int PIN_LCD_D0   = 46;
static constexpr int PIN_LCD_D1   = 45;
static constexpr int PIN_LCD_D2   = 42;
static constexpr int PIN_LCD_D3   = 41;
static constexpr int PIN_LCD_BL   = 5;
static constexpr int PIN_I2C_SDA  = 11;
static constexpr int PIN_I2C_SCL  = 10;
static constexpr int PIN_TP_INT   = 4;

static constexpr uint8_t ADDR_TCA9554 = 0x20;
static constexpr uint8_t ADDR_CST816  = 0x15;
static constexpr uint8_t EXIO_TP_RST  = 1;
static constexpr uint8_t EXIO_LCD_RST = 2;

static constexpr int W = 360, H = 360;
static constexpr uint32_t LCD_HZ      = 40000000;   // Standard von Arduino_GFX (Waveshare: 80 MHz)
static constexpr uint32_t LCD_READ_HZ = 3000000;    // wie Waveshare
static constexpr int      BL_CH       = 1;          // LEDC-Kanal Hintergrundbeleuchtung
static constexpr int      CHUNK_LINES = 10;         // Zeilen pro Block (360*10*2 = 7200 Byte)
static constexpr size_t   CHUNK_BYTES = W * CHUNK_LINES * 2;

// --- Init-Sequenzen: {Befehl, Anzahl Datenbytes, Pause ms, Daten ...} ---
// Waveshare liest Register 0x04 aus und wählt danach eine von zwei Sequenzen
// (es gibt das Board mit zwei Panel-Varianten).
// Standard (esp_lcd_st77916 vendor_specific_init_default)
static const uint8_t INIT_A[] = {
  0xF0, 1, 0, 0x28,
  0xF2, 1, 0, 0x28,
  0x7C, 1, 0, 0xD1,
  0x83, 1, 0, 0xE0,
  0x84, 1, 0, 0x61,
  0xF2, 1, 0, 0x82,
  0xF0, 1, 0, 0x00,
  0xF0, 1, 0, 0x01,
  0xF1, 1, 0, 0x01,
  0xB0, 1, 0, 0x49,
  0xB1, 1, 0, 0x4A,
  0xB2, 1, 0, 0x1F,
  0xB4, 1, 0, 0x46,
  0xB5, 1, 0, 0x34,
  0xB6, 1, 0, 0xD5,
  0xB7, 1, 0, 0x30,
  0xB8, 1, 0, 0x04,
  0xBA, 1, 0, 0x00,
  0xBB, 1, 0, 0x08,
  0xBC, 1, 0, 0x08,
  0xBD, 1, 0, 0x00,
  0xC0, 1, 0, 0x80,
  0xC1, 1, 0, 0x10,
  0xC2, 1, 0, 0x37,
  0xC3, 1, 0, 0x80,
  0xC4, 1, 0, 0x10,
  0xC5, 1, 0, 0x37,
  0xC6, 1, 0, 0xA9,
  0xC7, 1, 0, 0x41,
  0xC8, 1, 0, 0x01,
  0xC9, 1, 0, 0xA9,
  0xCA, 1, 0, 0x41,
  0xCB, 1, 0, 0x01,
  0xD0, 1, 0, 0x91,
  0xD1, 1, 0, 0x68,
  0xD2, 1, 0, 0x68,
  0xF5, 2, 0, 0x00, 0xA5,
  0xF1, 1, 0, 0x10,
  0xF0, 1, 0, 0x00,
  0xF0, 1, 0, 0x02,
  0xE0, 14, 0, 0x70, 0x09, 0x12, 0x0C, 0x0B, 0x27, 0x38, 0x54, 0x4E, 0x19, 0x15, 0x15, 0x2C, 0x2F,
  0xE1, 14, 0, 0x70, 0x08, 0x11, 0x0C, 0x0B, 0x27, 0x38, 0x43, 0x4C, 0x18, 0x14, 0x14, 0x2B, 0x2D,
  0xF0, 1, 0, 0x10,
  0xF3, 1, 0, 0x10,
  0xE0, 1, 0, 0x08,
  0xE1, 1, 0, 0x00,
  0xE2, 1, 0, 0x0B,
  0xE3, 1, 0, 0x00,
  0xE4, 1, 0, 0xE0,
  0xE5, 1, 0, 0x06,
  0xE6, 1, 0, 0x21,
  0xE7, 1, 0, 0x00,
  0xE8, 1, 0, 0x05,
  0xE9, 1, 0, 0x82,
  0xEA, 1, 0, 0xDF,
  0xEB, 1, 0, 0x89,
  0xEC, 1, 0, 0x20,
  0xED, 1, 0, 0x14,
  0xEE, 1, 0, 0xFF,
  0xEF, 1, 0, 0x00,
  0xF8, 1, 0, 0xFF,
  0xF9, 1, 0, 0x00,
  0xFA, 1, 0, 0x00,
  0xFB, 1, 0, 0x30,
  0xFC, 1, 0, 0x00,
  0xFD, 1, 0, 0x00,
  0xFE, 1, 0, 0x00,
  0xFF, 1, 0, 0x00,
  0x60, 1, 0, 0x42,
  0x61, 1, 0, 0xE0,
  0x62, 1, 0, 0x40,
  0x63, 1, 0, 0x40,
  0x64, 1, 0, 0x02,
  0x65, 1, 0, 0x00,
  0x66, 1, 0, 0x40,
  0x67, 1, 0, 0x03,
  0x68, 1, 0, 0x00,
  0x69, 1, 0, 0x00,
  0x6A, 1, 0, 0x00,
  0x6B, 1, 0, 0x00,
  0x70, 1, 0, 0x42,
  0x71, 1, 0, 0xE0,
  0x72, 1, 0, 0x40,
  0x73, 1, 0, 0x40,
  0x74, 1, 0, 0x02,
  0x75, 1, 0, 0x00,
  0x76, 1, 0, 0x40,
  0x77, 1, 0, 0x03,
  0x78, 1, 0, 0x00,
  0x79, 1, 0, 0x00,
  0x7A, 1, 0, 0x00,
  0x7B, 1, 0, 0x00,
  0x80, 1, 0, 0x38,
  0x81, 1, 0, 0x00,
  0x82, 1, 0, 0x04,
  0x83, 1, 0, 0x02,
  0x84, 1, 0, 0xDC,
  0x85, 1, 0, 0x00,
  0x86, 1, 0, 0x00,
  0x87, 1, 0, 0x00,
  0x88, 1, 0, 0x38,
  0x89, 1, 0, 0x00,
  0x8A, 1, 0, 0x06,
  0x8B, 1, 0, 0x02,
  0x8C, 1, 0, 0xDE,
  0x8D, 1, 0, 0x00,
  0x8E, 1, 0, 0x00,
  0x8F, 1, 0, 0x00,
  0x90, 1, 0, 0x38,
  0x91, 1, 0, 0x00,
  0x92, 1, 0, 0x08,
  0x93, 1, 0, 0x02,
  0x94, 1, 0, 0xE0,
  0x95, 1, 0, 0x00,
  0x96, 1, 0, 0x00,
  0x97, 1, 0, 0x00,
  0x98, 1, 0, 0x38,
  0x99, 1, 0, 0x00,
  0x9A, 1, 0, 0x0A,
  0x9B, 1, 0, 0x02,
  0x9C, 1, 0, 0xE2,
  0x9D, 1, 0, 0x00,
  0x9E, 1, 0, 0x00,
  0x9F, 1, 0, 0x00,
  0xA0, 1, 0, 0x38,
  0xA1, 1, 0, 0x00,
  0xA2, 1, 0, 0x03,
  0xA3, 1, 0, 0x02,
  0xA4, 1, 0, 0xDB,
  0xA5, 1, 0, 0x00,
  0xA6, 1, 0, 0x00,
  0xA7, 1, 0, 0x00,
  0xA8, 1, 0, 0x38,
  0xA9, 1, 0, 0x00,
  0xAA, 1, 0, 0x05,
  0xAB, 1, 0, 0x02,
  0xAC, 1, 0, 0xDD,
  0xAD, 1, 0, 0x00,
  0xAE, 1, 0, 0x00,
  0xAF, 1, 0, 0x00,
  0xB0, 1, 0, 0x38,
  0xB1, 1, 0, 0x00,
  0xB2, 1, 0, 0x07,
  0xB3, 1, 0, 0x02,
  0xB4, 1, 0, 0xDF,
  0xB5, 1, 0, 0x00,
  0xB6, 1, 0, 0x00,
  0xB7, 1, 0, 0x00,
  0xB8, 1, 0, 0x38,
  0xB9, 1, 0, 0x00,
  0xBA, 1, 0, 0x09,
  0xBB, 1, 0, 0x02,
  0xBC, 1, 0, 0xE1,
  0xBD, 1, 0, 0x00,
  0xBE, 1, 0, 0x00,
  0xBF, 1, 0, 0x00,
  0xC0, 1, 0, 0x22,
  0xC1, 1, 0, 0xAA,
  0xC2, 1, 0, 0x65,
  0xC3, 1, 0, 0x74,
  0xC4, 1, 0, 0x47,
  0xC5, 1, 0, 0x56,
  0xC6, 1, 0, 0x00,
  0xC7, 1, 0, 0x88,
  0xC8, 1, 0, 0x99,
  0xC9, 1, 0, 0x33,
  0xD0, 1, 0, 0x11,
  0xD1, 1, 0, 0xAA,
  0xD2, 1, 0, 0x65,
  0xD3, 1, 0, 0x74,
  0xD4, 1, 0, 0x47,
  0xD5, 1, 0, 0x56,
  0xD6, 1, 0, 0x00,
  0xD7, 1, 0, 0x88,
  0xD8, 1, 0, 0x99,
  0xD9, 1, 0, 0x33,
  0xF3, 1, 0, 0x01,
  0xF0, 1, 0, 0x00,
  0x21, 0, 0,
  0x11, 0, 120,
  0x29, 0, 0,
};
// neuere Panels, Kennung 00 02 7F 7F (vendor_specific_init_new)
static const uint8_t INIT_B[] = {
  0xF0, 1, 0, 0x28,
  0xF2, 1, 0, 0x28,
  0x73, 1, 0, 0xF0,
  0x7C, 1, 0, 0xD1,
  0x83, 1, 0, 0xE0,
  0x84, 1, 0, 0x61,
  0xF2, 1, 0, 0x82,
  0xF0, 1, 0, 0x00,
  0xF0, 1, 0, 0x01,
  0xF1, 1, 0, 0x01,
  0xB0, 1, 0, 0x56,
  0xB1, 1, 0, 0x4D,
  0xB2, 1, 0, 0x24,
  0xB4, 1, 0, 0x87,
  0xB5, 1, 0, 0x44,
  0xB6, 1, 0, 0x8B,
  0xB7, 1, 0, 0x40,
  0xB8, 1, 0, 0x86,
  0xBA, 1, 0, 0x00,
  0xBB, 1, 0, 0x08,
  0xBC, 1, 0, 0x08,
  0xBD, 1, 0, 0x00,
  0xC0, 1, 0, 0x80,
  0xC1, 1, 0, 0x10,
  0xC2, 1, 0, 0x37,
  0xC3, 1, 0, 0x80,
  0xC4, 1, 0, 0x10,
  0xC5, 1, 0, 0x37,
  0xC6, 1, 0, 0xA9,
  0xC7, 1, 0, 0x41,
  0xC8, 1, 0, 0x01,
  0xC9, 1, 0, 0xA9,
  0xCA, 1, 0, 0x41,
  0xCB, 1, 0, 0x01,
  0xD0, 1, 0, 0x91,
  0xD1, 1, 0, 0x68,
  0xD2, 1, 0, 0x68,
  0xF5, 2, 0, 0x00, 0xA5,
  0xDD, 1, 0, 0x4F,
  0xDE, 1, 0, 0x4F,
  0xF1, 1, 0, 0x10,
  0xF0, 1, 0, 0x00,
  0xF0, 1, 0, 0x02,
  0xE0, 14, 0, 0xF0, 0x0A, 0x10, 0x09, 0x09, 0x36, 0x35, 0x33, 0x4A, 0x29, 0x15, 0x15, 0x2E, 0x34,
  0xE1, 14, 0, 0xF0, 0x0A, 0x0F, 0x08, 0x08, 0x05, 0x34, 0x33, 0x4A, 0x39, 0x15, 0x15, 0x2D, 0x33,
  0xF0, 1, 0, 0x10,
  0xF3, 1, 0, 0x10,
  0xE0, 1, 0, 0x07,
  0xE1, 1, 0, 0x00,
  0xE2, 1, 0, 0x00,
  0xE3, 1, 0, 0x00,
  0xE4, 1, 0, 0xE0,
  0xE5, 1, 0, 0x06,
  0xE6, 1, 0, 0x21,
  0xE7, 1, 0, 0x01,
  0xE8, 1, 0, 0x05,
  0xE9, 1, 0, 0x02,
  0xEA, 1, 0, 0xDA,
  0xEB, 1, 0, 0x00,
  0xEC, 1, 0, 0x00,
  0xED, 1, 0, 0x0F,
  0xEE, 1, 0, 0x00,
  0xEF, 1, 0, 0x00,
  0xF8, 1, 0, 0x00,
  0xF9, 1, 0, 0x00,
  0xFA, 1, 0, 0x00,
  0xFB, 1, 0, 0x00,
  0xFC, 1, 0, 0x00,
  0xFD, 1, 0, 0x00,
  0xFE, 1, 0, 0x00,
  0xFF, 1, 0, 0x00,
  0x60, 1, 0, 0x40,
  0x61, 1, 0, 0x04,
  0x62, 1, 0, 0x00,
  0x63, 1, 0, 0x42,
  0x64, 1, 0, 0xD9,
  0x65, 1, 0, 0x00,
  0x66, 1, 0, 0x00,
  0x67, 1, 0, 0x00,
  0x68, 1, 0, 0x00,
  0x69, 1, 0, 0x00,
  0x6A, 1, 0, 0x00,
  0x6B, 1, 0, 0x00,
  0x70, 1, 0, 0x40,
  0x71, 1, 0, 0x03,
  0x72, 1, 0, 0x00,
  0x73, 1, 0, 0x42,
  0x74, 1, 0, 0xD8,
  0x75, 1, 0, 0x00,
  0x76, 1, 0, 0x00,
  0x77, 1, 0, 0x00,
  0x78, 1, 0, 0x00,
  0x79, 1, 0, 0x00,
  0x7A, 1, 0, 0x00,
  0x7B, 1, 0, 0x00,
  0x80, 1, 0, 0x48,
  0x81, 1, 0, 0x00,
  0x82, 1, 0, 0x06,
  0x83, 1, 0, 0x02,
  0x84, 1, 0, 0xD6,
  0x85, 1, 0, 0x04,
  0x86, 1, 0, 0x00,
  0x87, 1, 0, 0x00,
  0x88, 1, 0, 0x48,
  0x89, 1, 0, 0x00,
  0x8A, 1, 0, 0x08,
  0x8B, 1, 0, 0x02,
  0x8C, 1, 0, 0xD8,
  0x8D, 1, 0, 0x04,
  0x8E, 1, 0, 0x00,
  0x8F, 1, 0, 0x00,
  0x90, 1, 0, 0x48,
  0x91, 1, 0, 0x00,
  0x92, 1, 0, 0x0A,
  0x93, 1, 0, 0x02,
  0x94, 1, 0, 0xDA,
  0x95, 1, 0, 0x04,
  0x96, 1, 0, 0x00,
  0x97, 1, 0, 0x00,
  0x98, 1, 0, 0x48,
  0x99, 1, 0, 0x00,
  0x9A, 1, 0, 0x0C,
  0x9B, 1, 0, 0x02,
  0x9C, 1, 0, 0xDC,
  0x9D, 1, 0, 0x04,
  0x9E, 1, 0, 0x00,
  0x9F, 1, 0, 0x00,
  0xA0, 1, 0, 0x48,
  0xA1, 1, 0, 0x00,
  0xA2, 1, 0, 0x05,
  0xA3, 1, 0, 0x02,
  0xA4, 1, 0, 0xD5,
  0xA5, 1, 0, 0x04,
  0xA6, 1, 0, 0x00,
  0xA7, 1, 0, 0x00,
  0xA8, 1, 0, 0x48,
  0xA9, 1, 0, 0x00,
  0xAA, 1, 0, 0x07,
  0xAB, 1, 0, 0x02,
  0xAC, 1, 0, 0xD7,
  0xAD, 1, 0, 0x04,
  0xAE, 1, 0, 0x00,
  0xAF, 1, 0, 0x00,
  0xB0, 1, 0, 0x48,
  0xB1, 1, 0, 0x00,
  0xB2, 1, 0, 0x09,
  0xB3, 1, 0, 0x02,
  0xB4, 1, 0, 0xD9,
  0xB5, 1, 0, 0x04,
  0xB6, 1, 0, 0x00,
  0xB7, 1, 0, 0x00,
  0xB8, 1, 0, 0x48,
  0xB9, 1, 0, 0x00,
  0xBA, 1, 0, 0x0B,
  0xBB, 1, 0, 0x02,
  0xBC, 1, 0, 0xDB,
  0xBD, 1, 0, 0x04,
  0xBE, 1, 0, 0x00,
  0xBF, 1, 0, 0x00,
  0xC0, 1, 0, 0x10,
  0xC1, 1, 0, 0x47,
  0xC2, 1, 0, 0x56,
  0xC3, 1, 0, 0x65,
  0xC4, 1, 0, 0x74,
  0xC5, 1, 0, 0x88,
  0xC6, 1, 0, 0x99,
  0xC7, 1, 0, 0x01,
  0xC8, 1, 0, 0xBB,
  0xC9, 1, 0, 0xAA,
  0xD0, 1, 0, 0x10,
  0xD1, 1, 0, 0x47,
  0xD2, 1, 0, 0x56,
  0xD3, 1, 0, 0x65,
  0xD4, 1, 0, 0x74,
  0xD5, 1, 0, 0x88,
  0xD6, 1, 0, 0x99,
  0xD7, 1, 0, 0x01,
  0xD8, 1, 0, 0xBB,
  0xD9, 1, 0, 0xAA,
  0xF3, 1, 0, 0x01,
  0xF0, 1, 0, 0x00,
  0x21, 1, 0, 0x00,
  0x11, 1, 120, 0x00,
  0x29, 1, 0, 0x00,
};

// QSPI-Bus aus Arduino_GFX 1.4.x (läuft mit Arduino-ESP32 2.0.x). CS steuert die Library selbst.
// Nicht "shared": der Bus gehört nach begin() dauerhaft dem Display (in 1.4.9 belegt
// endWrite() den Bus im shared-Modus erneut, statt ihn freizugeben).
static Arduino_ESP32QSPI bus(PIN_LCD_CS, PIN_LCD_SCK, PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2, PIN_LCD_D3, false);
static uint8_t    *dmaBuf = nullptr;
static struct {
  char panel[48] = "nicht gelesen";
  bool expander = false;
  bool lcd = false;
  char buffer[40] = "keiner";
} diag;
static LGFX_Sprite spr;
static bool        sprOk = false;
static uint8_t     rot = 0;
static uint8_t     expanderOut = 0xFF;
static bool        touchOk = false;

// ---------------------------------------------------------------- I2C-Helfer
static bool i2cWrite(uint8_t addr, uint8_t reg, const uint8_t *d, size_t n) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (n) Wire.write(d, n);
  return Wire.endTransmission() == 0;
}

static bool i2cRead(uint8_t addr, uint8_t reg, uint8_t *d, size_t n) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)addr, (int)n) != (int)n) return false;
  for (size_t i = 0; i < n; i++) d[i] = Wire.read();
  return true;
}

static void exio(uint8_t pin, bool high) {   // pin 1..8
  uint8_t m = 1u << (pin - 1);
  expanderOut = high ? (expanderOut | m) : (expanderOut & ~m);
  i2cWrite(ADDR_TCA9554, 0x01, &expanderOut, 1);
}

// ---------------------------------------------------------------- QSPI
// Kennung lesen: eigener, kurzlebiger SPI-Bus mit 3 MHz (wie Waveshare), danach wieder freigeben.
static bool readId(uint8_t id[4]) {
  spi_bus_config_t bc = {};
  bc.mosi_io_num     = PIN_LCD_D0;
  bc.miso_io_num     = PIN_LCD_D1;
  bc.sclk_io_num     = PIN_LCD_SCK;
  bc.quadwp_io_num   = PIN_LCD_D2;
  bc.quadhd_io_num   = PIN_LCD_D3;
  bc.max_transfer_sz = 64;
  bc.flags           = SPICOMMON_BUSFLAG_MASTER;
  if (spi_bus_initialize(SPI2_HOST, &bc, SPI_DMA_CH_AUTO) != ESP_OK) return false;
  spi_device_interface_config_t dc = {};
  dc.command_bits   = 8;
  dc.address_bits   = 24;
  dc.clock_speed_hz = LCD_READ_HZ;
  dc.spics_io_num   = PIN_LCD_CS;
  dc.queue_size     = 1;
  dc.flags          = SPI_DEVICE_HALFDUPLEX;
  spi_device_handle_t h = nullptr;
  bool ok = false;
  if (spi_bus_add_device(SPI2_HOST, &dc, &h) == ESP_OK) {
    spi_transaction_t t = {};
    t.flags    = SPI_TRANS_USE_RXDATA;
    t.cmd      = 0x0B;
    t.addr     = 0x04 << 8;
    t.rxlength = 32;
    ok = spi_device_polling_transmit(h, &t) == ESP_OK;
    memcpy(id, t.rx_data, 4);
    spi_bus_remove_device(h);
  }
  spi_bus_free(SPI2_HOST);
  return ok;
}

static void runInit(const uint8_t *seq, size_t len) {
  uint8_t buf[16];
  size_t i = 0;
  bus.beginWrite();
  while (i + 3 <= len) {
    uint8_t cmd = seq[i], n = seq[i + 1], ms = seq[i + 2];
    if (n == 0) {
      bus.writeCommand(cmd);
    } else {
      memcpy(buf, &seq[i + 3], n);
      bus.writeC8Bytes(cmd, buf, n);
    }
    if (ms) delay(ms);
    i += 3 + n;
  }
  bus.endWrite();
}

static bool lcdInit() {
  // Hardware-Reset über den IO-Expander
  exio(EXIO_LCD_RST, false);
  delay(10);
  exio(EXIO_LCD_RST, true);
  delay(120);

  uint8_t id[4] = {0};
  bool idOk = readId(id);
  bool variantB = idOk && id[0] == 0x00 && id[1] == 0x02 && id[2] == 0x7F && id[3] == 0x7F;
  snprintf(diag.panel, sizeof(diag.panel), "%s%02X %02X %02X %02X, Init %s", idOk ? "" : "Lesefehler ", id[0],
           id[1], id[2], id[3], variantB ? "B" : "A");
  Serial.printf("[Display] ST77916 Kennung %s\n", diag.panel);

  if (!bus.begin(LCD_HZ)) {
    Serial.println("[Display] QSPI-Bus konnte nicht gestartet werden");
    return false;
  }
  uint8_t v;
  bus.beginWrite();
  v = 0x00; bus.writeC8Bytes(0x36, &v, 1);   // MADCTL: normale Ausrichtung, RGB (Drehung macht der Bildpuffer)
  v = 0x55; bus.writeC8Bytes(0x3A, &v, 1);   // COLMOD: 16 Bit RGB565
  bus.endWrite();
  if (variantB) runInit(INIT_B, sizeof(INIT_B));
  else          runInit(INIT_A, sizeof(INIT_A));

  dmaBuf = (uint8_t *)heap_caps_malloc(CHUNK_BYTES, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  return dmaBuf != nullptr;
}

static void lcdWindow() {
  bus.writeC8D16D16(0x2A, 0, W - 1);   // CASET
  bus.writeC8D16D16(0x2B, 0, H - 1);   // RASET
  bus.writeCommand(0x2C);              // RAMWR, Pixel folgen mit 0x32/0x3C
}

// Testbild direkt ins Panel (ohne Bildpuffer): drei Farbbalken.
// Zeigt beim Start, dass Display und Ansteuerung funktionieren.
static void lcdTestBars() {
  static const uint16_t col[3] = {0xF800, 0x07E0, 0x001F};   // Rot, Grün, Blau
  bus.beginWrite();
  lcdWindow();
  for (int y = 0; y < H; y += CHUNK_LINES) {
    int lines = H - y < CHUNK_LINES ? H - y : CHUNK_LINES;
    for (int i = 0; i < lines * W; i++) {
      uint16_t c = col[((y + i / W) * 3) / H];
      dmaBuf[2 * i] = c >> 8;
      dmaBuf[2 * i + 1] = c & 0xFF;
    }
    bus.writeBytes(dmaBuf, lines * W * 2);
  }
  bus.endWrite();
}

// Ganzes Bild senden. Der Puffer liegt im PSRAM (16 Bit, RGB565 big-endian wie das Panel
// es erwartet) oder im internen RAM (8 Bit RGB332, wird beim Kopieren umgerechnet).
static void lcdPush(const uint8_t *fb, int depth) {
  bus.beginWrite();
  lcdWindow();
  const size_t total = (size_t)W * H;
  const size_t chunkPx = CHUNK_BYTES / 2;
  for (size_t off = 0; off < total; off += chunkPx) {
    size_t n = total - off < chunkPx ? total - off : chunkPx;
    if (depth == 16) {
      memcpy(dmaBuf, fb + off * 2, n * 2);
    } else {
      for (size_t i = 0; i < n; i++) {
        uint8_t c = fb[off + i];   // RRRGGGBB
        uint16_t r = (c >> 5) & 7, g = (c >> 2) & 7, b = c & 3;
        uint16_t p = ((r * 31 / 7) << 11) | ((g * 63 / 7) << 5) | (b * 31 / 3);
        dmaBuf[2 * i] = p >> 8;
        dmaBuf[2 * i + 1] = p & 0xFF;
      }
    }
    bus.writeBytes(dmaBuf, n * 2);
  }
  bus.endWrite();
}

// ---------------------------------------------------------------- Hintergrundbeleuchtung
static void backlightWrite(uint8_t b) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_LCD_BL, b);
#else
  ledcWrite(BL_CH, b);
#endif
}

// PWM auf GPIO 5 (high = hell). Arduino-ESP32 3.x hat eine andere LEDC-API als 2.x.
static void backlightInit() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_LCD_BL, 20000, 8);
#else
  ledcSetup(BL_CH, 20000, 8);
  ledcAttachPin(PIN_LCD_BL, BL_CH);
#endif
  backlightWrite(0);
}

// ---------------------------------------------------------------- Touch
static void touchInit() {
  pinMode(PIN_TP_INT, INPUT_PULLUP);
  exio(EXIO_TP_RST, false);
  delay(10);
  exio(EXIO_TP_RST, true);
  delay(50);
  uint8_t v = 0;
  touchOk = i2cRead(ADDR_CST816, 0xA7, &v, 1);   // Chip-ID
  Serial.printf("[Touch] CST816 %s (ID 0x%02X)\n", touchOk ? "gefunden" : "nicht gefunden", v);
  uint8_t noSleep = 0x01;
  i2cWrite(ADDR_CST816, 0xFE, &noSleep, 1);       // automatischen Schlafmodus aus
}

// ---------------------------------------------------------------- Schnittstelle
void begin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 400000);

  // TCA9554: alle Pins als Ausgang, alle high (Resets inaktiv)
  expanderOut = 0xFF;
  i2cWrite(ADDR_TCA9554, 0x01, &expanderOut, 1);
  uint8_t cfg = 0x00;
  diag.expander = i2cWrite(ADDR_TCA9554, 0x03, &cfg, 1);
  if (!diag.expander) Serial.println("[Board] IO-Expander TCA9554 antwortet nicht");

  backlightInit();

  diag.lcd = lcdInit();
  if (diag.lcd) {
    lcdTestBars();
    backlightWrite(255);
  }
  touchInit();

  // Bildpuffer: 16 Bit im PSRAM (253 KB). Ohne PSRAM ersatzweise 8 Bit im internen RAM (127 KB).
  Serial.printf("[Board] PSRAM: %u KB frei\n", (unsigned)(ESP.getFreePsram() / 1024));
  if (diag.lcd) {
    spr.setColorDepth(16);
    spr.setPsram(true);
    sprOk = spr.createSprite(W, H) != nullptr;
    if (!sprOk) {
      spr.setPsram(false);
      spr.setColorDepth(8);
      sprOk = spr.createSprite(W, H) != nullptr;
    }
  }
  snprintf(diag.buffer, sizeof(diag.buffer), "%s", !sprOk ? "keiner" : spr.getColorDepth() == 16 ? "16 Bit (PSRAM)" : "8 Bit (intern)");
  Serial.printf("[Display] ST77916 %s, Puffer %s\n", diag.lcd ? "bereit" : "FEHLER", diag.buffer);
  delay(400);   // Farbbalken kurz stehen lassen
  if (sprOk) {
    spr.fillScreen(0x000000u);
    present();
  }
}

String info() {
  char b[200];
  snprintf(b, sizeof(b), "Display: %s · Kennung %s · Puffer %s · PSRAM %u KB · IO-Expander %s · Touch %s",
           diag.lcd ? "ok" : "Fehler", diag.panel, diag.buffer, (unsigned)(ESP.getPsramSize() / 1024),
           diag.expander ? "ok" : "fehlt", touchOk ? "ok" : "fehlt");
  return b;
}

int width()  { return W; }
int height() { return H; }

// Die Drehung übernimmt der Bildpuffer: er legt die Pixel gedreht ab, das Panel bleibt fest.
void setRotation(uint8_t r) {
  rot = r & 3;
  if (sprOk) spr.setRotation(rot);
}
uint8_t rotation() { return rot; }

void setBrightness(uint8_t b) { backlightWrite(b); }

bool getTouch(int32_t *x, int32_t *y) {
  if (!touchOk) return false;
  // Der Chip wird höchstens alle 10 ms gefragt, dazwischen gilt der letzte Stand.
  static uint32_t last = 0;
  static bool down = false;
  static int32_t px = 0, py = 0;
  uint32_t now = millis();
  if (now - last >= 10) {
    last = now;
    uint8_t d[6];
    if (i2cRead(ADDR_CST816, 0x01, d, 6)) {
      down = d[1] != 0;
      if (down) {
        px = ((d[2] & 0x0F) << 8) | d[3];
        py = ((d[4] & 0x0F) << 8) | d[5];
        if (px > W - 1) px = W - 1;
        if (py > H - 1) py = H - 1;
      }
    } else {
      down = false;
    }
  }
  if (!down) return false;
  // Panel-Koordinaten -> logische Koordinaten (Umkehrung der Sprite-Drehung von LovyanGFX)
  switch (rot) {
    case 1:  *x = py;         *y = W - 1 - px; break;
    case 2:  *x = W - 1 - px; *y = H - 1 - py; break;
    case 3:  *x = H - 1 - py; *y = px;         break;
    default: *x = px;         *y = py;         break;
  }
  return true;
}

LGFX_Sprite *canvas() { return sprOk ? &spr : nullptr; }

void present() {
  if (sprOk) lcdPush((const uint8_t *)spr.getBuffer(), spr.getColorDepth());
}

}  // namespace board
#endif
