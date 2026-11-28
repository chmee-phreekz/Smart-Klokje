#include "net_manager.h"
#include <ESPmDNS.h>
#include <time.h>
#include "button_action.h"
#include "version.h"
#include <Update.h>
#include <esp_ota_ops.h>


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
<title>Smart-Klokje</title><style>
body{font-family:system-ui,sans-serif;background:#111;color:#eee;margin:0;padding:16px}
main{max-width:420px;margin:auto}h1{font-size:1.4em}a{color:#ff6060}
label{display:block;margin:14px 0 4px}input,select,button{width:100%;box-sizing:border-box;
padding:10px;font-size:1em;border-radius:8px;border:1px solid #444;background:#222;color:#eee}
button{background:#d33;border:0;margin-top:20px;font-weight:600}.box{background:#1c1c1c;
padding:12px 16px;border-radius:10px;margin:12px 0}small{color:#999}
input[type=color]{padding:2px;height:40px}.row{display:flex;gap:8px;align-items:center}
.row>*{flex:1}.radio{display:flex;gap:10px;align-items:center;margin:8px 0}
.radio input{width:auto}h2{font-size:1.1em;margin:0 0 4px}nav a{margin-right:14px}
.sw{display:inline-block;width:14px;height:14px;border-radius:50%;vertical-align:middle;margin-right:6px}
button.sec{background:#444;margin-top:8px}
</style></head><body><main>)HTML";
static const char PAGE_TAIL[] PROGMEM =
    "<p><small>Smart-Klokje v" FW_VERSION "</small></p></main></body></html>";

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
  configTzTime(_s.tz.c_str(), "pool.ntp.org", "time.cloudflare.com", "ptbtime1.ptb.de");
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
  _server.on("/design", HTTP_GET, [this] { handleDesignForm(); });
  _server.on("/design", HTTP_POST, [this] { handleDesignSave(); });
  _server.on("/buttons", HTTP_GET, [this] { handleButtonsForm(); });
  _server.on("/buttons", HTTP_POST, [this] { handleButtonsSave(); });
  _server.on("/zeit", HTTP_GET, [this] { handleTimeForm(); });
  _server.on("/zeit", HTTP_POST, [this] { handleTimeSave(); });
  _server.on("/update", HTTP_GET, [this] { handleUpdateForm(); });
  _server.on("/update", HTTP_POST, [this] { handleUpdateDone(); }, [this] { handleUpdateUpload(); });
  _server.on("/test", HTTP_GET, [this] { handleButtonTest(); });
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

  String b = "<h1>Smart-Klokje</h1><div class=box>";
  b += "Firmware: <b>v" FW_VERSION "</b><br>";
  b += "WLAN: <b>" + htmlEscape(_s.wifiSsid) + "</b><br>";
  b += "IP: " + WiFi.localIP().toString() + "<br>";
  b += "Signal: " + String(WiFi.RSSI()) + " dBm<br>";
  time_t t = time(nullptr);
  tm lt;
  localtime_r(&t, &lt);
  char buf[32];
  strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M:%S", &lt);
  b += "Uhrzeit: " + String(timeSynced() ? buf : "noch nicht synchronisiert") + "</div>";
  b += "<div class=box>Design: <b>" + String(designName(_s.design)) + "</b><br>Drehung: " +
       String(_s.rotation * 90) + "°</div>";
  b += "<p><a href=/design>Design &amp; Farben</a></p>";
  b += "<p><a href=/buttons>Buttons &amp; URLs</a></p>";
  b += "<p><a href=/zeit>Zeitzone</a></p>";
  b += "<p><a href=/update>Firmware-Update</a></p>";
  b += "<p><a href=/wifi>WLAN ändern</a></p>";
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

// --------------------------- Design & Farben ------------------------------

static const char NAV[] PROGMEM =
    "<nav><a href=/>Status</a><a href=/design>Design</a><a href=/buttons>Buttons</a><a href=/zeit>Zeitzone</a><a href=/update>Update</a></nav>";

struct ColorField { const char *name; const char *label; uint32_t Theme::*field; };
static const ColorField COLOR_FIELDS[] = {
  {"bg",  "Hintergrund",                    &Theme::background},
  {"rg",  "Ring / Lünette",                 &Theme::ring},
  {"tk",  "Minutenstriche, Nebentexte",     &Theme::ticks},
  {"th",  "Stunden-Indizes",                &Theme::ticksHour},
  {"nu",  "Ziffern / Datum",                &Theme::numbers},
  {"hh",  "Stundenzeiger / Stunden",        &Theme::hourHand},
  {"mh",  "Minutenzeiger / Minuten",        &Theme::minuteHand},
  {"sh",  "Sekundenzeiger / Sekunden",      &Theme::secondHand},
  {"ce",  "Mittelpunkt / Akzent",           &Theme::center},
};

static String hexColor(uint32_t c) {
  char b[8];
  snprintf(b, sizeof(b), "#%06X", (unsigned)(c & 0xFFFFFF));
  return String(b);
}

static bool parseColor(const String &s, uint32_t &out) {
  if (s.length() != 7 || s[0] != '#') return false;
  char *end;
  uint32_t v = strtoul(s.c_str() + 1, &end, 16);
  if (*end) return false;
  out = v;
  return true;
}

void NetManager::handleDesignForm() {
  if (captiveRedirect()) return;
  String b = FPSTR(NAV);
  b += "<h1>Design &amp; Farben</h1><form method=post action=/design><div class=box><h2>Zifferblatt</h2>";
  for (uint8_t d = 0; d < DESIGN_COUNT; d++) {
    b += "<label class=radio><input type=radio name=design value=" + String(d) +
         (d == _s.design ? " checked" : "") + "> " + designName(d) + "</label>";
  }
  b += "</div><div class=box><h2>Drehung</h2><select name=rot>";
  for (uint8_t r = 0; r < 4; r++) {
    b += "<option value=" + String(r) + (r == _s.rotation ? " selected" : "") + ">" +
         String(r * 90) + "° im Uhrzeigersinn</option>";
  }
  b += "</select><p><small>Dreht Anzeige und Touch gemeinsam, z. B. wenn die Uhr anders eingebaut ist.</small></p>";
  b += "</div><div class=box><h2>Farben</h2><small>Gelten für alle Designs.</small>";
  for (auto &f : COLOR_FIELDS) {
    b += "<div class=row><span>" + String(f.label) + "</span><input type=color name=" + f.name +
         " value=\"" + hexColor(_s.theme.*(f.field)) + "\"></div>";
  }
  b += "</div><button type=submit>Speichern</button>";
  b += "<button class=sec type=submit name=reset value=1>Standardfarben</button></form>";
  _server.send(200, "text/html; charset=utf-8", page(b));
}

void NetManager::handleDesignSave() {
  if (_server.hasArg("design")) {
    int d = _server.arg("design").toInt();
    if (d >= 0 && d < DESIGN_COUNT && d != _s.design) {
      _s.design = d;
      settings::saveDesign(_s.design);
    }
  }
  if (_server.hasArg("rot")) {
    int r = _server.arg("rot").toInt();
    if (r >= 0 && r < 4 && r != _s.rotation) {
      _s.rotation = r;
      settings::saveRotation(_s.rotation);
    }
  }
  if (_server.hasArg("reset")) {
    _s.theme = Theme();
  } else {
    for (auto &f : COLOR_FIELDS) {
      uint32_t c;
      if (parseColor(_server.arg(f.name), c)) _s.theme.*(f.field) = c;
    }
  }
  settings::saveTheme(_s.theme);
  _displayChanged = true;
  _server.sendHeader("Location", "/design", true);
  _server.send(303, "text/plain", "");
}

// --------------------------- Buttons --------------------------------------

void NetManager::handleButtonsForm() {
  if (captiveRedirect()) return;
  String b = FPSTR(NAV);
  b += "<h1>Buttons &amp; URLs</h1><p><small>Auf der Uhr nach rechts wischen: linke Seite mit "
       "4 runden Buttons. Nach links wischen: rechte Seite mit 4 Vierteln. "
       "Tippen sendet die URL. Leere URL = Button ohne Funktion (blass).</small></p>";
  b += "<form method=post action=/buttons>";
  for (int i = 0; i < BUTTON_COUNT; i++) {
    const ButtonCfg &c = _s.buttons[i];
    String n = String(i);
    if (i == 0) b += "<h2>Linke Seite (rund)</h2>";
    if (i == 4) b += "<h2>Rechte Seite (Viertel)</h2>";
    b += "<div class=box><b><span class=sw style=\"background:" + hexColor(c.color) + "\"></span>Taste " +
         String(i + 1) + ": " + buttonPosName(i) + "</b>";
    b += "<div class=row><input name=l" + n + " maxlength=" + String(BUTTON_LABEL_MAX) +
         " placeholder=Beschriftung value=\"" + htmlEscape(c.label) + "\">";
    b += "<input type=color name=c" + n + " value=\"" + hexColor(c.color) + "\" style=\"flex:0 0 60px\">";
    b += "<select name=m" + n + " style=\"flex:0 0 90px\"><option value=0" + (c.post ? "" : " selected") +
         ">GET</option><option value=1" + (c.post ? " selected" : "") + ">POST</option></select></div>";
    b += "<label>URL</label><input name=u" + n + " type=url maxlength=" + String(BUTTON_URL_MAX) +
         " placeholder=\"http://192.168.1.50/relay/0?turn=toggle\" value=\"" + htmlEscape(c.url) + "\">";
    b += "<button class=sec type=button onclick=\"t(" + n + ",this)\">Testen (gespeicherte URL)</button></div>";
  }
  b += "<button type=submit>Speichern</button></form>";
  b += "<script>function t(i,el){el.textContent='sende ...';fetch('/test?i='+i).then(r=>r.text())"
       ".then(x=>el.textContent='Ergebnis: '+x).catch(e=>el.textContent='Fehler: '+e)}</script>";
  _server.send(200, "text/html; charset=utf-8", page(b));
}

void NetManager::handleButtonsSave() {
  for (int i = 0; i < BUTTON_COUNT; i++) {
    String n = String(i);
    if (!_server.hasArg("u" + n)) continue;
    ButtonCfg c = _s.buttons[i];
    String label = _server.arg("l" + n);
    label.trim();
    if (label.length() > BUTTON_LABEL_MAX) label = label.substring(0, BUTTON_LABEL_MAX);
    String url = _server.arg("u" + n);
    url.trim();
    if (url.length() > BUTTON_URL_MAX) url = url.substring(0, BUTTON_URL_MAX);
    uint32_t col;
    if (parseColor(_server.arg("c" + n), col)) c.color = col;
    c.label = label;
    c.url = url;
    c.post = _server.arg("m" + n) == "1";
    _s.buttons[i] = c;
    settings::saveButton(i, c);
  }
  _server.sendHeader("Location", "/buttons", true);
  _server.send(303, "text/plain", "");
}

void NetManager::handleButtonTest() {
  int i = _server.arg("i").toInt();
  if (i < 0 || i >= BUTTON_COUNT) { _server.send(400, "text/plain", "ungueltig"); return; }
  String text;
  int code = sendButtonRequest(_s.buttons[i], text);
  _server.send(200, "text/plain; charset=utf-8", text + (code > 0 ? "" : " (" + String(code) + ")"));
}

// --------------------------- Zeitzone -------------------------------------

static bool validTz(const String &tz) {
  if (tz.isEmpty() || tz.length() > TZ_MAX) return false;
  for (char c : tz) {
    if (!(isalnum((unsigned char)c) || strchr("+-:,./<>", c))) return false;
  }
  return isalpha((unsigned char)tz[0]) || tz[0] == '<';
}

void NetManager::handleTimeForm() {
  if (captiveRedirect()) return;
  String b = FPSTR(NAV);
  b += "<h1>Zeitzone</h1><form method=post action=/zeit><div class=box>";
  b += "<label for=z>Zeitzone</label><select id=z name=tz>";
  bool known = false;
  for (int i = 0; i < TIMEZONE_COUNT; i++) {
    bool sel = _s.tz == TIMEZONES[i].posix;
    known |= sel;
    b += "<option value=\"" + String(TIMEZONES[i].posix) + "\"" + (sel ? " selected" : "") + ">" +
         TIMEZONES[i].name + "</option>";
  }
  b += "<option value=\"\"" + String(known ? "" : " selected") + ">Eigene (unten eintragen)</option></select>";
  b += "<label for=c>Eigene Zeitzone (POSIX-Format, optional)</label><input id=c name=custom maxlength=" +
       String(TZ_MAX) + " placeholder=\"CET-1CEST,M3.5.0,M10.5.0/3\" value=\"" +
       (known ? String() : htmlEscape(_s.tz)) + "\">";
  b += "<p><small>Ein Eintrag hier hat Vorrang vor der Liste. Aktuell: <code>" + htmlEscape(_s.tz) +
       "</code></small></p></div><button type=submit>Speichern</button></form>";
  _server.send(200, "text/html; charset=utf-8", page(b));
}

void NetManager::handleTimeSave() {
  String tz = _server.arg("custom");
  tz.trim();
  if (tz.isEmpty()) tz = _server.arg("tz");
  if (!validTz(tz)) {
    _server.send(400, "text/html; charset=utf-8",
                 page("<h1>Fehler</h1><p>Ungültige Zeitzone.</p><p><a href=/zeit>Zurück</a></p>"));
    return;
  }
  _s.tz = tz;
  settings::saveTimezone(tz);
  setenv("TZ", tz.c_str(), 1);   // sofort wirksam, NTP läuft unverändert weiter
  tzset();
  Serial.printf("[Zeit] Zeitzone: %s\n", tz.c_str());
  _server.sendHeader("Location", "/zeit", true);
  _server.send(303, "text/plain", "");
}

// --------------------------- OTA-Update -----------------------------------
// Standard-Partitionstabelle: zwei App-Bereiche (app0/app1, je 1,25 MB). Das neue
// Image wird in den gerade nicht laufenden Bereich geschrieben und erst nach
// erfolgreicher Prüfung aktiviert. Bei Abbruch bleibt die alte Firmware aktiv.

void NetManager::handleUpdateForm() {
  if (captiveRedirect()) return;
  const esp_partition_t *run = esp_ota_get_running_partition();
  String b = FPSTR(NAV);
  b += "<h1>Firmware-Update</h1><div class=box>Installiert: <b>v" FW_VERSION "</b><br>"
       "Läuft aus Bereich: " + String(run ? run->label : "?") + "</div>";
  b += "<div class=box><label for=f>Neue Firmware (<b>…-app.bin</b>, nicht die -full.bin)</label>"
       "<input id=f type=file accept=.bin><button id=go type=button onclick=up()>Hochladen &amp; installieren</button>"
       "<p id=st></p></div>";
  b += "<p><small>Die Uhr startet danach neu. WLAN, Farben, Buttons und Zeitzone bleiben erhalten. "
       "Schlägt das Update fehl, läuft die bisherige Firmware weiter.</small></p>";
  b += "<script>function up(){var f=document.getElementById('f').files[0],st=document.getElementById('st');"
       "if(!f){st.textContent='Bitte zuerst eine Datei wählen.';return}"
       "if(/full/i.test(f.name)&&!confirm('Das sieht nach der -full.bin aus. Trotzdem senden?'))return;"
       "document.getElementById('go').disabled=true;var fd=new FormData();fd.append('fw',f,f.name);"
       "var x=new XMLHttpRequest();x.open('POST','/update?size='+f.size);"
       "x.upload.onprogress=function(e){if(e.lengthComputable)st.textContent='Übertrage … '+Math.round(e.loaded*100/e.total)+' %'};"
       "x.onload=function(){st.innerHTML=x.responseText;if(x.status==200)setTimeout(function(){location.href='/'},15000)};"
       "x.onerror=function(){st.textContent='Verbindung abgebrochen.';document.getElementById('go').disabled=false};"
       "x.send(fd)}</script>";
  _server.send(200, "text/html; charset=utf-8", page(b));
}

void NetManager::handleUpdateUpload() {
  HTTPUpload &up = _server.upload();
  switch (up.status) {
    case UPLOAD_FILE_START:
      _otaError = "";
      _otaActive = true;
      _otaPercent = -1;
      _otaTotal = _server.hasArg("size") ? _server.arg("size").toInt() : 0;
      if (_otaTotal) _otaPercent = 0;
      if (_otaCb) _otaCb();
      Serial.printf("[OTA] Start: %s (%u Bytes)\n", up.filename.c_str(), (unsigned)_otaTotal);
      if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) _otaError = Update.errorString();
      break;

    case UPLOAD_FILE_WRITE:
      if (_otaError.length()) break;
      // Erster Block: nur App-Images annehmen (App-Beschreibung bei Offset 32, Magic 0xABCD5432).
      // Hinweis: Der WebServer zählt totalSize erst NACH diesem Aufruf hoch, beim ersten
      // Block ist totalSize also noch 0.
      if (up.totalSize == 0) {
        if (up.currentSize < 36) {
          _otaError = "Datei zu klein.";
          Update.abort();
          break;
        }
        const uint8_t *d = up.buf;
        if (d[0] != 0xE9 || d[32] != 0x32 || d[33] != 0x54 || d[34] != 0xCD || d[35] != 0xAB) {
          _otaError = "Keine App-Firmware. Bitte die Datei ...-app.bin verwenden, nicht die -full.bin.";
          Update.abort();
          break;
        }
      }
      if (Update.write(up.buf, up.currentSize) != up.currentSize) {
        _otaError = Update.errorString();
        Update.abort();
        break;
      }
      if (_otaTotal) {
        int p = min(100, (int)((uint64_t)(up.totalSize + up.currentSize) * 100 / _otaTotal));
        if (p != _otaPercent) { _otaPercent = p; if (_otaCb) _otaCb(); }
      }
      break;

    case UPLOAD_FILE_END:
      if (_otaError.isEmpty() && !Update.end(true)) _otaError = Update.errorString();
      Serial.printf("[OTA] Ende: %u Bytes, %s\n", (unsigned)up.totalSize,
                    _otaError.isEmpty() ? "OK" : _otaError.c_str());
      if (_otaError.length()) _otaActive = false;
      break;

    case UPLOAD_FILE_ABORTED:
      Update.abort();
      _otaError = "Übertragung abgebrochen.";
      _otaActive = false;
      break;
  }
}

void NetManager::handleUpdateDone() {
  if (_otaError.length() || !Update.isFinished()) {
    _otaActive = false;
    _server.send(500, "text/html; charset=utf-8",
                 "<b>Update fehlgeschlagen:</b> " + htmlEscape(_otaError.length() ? _otaError : String("unvollständig")) +
                 "<br>Die bisherige Firmware läuft weiter.");
    return;
  }
  _server.send(200, "text/html; charset=utf-8",
               "<b>Update erfolgreich.</b> Die Uhr startet neu, diese Seite lädt in 15 s neu.");
  _otaPercent = 100;
  _restartPending = true;
  _restartAt = millis() + 1500;
}
