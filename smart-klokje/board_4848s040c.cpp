// Board-Umsetzung Sunton/Guition ESP32-4848S040C (ESP32-S3, 4,0" ST7701S 480x480, GT911)
// Das Display ist quadratisch, die Designs sind rund: das Zifferblatt füllt die
// Mitte (Durchmesser 480), die Ecken tragen die Hintergrundfarbe des Designs.
#include "board.h"
#ifdef BOARD_ESP32_4848S040C
#include "board_4848s040c.h"

namespace board {

const char *const NAME   = "ESP32-4848S040C (ESP32-S3, 4,0\" 480x480)";
const char *const FW_TAG = BOARD_FW_TAG;

static constexpr int W = 480, H = 480;

static LGFX        lcd;
static LGFX_Sprite spr(&lcd);
static bool        lcdOk = false;
static bool        sprOk = false;
static bool        touchOk = false;

void begin() {
  lcdOk = lcd.init();
  touchOk = lcd.touchReady();
  Serial.printf("[Touch] GT911 %s (0x%02X)\n", touchOk ? "gefunden" : "nicht gefunden", lcd.touchAddr());
  // Zeichenpuffer 16 Bit im PSRAM (450 KB); ohne PSRAM ersatzweise 8 Bit intern (225 KB).
  Serial.printf("[Board] PSRAM: %u KB frei\n", (unsigned)(ESP.getFreePsram() / 1024));
  spr.setColorDepth(16);
  spr.setPsram(true);
  sprOk = spr.createSprite(W, H) != nullptr;
  if (!sprOk) {
    spr.setPsram(false);
    spr.setColorDepth(8);
    sprOk = spr.createSprite(W, H) != nullptr;
  }
  Serial.printf("[Display] ST7701S %s, Puffer %s\n", lcdOk ? "bereit" : "FEHLER",
                !sprOk ? "keiner" : spr.getColorDepth() == 16 ? "16 Bit" : "8 Bit");
  lcd.fillScreen(0x000000u);
}

int width()  { return W; }
int height() { return H; }

// Das Panel dreht selbst (im Bildspeicher) und nimmt die Touch-Koordinaten mit
void    setRotation(uint8_t r) { if (lcd.getRotation() != (r & 3)) lcd.setRotation(r & 3); }
uint8_t rotation()             { return lcd.getRotation(); }
void    setBrightness(uint8_t b) { lcd.setBrightness(b); }
bool    getTouch(int32_t *x, int32_t *y) { return lcd.getTouch(x, y); }

LGFX_Sprite *canvas() { return sprOk ? &spr : nullptr; }
void present() { if (sprOk) spr.pushSprite(0, 0); }

String info() {
  char b[180];
  snprintf(b, sizeof(b), "Display ST7701S (RGB) %s · Puffer %s · PSRAM %u KB · Touch GT911 %s (0x%02X)",
           lcdOk ? "ok" : "Fehler", !sprOk ? "keiner" : spr.getColorDepth() == 16 ? "16 Bit" : "8 Bit",
           (unsigned)(ESP.getPsramSize() / 1024), touchOk ? "ok" : "fehlt", lcd.touchAddr());
  return b;
}

}  // namespace board
#endif
