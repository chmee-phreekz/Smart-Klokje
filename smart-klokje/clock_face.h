#pragma once
#include "board.h"
#include "settings.h"
#include <time.h>

// Was ein Button auf dem Display zeigt (die Hauptdatei füllt das aus Einstellungen
// und Home-Assistant-Zustand)
struct ButtonView {
  String   label;
  uint32_t color = 0;
  bool     active = false;   // belegt (sonst blass)
  bool     dim = false;      // Zustand "aus"/"zu": gedämpft, aber lesbar
  String   sub;              // zweite Zeile, z. B. "an" oder "21.5 C" (leer = keine)
  float    level = -1;       // Fader: 0..1, -1 = kein Fader
};

// Zeichnet Zifferblatt und Button-Seiten in einen Off-Screen-Puffer (Sprite)
// und schiebt ihn als Ganzes aufs Display -> flackerfrei.
class ClockFace {
public:
  ClockFace() = default;

  // Holt sich den Bildpuffer vom Board und richtet den Maßstab ein
  // (alle Maße sind für 240x240 entworfen und werden auf die Displaygröße umgerechnet).
  bool begin();
  void setTheme(const Theme &t) { _theme = t; }
  // Design setzen; die Button-Seiten folgen seinem Stil (Standard, Neon, Kacheln).
  void setDesign(uint8_t d);

  // Uhr im eingestellten Design zeichnen.
  // ms = Millisekunden innerhalb der Sekunde (für gleitenden Sekundenzeiger).
  // info: optionale Statuszeile (leer = keine).
  void drawClock(const tm &t, time_t epoch, int ms, const String &info);

  // Vorschaubild für die Webseite: zeichnet ein Design in den Puffer (ohne Anzeige)
  // und liefert es verkleinert auf 120x120 (Faktor 2 bei 240, 3 bei 360) zeilenweise als RGB888.
  // row(y, rgb, userdata) wird für y = 119 .. 0 aufgerufen (BMP-Reihenfolge).
  // Danach zeichnet der nächste normale Frame die Anzeige wieder neu.
  static constexpr int THUMB = 120;
  void renderThumb(uint8_t design, uint32_t outside,
                   void (*row)(int y, const uint8_t *bgr, void *ud), void *ud);

  // Button-Seiten. pressed = gedrückter Button (-1 = keiner),
  // status/statusColor = Rückmeldung in der Mitte (leer = Uhrzeit).
  // left = true: runde Buttons N/O/S/W (Index 0..3), sonst Viertel (Index 4..7).
  // Eckige Displays: beide Seiten als Tortenstücke bis in die Ecken; links um 45° gedreht
  // (Dreiecke oben/rechts/unten/links, oben = 10:30 bis 1:30), rechts Viertel ab 12 Uhr.
  // Stil "Kacheln": je Seite 2x2 Kacheln, im Uhrzeigersinn um 45° gedreht wie die Tortenstücke:
  // links 0 oben links, 1 oben rechts, 2 unten rechts, 3 unten links;
  // rechts 4 oben rechts, 5 unten rechts, 6 unten links, 7 oben links.
  void drawButtons(bool left, const ButtonView *buttons, int pressed, const tm &t,
                   const String &status, uint32_t statusColor);

  // Liefert den Button-Index (0..7) unter (x, y) oder -1.
  static int hitTest(bool left, int x, int y);
  // Fader-Wert 0..1 für eine Fingerposition: runde Buttons von unten nach oben,
  // Viertel (und auf eckigen Displays alle Tortenstücke) im Uhrzeigersinn.
  static float faderValue(bool left, int idx, int x, int y);

  // Vollbild-Meldung (z. B. "Verbinde mit WLAN …", Setup-Hinweise).
  void drawMessage(const String &title, const String &l1 = "", const String &l2 = "",
                   const String &l3 = "", const String &l4 = "");

private:
  void push();
  void setFont(const lgfx::IFont *font, float size = 1.0f);
  void hand(float angleDeg, float len, float tail, float wBase, float wTip, uint32_t color);
  void fitText(const String &s, int x, int y, int maxW, const lgfx::IFont *font, uint32_t color);
  void infoLine(const String &info, int y);
  void band(float rOut, float rIn, uint32_t color);
  void bandProgress(float rOut, float rIn, float deg, uint32_t color);

  void drawDesign(uint8_t design, const tm &t, time_t epoch, int ms, const String &info);
  void glowLine(float x0, float y0, float x1, float y1, float r, uint32_t color);
  void gloss(int x, int y, int r, uint32_t color);
  void buttonsStandard(bool left, const ButtonView *buttons, int pressed);
  void buttonsNeon(bool left, const ButtonView *buttons, int pressed);
  void buttonsTiles(bool left, const ButtonView *buttons, int pressed, const tm &t,
                    const String &status, uint32_t statusColor);
  void drawNeon(const tm &t, int ms, const String &info);
  void drawTiles(const tm &t, int ms, const String &info);
  void drawClassic(const tm &t, int ms, const String &info);
  void drawModern(const tm &t, int ms, const String &info);
  void drawLuxury(const tm &t, int ms, const String &info);
  void drawDigital(const tm &t, int ms, const String &info);
  void drawStacked(const tm &t, const String &info);
  void drawTimestamp(const tm &t, time_t epoch, const String &info);

  LGFX_Sprite *_c = nullptr;
  Theme _theme;
  uint8_t _design = DESIGN_CLASSIC;
  bool _useCanvas = false;
};
