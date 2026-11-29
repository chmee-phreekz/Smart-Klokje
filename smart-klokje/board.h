#pragma once
// Hardware-Abstraktion: Die übrige Firmware kennt nur diese Schnittstelle.
// Welches Gerät gebaut wird, legt ein Build-Flag fest (siehe platformio.ini):
//   BOARD_ESP32_2424S012        ESP32-2424S012C-I        (ESP32-C3, 1,28" GC9A01 240x240, CST816S)
//   BOARD_WS_S3_TOUCH_LCD_185C  Waveshare ESP32-S3-Touch-LCD-1.85C (ESP32-S3, 1,85" ST77916 360x360, CST816)
//   BOARD_ESP32_4848S040C       Sunton/Guition ESP32-4848S040C (ESP32-S3, 4,0" ST7701S 480x480 eckig, GT911)
// Ohne Flag (z. B. Arduino IDE) wird nach Chip gewählt: ESP32-S3 -> Waveshare, sonst ESP32-2424S012.
// Für das ESP32-4848S040C in der Arduino IDE weiter unten die Zeile
// "// #define BOARD_ESP32_4848S040C" aktivieren (beide Geräte sind ESP32-S3).
//
// Gezeichnet wird immer in einen Bildpuffer (canvas()) in logischen Koordinaten
// 0..width()-1 / 0..height()-1; present() bringt ihn aufs Display. Drehung und
// Touch-Koordinaten erledigt das Board.

// #define BOARD_ESP32_4848S040C

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

#if !defined(BOARD_ESP32_2424S012) && !defined(BOARD_WS_S3_TOUCH_LCD_185C) && !defined(BOARD_ESP32_4848S040C)
  #if defined(CONFIG_IDF_TARGET_ESP32S3)
    #define BOARD_WS_S3_TOUCH_LCD_185C
  #else
    #define BOARD_ESP32_2424S012
  #endif
#endif

// Kürzel des Geräts in den Firmware-Dateinamen; steht auch als Kennung im Image,
// damit die Update-Seite Dateien für ein anderes Gerät mit gleichem Chip erkennt.
#if defined(BOARD_ESP32_4848S040C)
  #define BOARD_FW_TAG "ESP32-4848S040C"
#elif defined(BOARD_WS_S3_TOUCH_LCD_185C)
  #define BOARD_FW_TAG "ESP32-S3-Touch-LCD-1.85C"
#else
  #define BOARD_FW_TAG "ESP32-2424S012"
#endif

// Form des Displays: 1 = eckig (Zifferblatt und Buttons folgen dem Rechteck), 0 = rund
#if defined(BOARD_ESP32_4848S040C)
  #define BOARD_RECT 1
#else
  #define BOARD_RECT 0
#endif

namespace board {

extern const char *const NAME;      // Gerätename für Webseite und serielle Ausgabe
extern const char *const FW_TAG;    // Kürzel in den Firmware-Dateinamen

// Display, Touch und Hintergrundbeleuchtung starten
void begin();

int width();
int height();
// Maßstab gegenüber dem ursprünglichen 240x240-Layout (1.0, 1.5 bzw. 2.0)
inline float scale() { return width() / 240.0f; }

void    setRotation(uint8_t r);     // 0..3 in 90°-Schritten, dreht auch den Touch
uint8_t rotation();
void    setBrightness(uint8_t b);   // 0..255

// true, solange ein Finger aufliegt; x/y in logischen (gedrehten) Koordinaten
bool getTouch(int32_t *x, int32_t *y);

// Bildpuffer (16 Bit, falls möglich) in Displaygröße; nullptr wenn kein Speicher
LGFX_Sprite *canvas();
void present();

// Kurzer Diagnosetext für die Statusseite (z. B. Display-Kennung, Puffer, Touch)
String info();

}  // namespace board
