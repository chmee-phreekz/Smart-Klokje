// Board-Umsetzung ESP32-2424S012C-I (ESP32-C3, GC9A01 240x240, CST816S)
#include "board.h"
#ifdef BOARD_ESP32_2424S012
#include "board_2424s012.h"

namespace board {

const char *const NAME   = "ESP32-2424S012C-I (ESP32-C3, 1,28\" 240x240)";
const char *const FW_TAG = "ESP32-2424S012";

static LGFX        lcd;
static LGFX_Sprite spr(&lcd);
static bool        sprOk = false;

void begin() {
  lcd.init();
  // 16-Bit-Puffer (115 KB). Falls zu wenig RAM frei ist: 8-Bit-Puffer (58 KB).
  spr.setColorDepth(16);
  sprOk = spr.createSprite(240, 240) != nullptr;
  if (!sprOk) {
    spr.setColorDepth(8);
    sprOk = spr.createSprite(240, 240) != nullptr;
  }
}

int width()  { return 240; }
int height() { return 240; }

// Das Panel dreht selbst und nimmt die Touch-Koordinaten mit
void    setRotation(uint8_t r) { if (lcd.getRotation() != (r & 3)) lcd.setRotation(r & 3); }
uint8_t rotation()             { return lcd.getRotation(); }
void    setBrightness(uint8_t b) { lcd.setBrightness(b); }
bool    getTouch(int32_t *x, int32_t *y) { return lcd.getTouch(x, y); }

LGFX_Sprite *canvas() { return sprOk ? &spr : nullptr; }
void present() { if (sprOk) spr.pushSprite(0, 0); }

String info() {
  return String("Display GC9A01 · Puffer ") + (!sprOk ? "keiner" : spr.getColorDepth() == 16 ? "16 Bit" : "8 Bit");
}

}  // namespace board
#endif
