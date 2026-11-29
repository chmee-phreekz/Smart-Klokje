#include "clock_face.h"
#include "font_aa.h"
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

// Pixel mit Deckkraft a (0..1) über das Vorhandene legen (Kantenglättung)
static void blendPixel(LGFX_Sprite &g, int x, int y, uint32_t c, float a) {
  if (a >= 0.996f) { g.drawPixel(x, y, c); return; }
  uint16_t p = g.readPixel(x, y);   // RGB565
  uint32_t old = ((((p >> 11) & 0x1F) * 255 / 31) << 16) | ((((p >> 5) & 0x3F) * 255 / 63) << 8) |
                 ((p & 0x1F) * 255 / 31);
  g.drawPixel(x, y, mix(old, c, a));
}

static inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

// Kantengeglätteter Ring-Bogen um (cx, cy) zwischen rIn und rOut (Pixel), von a0 bis a1
// (Grad, 0 = 12 Uhr, im Uhrzeigersinn; a1 darf > 360 sein). Ersetzt fillArc, das keine
// Kantenglättung kann. Rechnet ohne Winkelfunktionen pro Pixel (der C3 hat keine FPU).
static void smoothArc(LGFX_Sprite &g, float cx, float cy, float rOut, float rIn, float a0, float a1,
                      uint32_t color) {
  float span = a1 - a0;
  if (span <= 0.05f || rOut <= rIn) return;
  const bool full = span >= 359.95f, wide = span > 180.0f;
  const float t0 = a0 * DEG2RAD, t1 = a1 * DEG2RAD;
  const float e0x = sinf(t0), e0y = -cosf(t0), e1x = sinf(t1), e1y = -cosf(t1);
  const float ro2 = (rOut + 0.5f) * (rOut + 0.5f), ri2 = rIn > 0.5f ? (rIn - 0.5f) * (rIn - 0.5f) : -1;
  const float roIn2 = rOut > 0.5f ? (rOut - 0.5f) * (rOut - 0.5f) : 0, riOut2 = (rIn + 0.5f) * (rIn + 0.5f);
  const int W = g.width(), H = g.height();
  int y0 = max(0, (int)floorf(cy - rOut - 1)), y1 = min(H - 1, (int)ceilf(cy + rOut + 1));
  for (int y = y0; y <= y1; y++) {
    float dy = y - cy, dy2 = dy * dy;
    if (dy2 > ro2) continue;
    float xr = sqrtf(ro2 - dy2);
    float xh = (ri2 > 0 && dy2 < ri2) ? sqrtf(ri2 - dy2) - 1.0f : -1.0f;   // Loch innen
    int xa = max(0, (int)floorf(cx - xr)), xb = min(W - 1, (int)ceilf(cx + xr));
    for (int x = xa; x <= xb; x++) {
      float dx = x - cx;
      if (xh > 0 && fabsf(dx) < xh) {   // Loch überspringen
        int nx = (int)ceilf(cx + xh) - 1;
        if (nx > x) x = nx;
        continue;
      }
      float d2 = dx * dx + dy2;
      if (d2 > ro2 || d2 < ri2) continue;
      float cov = 1.0f;
      if (d2 > roIn2 || d2 < riOut2) {
        float d = sqrtf(d2);
        cov = fminf(clamp01(rOut + 0.5f - d), rIn > 0 ? clamp01(d - rIn + 0.5f) : 1.0f);
      }
      if (!full) {
        float d0 = e0x * dy - e0y * dx;      // > 0: im Uhrzeigersinn hinter der Startkante
        float d1 = e1y * dx - e1x * dy;      // > 0: vor der Endkante
        float da = wide ? fmaxf(d0, d1) : fminf(d0, d1);
        cov *= clamp01(da + 0.5f);
      }
      if (cov > 0.004f) blendPixel(g, x, y, color, cov);
    }
  }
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
  // geglättete Kanten an Anfang und Ende
  polar(a0, rectEdge(a0, inset), x0, y0);
  g.drawWideLine(CX, CY, lroundf(x0), lroundf(y0), 0.6f, color);
  polar(a1, rectEdge(a1, inset), x1, y1);
  g.drawWideLine(CX, CY, lroundf(x1), lroundf(y1), 0.6f, color);
}

// ---------------------------------------------------------------------------
// Kantengeglättete Schrift (font_aa.h, erzeugt mit tools/make_aa_fonts.py)
// Eigenes Zeichnen statt LovyanGFX-Fonts: die GFX-Schriften sind 1 Bit, werden krumm
// skaliert und kennen keine Umlaute; der VLW-Font von LovyanGFX legt jede Glyphe per alloca
// auf den Stack (Absturz in v2.21). Hier wird jede Glyphe in einen festen Puffer dekodiert
// und mit Flächenmittel auf die gewünschte Größe gebracht – nur Ganzzahl-Rechnung, weil der
// ESP32-C3 keine Gleitkomma-Einheit hat.
static uint8_t g_aaBuf[AA_MAXPIX];

static uint32_t utf8Next(const char *&p) {
  uint8_t c = *p++;
  if (c < 0x80) return c;
  if ((c & 0xE0) == 0xC0 && (*p & 0xC0) == 0x80) return ((c & 0x1F) << 6) | (*p++ & 0x3F);
  if ((c & 0xF0) == 0xE0 && (p[0] & 0xC0) == 0x80 && (p[1] & 0xC0) == 0x80) {
    uint32_t r = ((c & 0x0F) << 12) | ((p[0] & 0x3F) << 6) | (p[1] & 0x3F);
    p += 2;
    return r;
  }
  while ((*p & 0xC0) == 0x80) p++;   // unbekannte Folge überspringen
  return '?';
}

static const AAGlyph *aaGlyph(const AAFont &f, uint32_t cp) {
  for (int i = 0; i < f.count; i++) if (f.glyphs[i].code == cp) return &f.glyphs[i];
  if (cp != '?') return aaGlyph(f, '?');   // fehlendes Zeichen als '?'
  return nullptr;
}

static void aaDecode(const AAFont &f, const AAGlyph &gl) {
  const uint8_t *p = f.bits + gl.off;
  int n = gl.w * gl.h, i = 0;
  bool hi = false;
  auto nib = [&]() -> uint8_t { uint8_t v = hi ? (*p++ >> 4) : (*p & 0x0F); hi = !hi; return v; };
  while (i < n) {
    uint8_t v = nib();
    if (v == 0 || v == 15) {
      int run = nib() + 1;
      while (run-- && i < n) g_aaBuf[i++] = v;
    } else {
      g_aaBuf[i++] = v;
    }
  }
}

// Breite in Pixeln der Originalgröße
static int aaWidth(const AAFont &f, const char *t) {
  int w = 0;
  while (*t) {
    const AAGlyph *g = aaGlyph(f, utf8Next(t));
    if (g) w += g->adv;
  }
  return w;
}

// Pixel mit Deckkraft a (0..255) überblenden, ganzzahlig
static void blendPixel8(LGFX_Sprite &g, int x, int y, uint32_t c, uint32_t a) {
  if (a >= 252) { g.drawPixel(x, y, c); return; }
  uint16_t p = g.readPixel(x, y);   // RGB565
  int r0 = ((p >> 11) & 0x1F) * 255 / 31, g0 = ((p >> 5) & 0x3F) * 255 / 63, b0 = (p & 0x1F) * 255 / 31;
  int r = r0 + ((((int)(c >> 16) & 0xFF) - r0) * (int)a) / 255;
  int gg = g0 + ((((int)(c >> 8) & 0xFF) - g0) * (int)a) / 255;
  int b = b0 + ((((int)c & 0xFF) - b0) * (int)a) / 255;
  g.drawPixel(x, y, (uint32_t)((r << 16) | (gg << 8) | b));
}

// Text in Schriftgröße px zeichnen; x = linke Kante, base = Grundlinie. Liefert das Ende.
static float aaDraw(LGFX_Sprite &gfx, const AAFont &f, const char *t, float x, float base, float px,
                    uint32_t color) {
  const float k = px / f.px;
  if (k <= 0.05f) return x;
  const int32_t R = (int32_t)(65536.0f / k);   // Quellpixel je Zielpixel, 16.16
  const int W = gfx.width(), H = gfx.height();
  const int32_t base16 = (int32_t)(base * 65536.0f);
  int32_t x16 = (int32_t)(x * 65536.0f);
  const int32_t k16 = (int32_t)(k * 65536.0f);
  const uint32_t r8 = (uint32_t)R >> 8, area = r8 * r8;
  while (*t) {
    const AAGlyph *gl = aaGlyph(f, utf8Next(t));
    if (!gl) continue;
    if (gl->w) {
      aaDecode(f, *gl);
      // Lage der Bitmap im Ziel (16.16)
      const int32_t gx = x16 + gl->dx * k16, gy = base16 - gl->dy * k16;
      const int32_t gw = gl->w * k16, gh = gl->h * k16;
      int px0 = gx >> 16, py0 = gy >> 16;
      int px1 = (gx + gw + 0xFFFF) >> 16, py1 = (gy + gh + 0xFFFF) >> 16;
      if (px0 < 0) px0 = 0;
      if (py0 < 0) py0 = 0;
      if (px1 > W) px1 = W;
      if (py1 > H) py1 = H;
      const int32_t srcW = gl->w << 16, srcH = gl->h << 16;
      for (int py = py0; py < py1; py++) {
        // Zielzeile py deckt in der Quelle [sy0, sy1) ab
        int32_t sy0 = (int32_t)(((int64_t)((py << 16) - gy) * R) >> 16), sy1 = sy0 + R;
        if (sy0 < 0) sy0 = 0;
        if (sy1 > srcH) sy1 = srcH;
        if (sy1 <= sy0) continue;
        for (int pxx = px0; pxx < px1; pxx++) {
          int32_t sx0 = (int32_t)(((int64_t)((pxx << 16) - gx) * R) >> 16), sx1 = sx0 + R;
          if (sx0 < 0) sx0 = 0;
          if (sx1 > srcW) sx1 = srcW;
          if (sx1 <= sx0) continue;
          uint32_t sum = 0;
          for (int v = sy0 >> 16; v <= (sy1 - 1) >> 16; v++) {
            int32_t a0 = v << 16, a1 = a0 + 65536;
            uint32_t wy = (uint32_t)((sy1 < a1 ? sy1 : a1) - (sy0 > a0 ? sy0 : a0)) >> 8;
            const uint8_t *row = g_aaBuf + v * gl->w;
            uint32_t rs = 0;
            for (int u = sx0 >> 16; u <= (sx1 - 1) >> 16; u++) {
              uint8_t al = row[u];
              if (!al) continue;
              int32_t b0 = u << 16, b1 = b0 + 65536;
              uint32_t wx = (uint32_t)((sx1 < b1 ? sx1 : b1) - (sx0 > b0 ? sx0 : b0)) >> 8;
              rs += wx * al;
            }
            sum += (rs * wy) >> 8;
          }
          if (!sum) continue;
          uint32_t a = (uint32_t)(((uint64_t)sum * 17 * 256) / area);   // 15 -> 255
          if (a > 255) a = 255;
          if (a >= 6) blendPixel8(gfx, pxx, py, color, a);
        }
      }
    }
    x16 += gl->adv * k16;
  }
  return x16 / 65536.0f;
}

// Lage des Textes relativ zu (x, y), wie textdatum von LovyanGFX
enum AAAlign : uint8_t { AA_CENTER, AA_TOP_LEFT, AA_BOTTOM_LEFT, AA_MIDDLE_LEFT, AA_MIDDLE_RIGHT };

// Text in Größe px ausgeben, bei Bedarf so verkleinert, dass er in maxW passt (0 = egal)
static void aaText(LGFX_Sprite &gfx, const AAFont &f, const char *t, float x, float y, float px,
                   uint32_t color, AAAlign al = AA_CENTER, float maxW = 0) {
  float w = aaWidth(f, t) * px / f.px;
  if (maxW > 0 && w > maxW) { px *= maxW / w; w = maxW; }
  const float k = px / f.px, cap = f.capHeight * k;
  float base;
  switch (al) {
    case AA_TOP_LEFT:    base = y + cap; break;
    case AA_BOTTOM_LEFT: base = y - px * 0.24f; break;   // Platz für Unterlängen
    default:             base = y + cap / 2; break;
  }
  if (al == AA_CENTER) x -= w / 2;
  else if (al == AA_MIDDLE_RIGHT) x -= w;
  aaDraw(gfx, f, t, x, base, px, color);
}

// Größen der bisherigen Schriften im 240er-Maß (Schriftgröße in Pixeln)
static constexpr float PX_SMALL = 15;   // wie Font2
static constexpr float PX_MED   = 18;   // wie FreeSansBold9pt7b
static constexpr float PX_LARGE = 24;   // wie FreeSansBold12pt7b

static uint8_t g_style = STYLE_STANDARD;   // Stil der Button-Seiten (auch für hitTest)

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

void ClockFace::setDesign(uint8_t d) {
  _design = d < DESIGN_COUNT ? d : DESIGN_CLASSIC;
  g_style = designStyle(_design);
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
  // Glanz: feine helle Mittellinie auf breiten Zeigern
  if (wBase * S >= 3.0f && len > 0) {
    float l2 = len * 0.82f, t2 = tail * 0.6f;
    _c->drawWedgeLine(CX - c * t2, CY - s * t2, CX + c * l2, CY + s * l2,
                      wBase * S * 0.28f, wTip * S * 0.22f, mix(color, C_WHITE, 0.45f));
  }
}

// Leuchtlinie (Neon): mehrere breite, vorgemischte Striche unter einem hellen Kern
void ClockFace::glowLine(float x0, float y0, float x1, float y1, float r, uint32_t color) {
  const uint32_t bg = _theme.background;
  static const float K[3] = {3.6f, 2.5f, 1.7f}, T[3] = {0.10f, 0.20f, 0.38f};
  for (int i = 0; i < 3; i++) _c->drawWideLine(x0, y0, x1, y1, r * K[i], mix(bg, color, T[i]));
  _c->drawWideLine(x0, y0, x1, y1, r, color);
  _c->drawWideLine(x0, y0, x1, y1, fmaxf(0.5f, r * 0.35f), mix(color, C_WHITE, 0.7f));
}

// Glanz auf einem runden Button: obere Hälfte nach oben hin heller (Verlauf)
void ClockFace::gloss(int x, int y, int r, uint32_t color) {
  int top = y - r + 2;
  for (int yy = top; yy < y - r / 6; yy++) {
    float dy = yy - y, hw = sqrtf(fmaxf(0.0f, (float)r * r - dy * dy)) - 2.0f;
    if (hw <= 0) continue;
    float k = 1.0f - (float)(yy - top) / (r * 5 / 6);
    _c->drawFastHLine(x - hw, yy, 2 * hw + 1, mix(color, C_WHITE, 0.30f * k * k));
  }
}

// Rand-Ring zwischen rOut und rIn (240er-Maß). Eckig: Rahmen; füllt dabei das Innere
// mit der Hintergrundfarbe, wird deshalb immer als Erstes gezeichnet.
void ClockFace::band(float rOut, float rIn, uint32_t color) {
  if (!RECT) { smoothArc(*_c, CX, CY, s(rOut), s(rIn), 0, 360, color); return; }
  roundRect(*_c, s(120 - rOut), color);
  roundRect(*_c, s(120 - rIn), _theme.background);
}

// Sekunden-Fortschritt auf dem Rand-Ring, ab 12 Uhr im Uhrzeigersinn bis deg Grad.
// Direkt nach band() zeichnen.
void ClockFace::bandProgress(float rOut, float rIn, float deg, uint32_t color) {
  if (deg <= 0.3f) return;
  if (!RECT) { smoothArc(*_c, CX, CY, s(rOut), s(rIn), 0, deg, color); return; }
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
  drawDesign(_design, t, epoch, ms, info);
  push();
}

void ClockFace::drawDesign(uint8_t design, const tm &t, time_t epoch, int ms, const String &info) {
  _c->fillScreen(_theme.background);
  switch (design) {
    case DESIGN_MODERN:    drawModern(t, ms, info); break;
    case DESIGN_LUXURY:    drawLuxury(t, ms, info); break;
    case DESIGN_DIGITAL:   drawDigital(t, ms, info); break;
    case DESIGN_STACKED:   drawStacked(t, info); break;
    case DESIGN_TIMESTAMP: drawTimestamp(t, epoch, info); break;
    case DESIGN_NEON:      drawNeon(t, ms, info); break;
    case DESIGN_TILES:     drawTiles(t, ms, info); break;
    default:               drawClassic(t, ms, info); break;
  }
}

void ClockFace::renderThumb(uint8_t design, uint32_t outside,
                            void (*row)(int y, const uint8_t *bgr, void *ud), void *ud) {
  // Beispielzeit 10:09:37 am 28.11.2026 (klassische Werbe-Zeigerstellung)
  tm t{};
  t.tm_year = 126; t.tm_mon = 10; t.tm_mday = 28; t.tm_wday = 6;
  t.tm_hour = 10;  t.tm_min = 9;  t.tm_sec = 37;
  time_t epoch = 1795950577;

  if (!_c) return;
  drawDesign(design < DESIGN_COUNT ? design : DESIGN_CLASSIC, t, epoch, 300, "");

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

  g.fillSmoothCircle(CX, CY, s(6), th.center);
  g.fillSmoothCircle(CX - s(1.5f), CY - s(1.5f), s(2.5f), mix(th.center, C_WHITE, 0.35f));
  g.fillSmoothCircle(CX, CY, s(2), th.background);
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
  g.drawWideLine(CX - s(7), CY - s(13), CX, CY - s(3), 0.6f, th.center);
  g.drawWideLine(CX + s(7), CY - s(13), CX, CY - s(3), 0.6f, th.center);

  // Minutenspur
  for (int i = 0; i < 60; i++) {
    if (i % 5 == 0) continue;
    float x0, y0, x1, y1;
    polarF(i * 6.0f, 99, x0, y0);
    polarF(i * 6.0f, 103, x1, y1);
    g.drawWideLine(x0, y0, x1, y1, fmaxf(0.6f, s(0.7f)), th.ticks);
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
      g.drawWideLine(lx, ly, px, py, 0.6f, idx);
      g.drawWideLine(rx, ry, px, py, 0.6f, idx);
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
      g.fillSmoothCircle(x - s(1.5f), y - s(1.5f), s(2), mix(idx, C_WHITE, 0.5f));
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

// Farbe eines Buttons: gedrückt heller, unbelegt blass, "aus" gedämpft
static uint32_t buttonColor(const ButtonView &b, bool pressed, uint32_t bg) {
  uint32_t c = pressed ? mix(b.color, C_WHITE, 0.45f) : b.color;
  if (!b.active)  return mix(c, bg, 0.55f);
  if (b.dim)      return mix(c, bg, 0.6f);
  return c;
}

// Kachel-Geometrie (Stil "Kacheln"): Position 0 oben links, 1 oben rechts, 2 unten rechts,
// 3 unten links. Links liegt Button q auf Position q, rechts Button 4+q auf Position q+1.
static void tileRect(int pos, float &x, float &y, float &w, float &h) {
  float x0, y0, gap = 8;
  if (RECT) { x0 = 8; y0 = 46; w = (240 - 2 * x0 - gap) / 2; h = (240 - y0 - 8 - gap) / 2; }
  else      { x0 = 44; y0 = 50; w = 72; h = 72; }
  int col = (pos == 1 || pos == 2) ? 1 : 0, row = pos >= 2 ? 1 : 0;
  x = CX + s(x0 - 120 + col * (w + gap));
  y = CY + s(y0 - 120 + row * (h + gap));
  w = s(w); h = s(h);
}
static int tilePos(bool left, int idx) { return left ? idx : (idx - 4 + 1) & 3; }

int ClockFace::hitTest(bool left, int x, int y) {
  if (g_style == STYLE_TILES) {
    const float m = s(4);   // halbe Fuge zählt mit
    for (int q = 0; q < 4; q++) {
      int idx = (left ? 0 : 4) + q;
      float tx, ty, tw, th;
      tileRect(tilePos(left, idx), tx, ty, tw, th);
      if (x >= tx - m && x < tx + tw + m && y >= ty - m && y < ty + th + m) return idx;
    }
    return -1;
  }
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
  if (g_style == STYLE_TILES) {   // Kachel: Füllstand von unten nach oben
    if (idx < (left ? 0 : 4) || idx > (left ? 3 : 7)) return 0;
    float tx, ty, tw, th;
    tileRect(tilePos(left, idx), tx, ty, tw, th);
    return constrain((ty + th - y) / th, 0.0f, 1.0f);
  }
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

void ClockFace::drawButtons(bool left, const ButtonView *buttons, int pressed, const tm &t,
                            const String &status, uint32_t statusColor) {
  if (!_c) return;
  _c->fillScreen(_theme.background);
  if (g_style == STYLE_TILES) {
    buttonsTiles(left, buttons, pressed, t, status, statusColor);
    push();
    return;
  }
  if (g_style == STYLE_NEON) buttonsNeon(left, buttons, pressed);
  else                       buttonsStandard(left, buttons, pressed);

  // Mitte: Uhrzeit oder Rückmeldung
  uint32_t tc = g_style == STYLE_NEON ? _theme.minuteHand : _theme.numbers;
  if (status.length()) {
    aaText(*_c, AA_TEXT, status.c_str(), CX, CY, s(PX_MED), statusColor, AA_CENTER, s(58));
  } else {
    char buf[8];
    snprintf(buf, sizeof(buf), "%02d:%02d", t.tm_hour, t.tm_min);
    aaText(*_c, AA_TEXT, buf, CX, CY, s(PX_MED), tc, AA_CENTER, s(56));
  }
  push();
}

// Beschriftung, darunter optional der Zustand
#define BUTTON_LABELS                                                                    \
  auto labels = [&](const ButtonView &b, int x, int y, int maxW, uint32_t tc, uint32_t sc) { \
    if (b.sub.length()) {                                                                \
      aaText(*_c, AA_TEXT, b.label.c_str(), x, y - s(9), s(PX_MED), tc, AA_CENTER, maxW); \
      aaText(*_c, AA_TEXT, b.sub.c_str(), x, y + s(11), s(PX_SMALL), sc, AA_CENTER, maxW); \
    } else {                                                                             \
      aaText(*_c, AA_TEXT, b.label.c_str(), x, y + s(1), s(PX_LARGE), tc, AA_CENTER, maxW); \
    }                                                                                    \
  };

// --- Stil Standard: volle Farbflächen mit Glanz, kantengeglättet ---
void ClockFace::buttonsStandard(bool left, const ButtonView *buttons, int pressed) {
  auto &g = *_c;
  const Theme &th = _theme;
  const float lr = s(LEFT_R);
  BUTTON_LABELS

  if (RECT) {
    // Tortenstücke bis in die Ecken (Fader: im Uhrzeigersinn bis zum Wert gefüllt),
    // zum Rand hin heller (Glanz)
    const int first = left ? 0 : 4;
    const float inset = s(1);
    uint32_t cols[4];
    for (int q = 0; q < 4; q++) {
      const ButtonView &b = buttons[first + q];
      float a0 = rectStart(left, q);
      uint32_t c = buttonColor(b, pressed == first + q, th.background);
      auto glossy = [&](float from, float to, uint32_t col) {
        for (int k = 0; k < 6; k++)
          rectSector(g, from, to, inset + s(3) * k, mix(col, C_WHITE, 0.22f * (1.0f - k / 6.0f)));
        rectSector(g, from, to, inset + s(18), col);
      };
      if (b.level >= 0) {
        uint32_t empty = mix(b.color, th.background, 0.72f);
        rectSector(g, a0, a0 + 90, inset, empty);
        if (b.level > 0.005f) glossy(a0, a0 + 90 * b.level, b.color);
        c = b.level >= 0.5f ? b.color : empty;
      } else {
        glossy(a0, a0 + 90, c);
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
      uint32_t tc = contrastText(cols[q]);
      labels(buttons[first + q], x, y, s(left ? 96 : 84), tc, tc);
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
        gloss(x, y, lr, empty);
        g.setClipRect(x - lr - 1, top, 2 * lr + 3, y + lr - top + 2);
        gloss(x, y, lr, full);
        g.clearClipRect();
        smoothArc(g, x, y, lr + 0.5f, lr - 0.8f, 0, 360, full);
        c = b.level >= 0.5f ? full : empty;
      } else {
        g.fillSmoothCircle(x, y, lr, c);
        gloss(x, y, lr, c);
        if (pressed == i) smoothArc(g, x, y, lr, lr - s(3), 0, 360, C_WHITE);
      }
      uint32_t tc = contrastText(c);
      labels(b, x, y, s(LEFT_R * 2 - 16), tc, tc);
    }
  } else {
    // Viertel ab 12 Uhr im Uhrzeigersinn, zum Rand hin heller (Glanz)
    const float rO = s(119), rI = s(PIE_INNER);
    uint32_t cols[4];
    auto glossy = [&](float a0, float a1, uint32_t col) {
      smoothArc(g, CX, CY, rO, rI, a0, a1, col);
      for (int k = 0; k < 6; k++)
        smoothArc(g, CX, CY, rO - s(3) * k, rO - s(3) * (k + 1) - 0.5f, a0, a1,
                  mix(col, C_WHITE, 0.22f * (1.0f - k / 6.0f)));
    };
    for (int q = 0; q < 4; q++) {
      const ButtonView &b = buttons[4 + q];
      uint32_t c = buttonColor(b, pressed == 4 + q, th.background);
      float a0 = q * 90.0f;
      if (b.level >= 0) {
        uint32_t empty = mix(b.color, th.background, 0.72f);
        smoothArc(g, CX, CY, rO, rI, a0, a0 + 90, empty);
        if (b.level > 0.005f) glossy(a0, a0 + 90 * b.level, b.color);
        c = b.level >= 0.5f ? b.color : empty;
      } else {
        glossy(a0, a0 + 90, c);
      }
      cols[q] = c;
    }
    // Fugen zwischen den Stücken
    g.drawWideLine(CX, 0, CX, DW - 1, s(3.0f), th.background);
    g.drawWideLine(0, CY, DW - 1, CY, s(3.0f), th.background);
    for (int q = 0; q < 4; q++) {
      float x, y;
      polar(45.0f + q * 90.0f, s(78), x, y);
      uint32_t tc = contrastText(cols[q]);
      labels(buttons[4 + q], x, y, s(66), tc, tc);
    }
  }
}

// --- Stil Neon: getönte Flächen mit leuchtendem Rand, Fader als Drehregler ---
void ClockFace::buttonsNeon(bool left, const ButtonView *buttons, int pressed) {
  auto &g = *_c;
  const uint32_t bg = _theme.background;
  BUTTON_LABELS

  // Rand- und Textfarben je Zustand
  auto rim = [&](const ButtonView &b, bool pr) {
    if (pr)        return mix(b.color, C_WHITE, 0.5f);
    if (!b.active) return mix(bg, b.color, 0.22f);
    if (b.dim)     return mix(bg, b.color, 0.45f);
    return b.color;
  };
  auto fillOf = [&](const ButtonView &b, bool pr) {
    if (pr)                  return mix(bg, b.color, 0.45f);
    if (!b.active || b.dim)  return mix(bg, b.color, 0.06f);
    return mix(bg, b.color, 0.25f);
  };
  auto textOf = [&](const ButtonView &b) {
    if (!b.active) return mix(bg, b.color, 0.4f);
    if (b.dim)     return mix(bg, b.color, 0.8f);
    return mix(b.color, C_WHITE, 0.6f);
  };
  auto lit = [&](const ButtonView &b) { return b.active && !b.dim && b.level < 0; };

  if (RECT) {
    const int first = left ? 0 : 4;
    const float inset = s(2);
    for (int q = 0; q < 4; q++) {
      const ButtonView &b = buttons[first + q];
      bool pr = pressed == first + q;
      float a0 = rectStart(left, q);
      if (b.level >= 0) {
        rectSector(g, a0, a0 + 90, inset, mix(bg, b.color, 0.25f));
        if (b.level > 0.005f) rectSector(g, a0, a0 + 90 * b.level, inset, mix(b.color, C_WHITE, pr ? 0.4f : 0.1f));
        rectSector(g, a0, a0 + 90, inset + s(4), mix(bg, b.color, 0.07f));
        if (b.level > 0.005f) rectSector(g, a0, a0 + 90 * b.level, inset + s(4), mix(bg, b.color, 0.2f));
      } else {
        uint32_t r = rim(b, pr);
        if (lit(b)) rectSector(g, a0, a0 + 90, inset, mix(bg, r, 0.5f));
        rectSector(g, a0, a0 + 90, inset + (lit(b) ? s(2) : 0), r);
        rectSector(g, a0, a0 + 90, inset + s(lit(b) ? 5 : 3), fillOf(b, pr));
      }
    }
    g.fillSmoothCircle(CX, CY, s(PIE_INNER), bg);
    smoothArc(g, CX, CY, s(PIE_INNER - 6), s(PIE_INNER - 7), 0, 360, mix(bg, _theme.minuteHand, 0.4f));
    if (left) {
      g.drawWideLine(0, 0, DW - 1, DH - 1, s(4.0f), bg);
      g.drawWideLine(DW - 1, 0, 0, DH - 1, s(4.0f), bg);
    } else {
      g.drawWideLine(CX, 0, CX, DH - 1, s(4.0f), bg);
      g.drawWideLine(0, CY, DW - 1, CY, s(4.0f), bg);
    }
    for (int q = 0; q < 4; q++) {
      float x, y;
      polar(rectStart(left, q) + 45.0f, s(left ? 76 : 88), x, y);
      uint32_t tc = textOf(buttons[first + q]);
      labels(buttons[first + q], x, y, s(left ? 96 : 84), tc, mix(tc, bg, 0.3f));
    }
  } else if (left) {
    const float r = s(LEFT_R - 4);
    for (int i = 0; i < 4; i++) {
      const ButtonView &b = buttons[i];
      bool pr = pressed == i;
      int x = CX + s(LEFT_POS[i][0]), y = CY + s(LEFT_POS[i][1]);
      if (b.level >= 0) {
        // Drehregler: Bogen von 7:30 bis 4:30 Uhr (270°)
        g.fillSmoothCircle(x, y, r, mix(bg, b.color, pr ? 0.25f : 0.07f));
        smoothArc(g, x, y, r - s(2), r - s(5), 225, 495, mix(bg, b.color, 0.22f));
        float ae = 225 + 270 * b.level;
        smoothArc(g, x, y, r - s(1.5f), r - s(5.5f), 225, ae, b.color);
        float kx, ky, a = (ae - 90.0f) * DEG2RAD;
        kx = x + cosf(a) * (r - s(3.5f)); ky = y + sinf(a) * (r - s(3.5f));
        g.fillSmoothCircle(kx, ky, s(5.5f), mix(bg, b.color, 0.4f));
        g.fillSmoothCircle(kx, ky, s(3.5f), C_WHITE);
      } else {
        uint32_t rc = rim(b, pr);
        if (lit(b)) {
          static const float K[3] = {1.22f, 1.14f, 1.07f}, T[3] = {0.10f, 0.22f, 0.42f};
          for (int k = 0; k < 3; k++) g.fillSmoothCircle(x, y, r * K[k], mix(bg, rc, T[k]));
        }
        g.fillSmoothCircle(x, y, r, rc);
        g.fillSmoothCircle(x, y, r - s(lit(b) ? 3 : 1.5f), fillOf(b, pr));
      }
      uint32_t tc = textOf(b);
      labels(b, x, y, s(LEFT_R * 2 - 20), tc, mix(tc, bg, 0.3f));
    }
  } else {
    const float rO = s(117), rI = s(PIE_INNER + 2);
    for (int q = 0; q < 4; q++) {
      const ButtonView &b = buttons[4 + q];
      bool pr = pressed == 4 + q;
      float a0 = q * 90.0f;
      if (b.level >= 0) {
        smoothArc(g, CX, CY, rO, rI, a0, a0 + 90, mix(bg, b.color, 0.07f));
        if (b.level > 0.005f) smoothArc(g, CX, CY, rO, rI, a0, a0 + 90 * b.level, mix(bg, b.color, pr ? 0.35f : 0.2f));
        smoothArc(g, CX, CY, rO, rO - s(4), a0, a0 + 90, mix(bg, b.color, 0.3f));
        if (b.level > 0.005f) smoothArc(g, CX, CY, rO + s(1), rO - s(5), a0, a0 + 90 * b.level, b.color);
      } else {
        uint32_t rc = rim(b, pr);
        smoothArc(g, CX, CY, rO, rI, a0, a0 + 90, fillOf(b, pr));
        if (lit(b)) smoothArc(g, CX, CY, rO - s(4), rO - s(10), a0, a0 + 90, mix(bg, rc, 0.3f));
        smoothArc(g, CX, CY, rO, rO - s(lit(b) ? 4 : 2.5f), a0, a0 + 90, rc);
      }
    }
    g.drawWideLine(CX, 0, CX, DW - 1, s(4.0f), bg);
    g.drawWideLine(0, CY, DW - 1, CY, s(4.0f), bg);
    for (int q = 0; q < 4; q++) {
      float x, y;
      polar(45.0f + q * 90.0f, s(76), x, y);
      uint32_t tc = textOf(buttons[4 + q]);
      labels(buttons[4 + q], x, y, s(66), tc, mix(tc, bg, 0.3f));
    }
  }
}

// --- Stil Kacheln: 2x2 abgerundete Kacheln, Uhrzeit darüber ---
void ClockFace::buttonsTiles(bool left, const ButtonView *buttons, int pressed, const tm &t,
                             const String &status, uint32_t statusColor) {
  auto &g = *_c;
  const Theme &th = _theme;
  const uint32_t bg = th.background, fg = th.numbers;
  const uint32_t grey = mix(bg, fg, 0.13f);
  const float rad = s(RECT ? 16 : 15), pad = s(RECT ? 12 : 9);

  // Kopfzeile: Uhrzeit oder Rückmeldung
  char buf[16];
  snprintf(buf, sizeof(buf), "%02d:%02d", t.tm_hour, t.tm_min);
  if (RECT) {
    aaText(g, AA_DIGITS, buf, s(12), s(24), s(PX_LARGE * 1.4f), fg, AA_MIDDLE_LEFT);
    if (status.length()) {
      aaText(g, AA_TEXT, status.c_str(), DW - s(12), s(24), s(PX_MED), statusColor, AA_MIDDLE_RIGHT, s(130));
    } else {
      snprintf(buf, sizeof(buf), "%s %d.%d.", WD[t.tm_wday % 7], t.tm_mday, t.tm_mon + 1);
      aaText(g, AA_TEXT, buf, DW - s(12), s(24), s(PX_SMALL), mix(bg, fg, 0.55f), AA_MIDDLE_RIGHT);
    }
  } else {
    if (status.length()) aaText(g, AA_TEXT, status.c_str(), CX, s(30), s(PX_MED), statusColor, AA_CENTER, s(110));
    else                 aaText(g, AA_TEXT, buf, CX, s(30), s(PX_MED), fg, AA_CENTER, s(110));
  }

  for (int q = 0; q < 4; q++) {
    int idx = (left ? 0 : 4) + q;
    const ButtonView &b = buttons[idx];
    bool pr = pressed == idx;
    float x, y, w, h;
    tileRect(tilePos(left, idx), x, y, w, h);
    uint32_t tc, sc, tileCol;
    bool on = b.active && !b.dim && b.level < 0;
    if (b.level >= 0) {
      tileCol = pr ? mix(grey, fg, 0.12f) : grey;
      g.fillSmoothRoundRect(x, y, w, h, rad, tileCol);
      int top = y + h - (int)(h * b.level + 0.5f);
      if (b.level > 0.005f) {
        g.setClipRect(x, top, w + 1, y + h - top + 1);
        g.fillSmoothRoundRect(x, y, w, h, rad, pr ? mix(b.color, C_WHITE, 0.3f) : b.color);
        g.clearClipRect();
      }
      tc = (b.level > 0.8f) ? contrastText(b.color) : fg;
      sc = b.level > 0.3f ? contrastText(b.color) : fg;
    } else if (on) {
      tileCol = pr ? mix(b.color, C_WHITE, 0.35f) : b.color;
      g.fillSmoothRoundRect(x, y, w, h, rad, tileCol);
      tc = contrastText(tileCol);
      sc = mix(tileCol, tc, 0.6f);
      // Zustandspunkt oben rechts
      g.fillSmoothCircle(x + w - pad - s(3), y + pad + s(3), s(RECT ? 5 : 4), tc);
    } else {
      tileCol = pr ? mix(grey, fg, 0.15f) : grey;
      g.fillSmoothRoundRect(x, y, w, h, rad, tileCol);
      tc = b.active ? (b.dim ? fg : mix(grey, b.color, 0.6f)) : mix(grey, fg, 0.35f);
      sc = mix(grey, fg, 0.5f);
      if (b.active) g.fillSmoothCircle(x + w - pad - s(3), y + pad + s(3), s(RECT ? 5 : 4), mix(grey, b.color, b.dim ? 0.5f : 1.0f));
    }
    // Beschriftung oben links, Zustand bzw. Fader-Wert unten links
    int maxW = w - 2 * pad - s(14);   // Platz für den Zustandspunkt
    aaText(g, AA_TEXT, b.label.c_str(), x + pad, y + pad + s(2), s(PX_MED * (RECT ? 1.15f : 0.85f)), tc,
           AA_TOP_LEFT, maxW);
    if (b.sub.length()) {
      float px = b.level >= 0 ? s(PX_LARGE * (RECT ? 1.2f : 0.85f)) : s(PX_SMALL * (RECT ? 1.2f : 1.0f));
      aaText(g, AA_TEXT, b.sub.c_str(), x + pad, y + h - pad + s(2), px, sc, AA_BOTTOM_LEFT, w - 2 * pad);
    }
  }
}

// --- Design Neon: Leuchtzeiger, Kometenschweif als Sekunde ---
void ClockFace::drawNeon(const tm &t, int ms, const String &info) {
  auto &g = *_c;
  const Theme &th = _theme;
  const uint32_t bg = th.background;

  for (int i = 0; i < 60; i++) {
    float a = i * 6.0f, x0, y0, x1, y1;
    if (i % 5) {
      polarF(a, 108, x0, y0);
      g.fillSmoothCircle(x0, y0, fmaxf(1.0f, s(0.9f)), mix(bg, th.ticks, 0.6f));
      continue;
    }
    polarF(a, 111, x0, y0);
    polarF(a, 100, x1, y1);
    g.drawWideLine(x0, y0, x1, y1, s(2.6f), mix(bg, th.ticksHour, 0.28f));
    g.drawWideLine(x0, y0, x1, y1, s(1.1f), i % 15 ? mix(bg, th.ticksHour, 0.75f) : th.ticksHour);
  }

  float sec = t.tm_sec + ms / 1000.0f;
  float min = t.tm_min + sec / 60.0f;
  float hr  = (t.tm_hour % 12) + min / 60.0f;
  float sa = sec * 6.0f;

  // Kometenschweif: 100° hinter der Sekunde, nach hinten ausblendend
  const int N = 25;
  for (int k = 0; k < N; k++) {
    float f = (k + 1.0f) / N, a0 = sa - 100 + k * 4.0f;
    uint32_t c = mix(bg, th.secondHand, f * f * sqrtf(f));
    if (RECT) {
      for (float a = a0; a < a0 + 4.0f; a += 0.5f) {
        float x, y;
        polarF(a, 116.5f, x, y);
        g.fillSmoothCircle(x, y, s(1.6f), c);
      }
    } else {
      smoothArc(g, CX, CY, s(118.5f), s(115.5f), a0, a0 + 4.6f, c);
    }
  }
  float hx, hy;
  polarF(sa, RECT ? 116.5f : 117, hx, hy);
  g.fillSmoothCircle(hx, hy, s(7), mix(bg, th.secondHand, 0.15f));
  g.fillSmoothCircle(hx, hy, s(5), mix(bg, th.secondHand, 0.35f));
  g.fillSmoothCircle(hx, hy, s(3.2f), th.secondHand);
  g.fillSmoothCircle(hx, hy, s(1.5f), mix(th.secondHand, C_WHITE, 0.8f));

  // Datum unten, Statuszeile hat Vorrang
  if (info.length()) {
    infoLine(info, CY + s(45));
  } else {
    char buf[12];
    snprintf(buf, sizeof(buf), "%s %d", WD[t.tm_wday % 7], t.tm_mday);
    fitText(buf, CX, CY + s(42), s(80), &fonts::FreeSansBold9pt7b, th.numbers);
  }

  auto ray = [&](float ang, float len, float tail, float r, uint32_t c) {
    float a = (ang - 90.0f) * DEG2RAD, cx = cosf(a), cy = sinf(a);
    glowLine(CX - cx * s(tail), CY - cy * s(tail), CX + cx * s(len), CY + cy * s(len), s(r), c);
  };
  ray(hr * 30.0f, 55, 8, 2.1f, th.hourHand);
  ray(min * 6.0f, 88, 10, 1.5f, th.minuteHand);

  g.fillSmoothCircle(CX, CY, s(6), mix(bg, th.center, 0.4f));
  g.fillSmoothCircle(CX, CY, s(4), th.center);
  g.fillSmoothCircle(CX, CY, s(1.8f), bg);
}

// --- Design Kacheln: große Digitalzeit, Minutenpunkte am Rand ---
void ClockFace::drawTiles(const tm &t, int ms, const String &info) {
  auto &g = *_c;
  const Theme &th = _theme;
  const uint32_t bg = th.background;

  for (int i = 0; i < 60; i++) {
    float x, y;
    polarF(i * 6.0f, 112, x, y);
    if (i < t.tm_min)       g.fillSmoothCircle(x, y, s(2.0f), th.center);
    else if (i == t.tm_min) g.fillSmoothCircle(x, y, s(3.4f), th.numbers);
    else g.fillSmoothCircle(x, y, fmaxf(1.0f, s(i % 5 ? 1.4f : 2.0f)), mix(bg, th.ticks, i % 5 ? 0.3f : 0.55f));
  }

  char d[16];
  snprintf(d, sizeof(d), "%s %d.%d.", WD[t.tm_wday % 7], t.tm_mday, t.tm_mon + 1);
  aaText(g, AA_TEXT, d, CX, CY - s(44), s(PX_MED), mix(bg, th.numbers, 0.6f), AA_CENTER, s(120));

  // Uhrzeit: Stunden und Minuten in eigenen Farben, Doppelpunkt dazwischen
  char hh[4], mm[4];
  snprintf(hh, sizeof(hh), "%02d", t.tm_hour);
  snprintf(mm, sizeof(mm), "%02d", t.tm_min);
  const float px = AA_DIGITS.px;   // Originalgröße, je Gerät passend erzeugt
  float x = CX - (aaWidth(AA_DIGITS, hh) + aaWidth(AA_DIGITS, ":") + aaWidth(AA_DIGITS, mm)) / 2.0f;
  float base = CY + s(2) + AA_DIGITS.capHeight / 2.0f;
  x = aaDraw(g, AA_DIGITS, hh, x, base, px, th.hourHand);
  x = aaDraw(g, AA_DIGITS, ":", x, base - s(3), px, mix(bg, th.ticks, 0.8f));
  aaDraw(g, AA_DIGITS, mm, x, base, px, th.minuteHand);

  char ss[4];
  snprintf(ss, sizeof(ss), "%02d", t.tm_sec);
  aaText(g, AA_TEXT, ss, CX, CY + s(40), s(PX_MED), th.secondHand, AA_CENTER, s(40));
  if (info.length()) infoLine(info, CY + s(66));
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
