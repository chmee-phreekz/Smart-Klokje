#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include "settings.h"

// Verwaltet WLAN-Verbindung, Setup-Access-Point (Captive Portal) und Webserver.
// Der Webserver läuft in beiden Modi. Seiten: Status, WLAN, Design & Farben, Buttons.
class NetManager {
public:
  enum class Mode { Connecting, Connected, Portal };

  explicit NetManager(Settings &s) : _s(s), _server(80) {}

  void begin();          // Verbindungsaufbau starten (oder Portal, falls keine Daten)
  void loop();           // regelmäßig aus loop() aufrufen
  void startPortal();    // Setup-AP manuell öffnen

  Mode mode() const { return _mode; }

  // OTA-Update über die Webseite: läuft gerade? Fortschritt in Prozent (-1 = unbekannt)
  bool otaActive() const { return _otaActive; }
  int  otaPercent() const { return _otaPercent; }
  // Wird während des Uploads aufgerufen (der Webserver blockiert loop() so lange),
  // damit das Display den Fortschritt zeigen kann.
  void onOtaProgress(void (*cb)()) { _otaCb = cb; }

  // Vorschaubilder der Designs (/thumb?d=N) liefert die Hauptdatei, die das Display kennt.
  void onThumb(void (*cb)(uint8_t design, WebServer &srv)) { _thumbCb = cb; }

  // Letzte Gesten für die Touch-Seite (neueste zuerst)
  void logTouch(const String &line);
  bool timeSynced() const;
  String ip() const;
  const char *apName() const { return AP_SSID; }

  // true, wenn über die Webseite Design/Farben geändert wurden (setzt das Flag zurück)
  bool takeDisplayChanged() { bool c = _displayChanged; _displayChanged = false; return c; }
  // true, wenn Buttons oder Home-Assistant-Zugang gespeichert wurden (setzt das Flag zurück)
  bool takeButtonsChanged() { bool c = _buttonsChanged; _buttonsChanged = false; return c; }

  static constexpr const char *AP_SSID   = "Smart-Klokje-Setup";
  static constexpr uint32_t CONNECT_TIMEOUT_MS = 20000;   // 20 s
  static constexpr uint32_t PORTAL_IDLE_MS     = 300000;  // 5 min ohne Besucher -> Neustart/neuer Versuch

private:
  void registerRoutes();
  void onConnected();
  void scanNetworks();

  // HTTP-Handler
  void handleRoot();
  void handleWifiForm();
  void handleWifiSave();
  void handleHostSave();
  void handleNotFound();
  void handleDesignForm();
  void handleDesignSave();
  void handleButtonsForm();
  void handleButtonsSave();
  void handleButtonTest();
  void handleHaSave();
  void handleHaTest();
  void handleTimeForm();
  void handleTimeSave();
  void handleUpdateForm();
  void handleUpdateUpload();
  void handleUpdateDone();
  void handleTouchForm();
  void handleTouchSave();
  bool captiveRedirect();

  Settings &_s;
  WebServer _server;
  DNSServer _dns;
  Mode _mode = Mode::Connecting;
  uint32_t _modeSince = 0;
  uint32_t _lastPortalActivity = 0;
  bool _serverStarted = false;
  bool _restartPending = false;
  bool _otaActive = false;
  int  _otaPercent = -1;
  size_t _otaTotal = 0;      // erwartete Größe (vom Browser mitgeschickt), 0 = unbekannt
  String _otaError;
  String _otaTag;            // Gerätekennung, die in der hochgeladenen Datei gefunden wurde
  void otaScan(const uint8_t *d, size_t n);
  void (*_otaCb)() = nullptr;
  void (*_thumbCb)(uint8_t, WebServer &) = nullptr;
  String _touchLog;
  bool _displayChanged = false;
  bool _buttonsChanged = false;
  uint32_t _restartAt = 0;
  String _scanOptions;   // vorbereitete <option>-Liste der gefundenen Netze
};
