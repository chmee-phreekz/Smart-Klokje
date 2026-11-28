#include "clock_face.h"
#include <math.h>

static constexpr int   CX = 120, CY = 120;
static constexpr float DEG2RAD = 0.01745329252f;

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

void ClockFace::drawClock(const tm &t, int ms, const String &info) {
  auto &g = _canvas;
  const Theme &th = _theme;

  g.fillScreen(th.background);

  // Ring am Rand
  g.fillArc(CX, CY, 119, 114, 0, 360, th.ring);

  // Minuten- und Stundenstriche
  for (int i = 0; i < 60; i++) {
    float a = (i * 6 - 90) * DEG2RAD;
    float c = cosf(a), s = sinf(a);
    bool hour = (i % 5) == 0;
    float r0 = hour ? 96 : 104, r1 = 110;
    float w  = hour ? 2.2f : 0.8f;
    g.drawWedgeLine(CX + c * r0, CY + s * r0, CX + c * r1, CY + s * r1, w, w,
                    hour ? th.ticksHour : th.ticks);
  }

  // Ziffern 12, 3, 6, 9
  g.setFont(&fonts::FreeSansBold12pt7b);
  g.setTextDatum(textdatum_t::middle_center);
  g.setTextColor(th.numbers);
  g.drawString("12", CX, CY - 78);
  g.drawString("3",  CX + 80, CY + 1);
  g.drawString("6",  CX, CY + 80);
  g.drawString("9",  CX - 80, CY + 1);

  // Statuszeile (z. B. Hinweis "kein WLAN")
  if (info.length()) {
    g.setFont(&fonts::Font2);
    g.setTextColor(th.ticks);
    g.drawString(info, CX, CY + 45);
  }

  // Zeiger
  float sec = t.tm_sec + ms / 1000.0f;
  float min = t.tm_min + sec / 60.0f;
  float hr  = (t.tm_hour % 12) + min / 60.0f;

  hand(hr * 30.0f,  58, 12, 4.5f, 2.5f, th.hourHand);
  hand(min * 6.0f,  88, 14, 3.5f, 1.5f, th.minuteHand);
  hand(sec * 6.0f,  98, 22, 1.2f, 1.0f, th.secondHand);

  g.fillCircle(CX, CY, 6, th.center);
  g.fillCircle(CX, CY, 2, th.background);

  push();
}

void ClockFace::drawMessage(const String &title, const String &l1, const String &l2,
                            const String &l3, const String &l4) {
  auto &g = _canvas;
  g.fillScreen(_theme.background);
  g.fillArc(CX, CY, 119, 114, 0, 360, _theme.ring);
  g.setTextDatum(textdatum_t::middle_center);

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
