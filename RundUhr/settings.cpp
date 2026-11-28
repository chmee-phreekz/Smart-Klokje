#include "settings.h"
#include <Preferences.h>

static const char *NS = "runduhr";  // alter Name bleibt, damit gespeicherte Einstellungen erhalten bleiben

const char *designName(uint8_t d) {
  switch (d) {
    case DESIGN_CLASSIC:   return "Analog klassisch";
    case DESIGN_MODERN:    return "Analog modern";
    case DESIGN_LUXURY:    return "Analog Luxus (Taucheruhr-Stil)";
    case DESIGN_DIGITAL:   return "Digital hh:mm";
    case DESIGN_STACKED:   return "Digital hh / mm / ss untereinander";
    case DESIGN_TIMESTAMP: return "Unix-Timestamp";
    default:               return "?";
  }
}

const char *buttonPosName(int i) {
  static const char *names[BUTTON_COUNT] = {
    "Links: oben (N)",       "Links: rechts (O)",
    "Links: unten (S)",      "Links: links (W)",
    "Rechts: 12-3 Uhr",      "Rechts: 3-6 Uhr",
    "Rechts: 6-9 Uhr",       "Rechts: 9-12 Uhr",
  };
  return (i >= 0 && i < BUTTON_COUNT) ? names[i] : "?";
}

ButtonCfg defaultButton(int i) {
  static const uint32_t colors[BUTTON_COUNT] = {
    0xE53935, 0x43A047, 0x1E88E5, 0xFDD835,   // rot, grün, blau, gelb
    0xFB8C00, 0x8E24AA, 0x00ACC1, 0xD81B60,   // orange, lila, türkis, pink
  };
  ButtonCfg b;
  b.label = String(i + 1);
  b.color = colors[i % BUTTON_COUNT];
  return b;
}

static String key(int i, char k) {
  char buf[6];
  snprintf(buf, sizeof(buf), "b%d%c", i, k);
  return String(buf);
}

namespace settings {

void load(Settings &s) {
  Preferences p;
  p.begin(NS, true);
  s.wifiSsid = p.getString("ssid", "");
  s.wifiPass = p.getString("pass", "");
  Theme def;
  if (p.getBytesLength("theme") == sizeof(Theme)) {
    p.getBytes("theme", &s.theme, sizeof(Theme));
  } else {
    s.theme = def;
  }
  s.design = p.getUChar("design", DESIGN_CLASSIC);
  if (s.design >= DESIGN_COUNT) s.design = DESIGN_CLASSIC;
  s.rotation = p.getUChar("rot", 0) & 3;
  for (int i = 0; i < BUTTON_COUNT; i++) {
    ButtonCfg d = defaultButton(i);
    ButtonCfg &b = s.buttons[i];
    b.label = p.getString(key(i, 'l').c_str(), d.label);
    b.url   = p.getString(key(i, 'u').c_str(), "");
    b.color = p.getUInt(key(i, 'c').c_str(), d.color);
    b.post  = p.getBool(key(i, 'm').c_str(), false);
  }
  p.end();
}

void saveWifi(const String &ssid, const String &pass) {
  Preferences p;
  p.begin(NS, false);
  p.putString("ssid", ssid);
  p.putString("pass", pass);
  p.end();
}

void saveTheme(const Theme &t) {
  Preferences p;
  p.begin(NS, false);
  p.putBytes("theme", &t, sizeof(Theme));
  p.end();
}

void saveDesign(uint8_t d) {
  Preferences p;
  p.begin(NS, false);
  p.putUChar("design", d);
  p.end();
}

void saveRotation(uint8_t r) {
  Preferences p;
  p.begin(NS, false);
  p.putUChar("rot", r & 3);
  p.end();
}

void saveButton(int i, const ButtonCfg &b) {
  Preferences p;
  p.begin(NS, false);
  p.putString(key(i, 'l').c_str(), b.label);
  p.putString(key(i, 'u').c_str(), b.url);
  p.putUInt(key(i, 'c').c_str(), b.color);
  p.putBool(key(i, 'm').c_str(), b.post);
  p.end();
}

void clearAll() {
  Preferences p;
  p.begin(NS, false);
  p.clear();
  p.end();
}

}  // namespace settings
