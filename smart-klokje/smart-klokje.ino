/*
  Smart-Klokje (Version: version.h) – Baustufe 2: 6 Designs, Swipe-Buttons mit URLs
  Geräte (Auswahl über board.h / platformio.ini):
    - ESP32-2424S012C-I (ESP32-C3, 1,28" rundes GC9A01-Display 240x240, CST816S-Touch)
    - Waveshare ESP32-S3-Touch-LCD-1.85C (ESP32-S3, 1,85" rundes ST77916-Display 360x360, CST816-Touch)
    - Sunton/Guition ESP32-4848S040C (ESP32-S3, 4,0" quadratisches ST7701S-Display 480x480, GT911-Touch)

  - Zeit per NTP, Zeitzone über die Webseite wählbar (Standard Europa/Berlin)
  - WLAN-Zugangsdaten werden dauerhaft gespeichert (Preferences/NVS)
  - Klappt die Verbindung nicht, öffnet die Uhr den Access Point "Smart-Klokje-Setup"
    mit Einrichtungsseite (http://192.168.4.1)
  - Design, Farben und Drehung (90°-Schritte) über die Webseite (http://SmartKlokje-XXXX.local/design)
  - Uhr: kurz tippen = IP-Adresse und Version 5 s einblenden, 5 s halten = Setup-Portal
  - Nach rechts wischen: linke Seite mit 4 runden Buttons (N/O/S/W)
    Nach links wischen:  rechte Seite mit 4 Vierteln (ab 12 Uhr)
    Tippen auf einen Button sendet dessen URL (http://SmartKlokje-XXXX.local/buttons)
  - Firmware-Update über die Webseite (/update), Fortschritt auf dem Display
  - Zurück zur Uhr: in Gegenrichtung wischen oder 20 s nichts tun
*/
#include "board.h"
#include "settings.h"
#include "clock_face.h"
#include "net_manager.h"
#include "button_action.h"
#include "version.h"

static Settings   cfg;
static ClockFace  face;
static NetManager net(cfg);

static constexpr uint32_t FRAME_MS      = 40;    // ca. 25 Bilder/s -> gleitender Sekundenzeiger
static constexpr uint32_t INFO_SHOW_MS  = 5000;
static constexpr uint32_t LONGPRESS_MS  = 5000;
static constexpr uint32_t PAGE_IDLE_MS  = 20000;  // Button-Seite -> zurück zur Uhr
static constexpr uint32_t STATUS_MS     = 1500;   // Rückmeldung nach Tippen
// Schwellen für Wischen/Tippen kommen aus cfg.touch (Webseite /touch). Sie sind in Pixeln
// des 240er-Displays angegeben und werden auf größeren Displays mit board::scale() umgerechnet.
static int swipeMinPx() { return cfg.touch.swipeMin * board::scale(); }
static int tapMaxPx()   { return cfg.touch.tapMax * board::scale(); }

static uint32_t lastFrame = 0;
static uint32_t infoUntil = 0;

// Seiten: -1 = linke Button-Seite (rund), 0 = Uhr, +1 = rechte Button-Seite (Viertel)
static int      page = 0;
static uint32_t lastInteraction = 0;
static int      pressedBtn = -1;
static String   statusText;
static uint32_t statusColor = 0;
static uint32_t statusUntil = 0;

// Touch-Zustand
static bool     touchDown = false;
static uint32_t touchLast = 0;        // letzter Zeitpunkt mit Berührung
static bool     longPressHandled = false;
static uint32_t touchStart = 0;
static int32_t  tsx, tsy, tlx, tly;   // Start- und letzte Position

static bool buttonPagesAvailable() {
  return net.mode() == NetManager::Mode::Connected && net.timeSynced();
}

static void currentTime(tm &lt, timeval &tv) {
  gettimeofday(&tv, nullptr);
  localtime_r(&tv.tv_sec, &lt);
}

static void fireButton(int idx) {
  const ButtonCfg &b = cfg.buttons[idx];
  timeval tv;
  tm lt;
  currentTime(lt, tv);
  // gedrückt + "..." anzeigen, dann senden (blockiert max. einige Sekunden)
  face.drawButtons(page < 0, cfg.buttons, idx, lt, "...", cfg.theme.numbers);
  String text;
  int code = sendButtonRequest(b, text);
  statusText = text;
  statusColor = (code >= 200 && code < 300) ? 0x40E040 : 0xFF4040;
  statusUntil = millis() + STATUS_MS;
  pressedBtn = -1;
  lastInteraction = millis();
}

static void onRelease(uint32_t now) {
  int dx = tlx - tsx, dy = tly - tsy;
  int adx = abs(dx), ady = abs(dy);
  uint32_t dur = touchLast - touchStart;
  char logLine[80];

  // Wischen: genug waagerechte Strecke und eher waagerecht als senkrecht
  if (adx >= swipeMinPx() && adx > ady) {
    snprintf(logLine, sizeof(logLine), "Wischen %s  dx=%d dy=%d  %u ms", dx > 0 ? "nach rechts" : "nach links",
             dx, dy, (unsigned)dur);
    net.logTouch(logLine);
    // Wischen: Finger nach rechts -> Seite links davon, Finger nach links -> Seite rechts
    pressedBtn = -1;
    if (!buttonPagesAvailable()) return;
    int np = page + (dx > 0 ? -1 : +1);
    if (np < -1) np = -1;
    if (np > 1) np = 1;
    if (np != page) {
      page = np;
      statusText = "";
      Serial.printf("[Touch] Seite %d\n", page);
    }
    lastInteraction = now;
    return;
  }

  if (adx > tapMaxPx() || ady > tapMaxPx()) {
    snprintf(logLine, sizeof(logLine), "ignoriert (zwischen Tippen und Wischen)  dx=%d dy=%d  %u ms", dx, dy,
             (unsigned)dur);
    net.logTouch(logLine);
    pressedBtn = -1;
    return;
  }

  // Tippen
  snprintf(logLine, sizeof(logLine), "Tippen bei %d,%d  dx=%d dy=%d  %u ms", (int)tsx, (int)tsy, dx, dy,
           (unsigned)dur);
  net.logTouch(logLine);
  if (page == 0) {
    infoUntil = now + INFO_SHOW_MS;
    return;
  }
  int idx = ClockFace::hitTest(page < 0, tsx, tsy);
  Serial.printf("[Touch] Tipp %d,%d -> Button %d\n", (int)tsx, (int)tsy, idx);
  if (idx >= 0) fireButton(idx);
  pressedBtn = -1;
}

static void handleTouch() {
  int32_t x, y;
  bool pressed = board::getTouch(&x, &y);
  uint32_t now = millis();
  if (pressed && !touchDown) {
    touchDown = true;
    touchStart = now;
    longPressHandled = false;
    tsx = tlx = x;
    tsy = tly = y;
    lastInteraction = now;
    touchLast = now;
    pressedBtn = (page != 0) ? ClockFace::hitTest(page < 0, x, y) : -1;
  } else if (pressed && touchDown) {
    tlx = x;
    tly = y;
    touchLast = now;
    if (abs(tlx - tsx) > tapMaxPx() || abs(tly - tsy) > tapMaxPx()) pressedBtn = -1;
    if (page == 0 && !longPressHandled && now - touchStart > LONGPRESS_MS &&
        net.mode() != NetManager::Mode::Portal) {
      longPressHandled = true;
      net.startPortal();
    }
  } else if (!pressed && touchDown && now - touchLast >= cfg.touch.releaseMs) {
    // Erst nach einer kurzen Pause gilt der Finger als losgelassen. Der CST816S liefert
    // während einer Bewegung gelegentlich keine Daten; ohne diese Pause zerfiel ein
    // Wischen in mehrere Tipper (besonders störend auf der Viertel-Seite, wo fast
    // jede Stelle ein Button ist).
    touchDown = false;
    if (!longPressHandled) onRelease(now);
  }
}

// Vorschaubild als 24-Bit-BMP (120x120) direkt aus dem Zeichenpuffer streamen
static void thumbRow(int, const uint8_t *bgr, void *ud) {
  static_cast<WiFiClient *>(ud)->write(bgr, ClockFace::THUMB * 3);
}

static void sendThumb(uint8_t design, WebServer &srv) {
  const uint32_t S = ClockFace::THUMB, img = S * S * 3, size = 54 + img;
  uint8_t h[54] = {'B', 'M'};
  auto put32 = [&](int o, uint32_t v) { for (int i = 0; i < 4; i++) h[o + i] = (v >> (8 * i)) & 0xFF; };
  put32(2, size);  put32(10, 54); put32(14, 40); put32(18, S); put32(22, S);
  h[26] = 1; h[28] = 24;  put32(34, img);
  srv.sendHeader("Cache-Control", "max-age=86400");
  srv.setContentLength(size);
  srv.send(200, "image/bmp", "");
  WiFiClient c = srv.client();
  c.write(h, sizeof(h));
  face.renderThumb(design, 0x1A1D23, thumbRow, &c);   // Außenfarbe = Kartenhintergrund der Webseite
}

static void drawOta() {
  int p = net.otaPercent();
  face.drawMessage("Update", "Neue Firmware", "wird installiert", p >= 0 ? String(p) + " %" : String("..."),
                   "Nicht ausschalten!");
}

static void render() {
  if (net.otaActive()) {
    page = 0;
    drawOta();
    return;
  }
  switch (net.mode()) {
    case NetManager::Mode::Connecting:
      page = 0;
      face.drawMessage("WLAN", "Verbinde mit", cfg.wifiSsid, "...", "v" FW_VERSION);
      return;

    case NetManager::Mode::Portal:
      page = 0;
      face.drawMessage("WLAN-Setup", "1. Verbinden mit WLAN", net.apName(),
                       "2. Im Browser oeffnen:", "http://" + net.ip());
      return;

    case NetManager::Mode::Connected:
      break;
  }

  if (!net.timeSynced()) {
    page = 0;
    face.drawMessage("Uhrzeit", "Hole Zeit vom", "Internet ...", "", net.ip());
    return;
  }

  timeval tv;
  tm lt;
  currentTime(lt, tv);
  uint32_t now = millis();

  if (page != 0 && !touchDown && now - lastInteraction > PAGE_IDLE_MS) page = 0;

  if (page != 0) {
    bool showStatus = statusText.length() && (int32_t)(statusUntil - now) > 0;
    face.drawButtons(page < 0, cfg.buttons, pressedBtn, lt,
                     showStatus ? statusText : String(), statusColor);
    return;
  }

  String info;
  if (now < infoUntil)                     info = net.ip() + "\nv" FW_VERSION;
  else if (WiFi.status() != WL_CONNECTED)  info = "WLAN getrennt";
  face.drawClock(lt, tv.tv_sec, tv.tv_usec / 1000, info);
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n[Smart-Klokje] Start, Firmware v" FW_VERSION);
  Serial.printf("[Smart-Klokje] Gerät: %s\n", board::NAME);

  settings::load(cfg);

  board::begin();
  board::setRotation(cfg.rotation);   // dreht auch die Touch-Koordinaten mit
  board::setBrightness(200);
  face.setTheme(cfg.theme);
  face.setDesign(cfg.design);
  face.begin();

  net.onOtaProgress(drawOta);
  net.onThumb(sendThumb);
  net.begin();
}

void loop() {
  net.loop();
  if (net.takeDisplayChanged()) {
    if (board::rotation() != cfg.rotation) board::setRotation(cfg.rotation);
    face.setTheme(cfg.theme);
    face.setDesign(cfg.design);
  }
  handleTouch();

  uint32_t now = millis();
  if (now - lastFrame >= FRAME_MS) {
    lastFrame = now;
    render();
  }
  delay(1);
}
