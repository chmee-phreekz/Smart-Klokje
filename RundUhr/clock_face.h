#pragma once
#include "board.h"
#include "settings.h"
#include <time.h>

// Zeichnet das Zifferblatt in einen Off-Screen-Puffer (Sprite) und
// schiebt ihn als Ganzes aufs Display -> flackerfrei.
class ClockFace {
public:
  explicit ClockFace(LGFX &tft) : _tft(tft), _canvas(&tft) {}

  bool begin();
  void setTheme(const Theme &t) { _theme = t; }

  // Uhr zeichnen. ms = Millisekunden innerhalb der Sekunde (für gleitenden Sekundenzeiger).
  // info: optionale Statuszeile unten im Zifferblatt (leer = keine).
  void drawClock(const tm &t, int ms, const String &info);

  // Vollbild-Meldung (z. B. "Verbinde mit WLAN …", Setup-Hinweise).
  void drawMessage(const String &title, const String &l1 = "", const String &l2 = "",
                   const String &l3 = "", const String &l4 = "");

private:
  void push();
  void hand(float angleDeg, float len, float tail, float wBase, float wTip, uint32_t color);

  LGFX &_tft;
  LGFX_Sprite _canvas;
  Theme _theme;
  bool _useCanvas = false;
};
