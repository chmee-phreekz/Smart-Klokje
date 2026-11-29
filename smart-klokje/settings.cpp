#include "settings.h"
#include <Preferences.h>
#include <esp_mac.h>

static const char *NS = "runduhr";  // alter Name bleibt, damit gespeicherte Einstellungen erhalten bleiben

const char *designName(uint8_t d) {
  switch (d) {
    case DESIGN_CLASSIC:   return "Analog klassisch";
    case DESIGN_MODERN:    return "Analog modern";
    case DESIGN_LUXURY:    return "Analog Luxus (Taucheruhr-Stil)";
    case DESIGN_DIGITAL:   return "Digital hh:mm";
    case DESIGN_STACKED:   return "Digital hh / mm / ss untereinander";
    case DESIGN_TIMESTAMP: return "Unix-Timestamp";
    case DESIGN_NEON:      return "Neon (Buttons als Leuchtringe)";
    case DESIGN_TILES:     return "Kacheln (Buttons als Kacheln)";
    default:               return "?";
  }
}

const TzEntry TIMEZONES[] = {
  {"Europa/Berlin, Wien, Zürich, Amsterdam, Paris (MEZ/MESZ)", "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Europa/London, Dublin (GMT/BST)",                        "GMT0BST,M3.5.0/1,M10.5.0"},
  {"Europa/Lissabon, Kanaren (WEZ/WESZ)",                     "WET0WEST,M3.5.0/1,M10.5.0"},
  {"Europa/Helsinki, Athen, Kiew (OEZ/OESZ)",                 "EET-2EEST,M3.5.0/3,M10.5.0/4"},
  {"Europa/Istanbul (UTC+3)",                                 "<+03>-3"},
  {"Europa/Moskau (UTC+3)",                                   "MSK-3"},
  {"UTC",                                                     "UTC0"},
  {"Amerika/New York (Eastern)",                              "EST5EDT,M3.2.0,M11.1.0"},
  {"Amerika/Chicago (Central)",                               "CST6CDT,M3.2.0,M11.1.0"},
  {"Amerika/Denver (Mountain)",                               "MST7MDT,M3.2.0,M11.1.0"},
  {"Amerika/Phoenix (ohne Sommerzeit)",                       "MST7"},
  {"Amerika/Los Angeles (Pacific)",                           "PST8PDT,M3.2.0,M11.1.0"},
  {"Amerika/São Paulo (UTC-3)",                               "<-03>3"},
  {"Asien/Dubai (UTC+4)",                                     "<+04>-4"},
  {"Asien/Indien (UTC+5:30)",                                 "IST-5:30"},
  {"Asien/Bangkok (UTC+7)",                                   "<+07>-7"},
  {"Asien/China, Singapur (UTC+8)",                           "CST-8"},
  {"Asien/Tokio (UTC+9)",                                     "JST-9"},
  {"Australien/Sydney (AEST/AEDT)",                           "AEST-10AEDT,M10.1.0,M4.1.0/3"},
  {"Neuseeland/Auckland (NZST/NZDT)",                         "NZST-12NZDT,M9.5.0,M4.1.0/3"},
};
const int TIMEZONE_COUNT = sizeof(TIMEZONES) / sizeof(TIMEZONES[0]);

String defaultHostname() {
  uint8_t mac[6] = {0};
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  char buf[20];
  snprintf(buf, sizeof(buf), "SmartKlokje-%02X%02X", mac[4], mac[5]);
  return String(buf);
}

bool validHostname(const String &h) {
  if (h.isEmpty() || h.length() > HOSTNAME_MAX) return false;
  if (h[0] == '-' || h[h.length() - 1] == '-') return false;
  for (char c : h) {
    if (!(isalnum((unsigned char)c) || c == '-')) return false;
  }
  return true;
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

const char *buttonTileName(int i) {
  static const char *names[BUTTON_COUNT] = {
    "oben links", "oben rechts", "unten rechts", "unten links",
    "oben rechts", "unten rechts", "unten links", "oben links",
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
  TouchCfg td;
  s.touch.swipeMin  = p.getUChar("tsw", td.swipeMin);
  s.touch.tapMax    = p.getUChar("ttp", td.tapMax);
  s.touch.releaseMs = p.getUChar("trl", td.releaseMs);
  s.hostname = p.getString("host", "");
  if (!validHostname(s.hostname)) s.hostname = defaultHostname();
  s.tz = p.getString("tz", TZ_DEFAULT);
  if (s.tz.isEmpty()) s.tz = TZ_DEFAULT;
  for (int i = 0; i < BUTTON_COUNT; i++) {
    ButtonCfg d = defaultButton(i);
    ButtonCfg &b = s.buttons[i];
    b.label = p.getString(key(i, 'l').c_str(), d.label);
    b.url   = p.getString(key(i, 'u').c_str(), "");
    b.color = p.getUInt(key(i, 'c').c_str(), d.color);
    b.post  = p.getBool(key(i, 'm').c_str(), false);
    b.kind  = p.getUChar(key(i, 'k').c_str(), KIND_URL);
    if (b.kind > KIND_HA_FADER) b.kind = KIND_URL;
    b.entity = p.getString(key(i, 'e').c_str(), "");
    b.haMode = p.getUChar(key(i, 'a').c_str(), HA_AUTO);
    if (b.haMode > HA_TRIGGER) b.haMode = HA_AUTO;
    b.haCall = p.getString(key(i, 's').c_str(), "");
    b.haData = p.getString(key(i, 'd').c_str(), "");
  }
  s.haUrl   = p.getString("hau", "");
  s.haToken = p.getString("hat", "");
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

void saveTimezone(const String &tz) {
  Preferences p;
  p.begin(NS, false);
  p.putString("tz", tz);
  p.end();
}

void saveHostname(const String &h) {
  Preferences p;
  p.begin(NS, false);
  p.putString("host", h);
  p.end();
}

void saveTouch(const TouchCfg &t) {
  Preferences p;
  p.begin(NS, false);
  p.putUChar("tsw", t.swipeMin);
  p.putUChar("ttp", t.tapMax);
  p.putUChar("trl", t.releaseMs);
  p.end();
}

void saveButton(int i, const ButtonCfg &b) {
  Preferences p;
  p.begin(NS, false);
  p.putString(key(i, 'l').c_str(), b.label);
  p.putString(key(i, 'u').c_str(), b.url);
  p.putUInt(key(i, 'c').c_str(), b.color);
  p.putBool(key(i, 'm').c_str(), b.post);
  p.putUChar(key(i, 'k').c_str(), b.kind);
  p.putString(key(i, 'e').c_str(), b.entity);
  p.putUChar(key(i, 'a').c_str(), b.haMode);
  p.putString(key(i, 's').c_str(), b.haCall);
  p.putString(key(i, 'd').c_str(), b.haData);
  p.end();
}

void saveHa(const String &url, const String &token) {
  Preferences p;
  p.begin(NS, false);
  p.putString("hau", url);
  p.putString("hat", token);
  p.end();
}

void clearAll() {
  Preferences p;
  p.begin(NS, false);
  p.clear();
  p.end();
}

}  // namespace settings
