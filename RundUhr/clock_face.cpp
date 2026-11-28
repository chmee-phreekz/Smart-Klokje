#include "clock_face.h"
#include <math.h>

static constexpr int   CX = 120, CY = 120;
static constexpr float DEG2RAD = 0.01745329252f;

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

bool ClockFace::begin() {
  // 16-Bit-Puffer (115 KB). Falls zu wenig RAM frei ist: 8-Bit-Puffer (58 KB).
  _canvas.setColorDepth(16);
  _useCanvas = _canvas.createSprite(240, 240) != nullptr;
  if (!_useCanvas) {
    _canvas.setColorDepth(8);
    _useCanvas = _canvas.createSprite(240, 240) != nullptr;
  }
  Serial.printf("[Display] Puffer: %s\n",
                _useCanvas ? (_canvas.getColorDepth() == 16 ? "16 Bit" : "8 Bit") : "keiner");
  return _useCanvas;
}

void ClockFace::push() {
  if (_useCanvas) _canvas.pushSprite(0, 0);
}

void ClockFace::hand(float angleDeg, float len, float tail, float wBase, float wTip, uint32_t color) {
  float a = (angleDeg - 90.0f) * DEG2RAD;
  float c = cosf(a), s = sinf(a);
  _canvas.drawWedgeLine(CX - c * tail, CY - s * tail, CX + c * len, CY + s * len,
                        wBase, wTip, color);
}

// Text zentriert ausgeben, bei Bedarf verkleinert, damit er in maxW passt.
void ClockFace::fitText(const String &s, int x, int y, int maxW, const lgfx::IFont *font,
                        uint32_t color) {
  auto &g = _canvas;
  g.setFont(font);
  g.setTextSize(1.0f);
  int w = g.textWidth(s);
  if (w > maxW && w > 0) g.setTextSize((float)maxW / w);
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
    fitText(info, CX, y, 150, &fonts::Font2, _theme.ticks);
    return;
  }
  fitText(info.substring(0, nl), CX, y - 8, 150, &fonts::Font2, _theme.ticks);
  fitText(info.substring(nl + 1), CX, y + 8, 150, &fonts::Font2, _theme.ticks);
}

// ---------------------------------------------------------------------------

void ClockFace::drawClock(const tm &t, time_t epoch, int ms, const String &info) {
  _canvas.fillScreen(_theme.background);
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

  uint8_t keep = _design;
  _design = design < DESIGN_COUNT ? design : DESIGN_CLASSIC;
  _canvas.fillScreen(_theme.background);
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
  for (int ty = THUMB - 1; ty >= 0; ty--) {
    for (int tx = 0; tx < THUMB; tx++) {
      int sx = tx * 2, sy = ty * 2;
      int dx = sx + 1 - CX, dy = sy + 1 - CY;
      uint8_t *p = &line[tx * 3];
      if (dx * dx + dy * dy > 119 * 119) { p[0] = ob; p[1] = og; p[2] = orr; continue; }
      uint32_t r = 0, g = 0, b = 0;
      for (int k = 0; k < 4; k++) {
        uint16_t c = _canvas.readPixel(sx + (k & 1), sy + (k >> 1));   // RGB565
        r += ((c >> 11) & 0x1F) * 255 / 31;
        g += ((c >> 5) & 0x3F) * 255 / 63;
        b += (c & 0x1F) * 255 / 31;
      }
      p[0] = b / 4; p[1] = g / 4; p[2] = r / 4;   // BMP: B, G, R
    }
    row(ty, line, ud);
  }
}

// --- Analog klassisch (Baustufe 1) ---
void ClockFace::drawClassic(const tm &t, int ms, const String &info) {
  auto &g = _canvas;
  const Theme &th = _theme;

  g.fillArc(CX, CY, 119, 114, 0, 360, th.ring);

  for (int i = 0; i < 60; i++) {
    float a = (i * 6 - 90) * DEG2RAD;
    float c = cosf(a), s = sinf(a);
    bool hour = (i % 5) == 0;
    float r0 = hour ? 96 : 104, r1 = 110;
    float w  = hour ? 2.2f : 0.8f;
    g.drawWedgeLine(CX + c * r0, CY + s * r0, CX + c * r1, CY + s * r1, w, w,
                    hour ? th.ticksHour : th.ticks);
  }

  g.setFont(&fonts::FreeSansBold12pt7b);
  g.setTextSize(1.0f);
  g.setTextDatum(textdatum_t::middle_center);
  g.setTextColor(th.numbers);
  g.drawString("12", CX, CY - 78);
  g.drawString("3",  CX + 80, CY + 1);
  g.drawString("6",  CX, CY + 80);
  g.drawString("9",  CX - 80, CY + 1);

  infoLine(info, CY + 45);

  float sec = t.tm_sec + ms / 1000.0f;
  float min = t.tm_min + sec / 60.0f;
  float hr  = (t.tm_hour % 12) + min / 60.0f;

  hand(hr * 30.0f,  58, 12, 4.5f, 2.5f, th.hourHand);
  hand(min * 6.0f,  88, 14, 3.5f, 1.5f, th.minuteHand);
  hand(sec * 6.0f,  98, 22, 1.2f, 1.0f, th.secondHand);

  g.fillCircle(CX, CY, 6, th.center);
  g.fillCircle(CX, CY, 2, th.background);
}

// --- Analog modern: keine Ziffern, Balken-Indizes, Sekunden-Fortschrittsring ---
void ClockFace::drawModern(const tm &t, int ms, const String &info) {
  auto &g = _canvas;
  const Theme &th = _theme;

  float sec = t.tm_sec + ms / 1000.0f;
  float min = t.tm_min + sec / 60.0f;
  float hr  = (t.tm_hour % 12) + min / 60.0f;

  // dünne Grundspur + Sekunden-Fortschritt (0 = 12 Uhr; fillArc: 0° = 3 Uhr)
  g.fillArc(CX, CY, 119, 117, 0, 360, th.ring);
  if (sec > 0.05f) g.fillArc(CX, CY, 119, 115, 270, 270 + sec * 6.0f, th.secondHand);

  for (int i = 0; i < 12; i++) {
    float x0, y0, x1, y1;
    bool main = (i % 3) == 0;
    polar(i * 30.0f, main ? 84 : 96, x0, y0);
    polar(i * 30.0f, 106, x1, y1);
    g.drawWideLine(x0, y0, x1, y1, main ? 3.5f : 2.0f, main ? th.ticksHour : th.ticks);
  }

  // Datum unten, Statuszeile hat Vorrang
  if (info.length()) {
    infoLine(info, CY + 52);
  } else {
    char buf[12];
    snprintf(buf, sizeof(buf), "%s %d", WD[t.tm_wday % 7], t.tm_mday);
    fitText(buf, CX, CY + 52, 80, &fonts::FreeSansBold9pt7b, th.numbers);
  }

  float x, y;
  polar(hr * 30.0f, 56, x, y);
  g.drawWideLine(CX, CY, x, y, 5.0f, th.hourHand);
  polar(min * 6.0f, 86, x, y);
  g.drawWideLine(CX, CY, x, y, 3.5f, th.minuteHand);

  float tx, ty;
  polar(sec * 6.0f, 100, x, y);
  polar(sec * 6.0f + 180.0f, 20, tx, ty);
  g.drawWideLine(tx, ty, x, y, 1.0f, th.secondHand);
  g.fillSmoothCircle(tx, ty, 3.5f, th.secondHand);

  g.fillSmoothCircle(CX, CY, 7, th.center);
  g.fillSmoothCircle(CX, CY, 3, th.background);
}

// --- Analog Luxus: Lünette, Dreieck bei 12, Balken bei 6/9, Datumsfenster bei 3,
//     runde Indizes, Stundenzeiger mit Ring ---
void ClockFace::drawLuxury(const tm &t, int ms, const String &info) {
  auto &g = _canvas;
  const Theme &th = _theme;

  // Lünette mit 5-Minuten-Strichen und Dreieck bei 12
  g.fillArc(CX, CY, 119, 106, 0, 360, th.ring);
  for (int i = 1; i < 12; i++) {
    float x0, y0, x1, y1;
    polar(i * 30.0f, 108, x0, y0);
    polar(i * 30.0f, 117, x1, y1);
    g.drawWideLine(x0, y0, x1, y1, 1.5f, th.ticks);
  }
  g.fillTriangle(CX - 7, 107, CX + 7, 107, CX, 117, th.center);

  // Minutenspur
  for (int i = 0; i < 60; i++) {
    if (i % 5 == 0) continue;
    float x0, y0, x1, y1;
    polar(i * 6.0f, 99, x0, y0);
    polar(i * 6.0f, 103, x1, y1);
    g.drawLine(x0, y0, x1, y1, th.ticks);
  }

  // Stunden-Indizes
  uint32_t idx = th.ticksHour;
  uint32_t edge = mix(th.ticksHour, th.background, 0.5f);
  for (int h = 0; h < 12; h++) {
    float a = h * 30.0f;
    if (h == 0) {                       // Dreieck mit Spitze zur Mitte
      float lx, ly, rx, ry, px, py;
      polar(a - 6.0f, 100, lx, ly);
      polar(a + 6.0f, 100, rx, ry);
      polar(a, 74, px, py);
      g.fillTriangle(lx, ly, rx, ry, px, py, idx);
    } else if (h == 3) {                // Datumsfenster
      int wx = CX + 70, wy = CY;
      g.fillRect(wx - 15, wy - 11, 30, 22, th.numbers);
      g.drawRect(wx - 16, wy - 12, 32, 24, edge);
      char d[4];
      snprintf(d, sizeof(d), "%d", t.tm_mday);
      fitText(d, wx, wy + 1, 26, &fonts::FreeSansBold9pt7b, contrastText(th.numbers));
    } else if (h == 6 || h == 9) {      // Balken
      float x0, y0, x1, y1;
      polar(a, 74, x0, y0);
      polar(a, 98, x1, y1);
      g.drawWideLine(x0, y0, x1, y1, 4.5f, idx);
    } else {                            // runde Indizes
      float x, y;
      polar(a, 88, x, y);
      g.fillSmoothCircle(x, y, 7, edge);
      g.fillSmoothCircle(x, y, 5.5f, idx);
    }
  }

  infoLine(info, CY + 44);

  float sec = t.tm_sec + ms / 1000.0f;
  float min = t.tm_min + sec / 60.0f;
  float hr  = (t.tm_hour % 12) + min / 60.0f;

  // Stundenzeiger: Schaft, Ring, kurze Spitze
  float ha = hr * 30.0f, x, y;
  hand(ha, 34, 10, 3.5f, 3.0f, th.hourHand);
  polar(ha, 42, x, y);
  g.fillSmoothCircle(x, y, 10, th.hourHand);
  g.fillSmoothCircle(x, y, 6, th.background);
  hand(ha, 62, -50, 3.0f, 0.5f, th.hourHand);

  // Minutenzeiger: Schwertform
  hand(min * 6.0f, 92, 12, 4.0f, 1.0f, th.minuteHand);

  // Sekundenzeiger mit Leuchtpunkt
  float sa = sec * 6.0f;
  hand(sa, 100, 24, 1.0f, 1.0f, th.secondHand);
  polar(sa, 70, x, y);
  g.fillSmoothCircle(x, y, 5, th.secondHand);
  g.fillSmoothCircle(x, y, 3, th.ticksHour);

  g.fillSmoothCircle(CX, CY, 6, th.center);
  g.fillSmoothCircle(CX, CY, 2, th.background);
}

// --- Digital hh:mm, Datum, Sekunden als Ring ---
void ClockFace::drawDigital(const tm &t, int ms, const String &info) {
  auto &g = _canvas;
  const Theme &th = _theme;

  float sec = t.tm_sec + ms / 1000.0f;
  g.fillArc(CX, CY, 119, 116, 0, 360, th.ring);
  if (sec > 0.05f) g.fillArc(CX, CY, 119, 114, 270, 270 + sec * 6.0f, th.secondHand);

  char buf[8];
  g.setFont(&fonts::Font7);
  g.setTextSize(1.3f);
  g.setTextDatum(textdatum_t::middle_center);
  int y = CY - 4;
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
  fitText(d, CX, CY - 62, 140, &fonts::FreeSansBold9pt7b, th.numbers);

  if (info.length()) infoLine(info, CY + 58);
}

// --- Digital hh / mm / ss untereinander ---
void ClockFace::drawStacked(const tm &t, const String &info) {
  auto &g = _canvas;
  const Theme &th = _theme;

  g.fillArc(CX, CY, 119, 116, 0, 360, th.ring);

  // Mit Statuszeile rückt alles etwas nach oben, damit unten Platz bleibt.
  bool hasInfo = info.length() > 0;
  int yH = hasInfo ? 50 : 56, yM = hasInfo ? 108 : 120, yS = hasInfo ? 162 : 180;

  char buf[4];
  g.setFont(&fonts::Font7);
  g.setTextDatum(textdatum_t::middle_center);

  g.setTextSize(hasInfo ? 1.05f : 1.15f);
  snprintf(buf, sizeof(buf), "%02d", t.tm_hour);
  g.setTextColor(th.hourHand);
  g.drawString(buf, CX, yH);

  snprintf(buf, sizeof(buf), "%02d", t.tm_min);
  g.setTextColor(th.minuteHand);
  g.drawString(buf, CX, yM);

  g.setTextSize(hasInfo ? 0.8f : 0.9f);
  snprintf(buf, sizeof(buf), "%02d", t.tm_sec);
  g.setTextColor(th.secondHand);
  g.drawString(buf, CX, yS);
  g.setTextSize(1.0f);

  // feine Trennlinien
  g.drawFastHLine(CX - 30, (yH + yM) / 2, 60, th.ticks);
  g.drawFastHLine(CX - 30, (yM + yS) / 2 + 2, 60, th.ticks);

  if (hasInfo) infoLine(info, 206);
}

// --- Unix-Timestamp ---
void ClockFace::drawTimestamp(const tm &t, time_t epoch, const String &info) {
  auto &g = _canvas;
  const Theme &th = _theme;

  g.fillArc(CX, CY, 119, 116, 0, 360, th.ring);

  fitText("UNIX TIME", CX, CY - 46, 120, &fonts::FreeSansBold9pt7b, th.ticks);

  char buf[24];
  snprintf(buf, sizeof(buf), "%lld", (long long)epoch);
  // Die letzten drei Stellen (ändern sich laufend) in Sekundenfarbe
  String s(buf);
  String head = s.substring(0, s.length() > 3 ? s.length() - 3 : 0);
  String tail = s.substring(head.length());
  g.setFont(&fonts::FreeSansBold18pt7b);
  g.setTextSize(1.0f);
  int wh = g.textWidth(head), wt = g.textWidth(tail);
  float sc = (wh + wt) > 212 ? 212.0f / (wh + wt) : 1.0f;
  g.setTextSize(sc);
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
  fitText(buf, CX, CY + 38, 140, &fonts::Font2, th.minuteHand);
  strftime(buf, sizeof(buf), "%H:%M:%S", &t);
  fitText(buf, CX, CY + 56, 140, &fonts::Font2, th.hourHand);

  if (info.length()) infoLine(info, CY + 80);
}

// --------------------------- Button-Seiten ---------------------------------

static const int LEFT_POS[4][2] = {{CX, 48}, {192, CY}, {CX, 192}, {48, CY}};
static constexpr int LEFT_R = 40;
static constexpr int PIE_INNER = 34;

int ClockFace::hitTest(bool left, int x, int y) {
  if (left) {
    for (int i = 0; i < 4; i++) {
      int dx = x - LEFT_POS[i][0], dy = y - LEFT_POS[i][1];
      if (dx * dx + dy * dy <= (LEFT_R + 8) * (LEFT_R + 8)) return i;
    }
    return -1;
  }
  int dx = x - CX, dy = y - CY;
  if (dx * dx + dy * dy < (PIE_INNER - 4) * (PIE_INNER - 4)) return -1;
  float a = atan2f(dy, dx) / DEG2RAD;   // 0° = 3 Uhr, im Uhrzeigersinn (Bildschirm)
  if (a < 0) a += 360.0f;
  if (a >= 270.0f) return 4;            // 12-3 Uhr
  if (a < 90.0f)   return 5;            // 3-6 Uhr
  if (a < 180.0f)  return 6;            // 6-9 Uhr
  return 7;                             // 9-12 Uhr
}

void ClockFace::drawButtons(bool left, const ButtonCfg *buttons, int pressed, const tm &t,
                            const String &status, uint32_t statusColor) {
  auto &g = _canvas;
  const Theme &th = _theme;
  g.fillScreen(th.background);

  if (left) {
    for (int i = 0; i < 4; i++) {
      const ButtonCfg &b = buttons[i];
      uint32_t c = (pressed == i) ? mix(b.color, C_WHITE, 0.45f) : b.color;
      if (b.url.isEmpty()) c = mix(c, th.background, 0.55f);
      int x = LEFT_POS[i][0], y = LEFT_POS[i][1];
      g.fillSmoothCircle(x, y, LEFT_R, c);
      if (pressed == i) {
        g.fillArc(x, y, LEFT_R, LEFT_R - 3, 0, 360, C_WHITE);
      }
      fitText(b.label, x, y + 1, LEFT_R * 2 - 16, &fonts::FreeSansBold12pt7b, contrastText(c));
    }
  } else {
    // Viertel: fillArc-Winkel 0° = 3 Uhr, im Uhrzeigersinn
    static const float START[4] = {270, 0, 90, 180};
    for (int q = 0; q < 4; q++) {
      const ButtonCfg &b = buttons[4 + q];
      uint32_t c = (pressed == 4 + q) ? mix(b.color, C_WHITE, 0.45f) : b.color;
      if (b.url.isEmpty()) c = mix(c, th.background, 0.55f);
      g.fillArc(CX, CY, 119, PIE_INNER, START[q], START[q] + 90, c);
    }
    // Fugen zwischen den Stücken
    g.drawWideLine(CX, 0, CX, 239, 3.0f, th.background);
    g.drawWideLine(0, CY, 239, CY, 3.0f, th.background);
    for (int q = 0; q < 4; q++) {
      const ButtonCfg &b = buttons[4 + q];
      uint32_t c = (pressed == 4 + q) ? mix(b.color, C_WHITE, 0.45f) : b.color;
      if (b.url.isEmpty()) c = mix(c, th.background, 0.55f);
      float x, y;
      polar(45.0f + q * 90.0f, 78, x, y);
      fitText(b.label, x, y, 66, &fonts::FreeSansBold12pt7b, contrastText(c));
    }
  }

  // Mitte: Uhrzeit oder Rückmeldung
  if (status.length()) {
    fitText(status, CX, CY, 58, &fonts::FreeSansBold9pt7b, statusColor);
  } else {
    char buf[8];
    snprintf(buf, sizeof(buf), "%02d:%02d", t.tm_hour, t.tm_min);
    fitText(buf, CX, CY, 56, &fonts::FreeSansBold9pt7b, th.numbers);
  }
  push();
}

// ---------------------------------------------------------------------------

void ClockFace::drawMessage(const String &title, const String &l1, const String &l2,
                            const String &l3, const String &l4) {
  auto &g = _canvas;
  g.fillScreen(_theme.background);
  g.fillArc(CX, CY, 119, 114, 0, 360, _theme.ring);
  g.setTextDatum(textdatum_t::middle_center);
  g.setTextSize(1.0f);

  g.setFont(&fonts::FreeSansBold9pt7b);
  g.setTextColor(_theme.secondHand);
  g.drawString(title, CX, 62);

  g.setFont(&fonts::Font2);
  g.setTextColor(_theme.numbers);
  const String *lines[] = {&l1, &l2, &l3, &l4};
  int y = 98;
  for (auto *l : lines) {
    if (l->length()) g.drawString(*l, CX, y);
    y += 22;
  }
  push();
}
