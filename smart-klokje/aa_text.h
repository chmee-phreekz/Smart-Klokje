#pragma once
// Kantengeglättete Schrift aus dem Flash (4 Bit Alpha, lauflängenkomprimiert), erzeugt mit
// tools/make_aa_fonts.py. Gezeichnet wird ohne LovyanGFX-Fontcode und ohne Stack-Puffer:
// jede Glyphe wird in einen festen Puffer dekodiert und Pixel für Pixel überblendet.
#include <stdint.h>

struct AAGlyph {
  uint16_t code;      // Unicode-Zeichen
  uint8_t  w, h;      // Bitmap-Größe
  int8_t   dx, dy;    // Versatz der Bitmap: dx nach rechts, dy = Oberkante über der Grundlinie
  uint8_t  adv;       // Vorschub
  uint16_t off;       // Beginn der Daten in bits
};

struct AAFont {
  const AAGlyph *glyphs;
  const uint8_t *bits;
  uint16_t count;
  uint8_t  px;        // Schriftgröße, in der die Daten vorliegen
  uint8_t  ascent;
  uint8_t  capHeight; // Höhe der Großbuchstaben bzw. Ziffern
};
