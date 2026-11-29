#pragma once
#include "settings.h"

// Anbindung an die REST-API von Home Assistant (https://developers.home-assistant.io/docs/api/rest).
//
// Alle Anfragen laufen in einem eigenen FreeRTOS-Task, damit Anzeige und Touch nicht
// stocken, während Home Assistant antwortet. Die Hauptschleife
//   - meldet mit configure() die aktuelle Konfiguration (nach dem Start und nach jedem Speichern),
//   - sagt mit setVisible(), welche Buttons gerade zu sehen sind (nur deren Zustand wird abgefragt),
//   - schickt mit press()/setFader() Befehle in die Warteschlange,
//   - liest mit view() den zuletzt bekannten Zustand und mit takeResult() die Antwort auf einen Befehl.
//
// Für die Webseite gibt es zusätzlich blockierende Helfer (testConnection, describe, fire).
namespace ha {

// Zustand eines Buttons, wie er auf dem Display gezeigt wird
struct View {
  bool   known = false;    // schon einmal erfolgreich abgefragt
  bool   on = false;       // eingeschaltet / offen / läuft
  bool   unavailable = false;
  String text;             // kurzer Zustandstext, z. B. "an", "21.5 C", "62 %"
  // nur für Fader:
  bool   hasValue = false;
  float  value = 0, min = 0, max = 100, step = 1;
  String unit;             // z. B. " %" oder " C"
  float  frac() const { return max > min ? constrain((value - min) / (max - min), 0.0f, 1.0f) : 0.0f; }
};

// Fader-Stellung frac (0..1) als Wert mit Einheit, z. B. "62 %" oder "21.5 C"
String formatFrac(const View &v, float frac);

void begin();
void configure(const Settings &s);
bool configured();
void setVisible(uint8_t mask);           // Bit i = Button i ist sichtbar
void press(int idx);                     // Taste ausgelöst
void setFader(int idx, float frac);      // Fader losgelassen, frac = 0..1
bool view(int idx, View &out);           // false = noch nichts bekannt
// Antwort auf den letzten Befehl abholen (einmalig). ok = HTTP 2xx.
bool takeResult(int &idx, bool &ok, String &text);

// --- blockierend, für die Webseite ---
// GET /api/ -> "OK: API running." oder Fehlertext
String testConnection(const String &url, const String &token);
// Zustand und Name einer Entity als lesbarer Text (für "Status abfragen")
String describe(const Settings &s, int idx);
// Button sofort auslösen (wie Tippen auf dem Display), liefert Ergebnistext
String fire(const Settings &s, int idx);

}  // namespace ha
