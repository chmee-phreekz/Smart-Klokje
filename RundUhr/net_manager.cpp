#include "net_manager.h"
#include <ESPmDNS.h>
#include <time.h>

// Zeitzone Europa/Berlin inkl. Sommerzeit-Regel
static const char *TZ_BERLIN = "CET-1CEST,M3.5.0,M10.5.0/3";

static String htmlEscape(const String &in) {
  String o;
  o.reserve(in.length() + 8);
  for (char c : in) {
    switch (c) {
      case '&': o += F("&amp;"); break;
      case '<': o += F("&lt;"); break;
      case '>': o += F("&gt;"); break;
      case '"': o += F("&quot;"); break;
      case '\'': o += F("&#39;"); break;
      default: o += c;
    }
  }
  return o;
}

static const char PAGE_HEAD[] PROGMEM = R"HTML(<!doctype html><html lang="de"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>RundUhr</title><style>
body{font-family:system-ui,sans-serif;background:#111;color:#eee;margin:0;padding:16px}
main{max-width:420px;margin:auto}h1{font-size:1.4em}a{color:#ff6060}
label{display:block;margin:14px 0 4px}input,select,button{width:100%;box-sizing:border-box;
padding:10px;font-size:1em;border-radius:8px;border:1px solid #444;background:#222;color:#eee}
button{background:#d33;border:0;margin-top:20px;font-weight:600}.box{background:#1c1c1c;
padding:12px 16px;border-radius:10px;margin:12px 0}small{color:#999}
</style></head><body><main>)HTML";
static const char PAGE_TAIL[] PROGMEM = "</main></body></html>";

static String page(const String &body) {
  String s = FPSTR(PAGE_HEAD);
  s += body;
  s += FPSTR(PAGE_TAIL);
  return s;
}

// ---------------------------------------------------------------------------

void NetManager::begin() {
  WiFi.persistent(false);   // Zugangsdaten verwalten wir selbst (Preferences)
  WiFi.setHostname(HOSTNAME);
  registerRoutes();

  if (_s.wifiSsid.isEmpty()) {
    Serial.println("[WLAN] Keine Zugangsdaten gespeichert -> Setup-Portal");
    startPortal();
    return;
  }
  Serial.printf("[WLAN] Verbinde mit \"%s\" ...\n", _s.wifiSsid.c_str());
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(_s.wifiSsid.c_str(), _s.wifiPass.c_str());
  _mode = Mode::Connecting;
  _modeSince = millis();
}

void NetManager::onConnected() {
  _mode = Mode::Connected;
  Serial.printf("[WLAN] Verbunden, IP %s\n", WiFi.localIP().toString().c_str());
  configTzTime(TZ_BERLIN, "pool.ntp.org", "time.cloudflare.com", "ptbtime1.ptb.de");
  if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);
  if (!_serverStarted) { _server.begin(); _serverStarted = true; }
}

void NetManager::scanNetworks() {
  Serial.println("[WLAN] Suche Netzwerke ...");
  int n = WiFi.scanNetworks(false, false);
  _scanOptions = "";
  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.isEmpty()) continue;
    // Duplikate (mehrere Access Points gleicher SSID) überspringen
    bool dup = false;
    for (int j = 0; j < i; j++) if (WiFi.SSID(j) == ssid) { dup = true; break; }
    if (dup) continue;
    String e = htmlEscape(ssid);
    _scanOptions += "<option value=\"" + e + "\">" + e + " (" + String(WiFi.RSSI(i)) + " dBm" +
                    (WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? ", offen" : "") + ")</option>";
  }
  WiFi.scanDelete();
  Serial.printf("[WLAN] %d Netzwerke gefunden\n", n);
}

void NetManager::startPortal() {
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_AP_STA);
  scanNetworks();
  WiFi.softAP(AP_SSID);
  delay(100);
  _dns.setErrorReplyCode(DNSReplyCode::NoError);
  _dns.start(53, "*", WiFi.softAPIP());
  if (!_serverStarted) { _server.begin(); _serverStarted = true; }
  _mode = Mode::Portal;
  _modeSince = _lastPortalActivity = millis();
  Serial.printf("[WLAN] Setup-AP \"%s\" aktiv, http://%s/\n", AP_SSID,
                WiFi.softAPIP().toString().c_str());
}

void NetManager::loop() {
  uint32_t now = millis();

  switch (_mode) {
    case Mode::Connecting:
      if (WiFi.status() == WL_CONNECTED) {
        onConnected();
      } else if (now - _modeSince > CONNECT_TIMEOUT_MS) {
        Serial.println("[WLAN] Verbindung fehlgeschlagen -> Setup-Portal");
        startPortal();
      }
      break;

    case Mode::Connected:
      break;  // Wiederverbinden übernimmt der WLAN-Stack (AutoReconnect)

    case Mode::Portal:
      _dns.processNextRequest();
      if (WiFi.softAPgetStationNum() > 0) _lastPortalActivity = now;
      // Niemand richtet etwas ein, aber es gibt gespeicherte Daten
      // (z. B. Router war nur kurz aus) -> neu starten und erneut versuchen.
      if (!_s.wifiSsid.isEmpty() && now - _lastPortalActivity > PORTAL_IDLE_MS) {
        Serial.println("[WLAN] Portal-Timeout -> Neustart");
        ESP.restart();
      }
      break;
  }

  if (_serverStarted) _server.handleClient();

  if (_restartPending && (int32_t)(now - _restartAt) > 0) ESP.restart();
}

bool NetManager::timeSynced() const {
  time_t t = time(nullptr);
  return t > 1700000000;  // nach Nov. 2023 = NTP hat geantwortet
}

String NetManager::ip() const {
  if (_mode == Mode::Portal) return WiFi.softAPIP().toString();
  return WiFi.localIP().toString();
}

// --------------------------- Webserver ------------------------------------

void NetManager::registerRoutes() {
  _server.on("/", HTTP_GET, [this] { handleRoot(); });
  _server.on("/wifi", HTTP_GET, [this] { handleWifiForm(); });
  _server.on("/wifi", HTTP_POST, [this] { handleWifiSave(); });
  _server.on("/rescan", HTTP_GET, [this] {
    scanNetworks();
    _server.sendHeader("Location", "/wifi", true);
    _server.send(302, "text/plain", "");
  });
  // Baustufe 2: hier z. B. _server.on("/farben", ...) ergänzen
  _server.onNotFound([this] { handleNotFound(); });
}

// Im Portal-Modus alle fremden Hostnamen (Captive-Portal-Erkennung von
// Android/iOS/Windows) auf die Setup-Seite umleiten.
bool NetManager::captiveRedirect() {
  if (_mode != Mode::Portal) return false;
  String host = _server.hostHeader();
  if (host == WiFi.softAPIP().toString()) return false;
  _server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/wifi", true);
  _server.send(302, "text/plain", "");
  return true;
}

void NetManager::handleRoot() {
  if (captiveRedirect()) return;
  if (_mode == Mode::Portal) { handleWifiForm(); return; }

  String b = "<h1>RundUhr</h1><div class=box>";
  b += "WLAN: <b>" + htmlEscape(_s.wifiSsid) + "</b><br>";
  b += "IP: " + WiFi.localIP().toString() + "<br>";
  b += "Signal: " + String(WiFi.RSSI()) + " dBm<br>";
  time_t t = time(nullptr);
  tm lt;
  localtime_r(&t, &lt);
  char buf[32];
  strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M:%S", &lt);
  b += "Uhrzeit: " + String(timeSynced() ? buf : "noch nicht synchronisiert") + "</div>";
  b += "<p><a href=\"/wifi\">WLAN ändern</a></p>";
  b += "<p><small>Farbauswahl folgt in Baustufe 2.</small></p>";
  _server.send(200, "text/html; charset=utf-8", page(b));
}

void NetManager::handleWifiForm() {
  if (captiveRedirect()) return;
  _lastPortalActivity = millis();
  String b = "<h1>WLAN einrichten</h1>";
  b += "<form method=post action=/wifi>";
  b += "<label>Gefundene Netzwerke</label><select onchange=\"document.getElementById('s').value=this.value\">";
  b += "<option value=\"\">– auswählen –</option>" + _scanOptions + "</select>";
  b += "<p><small><a href=/rescan>Neu suchen</a></small></p>";
  b += "<label for=s>Netzwerkname (SSID)</label><input id=s name=ssid maxlength=32 required value=\"" +
       htmlEscape(_s.wifiSsid) + "\">";
  b += "<label for=p>Passwort</label><input id=p name=pass type=password maxlength=64>";
  b += "<button type=submit>Speichern &amp; neu starten</button></form>";
  _server.send(200, "text/html; charset=utf-8", page(b));
}

void NetManager::handleWifiSave() {
  String ssid = _server.arg("ssid");
  String pass = _server.arg("pass");
  ssid.trim();
  if (ssid.isEmpty() || ssid.length() > 32 || pass.length() > 64) {
    _server.send(400, "text/html; charset=utf-8",
                 page("<h1>Fehler</h1><p>Ungültige Eingabe.</p><p><a href=/wifi>Zurück</a></p>"));
    return;
  }
  settings::saveWifi(ssid, pass);
  _s.wifiSsid = ssid;
  _s.wifiPass = pass;
  Serial.printf("[WLAN] Neue Zugangsdaten für \"%s\" gespeichert, Neustart\n", ssid.c_str());
  _server.send(200, "text/html; charset=utf-8",
               page("<h1>Gespeichert</h1><p>Die Uhr startet neu und verbindet sich mit <b>" +
                    htmlEscape(ssid) + "</b>.</p><p><small>Klappt es nicht, erscheint der "
                    "Setup-Zugangspunkt nach ca. 20 Sekunden erneut.</small></p>"));
  _restartPending = true;
  _restartAt = millis() + 1500;
}

void NetManager::handleNotFound() {
  if (captiveRedirect()) return;
  _server.send(404, "text/plain", "Nicht gefunden");
}
