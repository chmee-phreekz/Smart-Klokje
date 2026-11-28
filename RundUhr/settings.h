#pragma once
#include <Arduino.h>

// Farbschema der Uhr (RGB888, z. B. 0xFF0000 = Rot).
// Baustufe 2: Diese Werte werden über die Webseite änderbar.
struct Theme {
  uint32_t background = 0x000000;  // Zifferblatt-Hintergrund
  uint32_t ring       = 0x303030;  // äußerer Ring
  uint32_t ticks      = 0xC0C0C0;  // Minutenstriche
  uint32_t ticksHour  = 0xFFFFFF;  // Stundenstriche
  uint32_t numbers    = 0xFFFFFF;  // Ziffern 12/3/6/9
  uint32_t hourHand   = 0xFFFFFF;
  uint32_t minuteHand = 0xFFFFFF;
  uint32_t secondHand = 0xFF3030;
  uint32_t center     = 0xFF3030;  // Mittelpunkt
};

struct Settings {
  String wifiSsid;
  String wifiPass;
  Theme  theme;
};

namespace settings {
  void load(Settings &s);
  void saveWifi(const String &ssid, const String &pass);
  void saveTheme(const Theme &t);
  void clearAll();
}
