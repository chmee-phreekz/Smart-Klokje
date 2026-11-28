/*
  RundUhr – Baustufe 1: analoge Uhr
  Board: ESP32-2424S012C-I (ESP32-C3, 1,28" rundes GC9A01-Display 240x240, CST816S-Touch)

  - Zeit per NTP, Zeitzone Europa/Berlin (Sommer-/Winterzeit automatisch)
  - WLAN-Zugangsdaten werden dauerhaft gespeichert (Preferences/NVS)
  - Klappt die Verbindung nicht, öffnet die Uhr den Access Point "RundUhr-Setup"
    mit Einrichtungsseite (http://192.168.4.1)
  - Touch kurz tippen: IP-Adresse / Status für 5 s einblenden
  - Touch 5 s halten: Setup-Portal manuell öffnen (z. B. für neues WLAN)
*/
#include "board.h"
#include "settings.h"
#include "clock_face.h"
#include "net_manager.h"

static LGFX       tft;
static Settings   cfg;
static ClockFace  face(tft);
static NetManager net(cfg);

static constexpr uint32_t FRAME_MS      = 40;    // ca. 25 Bilder/s -> gleitender Sekundenzeiger
static constexpr uint32_t INFO_SHOW_MS  = 5000;
static constexpr uint32_t LONGPRESS_MS  = 5000;

static uint32_t lastFrame = 0;
static uint32_t infoUntil = 0;
static uint32_t touchStart = 0;
static bool     touchDown = false;
static bool     longPressHandled = false;

static void handleTouch() {
  int32_t x, y;
  bool pressed = tft.getTouch(&x, &y);
  uint32_t now = millis();
  if (pressed && !touchDown) {
    touchDown = true;
    touchStart = now;
    longPressHandled = false;
  } else if (pressed && touchDown) {
    if (!longPressHandled && now - touchStart > LONGPRESS_MS &&
        net.mode() != NetManager::Mode::Portal) {
      longPressHandled = true;
      net.startPortal();
    }
  } else if (!pressed && touchDown) {
    touchDown = false;
    if (!longPressHandled) infoUntil = now + INFO_SHOW_MS;  // kurzer Tipp
  }
}

static void render() {
  switch (net.mode()) {
    case NetManager::Mode::Connecting:
      face.drawMessage("WLAN", "Verbinde mit", cfg.wifiSsid, "...");
      return;

    case NetManager::Mode::Portal:
      face.drawMessage("WLAN-Setup", "1. Verbinden mit WLAN", net.apName(),
                       "2. Im Browser oeffnen:", "http://" + net.ip());
      return;

    case NetManager::Mode::Connected:
      break;
  }

  if (!net.timeSynced()) {
    face.drawMessage("Uhrzeit", "Hole Zeit vom", "Internet ...", "", net.ip());
    return;
  }

  timeval tv;
  gettimeofday(&tv, nullptr);
  tm lt;
  localtime_r(&tv.tv_sec, &lt);

  String info;
  if (millis() < infoUntil)                info = net.ip();
  else if (WiFi.status() != WL_CONNECTED)  info = "WLAN getrennt";
  face.drawClock(lt, tv.tv_usec / 1000, info);
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n[RundUhr] Start");

  settings::load(cfg);

  tft.init();
  tft.setBrightness(200);
  face.setTheme(cfg.theme);
  face.begin();

  net.begin();
}

void loop() {
  net.loop();
  handleTouch();

  uint32_t now = millis();
  if (now - lastFrame >= FRAME_MS) {
    lastFrame = now;
    render();
  }
  delay(1);
}
