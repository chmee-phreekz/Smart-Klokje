#include "clock_face.h"
#include <math.h>

// Alle Maße sind für ein 240x240-Display entworfen. S rechnet sie auf die
// tatsächliche Displaygröße um (1,0 beim 1,28"-Board, 1,5 bei 360x360, 2,0 bei 480x480).
static int   CX = 120, CY = 120, DW = 240, DH = 240;
static float S = 1.0f;
static constexpr float DEG2RAD = 0.01745329252f;

static inline float s(float v) { return v * S; }   // Länge umrechnen

// Farben immer als uint32_t (RGB888) übergeben – LovyanGFX deutet den
// Datentyp der Farbe aus (int-Literale würden als RGB565 gelesen).
static constexpr uint32_t C_WHITE = 0xFFFFFF;
static constexpr uint32_t C_BLACK = 0x000000;

static const char *WD[] = {"SO", "MO", "DI", "MI", "DO", "FR", "SA"};

static uint32_t mix(uint32_t a, uint32_t b, float f) {   // f = Anteil von b
  auto ch = [&](int sh) {
    int ca = (a >> sh) & 0xFF, cb = (b >> sh) & 0xFF;
    return (uint32_t)(ca + (cb - ca) * f) & 0xFF;
  };
  return (ch(16) << 16) | (ch(8) << 8) | ch(0);
}

static uint32_t contrastText(uint32_t c) {
  int r = (c >> 16) & 0xFF, g = (c >> 8) & 0xFF, b = c & 0xFF;
  return (r * 299 + g * 587 + b * 114) / 1000 > 150 ? C_BLACK : C_WHITE;
}

static void polar(float angleDeg, float r, float &x, float &y) {
  float a = (angleDeg - 90.0f) * DEG2RAD;   // 0° = 12 Uhr, im Uhrzeigersinn
  x = CX + cosf(a) * r;
  y = CY + sinf(a) * r;
}

// --- Eckige Displays (BOARD_RECT) ---
// Dort ist das Zifferblatt ein Rechteck mit abgerundeten Ecken, das die ganze Fläche
// nutzt. Alles, was bei runden Displays auf einem Kreis mit Radius r (240er-Maß) liegt,
// liegt beim Rechteck im gleichen Abstand zum Rand: Striche und Indizes laufen so
// in die Ecken hinaus. Bei runden Displays bleibt alles wie bisher.
static constexpr bool  RECT   = BOARD_RECT;
static constexpr float CORNER = 30;   // Eckenradius des Rahmens, 240er-Maß

// Abstand Mitte -> Rand des um inset Pixel nach innen versetzten Rahmens in Richtung angleDeg
static float rectEdge(float angleDeg, float inset) {
  float a = (angleDeg - 90.0f) * DEG2RAD;
  float dx = fabsf(cosf(a)), dy = fabsf(sinf(a));
  float hx = DW / 2.0f - inset, hy = DH / 2.0f - inset;
  float rc = fmaxf(s(CORNER) - inset, 0.0f);
  float t = 1e9f;
  if (dx > 1e-6f) t = hx / dx;
  if (dy > 1e-6f) t = fminf(t, hy / dy);
  float ex = hx - rc, ey = hy - rc;          // Mittelpunkt des Eckkreises
  if (rc > 0 && dx * t > ex && dy * t > ey) {
    float b = dx * ex + dy * ey, c = ex * ex + ey * ey - rc * rc;
    t = b + sqrtf(fmaxf(b * b - c, 0.0f));   // Schnitt mit dem Eckkreis
  }
  return t;
}

// Punkt auf dem Zifferblatt: r im 240er-Maß (119 = äußerer Rand)
static void polarF(float angleDeg, float r, float &x, float &y) {
  polar(angleDeg, RECT ? rectEdge(angleDeg, s(120 - r)) : s(r), x, y);
}

// Abgerundetes Rechteck, um inset Pixel kleiner als das Display
static void roundRect(LGFX_Sprite &g, float inset, uint32_t color) {
  float rc = fmaxf(s(CORNER) - inset, 0.0f);
  g.fillSmoothRoundRect(inset, inset, DW - 2 * inset, DH - 2 * inset, rc, color);
}

// Tortenstück von a0 bis a1 (Grad, 0 = 12 Uhr, im Uhrzeigersinn) von der Mitte bis zum
// Rahmen (inset Pixel innerhalb des Displayrands), aus schmalen Dreiecken zusammengesetzt
static void rectSector(LGFX_Sprite &g, float a0, float a1, float inset, uint32_t color) {
  if (a1 <= a0) return;
  float x0, y0, x1, y1;
  polar(a0, rectEdge(a0, inset), x0, y0);
  for (float a = a0; a < a1;) {
    float b = fminf(a + 1.5f, a1);
    polar(b, rectEdge(b, inset), x1, y1);
    g.fillTriangle(CX, CY, lroundf(x0), lroundf(y0), lroundf(x1), lroundf(y1), color);
    x0 = x1; y0 = y1; a = b;
  }
}

bool ClockFace::begin() {
  _c = board::canvas();
  DW = board::width();
  DH = board::height();
  CX = DW / 2;
  CY = DH / 2;
  S  = (DW < DH ? DW : DH) / 240.0f;
  Serial.printf("[Display] %dx%d %s, Maßstab %.2f, Puffer: %s\n", DW, DH, RECT ? "eckig" : "rund", S,
                _c ? (_c->getColorDepth() == 16 ? "16 Bit" : "8 Bit") : "keiner");
  return _c != nullptr;
}

void ClockFace::push() {
  board::present();
}

// Schrift wählen und auf den Maßstab bringen. Auf größeren Displays wird statt
// hochskalierter Pixel die nächstgrößere Schrift genommen (bleibt scharf).
void ClockFace::setFont(const lgfx::IFont *font, float size) {
  float k = S;
#ifndef BOARD_ESP32_2424S012   // spart auf dem 240er-Board den Flash für die großen Schriften
  if (S > 1.2f) {
    if      (font == &fonts::FreeSansBold9pt7b)  { font = &fonts::FreeSansBold12pt7b; k = S * 9 / 12; }
    else if (font == &fonts::FreeSansBold12pt7b) { font = &fonts::FreeSansBold18pt7b; k = S * 12 / 18; }
    else if (font == &fonts::FreeSansBold18pt7b) { font = &fonts::FreeSansBold24pt7b; k = S * 18 / 24; }
    else if (font == &fonts::Font2)              { font = &fonts::FreeSans12pt7b;     k = S / 1.5f; }
    if (fabsf(k - 1.0f) < 0.15f) k = 1.0f;
  }
#endif
  _c->setFont(font);
  _c->setTextSize(size * k);
}

void ClockFace::hand(float angleDeg, float len, float tail, float wBase, float wTip, uint32_t color) {
  float a = (angleDeg - 90.0f) * DEG2RAD;
  float c = cosf(a), s = sinf(a);
  len *= S; tail *= S;
  _c->drawWedgeLine(CX - c * tail, CY - s * tail, CX + c * len, CY + s * len,
                    wBase * S, wTip * S, color);
}

// Rand-Ring zwischen rOut und rIn (240er-Maß). Eckig: Rahmen; füllt dabei das Innere
// mit der Hintergrundfarbe, wird deshalb immer als Erstes gezeichnet.
void ClockFace::band(float rOut, float rIn, uint32_t color) {
  if (!RECT) { _c->fillArc(CX, CY, s(rOut), s(rIn), 0, 360, color); return; }
  roundRect(*_c, s(120 - rOut), color);
  roundRect(*_c, s(120 - rIn), _theme.background);
}

// Sekunden-Fortschritt auf dem Rand-Ring, ab 12 Uhr im Uhrzeigersinn bis deg Grad.
// Direkt nach band() zeichnen.
void ClockFace::bandProgress(float rOut, float rIn, float deg, uint32_t color) {
  if (deg <= 0.3f) return;
  if (!RECT) { _c->fillArc(CX, CY, s(rOut), s(rIn), 270, 270 + deg, color); return; }
  rectSector(*_c, 0, deg, s(120 - rOut), color);
  roundRect(*_c, s(120 - rIn), _theme.background);
}

// Text zentriert ausgeben, bei Bedarf verkleinert, damit er in maxW passt.
void ClockFace::fitText(const String &s, int x, int y, int maxW, const lgfx::IFont *font,
                        uint32_t color) {
  auto &g = *_c;
  setFont(font);
  float base = g.getTextSizeX();
  int w = g.textWidth(s);
  if (w > maxW && w > 0) g.setTextSize(base * maxW / w);
  g.setTextDatum(textdatum_t::middle_center);
  g.setTextColor(color);
  g.drawString(s, x, y);
  g.setTextSize(1.0f);
}

// Statuszeile; ein '\n' teilt sie in zwei Zeilen (z. B. IP-Adresse und Version).
void ClockFace::infoLine(const String &info, int y) {
  if (!info.length()) return;
  int nl = info.indexOf('\n');
  if (nl < 0) {
    fitText(info, CX, y, s(150), &fonts::Font2, _theme.ticks);
    return;
  }
  fitText(info.substring(0, nl), CX, y - s(8), s(150), &fonts::Font2, _theme.ticks);
  fitText(info.substring(nl + 1), CX, y + s(8), s(150), &fonts::Font2, _theme.ticks);
}

// ---------------------------------------------------------------------------

void ClockFace::drawClock(const tm &t, time_t epoch, int ms, const String &info) {
  if (!_c) return;
  _c->fillScreen(_theme.background);
  switch (_design) {
    case DESIGN_MODERN:    drawModern(t, ms, info); break;
    case DESIGN_LUXURY:    drawLuxury(t, ms, info); break;
    case DESIGN_DIGITAL:   drawDigital(t, ms, info); break;
    case DESIGN_STACKED:   drawStacked(t, info); break;
    case DESIGN_TIMESTAMP: drawTimestamp(t, epoch, info); break;
    default:               drawClassic(t, ms, info); break;
  }
  push();
}

void ClockFace::renderThumb(uint8_t design, uint32_t outside,
                            void (*row)(int y, const uint8_t *bgr, void *ud), void *ud) {
  // Beispielzeit 10:09:37 am 28.11.2026 (klassische Werbe-Zeigerstellung)
  tm t{};
  t.tm_year = 126; t.tm_mon = 10; t.tm_mday = 28; t.tm_wday = 6;
  t.tm_hour = 10;  t.tm_min = 9;  t.tm_sec = 37;
  time_t epoch = 1795950577;

  if (!_c) return;
  uint8_t keep = _design;
  _design = design < DESIGN_COUNT ? design : DESIGN_CLASSIC;
  _c->fillScreen(_theme.background);
  switch (_design) {
    case DESIGN_MODERN:    drawModern(t, 300, ""); break;
    case DESIGN_LUXURY:    drawLuxury(t, 300, ""); break;
    case DESIGN_DIGITAL:   drawDigital(t, 300, ""); break;
    case DESIGN_STACKED:   drawStacked(t, ""); break;
    case DESIGN_TIMESTAMP: drawTimestamp(t, epoch, ""); break;
    default:               drawClassic(t, 300, ""); break;
  }
  _design = keep;

  uint8_t line[THUMB * 3];
  const uint8_t ob = outside & 0xFF, og = (outside >> 8) & 0xFF, orr = (outside >> 16) & 0xFF;
  const int f = DW / THUMB, n = f * f;   // Verkleinerungsfaktor (2 oder 3)
  const int rr = DW / 2 - 1;
  for (int ty = THUMB - 1; ty >= 0; ty--) {
    for (int tx = 0; tx < THUMB; tx++) {
      int sx = tx * f, sy = ty * f;
      int dx = sx + f / 2 - CX, dy = sy + f / 2 - CY;
      uint8_t *p = &line[tx * 3];
      if (!RECT && dx * dx + dy * dy > rr * rr) { p[0] = ob; p[1] = og; p[2] = orr; continue; }
      uint32_t r = 0, g = 0, b = 0;
      for (int k = 0; k < n; k++) {
        uint16_t c = _c->readPixel(sx + k % f, sy + k / f);   // RGB565
        r += ((c >> 11) & 0x1F) * 255 / 31;
        g += ((c >> 5) & 0x3F) * 255 / 63;
        b += (c & 0x1F) * 255 / 31;
      }
      p[0] = b / n; p[1] = g / n; p[2] = r / n;   // BMP: B, G, R
    }
    row(ty, line, ud);
  }
}

// --- Analog klassisch (Baustufe 1) ---
void ClockFace::drawClassic(const tm &t, int ms, const String &info) {
  auto &g = *_c;
  const Theme &th = _theme;

  band(119, 114, th.ring);

  for (int i = 0; i < 60; i++) {
    bool hour = (i % 5) == 0;
    float x0, y0, x1, y1;
    polarF(i * 6.0f, hour ? 96 : 104, x0, y0);
    polarF(i * 6.0f, 110, x1, y1);
    float w = s(hour ? 2.2f : 0.8f);
    g.drawWedgeLine(x0, y0, x1, y1, w, w, hour ? th.ticksHour : th.ticks);
  }

  setFont(&fonts::FreeSansBold12pt7b);
  g.setTextDatum(textdatum_t::middle_center);
  g.setTextColor(th.numbers);
  static const char *NUM[4] = {"12", "3", "6", "9"};
  for (int q = 0; q < 4; q++) {
    float x, y;
    polarF(q * 90.0f, q ? 80 : 78, x, y);
    g.drawString(NUM[q], x, y + (q & 1 ? s(1) : 0));
  }
  g.setTextSize(1.0f);

  infoLine(info, CY + s(45));

  float sec = t.tm_sec + ms / 1000.0f;
  float min = t.tm_min + sec / 60.0f;
  float hr  = (t.tm_hour % 12) + min / 60.0f;

  hand(hr * 30.0f,  58, 12, 4.5f, 2.5f, th.hourHand);
  hand(min * 6.0f,  88, 14, 3.5f, 1.5f, th.minuteHand);
  hand(sec * 6.0f,  98, 22, 1.2f, 1.0f, th.secondHand);

  g.fillCircle(CX, CY, s(6), th.center);
  g.fillCircle(CX, CY, s(2), th.background);
}

// --- Analog modern: keine Ziffern, Balken-Indizes, Sekunden-Fortschrittsring ---
void ClockFace::drawModern(const tm &t, int ms, const String &info) {
  auto &g = *_c;
  const Theme &th = _theme;

  float sec = t.tm_sec + ms / 1000.0f;
  float min = t.tm_min + sec / 60.0f;
  float hr  = (t.tm_hour % 12) + min / 60.0f;

  // dünne Grundspur + Sekunden-Fortschritt (0 = 12 Uhr; fillArc: 0° = 3 Uhr)
  band(119, 117, th.ring);
  bandProgress(119, 115, sec * 6.0f, th.secondHand);

  for (int i = 0; i < 12; i++) {
    float x0, y0, x1, y1;
    bool main = (i % 3) == 0;
    polarF(i * 30.0f, main ? 84 : 96, x0, y0);
    polarF(i * 30.0f, 106, x1, y1);
    g.drawWideLine(x0, y0, x1, y1, s(main ? 3.5f : 2.0f), main ? th.ticksHour : th.ticks);
  }

  // Datum unten, Statuszeile hat Vorrang
  if (info.length()) {
    infoLine(info, CY + s(52));
  } else {
    char buf[12];
    snprintf(buf, sizeof(buf), "%s %d", WD[t.tm_wday % 7], t.tm_mday);
    fitText(buf, CX, CY + s(52), s(80), &fonts::FreeSansBold9pt7b, th.numbers);
  }

  float x, y;
  polar(hr * 30.0f, s(56), x, y);
  g.drawWideLine(CX, CY, x, y, s(5.0f), th.hourHand);
  polar(min * 6.0f, s(86), x, y);
  g.drawWideLine(CX, CY, x, y, s(3.5f), th.minuteHand);

  float tx, ty;
  polar(sec * 6.0f, s(100), x, y);
  polar(sec * 6.0f + 180.0f, s(20), tx, ty);
  g.drawWideLine(tx, ty, x, y, s(1.0f), th.secondHand);
  g.fillSmoothCircle(tx, ty, s(3.5f), th.secondHand);

  g.fillSmoothCircle(CX, CY, s(7), th.center);
  g.fillSmoothCircle(CX, CY, s(3), th.background);
}

// --- Analog Luxus: Lünette, Dreieck bei 12, Balken bei 6/9, Datumsfenster bei 3,
//     runde Indizes, Stundenzeiger mit Ring ---
void ClockFace::drawLuxury(const tm &t, int ms, const String &info) {
  auto &g = *_c;
  const Theme &th = _theme;

  // Lünette mit 5-Minuten-Strichen und Dreieck bei 12
  band(119, 106, th.ring);
  for (int i = 1; i < 12; i++) {
    float x0, y0, x1, y1;
    polarF(i * 30.0f, 108, x0, y0);
    polarF(i * 30.0f, 117, x1, y1);
    g.drawWideLine(x0, y0, x1, y1, s(1.5f), th.ticks);
  }
  // kleines Dreieck über der Mitte (Spitze nach unten)
  g.fillTriangle(CX - s(7), CY - s(13), CX + s(7), CY - s(13), CX, CY - s(3), th.center);

  // Minutenspur
  for (int i = 0; i < 60; i++) {
    if (i % 5 == 0) continue;
    float x0, y0, x1, y1;
    polarF(i * 6.0f, 99, x0, y0);
    polarF(i * 6.0f, 103, x1, y1);
    if (S > 1.2f) g.drawWideLine(x0, y0, x1, y1, s(0.7f), th.ticks);
    else          g.drawLine(x0, y0, x1, y1, th.ticks);
  }

  // Stunden-Indizes
  uint32_t idx = th.ticksHour;
  uint32_t edge = mix(th.ticksHour, th.background, 0.5f);
  for (int h = 0; h < 12; h++) {
    float a = h * 30.0f;
    if (h == 0) {                       // Dreieck mit Spitze zur Mitte
      float lx, ly, rx, ry, px, py;
      polarF(a - 6.0f, 100, lx, ly);
      polarF(a + 6.0f, 100, rx, ry);
      polarF(a, 74, px, py);
      g.fillTriangle(lx, ly, rx, ry, px, py, idx);
    } else if (h == 3) {                // Datumsfenster
      float fx, fy;
      polarF(90, 70, fx, fy);
      int wx = fx, wy = fy;
      g.fillRect(wx - s(15), wy - s(11), s(30), s(22), th.numbers);
      g.drawRect(wx - s(16), wy - s(12), s(32), s(24), edge);
      char d[4];
      snprintf(d, sizeof(d), "%d", t.tm_mday);
      fitText(d, wx, wy + s(1), s(26), &fonts::FreeSansBold9pt7b, contrastText(th.numbers));
    } else if (h == 6 || h == 9) {      // Balken
      float x0, y0, x1, y1;
      polarF(a, 74, x0, y0);
      polarF(a, 98, x1, y1);
      g.drawWideLine(x0, y0, x1, y1, s(4.5f), idx);
    } else {                            // runde Indizes
      float x, y;
      polarF(a, 88, x, y);
      g.fillSmoothCircle(x, y, s(7), edge);
      g.fillSmoothCircle(x, y, s(5.5f), idx);
    }
  }

  infoLine(info, CY + s(44));

  float sec = t.tm_sec + ms / 1000.0f;
  float min = t.tm_min + sec / 60.0f;
  float hr  = (t.tm_hour % 12) + min / 60.0f;

  // Stundenzeiger: Schaft, Ring, kurze Spitze
  float ha = hr * 30.0f, x, y;
  hand(ha, 34, 10, 3.5f, 3.0f, th.hourHand);
  polar(ha, s(42), x, y);
  g.fillSmoothCircle(x, y, s(10), th.hourHand);
  g.fillSmoothCircle(x, y, s(6), th.background);
  hand(ha, 62, -50, 3.0f, 0.5f, th.hourHand);

  // Minutenzeiger: Schwertform
  hand(min * 6.0f, 92, 12, 4.0f, 1.0f, th.minuteHand);

  // Sekundenzeiger mit Leuchtpunkt
  float sa = sec * 6.0f;
  hand(sa, 100, 24, 1.0f, 1.0f, th.secondHand);
  polar(sa, s(70), x, y);
  g.fillSmoothCircle(x, y, s(5), th.secondHand);
  g.fillSmoothCircle(x, y, s(3), th.ticksHour);

  g.fillSmoothCircle(CX, CY, s(6), th.center);
  g.fillSmoothCircle(CX, CY, s(2), th.background);
}

// --- Digital hh:mm, Datum, Sekunden als Ring ---
void ClockFace::drawDigital(const tm &t, int ms, const String &info) {
  auto &g = *_c;
  const Theme &th = _theme;

  float sec = t.tm_sec + ms / 1000.0f;
  band(119, 116, th.ring);
  bandProgress(119, 114, sec * 6.0f, th.secondHand);

  char buf[8];
  setFont(&fonts::Font7, 1.3f);
  g.setTextDatum(textdatum_t::middle_center);
  int y = CY - s(4);
  // Stunden und Minuten getrennt, damit sie eigene Farben haben können
  snprintf(buf, sizeof(buf), "%02d", t.tm_hour);
  int wHH = g.textWidth(buf);
  int wCol = g.textWidth(":");
  int total = wHH * 2 + wCol;
  int x0 = CX - total / 2;
  g.setTextDatum(textdatum_t::middle_left);
  g.setTextColor(th.hourHand);
  g.drawString(buf, x0, y);
  if (ms < 500) {
    g.setTextColor(th.secondHand);
    g.drawString(":", x0 + wHH, y);
  }
  snprintf(buf, sizeof(buf), "%02d", t.tm_min);
  g.setTextColor(th.minuteHand);
  g.drawString(buf, x0 + wHH + wCol, y);
  g.setTextSize(1.0f);

  char d[16];
  snprintf(d, sizeof(d), "%s %02d.%02d.", WD[t.tm_wday % 7], t.tm_mday, t.tm_mon + 1);
  fitText(d, CX, CY - s(62), s(140), &fonts::FreeSansBold9pt7b, th.numbers);

  if (info.length()) infoLine(info, CY + s(58));
}

// --- Digital hh / mm / ss untereinander ---
void ClockFace::drawStacked(const tm &t, const String &info) {
  auto &g = *_c;
  const Theme &th = _theme;

  band(119, 116, th.ring);

  // Mit Statuszeile rückt alles etwas nach oben, damit unten Platz bleibt.
  bool hasInfo = info.length() > 0;
  int yH = s(hasInfo ? 50 : 56), yM = s(hasInfo ? 108 : 120), yS = s(hasInfo ? 162 : 180);

  char buf[4];
  g.setTextDatum(textdatum_t::middle_center);

  setFont(&fonts::Font7, hasInfo ? 1.05f : 1.15f);
  snprintf(buf, sizeof(buf), "%02d", t.tm_hour);
  g.setTextColor(th.hourHand);
  g.drawString(buf, CX, yH);

  snprintf(buf, sizeof(buf), "%02d", t.tm_min);
  g.setTextColor(th.minuteHand);
  g.drawString(buf, CX, yM);

  setFont(&fonts::Font7, hasInfo ? 0.8f : 0.9f);
  snprintf(buf, sizeof(buf), "%02d", t.tm_sec);
  g.setTextColor(th.secondHand);
  g.drawString(buf, CX, yS);
  g.setTextSize(1.0f);

  // feine Trennlinien
  g.fillRect(CX - s(30), (yH + yM) / 2, s(60), S > 1.2f ? 2 : 1, th.ticks);
  g.fillRect(CX - s(30), (yM + yS) / 2 + s(2), s(60), S > 1.2f ? 2 : 1, th.ticks);

  if (hasInfo) infoLine(info, s(206));
}

// --- Unix-Timestamp ---
void ClockFace::drawTimestamp(const tm &t, time_t epoch, const String &info) {
  auto &g = *_c;
  const Theme &th = _theme;

  band(119, 116, th.ring);

  fitText("UNIX TIME", CX, CY - s(46), s(120), &fonts::FreeSansBold9pt7b, th.ticks);

  char buf[24];
  snprintf(buf, sizeof(buf), "%lld", (long long)epoch);
  // Die letzten drei Stellen (ändern sich laufend) in Sekundenfarbe
  String str(buf);
  String head = str.substring(0, str.length() > 3 ? str.length() - 3 : 0);
  String tail = str.substring(head.length());
  setFont(&fonts::FreeSansBold18pt7b);
  float base = g.getTextSizeX();
  int wh = g.textWidth(head), wt = g.textWidth(tail);
  float maxW = s(212);
  float sc = (wh + wt) > maxW ? maxW / (wh + wt) : 1.0f;
  g.setTextSize(base * sc);
  wh = g.textWidth(head);
  wt = g.textWidth(tail);
  int x0 = CX - (wh + wt) / 2;
  g.setTextDatum(textdatum_t::middle_left);
  g.setTextColor(th.numbers);
  g.drawString(head, x0, CY);
  g.setTextColor(th.secondHand);
  g.drawString(tail, x0 + wh, CY);
  g.setTextSize(1.0f);

  strftime(buf, sizeof(buf), "%Y-%m-%d", &t);
  fitText(buf, CX, CY + s(38), s(140), &fonts::Font2, th.minuteHand);
  strftime(buf, sizeof(buf), "%H:%M:%S", &t);
  fitText(buf, CX, CY + s(56), s(140), &fonts::Font2, th.hourHand);

  if (info.length()) infoLine(info, CY + s(80));
}

// --------------------------- Button-Seiten ---------------------------------

// Mittelpunkte der runden Buttons (oben, rechts, unten, links) relativ zur Mitte, 240er-Maß
static const int LEFT_POS[4][2] = {{0, -72}, {72, 0}, {0, 72}, {-72, 0}};
static constexpr int LEFT_R = 40;
static constexpr int PIE_INNER = 34;

// Eckige Displays: Startwinkel (0 = 12 Uhr, im Uhrzeigersinn) der Tortenstücke.
// Links um 45° gedreht: oben 10:30-1:30, rechts 1:30-4:30, unten 4:30-7:30, links 7:30-10:30.
static float rectStart(bool left, int q) { return q * 90.0f - (left ? 45.0f : 0.0f); }

static float clockAngle(int x, int y) {   // 0 = 12 Uhr, im Uhrzeigersinn, 0..360
  float a = atan2f(x - CX, CY - y) / DEG2RAD;
  return a < 0 ? a + 360.0f : a;
}

int ClockFace::hitTest(bool left, int x, int y) {
  if (RECT) {
    int dx = x - CX, dy = y - CY;
    const float ri = s(PIE_INNER - 4);
    if (dx * dx + dy * dy < ri * ri) return -1;
    float a = fmodf(clockAngle(x, y) + (left ? 45.0f : 0.0f), 360.0f);
    return (left ? 0 : 4) + ((int)(a / 90.0f) & 3);
  }
  if (left) {
    const float rr = s(LEFT_R + 8);
    for (int i = 0; i < 4; i++) {
      float dx = x - (CX + s(LEFT_POS[i][0])), dy = y - (CY + s(LEFT_POS[i][1]));
      if (dx * dx + dy * dy <= rr * rr) return i;
    }
    return -1;
  }
  int dx = x - CX, dy = y - CY;
  const float ri = s(PIE_INNER - 4);
  if (dx * dx + dy * dy < ri * ri) return -1;
  float a = atan2f(dy, dx) / DEG2RAD;   // 0° = 3 Uhr, im Uhrzeigersinn (Bildschirm)
  if (a < 0) a += 360.0f;
  if (a >= 270.0f) return 4;            // 12-3 Uhr
  if (a < 90.0f)   return 5;            // 3-6 Uhr
  if (a < 180.0f)  return 6;            // 6-9 Uhr
  return 7;                             // 9-12 Uhr
}

float ClockFace::faderValue(bool left, int idx, int x, int y) {
  if (RECT) {
    int q = idx - (left ? 0 : 4);
    if (q < 0 || q > 3) return 0;
    float rel = clockAngle(x, y) - rectStart(left, q);
    while (rel < -135) rel += 360;
    while (rel >= 225) rel -= 360;
    return constrain(rel / 90.0f, 0.0f, 1.0f);
  }
  if (left) {
    if (idx < 0 || idx > 3) return 0;
    float cy = CY + s(LEFT_POS[idx][1]), r = s(LEFT_R - 4);
    return constrain((cy + r - y) / (2 * r), 0.0f, 1.0f);
  }
  static const float START[4] = {270, 0, 90, 180};
  if (idx < 4 || idx > 7) return 0;
  float a = atan2f(y - CY, x - CX) / DEG2RAD;    // 0° = 3 Uhr, im Uhrzeigersinn
  float rel = a - START[idx - 4];
  while (rel < -135) rel += 360;
  while (rel >= 225) rel -= 360;
  return constrain(rel / 90.0f, 0.0f, 1.0f);
}

// Farbe eines Buttons: gedrückt heller, unbelegt blass, "aus" gedämpft
static uint32_t buttonColor(const ButtonView &b, bool pressed, uint32_t bg) {
  uint32_t c = pressed ? mix(b.color, C_WHITE, 0.45f) : b.color;
  if (!b.active)  return mix(c, bg, 0.55f);
  if (b.dim)      return mix(c, bg, 0.6f);
  return c;
}

void ClockFace::drawButtons(bool left, const ButtonView *buttons, int pressed, const tm &t,
                            const String &status, uint32_t statusColor) {
  if (!_c) return;
  auto &g = *_c;
  const Theme &th = _theme;
  g.fillScreen(th.background);
  const float lr = s(LEFT_R);

  // Beschriftung, darunter optional der Zustand
  auto labels = [&](const ButtonView &b, int x, int y, int maxW, uint32_t c) {
    uint32_t tc = contrastText(c);
    if (b.sub.length()) {
      fitText(b.label, x, y - s(9), maxW, &fonts::FreeSansBold9pt7b, tc);
      fitText(b.sub, x, y + s(11), maxW, &fonts::Font2, tc);
    } else {
      fitText(b.label, x, y + s(1), maxW, &fonts::FreeSansBold12pt7b, tc);
    }
  };

  if (RECT) {
    // Tortenstücke bis in die Ecken (Fader: im Uhrzeigersinn bis zum Wert gefüllt)
    const int first = left ? 0 : 4;
    const float inset = s(1);
    uint32_t cols[4];
    for (int q = 0; q < 4; q++) {
      const ButtonView &b = buttons[first + q];
      float a0 = rectStart(left, q);
      uint32_t c = buttonColor(b, pressed == first + q, th.background);
      if (b.level >= 0) {
        uint32_t empty = mix(b.color, th.background, 0.72f);
        rectSector(g, a0, a0 + 90, inset, empty);
        if (b.level > 0.005f) rectSector(g, a0, a0 + 90 * b.level, inset, b.color);
        c = b.level >= 0.5f ? b.color : empty;
      } else {
        rectSector(g, a0, a0 + 90, inset, c);
      }
      cols[q] = c;
    }
    g.fillSmoothCircle(CX, CY, s(PIE_INNER), th.background);
    // Fugen: links die Diagonalen, rechts Senkrechte und Waagerechte
    if (left) {
      g.drawWideLine(0, 0, DW - 1, DH - 1, s(3.0f), th.background);
      g.drawWideLine(DW - 1, 0, 0, DH - 1, s(3.0f), th.background);
    } else {
      g.drawWideLine(CX, 0, CX, DH - 1, s(3.0f), th.background);
      g.drawWideLine(0, CY, DW - 1, CY, s(3.0f), th.background);
    }
    for (int q = 0; q < 4; q++) {
      float x, y;
      polar(rectStart(left, q) + 45.0f, s(left ? 76 : 88), x, y);
      labels(buttons[first + q], x, y, s(left ? 96 : 84), cols[q]);
    }
  } else if (left) {
    for (int i = 0; i < 4; i++) {
      const ButtonView &b = buttons[i];
      int x = CX + s(LEFT_POS[i][0]), y = CY + s(LEFT_POS[i][1]);
      uint32_t c = buttonColor(b, pressed == i, th.background);
      if (b.level >= 0) {
        // Fader: Kreis wie ein Glas, von unten bis zum Wert gefüllt
        uint32_t full = mix(b.color, C_WHITE, pressed == i ? 0.3f : 0.0f);
        uint32_t empty = mix(b.color, th.background, 0.72f);
        g.fillSmoothCircle(x, y, lr, empty);
        int top = y + lr - (int)(2 * lr * b.level + 0.5f);
        g.setClipRect(x - lr - 1, top, 2 * lr + 3, y + lr - top + 2);
        g.fillSmoothCircle(x, y, lr, full);
        g.clearClipRect();
        g.drawCircle(x, y, lr, full);
        c = b.level >= 0.5f ? full : empty;
      } else {
        g.fillSmoothCircle(x, y, lr, c);
        if (pressed == i) g.fillArc(x, y, lr, lr - s(3), 0, 360, C_WHITE);
      }
      labels(b, x, y, s(LEFT_R * 2 - 16), c);
    }
  } else {
    // Viertel: fillArc-Winkel 0° = 3 Uhr, im Uhrzeigersinn
    static const float START[4] = {270, 0, 90, 180};
    uint32_t cols[4];
    for (int q = 0; q < 4; q++) {
      const ButtonView &b = buttons[4 + q];
      uint32_t c = buttonColor(b, pressed == 4 + q, th.background);
      if (b.level >= 0) {
        // Fader: Bogen im Uhrzeigersinn bis zum Wert gefüllt
        uint32_t empty = mix(b.color, th.background, 0.72f);
        g.fillArc(CX, CY, s(119), s(PIE_INNER), START[q], START[q] + 90, empty);
        if (b.level > 0.005f)
          g.fillArc(CX, CY, s(119), s(PIE_INNER), START[q], START[q] + 90 * b.level, b.color);
        c = b.level >= 0.5f ? b.color : empty;
      } else {
        g.fillArc(CX, CY, s(119), s(PIE_INNER), START[q], START[q] + 90, c);
      }
      cols[q] = c;
    }
    // Fugen zwischen den Stücken
    g.drawWideLine(CX, 0, CX, DW - 1, s(3.0f), th.background);
    g.drawWideLine(0, CY, DW - 1, CY, s(3.0f), th.background);
    for (int q = 0; q < 4; q++) {
      float x, y;
      polar(45.0f + q * 90.0f, s(78), x, y);
      labels(buttons[4 + q], x, y, s(66), cols[q]);
    }
  }

  // Mitte: Uhrzeit oder Rückmeldung
  if (status.length()) {
    fitText(status, CX, CY, s(58), &fonts::FreeSansBold9pt7b, statusColor);
  } else {
    char buf[8];
    snprintf(buf, sizeof(buf), "%02d:%02d", t.tm_hour, t.tm_min);
    fitText(buf, CX, CY, s(56), &fonts::FreeSansBold9pt7b, th.numbers);
  }
  push();
}

// ---------------------------------------------------------------------------

void ClockFace::drawMessage(const String &title, const String &l1, const String &l2,
                            const String &l3, const String &l4) {
  if (!_c) return;
  auto &g = *_c;
  g.fillScreen(_theme.background);
  band(119, 114, _theme.ring);
  g.setTextDatum(textdatum_t::middle_center);

  setFont(&fonts::FreeSansBold9pt7b);
  g.setTextColor(_theme.secondHand);
  g.drawString(title, CX, s(62));

  setFont(&fonts::Font2);
  g.setTextColor(_theme.numbers);
  const String *lines[] = {&l1, &l2, &l3, &l4};
  float y = s(98);
  for (auto *l : lines) {
    if (l->length()) g.drawString(*l, CX, y);
    y += s(22);
  }
  g.setTextSize(1.0f);
  push();
}
