/*
  Smart-Klokje (Version: version.h) – Baustufe 2: 6 Designs, Swipe-Buttons mit URLs
  Board: ESP32-2424S012C-I (ESP32-C3, 1,28" rundes GC9A01-Display 240x240, CST816S-Touch)

  - Zeit per NTP, Zeitzone über die Webseite wählbar (Standard Europa/Berlin)
  - WLAN-Zugangsdaten werden dauerhaft gespeichert (Preferences/NVS)
  - Klappt die Verbindung nicht, öffnet die Uhr den Access Point "Smart-Klokje-Setup"
    mit Einrichtungsseite (http://192.168.4.1)
  - Design, Farben und Drehung (90°-Schritte) über die Webseite (http://smart-klokje.local/design)
  - Uhr: kurz tippen = IP-Adresse und Version 5 s einblenden, 5 s halten = Setup-Portal
  - Nach rechts wischen: linke Seite mit 4 runden Buttons (N/O/S/W)
    Nach links wischen:  rechte Seite mit 4 Vierteln (ab 12 Uhr)
    Tippen auf einen Button sendet dessen URL (http://smart-klokje.local/buttons)
  - Firmware-Update über die Webseite (/update), Fortschritt auf dem Display
  - Zurück zur Uhr: in Gegenrichtung wischen oder 20 s nichts tun
*/
#include "board.h"
#include "settings.h"
#include "clock_face.h"
#include "net_manager.h"
#include "button_action.h"
#include "version.h"

static LGFX       tft;
static Settings   cfg;
static ClockFace  face(tft);
static NetManager net(cfg);

static constexpr uint32_t FRAME_MS      = 40;    // ca. 25 Bilder/s -> gleitender Sekundenzeiger
static constexpr uint32_t INFO_SHOW_MS  = 5000;
static constexpr uint32_t LONGPRESS_MS  = 5000;
static constexpr uint32_t PAGE_IDLE_MS  = 20000;  // Button-Seite -> zurück zur Uhr
static constexpr uint32_t STATUS_MS     = 1500;   // Rückmeldung nach Tippen
static constexpr int      SWIPE_MIN_PX  = 45;
static constexpr int      TAP_MAX_PX    = 25;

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

  if (adx >= SWIPE_MIN_PX && adx > ady + ady / 2) {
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

  if (adx > TAP_MAX_PX || ady > TAP_MAX_PX) { pressedBtn = -1; return; }

  // Tippen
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
  bool pressed = tft.getTouch(&x, &y);
  uint32_t now = millis();
  if (pressed && !touchDown) {
    touchDown = true;
    touchStart = now;
    longPressHandled = false;
    tsx = tlx = x;
    tsy = tly = y;
    lastInteraction = now;
    pressedBtn = (page != 0) ? ClockFace::hitTest(page < 0, x, y) : -1;
  } else if (pressed && touchDown) {
    tlx = x;
    tly = y;
    if (abs(tlx - tsx) > TAP_MAX_PX || abs(tly - tsy) > TAP_MAX_PX) pressedBtn = -1;
    if (page == 0 && !longPressHandled && now - touchStart > LONGPRESS_MS &&
        net.mode() != NetManager::Mode::Portal) {
      longPressHandled = true;
      net.startPortal();
    }
  } else if (!pressed && touchDown) {
    touchDown = false;
    if (!longPressHandled) onRelease(now);
  }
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

  settings::load(cfg);

  tft.init();
  tft.setRotation(cfg.rotation);   // dreht auch die Touch-Koordinaten mit
  tft.setBrightness(200);
  face.setTheme(cfg.theme);
  face.setDesign(cfg.design);
  face.begin();

  net.onOtaProgress(drawOta);
  net.begin();
}

void loop() {
  net.loop();
  if (net.takeDisplayChanged()) {
    if (tft.getRotation() != cfg.rotation) tft.setRotation(cfg.rotation);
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
