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
  bool timeSynced() const;
  String ip() const;
  const char *apName() const { return AP_SSID; }

  // true, wenn über die Webseite Design/Farben geändert wurden (setzt das Flag zurück)
  bool takeDisplayChanged() { bool c = _displayChanged; _displayChanged = false; return c; }

  static constexpr const char *AP_SSID   = "Smart-Klokje-Setup";
  static constexpr const char *HOSTNAME  = "smart-klokje";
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
  void handleNotFound();
  void handleDesignForm();
  void handleDesignSave();
  void handleButtonsForm();
  void handleButtonsSave();
  void handleButtonTest();
  void handleTimeForm();
  void handleTimeSave();
  bool captiveRedirect();

  Settings &_s;
  WebServer _server;
  DNSServer _dns;
  Mode _mode = Mode::Connecting;
  uint32_t _modeSince = 0;
  uint32_t _lastPortalActivity = 0;
  bool _serverStarted = false;
  bool _restartPending = false;
  bool _displayChanged = false;
  uint32_t _restartAt = 0;
  String _scanOptions;   // vorbereitete <option>-Liste der gefundenen Netze
};
