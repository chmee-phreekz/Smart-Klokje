#pragma once
#include <Arduino.h>

// Farbvorschlag für das Neon-Design (Webseite: "Neon-Farben")
static constexpr uint32_t NEON_COLORS[9] = {
  0x05070E, 0x1A2233, 0x5A6478, 0x22D3EE, 0x22D3EE, 0xFFFFFF, 0x22D3EE, 0xF472B6, 0x22D3EE,
};

// Farbschema der Uhr (RGB888, z. B. 0xFF0000 = Rot).
// Wird über die Webseite /design geändert und gilt für alle Designs.
struct Theme {
  uint32_t background = 0x000000;  // Zifferblatt-Hintergrund
  uint32_t ring       = 0x303030;  // äußerer Ring
  uint32_t ticks      = 0xC0C0C0;  // Minutenstriche
  uint32_t ticksHour  = 0xFFFFFF;  // Stundenstriche / Indizes
  uint32_t numbers    = 0xFFFFFF;  // Ziffern
  uint32_t hourHand   = 0xFFFFFF;  // Stundenzeiger bzw. Stunden (digital)
  uint32_t minuteHand = 0xFFFFFF;  // Minutenzeiger bzw. Minuten (digital)
  uint32_t secondHand = 0xFF3030;  // Sekundenzeiger bzw. Sekunden (digital)
  uint32_t center     = 0xFF3030;  // Mittelpunkt / Akzent
};

// Zifferblatt-Designs
enum Design : uint8_t {
  DESIGN_CLASSIC = 0,   // Analog klassisch
  DESIGN_MODERN,        // Analog modern
  DESIGN_LUXURY,        // Analog im Stil klassischer Taucher-/Luxusuhren
  DESIGN_DIGITAL,       // Digital hh:mm
  DESIGN_STACKED,       // Digital hh / mm / ss übereinander
  DESIGN_TIMESTAMP,     // Unix-Timestamp
  DESIGN_NEON,          // Stil "Neon": analog mit Leuchtzeigern, Buttons als Leuchtringe
  DESIGN_TILES,         // Stil "Kacheln": große Digitalzeit mit Minutenpunkten, Buttons als Kacheln
  DESIGN_COUNT
};

// Stil der Button-Seiten: folgt dem gewählten Design
enum UiStyle : uint8_t { STYLE_STANDARD = 0, STYLE_NEON, STYLE_TILES };
inline uint8_t designStyle(uint8_t d) {
  return d == DESIGN_NEON ? STYLE_NEON : d == DESIGN_TILES ? STYLE_TILES : STYLE_STANDARD;
}

const char *designName(uint8_t d);

// Zeitzonen-Auswahl für die Webseite (POSIX-TZ-Zeichenketten)
struct TzEntry { const char *name; const char *posix; };
extern const TzEntry TIMEZONES[];
extern const int TIMEZONE_COUNT;
static constexpr const char *TZ_DEFAULT = "CET-1CEST,M3.5.0,M10.5.0/3";   // Europa/Berlin
static constexpr int TZ_MAX = 64;
static constexpr int HOSTNAME_MAX = 32;
String defaultHostname();              // "SmartKlokje-" + letzte 4 Hex-Stellen der MAC, z. B. SmartKlokje-3A7F
bool validHostname(const String &h);   // A-Z, a-z, 0-9, '-', nicht am Anfang/Ende

// Touch-Buttons: 0..3 linke Seite (rund, N/O/S/W), 4..7 rechte Seite (Viertel ab 12 Uhr)
static constexpr int BUTTON_COUNT = 8;
static constexpr int BUTTON_LABEL_MAX = 12;
static constexpr int BUTTON_URL_MAX = 300;

// Was ein Button tut
enum ButtonKind : uint8_t {
  KIND_URL = 0,     // URL per GET/POST aufrufen (wie bisher)
  KIND_HA_BUTTON,   // Home Assistant: Zustand anzeigen, Tippen löst Action/Event aus
  KIND_HA_FADER,    // Home Assistant: Schieberegler (Helligkeit, Position, Lautstärke, Zahl ...)
};

// Was ein Home-Assistant-Button beim Tippen sendet
enum HaMode : uint8_t {
  HA_AUTO = 0,      // passend zur Domain (light/switch/... umschalten, script/scene starten, button drücken)
  HA_ACTION,        // eigene Action (Service), z. B. light.turn_on
  HA_EVENT,         // Event, z. B. klokje_taste
  HA_TRIGGER,       // Trigger: Webhook auslösen, ohne auf eine Antwort zu warten (kein Zustand)
};

static constexpr int HA_URL_MAX = 120;
static constexpr int HA_TOKEN_MAX = 400;
static constexpr int HA_ENTITY_MAX = 64;
static constexpr int HA_CALL_MAX = 64;
static constexpr int HA_DATA_MAX = 200;

struct ButtonCfg {
  String   label;
  String   url;          // leer = nicht belegt
  uint32_t color = 0;
  bool     post = false; // false = GET, true = POST
  uint8_t  kind = KIND_URL;
  String   entity;       // Home Assistant entity_id, z. B. light.wohnzimmer
  uint8_t  haMode = HA_AUTO;
  String   haCall;       // Action ("light.turn_on") bzw. Event-Typ
  String   haData;       // optionale JSON-Felder, z. B. {"brightness_pct":50}

  // true, wenn der Button etwas tut (sonst wird er blass gezeichnet)
  bool active() const {
    if (kind == KIND_URL) return !url.isEmpty();
    if (kind == KIND_HA_BUTTON && haMode != HA_AUTO && !haCall.isEmpty()) return true;
    return !entity.isEmpty();
  }
};

const char *buttonPosName(int i);   // z. B. "Links oben (N)"
const char *buttonTileName(int i);  // Lage im Stil "Kacheln", z. B. "oben links"
ButtonCfg defaultButton(int i);

// Touch-Schwellen (über /touch einstellbar)
struct TouchCfg {
  uint8_t  swipeMin  = 40;   // Pixel waagerecht, ab denen eine Bewegung als Wischen gilt
  uint8_t  tapMax    = 20;   // Pixel, die sich der Finger beim Tippen höchstens bewegen darf
  uint8_t  releaseMs = 80;   // so lange muss der Finger weg sein, bevor losgelassen gilt (Aussetzer überbrücken)
};

struct Settings {
  String    wifiSsid;
  String    wifiPass;
  Theme     theme;
  uint8_t   design = DESIGN_CLASSIC;
  String    hostname;       // Gerätename im Netz (DHCP und <name>.local)
  String    tz;             // POSIX-Zeitzone, z. B. "CET-1CEST,M3.5.0,M10.5.0/3"
  uint8_t   rotation = 0;
  TouchCfg  touch;   // Display-Drehung: 0..3 = 0°, 90°, 180°, 270° im Uhrzeigersinn
  ButtonCfg buttons[BUTTON_COUNT];
  String    haUrl;          // z. B. http://homeassistant.local:8123 (leer = nicht eingerichtet)
  String    haToken;        // Long-Lived Access Token aus dem HA-Benutzerprofil
};

namespace settings {
  void load(Settings &s);
  void saveWifi(const String &ssid, const String &pass);
  void saveTheme(const Theme &t);
  void saveDesign(uint8_t d);
  void saveRotation(uint8_t r);
  void saveTimezone(const String &tz);
  void saveTouch(const TouchCfg &t);
  void saveHostname(const String &h);
  void saveButton(int i, const ButtonCfg &b);
  void saveHa(const String &url, const String &token);
  void clearAll();
}
