#include "net_manager.h"
#include <ESPmDNS.h>
#include <time.h>
#include "button_action.h"
#include "ha_client.h"
#include "version.h"
#include "board.h"

#if BOARD_RECT
  #define BOARD_RECT_SEL(rect, round) rect
#else
  #define BOARD_RECT_SEL(rect, round) round
#endif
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

// Gemeinsames Layout aller Seiten: komplett eingebettet (kein CDN, keine externen Dateien),
// ca. 3 KB. Farben als CSS-Variablen, helles Schema automatisch nach Systemeinstellung.
static const char PAGE_HEAD[] PROGMEM = R"HTML(<!doctype html><html lang="en"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="dark light"><title>)HTML";
static const char PAGE_HEAD2[] PROGMEM = R"HTML( · Smart-Klokje</title><style>
:root{--bg:#0f1115;--card:#1a1d23;--line:#2b3039;--tx:#e8eaed;--mut:#9aa0a6;--ac:#ff5a4e;--ac2:#ff8a65;--ok:#3ecf8e}
@media(prefers-color-scheme:light){:root{--bg:#f3f4f6;--card:#fff;--line:#e2e5ea;--tx:#1d2127;--mut:#68707c}}
*{box-sizing:border-box}body{font:15px/1.5 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;background:var(--bg);color:var(--tx);margin:0}
header{position:sticky;top:0;z-index:2;background:var(--card);border-bottom:1px solid var(--line)}
.top{max-width:560px;margin:auto;padding:10px 16px 0;display:flex;align-items:center;gap:10px}
.top b{font-size:1.1em;letter-spacing:.3px}.top span{margin-left:auto;color:var(--mut);font-size:.8em}
nav{max-width:560px;margin:auto;display:flex;gap:4px;overflow-x:auto;padding:8px 12px;scrollbar-width:none}
nav a{flex:none;padding:6px 12px;border-radius:99px;color:var(--mut);text-decoration:none;font-size:.9em}
nav a.on,nav a:hover{background:var(--ac);color:#fff}
main{max-width:560px;margin:auto;padding:8px 16px 24px}h1{font-size:1.35em;margin:16px 0 8px}
h2{font-size:1em;margin:0 0 8px}a{color:var(--ac)}small,.mut{color:var(--mut);font-size:.85em}
.box{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:14px 16px;margin:12px 0}
label{display:block;margin:12px 0 4px;font-weight:500}
input,select,button{width:100%;padding:10px 12px;font:inherit;border-radius:10px;border:1px solid var(--line);background:var(--bg);color:var(--tx)}
input:focus,select:focus{outline:2px solid var(--ac);outline-offset:-1px}
button{background:linear-gradient(135deg,var(--ac),var(--ac2));color:#fff;border:0;margin-top:16px;font-weight:600;cursor:pointer}
button.sec{background:var(--line);color:var(--tx);margin-top:8px}button:disabled{opacity:.5}
input[type=color]{padding:3px;height:42px;cursor:pointer}input[type=range]{padding:0;accent-color:var(--ac)}
.row{display:flex;gap:8px;align-items:center;margin:6px 0}.row>*{flex:1}
.kv{display:grid;grid-template-columns:auto 1fr;gap:4px 14px}.kv dt{color:var(--mut)}.kv dd{margin:0;font-weight:500}
.tiles{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:10px}
.tiles a{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:14px;text-decoration:none;color:var(--tx);font-weight:600}
.tiles a small{display:block;font-weight:400}.tiles a:hover{border-color:var(--ac)}
.sw{display:inline-block;width:14px;height:14px;border-radius:50%;vertical-align:-2px;margin-right:6px}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(120px,1fr));gap:12px;margin-top:10px}
.th{text-align:center;cursor:pointer;font-size:.82em;margin:0;font-weight:400}.th input{display:none}
.th img{width:110px;height:110px;border-radius:50%;border:3px solid var(--line);display:block;margin:0 auto 6px;background:var(--card);transition:.15s}
.th input:checked+img{border-color:var(--ac);box-shadow:0 0 0 4px rgba(255,90,78,.25)}
output{font-weight:600;color:var(--ac)}pre{white-space:pre-wrap;font-size:.82em;margin:8px 0 0;font-family:ui-monospace,Menlo,monospace}
.k1 .ku,.k2 .ku,.k0 .kh,.k2 .kb,.m0 .mc{display:none}
footer{text-align:center;color:var(--mut);font-size:.8em;padding:0 0 24px}
</style></head><body><header><div class=top><svg width=26 height=26 viewBox="0 0 26 26"><circle cx=13 cy=13 r=11.5 fill=none stroke="#ff5a4e" stroke-width=2.5 /><path d="M13 6v7l5 3" fill=none stroke="currentColor" stroke-width=2.2 stroke-linecap=round /></svg><b>Smart-Klokje</b><span>v)HTML" FW_VERSION R"HTML(</span></div>
<nav><a href=/>Status</a><a href=/design>Design</a><a href=/buttons>Buttons</a><a href=/time>Time zone</a><a href=/touch>Touch</a><a href=/update>Update</a><a href=/wifi>Wi-Fi</a></nav></header><main>)HTML";
static const char PAGE_TAIL[] PROGMEM =
    "</main><footer>Smart-Klokje v" FW_VERSION "</footer><script>for(const a of document.querySelectorAll('nav a'))"
    "if(a.pathname==location.pathname)a.className='on'</script></body></html>";

// Hostname für den Seitentitel (ab v2.25), damit mehrere Uhren in Browser-Tabs unterscheidbar sind
static const String *g_host = nullptr;

static String page(const String &body) {
  String s = FPSTR(PAGE_HEAD);
  s += g_host ? htmlEscape(*g_host) : String("Smart-Klokje");
  s += FPSTR(PAGE_HEAD2);
  s += body;
  s += FPSTR(PAGE_TAIL);
  return s;
}

// ---------------------------------------------------------------------------

void NetManager::begin() {
  WiFi.persistent(false);   // Zugangsdaten verwalten wir selbst (Preferences)
  WiFi.setHostname(_s.hostname.c_str());
  g_host = &_s.hostname;
  registerRoutes();

  if (_s.wifiSsid.isEmpty()) {
    Serial.println("[WiFi] No credentials stored -> setup portal");
    startPortal();
    return;
  }
  Serial.printf("[WiFi] Connecting to \"%s\" ...\n", _s.wifiSsid.c_str());
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(_s.wifiSsid.c_str(), _s.wifiPass.c_str());
  _mode = Mode::Connecting;
  _modeSince = millis();
}

void NetManager::onConnected() {
  _mode = Mode::Connected;
  Serial.printf("[WiFi] Connected, IP %s\n", WiFi.localIP().toString().c_str());
  configTzTime(_s.tz.c_str(), "pool.ntp.org", "time.cloudflare.com", "ptbtime1.ptb.de");
  if (MDNS.begin(_s.hostname.c_str())) MDNS.addService("http", "tcp", 80);
  if (!_serverStarted) { _server.begin(); _serverStarted = true; }
}

void NetManager::scanNetworks() {
  Serial.println("[WiFi] Scanning networks ...");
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
                    (WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? ", open" : "") + ")</option>";
  }
  WiFi.scanDelete();
  Serial.printf("[WiFi] %d networks found\n", n);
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
  Serial.printf("[WiFi] Setup AP \"%s\" active, http://%s/\n", AP_SSID,
                WiFi.softAPIP().toString().c_str());
}

void NetManager::loop() {
  uint32_t now = millis();

  switch (_mode) {
    case Mode::Connecting:
      if (WiFi.status() == WL_CONNECTED) {
        onConnected();
      } else if (now - _modeSince > CONNECT_TIMEOUT_MS) {
        Serial.println("[WiFi] Connection failed -> setup portal");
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
        Serial.println("[WiFi] Portal timeout -> restart");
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
  _server.on("/hostname", HTTP_POST, [this] { handleHostSave(); });
  _server.on("/rescan", HTTP_GET, [this] {
    scanNetworks();
    _server.sendHeader("Location", "/wifi", true);
    _server.send(302, "text/plain", "");
  });
  _server.on("/design", HTTP_GET, [this] { handleDesignForm(); });
  _server.on("/design", HTTP_POST, [this] { handleDesignSave(); });
  _server.on("/buttons", HTTP_GET, [this] { handleButtonsForm(); });
  _server.on("/buttons", HTTP_POST, [this] { handleButtonsSave(); });
  _server.on("/time", HTTP_GET, [this] { handleTimeForm(); });
  _server.on("/time", HTTP_POST, [this] { handleTimeSave(); });
  _server.on("/zeit", HTTP_GET, [this] {   // alte Adresse (bis v2.25), z. B. Lesezeichen
    _server.sendHeader("Location", "/time", true);
    _server.send(301, "text/plain", "");
  });
  _server.on("/update", HTTP_GET, [this] { handleUpdateForm(); });
  _server.on("/update", HTTP_POST, [this] { handleUpdateDone(); }, [this] { handleUpdateUpload(); });
  _server.on("/thumb", HTTP_GET, [this] {
    if (!_thumbCb) { _server.send(404, "text/plain", ""); return; }
    int d = _server.arg("d").toInt();
    if (d < 0 || d >= DESIGN_COUNT) { _server.send(400, "text/plain", ""); return; }
    _thumbCb((uint8_t)d, _server);
  });
  _server.on("/touch", HTTP_GET, [this] { handleTouchForm(); });
  _server.on("/touch", HTTP_POST, [this] { handleTouchSave(); });
  _server.on("/touchlog", HTTP_GET, [this] {
    _server.sendHeader("Cache-Control", "no-store");
    _server.send(200, "text/plain; charset=utf-8", _touchLog.length() ? _touchLog : String("(no gesture yet)"));
  });
  _server.on("/test", HTTP_GET, [this] { handleButtonTest(); });
  _server.on("/ha", HTTP_POST, [this] { handleHaSave(); });
  _server.on("/hatest", HTTP_GET, [this] { handleHaTest(); });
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

  time_t t = time(nullptr);
  tm lt;
  localtime_r(&t, &lt);
  char buf[32];
  strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &lt);
  int rssi = WiFi.RSSI();
  const char *q = rssi > -60 ? "excellent" : rssi > -70 ? "good" : rssi > -80 ? "fair" : "weak";

  String b = "<h1>Status</h1><div class=box><dl class=kv>";
  b += "<dt>Time</dt><dd>" + String(timeSynced() ? buf : "not synchronized yet") + "</dd>";
  b += "<dt>Design</dt><dd>" + String(designName(_s.design)) + "</dd>";
  b += "<dt>Rotation</dt><dd>" + String(_s.rotation * 90) + "°</dd>";
  b += "<dt>Wi-Fi</dt><dd>" + htmlEscape(_s.wifiSsid) + "</dd>";
  b += "<dt>Signal</dt><dd>" + String(rssi) + " dBm (" + q + ")</dd>";
  b += "<dt>Address</dt><dd>" + WiFi.localIP().toString() + " · " + htmlEscape(_s.hostname) + ".local</dd>";
  b += "<dt>Firmware</dt><dd>v" FW_VERSION "</dd>";
  b += "<dt>Device</dt><dd>" + htmlEscape(board::NAME) + "</dd>";
  b += "<dt>Hardware</dt><dd><small>" + htmlEscape(board::info()) + "</small></dd></dl></div>";
  b += "<div class=tiles>"
       "<a href=/design>Design &amp; colors<small>Clock face, colors, rotation</small></a>"
       "<a href=/buttons>Buttons<small>URLs &amp; Home Assistant</small></a>"
       "<a href=/time>Time zone<small>incl. daylight saving</small></a>"
       "<a href=/touch>Touch<small>Tune swipes</small></a>"
       "<a href=/update>Update<small>Firmware over Wi-Fi</small></a>"
       "<a href=/wifi>Wi-Fi<small>Change network</small></a></div>";
  _server.send(200, "text/html; charset=utf-8", page(b));
}

void NetManager::handleWifiForm() {
  if (captiveRedirect()) return;
  _lastPortalActivity = millis();
  String b = "<h1>Wi-Fi setup</h1>";
  b += "<form method=post action=/wifi><div class=box>";
  b += "<label>Networks found</label><select onchange=\"document.getElementById('s').value=this.value\">";
  b += "<option value=\"\">– select –</option>" + _scanOptions + "</select>";
  b += "<p><small><a href=/rescan>Scan again</a></small></p>";
  b += "<label for=s>Network name (SSID)</label><input id=s name=ssid maxlength=32 required value=\"" +
       htmlEscape(_s.wifiSsid) + "\">";
  b += "<label for=p>Password</label><input id=p name=pass type=password maxlength=64></div>";
  b += "<button type=submit>Save &amp; restart</button></form>";
  b += "<form method=post action=/hostname><div class=box><h2>Device name on the network</h2>"
       "<label for=h>Hostname</label><input id=h name=host maxlength=" + String(HOSTNAME_MAX) +
       " pattern=\"[A-Za-z0-9]([A-Za-z0-9\\-]*[A-Za-z0-9])?\" value=\"" + htmlEscape(_s.hostname) + "\">"
       "<small>Letters, digits and hyphen. The clock is then reachable at "
       "<b>http://&lt;name&gt;.local</b> and shows up like this in your router. Leave empty = default: " +
       defaultHostname() + "</small></div><button type=submit>Save &amp; restart</button></form>";
  b += "<p><small>" + htmlEscape(board::NAME) + "<br>" + htmlEscape(board::info()) + "</small></p>";
  _server.send(200, "text/html; charset=utf-8", page(b));
}

void NetManager::handleHostSave() {
  String h = _server.arg("host");
  h.trim();
  if (h.isEmpty()) h = defaultHostname();
  if (!validHostname(h)) {
    _server.send(400, "text/html; charset=utf-8",
                 page("<h1>Error</h1><p>Invalid name. Allowed are A–Z, a–z, 0–9 and hyphen "
                      "(not at the start or end), at most 32 characters.</p><p><a href=/wifi>Back</a></p>"));
    return;
  }
  settings::saveHostname(h);
  _s.hostname = h;
  Serial.printf("[WiFi] New hostname \"%s\", restarting\n", h.c_str());
  _server.send(200, "text/html; charset=utf-8",
               page("<h1>Saved</h1><div class=box>The clock restarts and will shortly be reachable at "
                    "<a href=\"http://" + h + ".local/\">http://" + h + ".local</a>.</div>"
                    "<small>Some routers only show the new name after a while.</small>"));
  _restartPending = true;
  _restartAt = millis() + 1500;
}

void NetManager::handleWifiSave() {
  String ssid = _server.arg("ssid");
  String pass = _server.arg("pass");
  ssid.trim();
  if (ssid.isEmpty() || ssid.length() > 32 || pass.length() > 64) {
    _server.send(400, "text/html; charset=utf-8",
                 page("<h1>Error</h1><p>Invalid input.</p><p><a href=/wifi>Back</a></p>"));
    return;
  }
  settings::saveWifi(ssid, pass);
  _s.wifiSsid = ssid;
  _s.wifiPass = pass;
  Serial.printf("[WiFi] New credentials for \"%s\" saved, restarting\n", ssid.c_str());
  _server.send(200, "text/html; charset=utf-8",
               page("<h1>Saved</h1><p>The clock restarts and connects to <b>" +
                    htmlEscape(ssid) + "</b>.</p><p><small>If that fails, the setup "
                    "access point appears again after about 20 seconds.</small></p>"));
  _restartPending = true;
  _restartAt = millis() + 1500;
}

void NetManager::handleNotFound() {
  if (captiveRedirect()) return;
  _server.send(404, "text/plain", "Not found");
}

// --------------------------- Design & Farben ------------------------------



struct ColorField { const char *name; const char *label; uint32_t Theme::*field; };
static const ColorField COLOR_FIELDS[] = {
  {"bg",  "Background",                     &Theme::background},
  {"rg",  "Ring / bezel",                   &Theme::ring},
  {"tk",  "Minute ticks, secondary text",   &Theme::ticks},
  {"th",  "Hour markers",                   &Theme::ticksHour},
  {"nu",  "Numerals / date",                &Theme::numbers},
  {"hh",  "Hour hand / hours",              &Theme::hourHand},
  {"mh",  "Minute hand / minutes",          &Theme::minuteHand},
  {"sh",  "Second hand / seconds",          &Theme::secondHand},
  {"ce",  "Center / accent",                &Theme::center},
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
  String b;
  b += "<h1>Design &amp; colors</h1><form id=df method=post action=/design><div class=box><h2>Clock face</h2>"
       "<small>Tap to select a design right away. The preview uses your saved colors.</small><div class=grid>";
  // Kennung der Farben, damit der Browser nach Farbänderungen neue Bilder lädt
  uint32_t h = 2166136261u;
  const uint8_t *tp = (const uint8_t *)&_s.theme;
  for (size_t i = 0; i < sizeof(Theme); i++) h = (h ^ tp[i]) * 16777619u;
  String v = String(h, HEX);
  for (uint8_t d = 0; d < DESIGN_COUNT; d++) {
    b += "<label class=th><input type=radio name=design value=" + String(d) +
         (d == _s.design ? " checked" : "") + " onchange=\"document.getElementById('df').submit()\">"
         "<img loading=lazy alt=\"\"" BOARD_RECT_SEL(" style=\"border-radius:14px\"", "") " src=\"/thumb?d=" + String(d) + "&v=" + v + "\">" + designName(d) + "</label>";
  }
  b += "</div>";
  b += "</div><div class=box><h2>Rotation</h2><select name=rot>";
  for (uint8_t r = 0; r < 4; r++) {
    b += "<option value=" + String(r) + (r == _s.rotation ? " selected" : "") + ">" +
         String(r * 90) + "° clockwise</option>";
  }
  b += "</select><p><small>Rotates display and touch together, e.g. if the clock is mounted differently.</small></p>";
  b += "</div><div class=box><h2>Colors</h2><small>Apply to all designs.</small>";
  for (auto &f : COLOR_FIELDS) {
    b += "<div class=row><span>" + String(f.label) + "</span><input type=color name=" + f.name +
         " value=\"" + hexColor(_s.theme.*(f.field)) + "\"></div>";
  }
  b += "</div><button type=submit>Save</button>";
  b += "<button class=sec type=submit name=reset value=1>Default colors</button>";
  b += "<button class=sec type=submit name=reset value=2>Neon colors</button></form>";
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
  if (_server.arg("reset") == "2") {
    uint32_t *f[9] = {&_s.theme.background, &_s.theme.ring, &_s.theme.ticks, &_s.theme.ticksHour,
                      &_s.theme.numbers, &_s.theme.hourHand, &_s.theme.minuteHand,
                      &_s.theme.secondHand, &_s.theme.center};
    for (int i = 0; i < 9; i++) *f[i] = NEON_COLORS[i];
  } else if (_server.hasArg("reset")) {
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
  String b;
#if BOARD_RECT
  b += "<h1>Buttons</h1><p><small>Swipe right on the clock: left page with "
       "4 triangles (top, right, bottom, left). Swipe left: right page with 4 quarters. "
#else
  b += "<h1>Buttons</h1><p><small>Swipe right on the clock: left page with "
       "4 round buttons. Swipe left: right page with 4 quarters. "
#endif
       "A button either calls a URL or talks to Home Assistant. "
       "Unassigned buttons appear faded.</small></p>";

  // Home-Assistant-Zugang (gilt für alle Buttons)
  b += "<form method=post action=/ha><div class=box><h2>Home Assistant</h2>"
       "<label for=hu>Address</label><input id=hu name=hu type=url maxlength=" + String(HA_URL_MAX) +
       " placeholder=\"http://homeassistant.local:8123\" value=\"" + htmlEscape(_s.haUrl) + "\">"
       "<label for=ht>Long-Lived Access Token</label><input id=ht name=ht type=password autocomplete=off maxlength=" +
       String(HA_TOKEN_MAX) + " placeholder=\"" +
       (_s.haToken.length() ? "saved – leave empty = unchanged" : "in HA: Profile › Security › Create token") +
       "\">";
  if (_s.haToken.length())
    b += "<label class=row style=\"font-weight:400\"><input type=checkbox name=hx value=1 style=\"flex:0 0 20px\">"
         "<span>Delete token</span></label>";
  b += "<p><small>The token is stored on the clock only and never shown again. "
       "No certificate check for https.</small></p>"
       "<button type=submit>Save access</button>"
       "<button class=sec type=button onclick=\"q('/hatest',this)\">Test connection</button></div></form>";

  b += "<form method=post action=/buttons>";
  for (int i = 0; i < BUTTON_COUNT; i++) {
    const ButtonCfg &c = _s.buttons[i];
    String n = String(i);
    if (i == 0) b += BOARD_RECT ? "<h2>Left page (triangles)</h2>" : "<h2>Left page (round)</h2>";
    if (i == 4) b += "<h2>Right page (quarters)</h2>";
    b += "<div class=\"box k" + String(c.kind) + " m" + String(c.haMode) + "\" id=b" + n +
         "><b><span class=sw style=\"background:" + hexColor(c.color) + "\"></span>Button " +
         String(i + 1) + ": " + buttonPosName(i) +
         (designStyle(_s.design) == STYLE_TILES ? String(" · tile ") + buttonTileName(i) : String()) + "</b>";
    b += "<div class=row><input name=l" + n + " maxlength=" + String(BUTTON_LABEL_MAX) +
         " placeholder=Label value=\"" + htmlEscape(c.label) + "\">";
    b += "<input type=color name=c" + n + " value=\"" + hexColor(c.color) + "\" style=\"flex:0 0 60px\"></div>";
    b += "<select name=k" + n + " onchange=\"K(this," + n + ")\">";
    static const char *KINDS[] = {"Call URL", "Home Assistant: button", "Home Assistant: fader"};
    for (int k = 0; k <= KIND_HA_FADER; k++)
      b += "<option value=" + String(k) + (c.kind == k ? " selected" : "") + ">" + KINDS[k] + "</option>";
    b += "</select>";
    // URL
    b += "<div class=ku><div class=row><input name=u" + n + " type=url maxlength=" + String(BUTTON_URL_MAX) +
         " placeholder=\"http://192.168.1.50/relay/0?turn=toggle\" value=\"" + htmlEscape(c.url) + "\">";
    b += "<select name=m" + n + " style=\"flex:0 0 90px\"><option value=0" + (c.post ? "" : " selected") +
         ">GET</option><option value=1" + (c.post ? " selected" : "") + ">POST</option></select></div>";
    b += "<button class=sec type=button onclick=\"q('/test?i=" + n + "',this)\">Test (saved URL)</button></div>";
    // Home Assistant
    b += "<div class=kh><label>entity_id</label><input name=e" + n + " maxlength=" + String(HA_ENTITY_MAX) +
         " placeholder=\"light.living_room\" value=\"" + htmlEscape(c.entity) + "\" autocapitalize=off>";
    b += "<div class=kb><label>On tap</label><select name=a" + n + " onchange=\"M(this," + n + ")\">";
    static const char *MODES[] = {"automatic (toggle, start, press …)", "Send action", "Send event",
                                  "Trigger (webhook, no response)"};
    for (int m = 0; m <= HA_TRIGGER; m++)
      b += "<option value=" + String(m) + (c.haMode == m ? " selected" : "") + ">" + MODES[m] + "</option>";
    b += "</select><div class=mc><div class=row><input name=s" + n + " maxlength=" + String(HA_CALL_MAX) +
         " placeholder=\"light.turn_on / event type / webhook ID\" value=\"" + htmlEscape(c.haCall) + "\" autocapitalize=off></div>"
         "<input name=d" + n + " maxlength=" + String(HA_DATA_MAX) +
         " placeholder='Data (JSON, optional), e.g. {\"brightness_pct\":40}' value=\"" + htmlEscape(c.haData) +
         "\" autocapitalize=off></div></div>";
    b += "<div class=row><button class=sec type=button onclick=\"q('/hatest?i=" + n +
         "',this)\">Query state</button><button class=\"sec kb\" type=button onclick=\"q('/hatest?f=1&i=" + n +
         "',this)\">Fire</button></div></div>";
    b += "</div>";
  }
  b += "<div class=box><small><b>Home Assistant: button</b> shows the entity's state and fires an action "
       "on tap. Automatic means: toggle light, switch, fan, cover, input_boolean …, "
       "start script/scene, press button, lock/unlock lock, only display sensors. "
       "A custom action (e.g. <code>light.turn_on</code>) receives the entity_id plus the JSON data; "
       "an event (e.g. <code>klokje_button</code>) receives the data and, if set, the entity_id. "
       "A <b>trigger</b> calls the webhook with the given ID (in HA: automation with trigger "
       "“Webhook”), sends the JSON data along and does not wait for a response; the clock shows "
       "“sent” right away and does not query any state (entity_id may stay empty, no token needed).<br><br>"
       "<b>Home Assistant: fader</b> sets a value: brightness (light), position (cover, valve), "
       "speed (fan), volume (media_player), target temperature (climate) or the value of "
       "input_number/number. On the clock: "
       BOARD_RECT_SEL("drag clockwise across the wedge (Tiles design: bottom to top); ",
                      "round button from bottom to top, drag quarters clockwise "
                      "(Tiles design: bottom to top); ")
       "the value is sent on release. A gesture that starts on a fader never switches pages.</small></div>";
  b += "<button type=submit>Save</button></form>";
  b += "<script>function q(u,el){const o=el.textContent;el.textContent='…';fetch(u).then(r=>r.text())"
       ".then(x=>{el.textContent=o;alert(x)}).catch(e=>{el.textContent=o;alert('Error: '+e)})}"
       "function K(s,i){const d=document.getElementById('b'+i);d.className=d.className.replace(/k\\d/,'k'+s.value)}"
       "function M(s,i){const d=document.getElementById('b'+i);d.className=d.className.replace(/m\\d/,'m'+s.value)}"
       "</script>";
  _server.send(200, "text/html; charset=utf-8", page(b));
}

// entity_id: domain.objekt aus a-z, 0-9, _
static bool validEntity(const String &e) {
  if (e.isEmpty()) return true;
  int dot = e.indexOf('.');
  if (dot <= 0 || dot == (int)e.length() - 1 || e.indexOf('.', dot + 1) >= 0) return false;
  for (char c : e)
    if (!(islower((unsigned char)c) || isdigit((unsigned char)c) || c == '_' || c == '.')) return false;
  return true;
}

// Action "domain.service" bzw. Event-Typ: keine Zeichen, die den URL-Pfad verändern
static bool validCall(const String &c) {
  for (char ch : c)
    if (!(isalnum((unsigned char)ch) || ch == '_' || ch == '.' || ch == '-')) return false;
  return true;
}

static String clip(String s, int max) {
  s.trim();
  if ((int)s.length() > max) s = s.substring(0, max);
  return s;
}

void NetManager::handleButtonsSave() {
  for (int i = 0; i < BUTTON_COUNT; i++) {
    String n = String(i);
    if (!_server.hasArg("u" + n)) continue;
    ButtonCfg c = _s.buttons[i];
    uint32_t col;
    if (parseColor(_server.arg("c" + n), col)) c.color = col;
    c.label = clip(_server.arg("l" + n), BUTTON_LABEL_MAX);
    c.url = clip(_server.arg("u" + n), BUTTON_URL_MAX);
    c.post = _server.arg("m" + n) == "1";
    int k = _server.arg("k" + n).toInt();
    c.kind = (k >= 0 && k <= KIND_HA_FADER) ? k : KIND_URL;
    String e = clip(_server.arg("e" + n), HA_ENTITY_MAX);
    e.toLowerCase();
    if (validEntity(e)) c.entity = e;
    int a = _server.arg("a" + n).toInt();
    c.haMode = (a >= 0 && a <= HA_TRIGGER) ? a : HA_AUTO;
    String call = clip(_server.arg("s" + n), HA_CALL_MAX);
    if (validCall(call)) c.haCall = call;
    c.haData = clip(_server.arg("d" + n), HA_DATA_MAX);
    _s.buttons[i] = c;
    settings::saveButton(i, c);
  }
  _buttonsChanged = true;
  _server.sendHeader("Location", "/buttons", true);
  _server.send(303, "text/plain", "");
}

void NetManager::handleHaSave() {
  String url = clip(_server.arg("hu"), HA_URL_MAX);
  while (url.endsWith("/")) url.remove(url.length() - 1);
  if (url.length() && !url.startsWith("http://") && !url.startsWith("https://")) url = "http://" + url;
  String token = clip(_server.arg("ht"), HA_TOKEN_MAX);
  if (_server.hasArg("hx")) _s.haToken = "";
  else if (token.length()) _s.haToken = token;
  _s.haUrl = url;
  settings::saveHa(_s.haUrl, _s.haToken);
  _buttonsChanged = true;
  _server.sendHeader("Location", "/buttons", true);
  _server.send(303, "text/plain", "");
}

// /hatest            -> Verbindung prüfen
// /hatest?i=N        -> Zustand der Entity von Button N
// /hatest?i=N&f=1    -> Button N auslösen
void NetManager::handleHaTest() {
  String r;
  if (!_server.hasArg("i")) {
    r = ha::testConnection(_s.haUrl, _s.haToken);
  } else {
    int i = _server.arg("i").toInt();
    if (i < 0 || i >= BUTTON_COUNT) { _server.send(400, "text/plain", "invalid"); return; }
    r = _server.hasArg("f") ? ha::fire(_s, i) : ha::describe(_s, i);
    r = "Saved settings of button " + String(i + 1) + ":\n" + r;
  }
  _server.sendHeader("Cache-Control", "no-store");
  _server.send(200, "text/plain; charset=utf-8", r);
}

void NetManager::handleButtonTest() {
  int i = _server.arg("i").toInt();
  if (i < 0 || i >= BUTTON_COUNT) { _server.send(400, "text/plain", "invalid"); return; }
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
  String b;
  b += "<h1>Time zone</h1><form method=post action=/time><div class=box>";
  b += "<label for=z>Time zone</label><select id=z name=tz>";
  bool known = false;
  for (int i = 0; i < TIMEZONE_COUNT; i++) {
    bool sel = _s.tz == TIMEZONES[i].posix;
    known |= sel;
    b += "<option value=\"" + String(TIMEZONES[i].posix) + "\"" + (sel ? " selected" : "") + ">" +
         TIMEZONES[i].name + "</option>";
  }
  b += "<option value=\"\"" + String(known ? "" : " selected") + ">Custom (enter below)</option></select>";
  b += "<label for=c>Custom time zone (POSIX format, optional)</label><input id=c name=custom maxlength=" +
       String(TZ_MAX) + " placeholder=\"CET-1CEST,M3.5.0,M10.5.0/3\" value=\"" +
       (known ? String() : htmlEscape(_s.tz)) + "\">";
  b += "<p><small>An entry here takes precedence over the list. Current: <code>" + htmlEscape(_s.tz) +
       "</code></small></p></div><button type=submit>Save</button></form>";
  _server.send(200, "text/html; charset=utf-8", page(b));
}

void NetManager::handleTimeSave() {
  String tz = _server.arg("custom");
  tz.trim();
  if (tz.isEmpty()) tz = _server.arg("tz");
  if (!validTz(tz)) {
    _server.send(400, "text/html; charset=utf-8",
                 page("<h1>Error</h1><p>Invalid time zone.</p><p><a href=/time>Back</a></p>"));
    return;
  }
  _s.tz = tz;
  settings::saveTimezone(tz);
  setenv("TZ", tz.c_str(), 1);   // sofort wirksam, NTP läuft unverändert weiter
  tzset();
  Serial.printf("[Time] Time zone: %s\n", tz.c_str());
  _server.sendHeader("Location", "/time", true);
  _server.send(303, "text/plain", "");
}

// --------------------------- OTA-Update -----------------------------------
// Standard-Partitionstabelle: zwei App-Bereiche (app0/app1, je 1,25 MB). Das neue
// Image wird in den gerade nicht laufenden Bereich geschrieben und erst nach
// erfolgreicher Prüfung aktiviert. Bei Abbruch bleibt die alte Firmware aktiv.

void NetManager::handleUpdateForm() {
  if (captiveRedirect()) return;
  const esp_partition_t *run = esp_ota_get_running_partition();
  String b;
  b += "<h1>Firmware update</h1><div class=box><dl class=kv>"
       "<dt>Device</dt><dd><b>" + htmlEscape(board::NAME) + "</b></dd>"
       "<dt>Installed</dt><dd>v" FW_VERSION "</dd>"
       "<dt>Partition</dt><dd>" + String(run ? run->label : "?") + "</dd></dl></div>";
  b += "<div class=box><label for=f>New firmware for this device: <b>Smart-Klokje-v…-" BOARD_FW_TAG "-app.bin</b> "
       "(not the -full.bin)</label>"
       "<input id=f type=file accept=.bin><button id=go type=button onclick=up()>Upload &amp; install</button>"
       "<p id=st></p></div>";
  b += "<p><small>The clock restarts afterwards. Wi-Fi, colors, buttons and time zone are kept. "
       "If the update fails, the current firmware keeps running.</small></p>";
  b += "<script>function up(){var f=document.getElementById('f').files[0],st=document.getElementById('st');"
       "if(!f){st.textContent='Please choose a file first.';return}"
       "if(/full/i.test(f.name)&&!confirm('This looks like the -full.bin. Send anyway?'))return;"
       "if(f.name.indexOf('" BOARD_FW_TAG "-')<0&&!confirm('The file name does not contain " BOARD_FW_TAG ". Send anyway?'))return;"
       "document.getElementById('go').disabled=true;var fd=new FormData();fd.append('fw',f,f.name);"
       "var x=new XMLHttpRequest();x.open('POST','/update?size='+f.size);"
       "x.upload.onprogress=function(e){if(e.lengthComputable)st.textContent='Uploading … '+Math.round(e.loaded*100/e.total)+' %'};"
       "x.onload=function(){st.innerHTML=x.responseText;if(x.status==200)setTimeout(function(){location.href='/'},15000)};"
       "x.onerror=function(){st.textContent='Connection lost.';document.getElementById('go').disabled=false};"
       "x.send(fd)}</script>";
  _server.send(200, "text/html; charset=utf-8", page(b));
}

// Gerätekennung im Firmware-Image (ab v2.17). Beide S3-Geräte haben dieselbe Chip-Kennung,
// deshalb sucht die Update-Seite zusätzlich nach diesem Text in der hochgeladenen Datei.
extern "C" __attribute__((used)) const char SK_BOARD_MARK[] = "SK-BOARD:" BOARD_FW_TAG ";";
static constexpr size_t MARK_PREFIX = 9;    // "SK-BOARD:"
static constexpr size_t MARK_TAG_MAX = 32;

// Durchsucht einen Block der Datei nach "SK-BOARD:<Kennung>;". Das Ende des vorigen Blocks
// wird mitgeführt, damit eine Kennung auf der Blockgrenze nicht verloren geht.
void NetManager::otaScan(const uint8_t *d, size_t n) {
  static uint8_t buf[MARK_PREFIX + MARK_TAG_MAX + 1 + HTTP_UPLOAD_BUFLEN];
  static size_t  tail = 0;
  static constexpr size_t KEEP = MARK_PREFIX + MARK_TAG_MAX + 1;
  if (n == 0) { tail = 0; return; }   // Aufruf mit n = 0: neuer Upload
  if (!_otaTag.isEmpty()) return;
  if (n > HTTP_UPLOAD_BUFLEN) n = HTTP_UPLOAD_BUFLEN;
  memcpy(buf + tail, d, n);
  size_t len = tail + n;
  for (size_t i = 0; i + MARK_PREFIX < len; i++) {
    if (buf[i] != 'S' || memcmp(buf + i, SK_BOARD_MARK, MARK_PREFIX) != 0) continue;
    size_t j = i + MARK_PREFIX;
    while (j < len && j - i - MARK_PREFIX < MARK_TAG_MAX && (isalnum(buf[j]) || buf[j] == '-' || buf[j] == '.')) j++;
    if (j < len && buf[j] == ';' && j > i + MARK_PREFIX) {
      char tag[MARK_TAG_MAX + 1];
      memcpy(tag, buf + i + MARK_PREFIX, j - i - MARK_PREFIX);
      tag[j - i - MARK_PREFIX] = 0;
      _otaTag = tag;
      return;
    }
  }
  tail = len < KEEP ? len : KEEP;
  memmove(buf, buf + len - tail, tail);
}

void NetManager::handleUpdateUpload() {
  HTTPUpload &up = _server.upload();
  switch (up.status) {
    case UPLOAD_FILE_START:
      _otaError = "";
      _otaTag = "";
      otaScan(nullptr, 0);
      _otaActive = true;
      _otaPercent = -1;
      _otaTotal = _server.hasArg("size") ? _server.arg("size").toInt() : 0;
      if (_otaTotal) _otaPercent = 0;
      if (_otaCb) _otaCb();
      Serial.printf("[OTA] Start: %s (%u bytes)\n", up.filename.c_str(), (unsigned)_otaTotal);
      if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) _otaError = Update.errorString();
      break;

    case UPLOAD_FILE_WRITE:
      if (_otaError.length()) break;
      // Erster Block: nur App-Images annehmen (App-Beschreibung bei Offset 32, Magic 0xABCD5432).
      // Hinweis: Der WebServer zählt totalSize erst NACH diesem Aufruf hoch, beim ersten
      // Block ist totalSize also noch 0.
      if (up.totalSize == 0) {
        if (up.currentSize < 36) {
          _otaError = "File too small.";
          Update.abort();
          break;
        }
        const uint8_t *d = up.buf;
        if (d[0] != 0xE9 || d[32] != 0x32 || d[33] != 0x54 || d[34] != 0xCD || d[35] != 0xAB) {
          _otaError = "Not an app firmware. Please use the ...-app.bin file, not the -full.bin.";
          Update.abort();
          break;
        }
        // Chip-Kennung im Image-Kopf (Byte 12/13) muss zum Gerät passen,
        // sonst wurde die Datei für ein anderes Board gebaut.
        uint16_t chip = d[12] | (d[13] << 8);
        if (chip != CONFIG_IDF_FIRMWARE_CHIP_ID) {
          _otaError = String("This file is for a different device. Please use the file with ") + board::FW_TAG +
                      " in its name.";
          Update.abort();
          break;
        }
      }
      otaScan(up.buf, up.currentSize);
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
      // Datei trägt die Kennung eines anderen Geräts (z. B. ESP32-S3-1.85C-Datei auf dem 4848S040C)?
      // Dateien vor v2.17 haben keine Kennung, dort bleibt es bei der Prüfung der Chip-Kennung.
      if (_otaError.isEmpty() && !_otaTag.isEmpty() && _otaTag != board::FW_TAG) {
        _otaError = "This file is for " + _otaTag + ". Please use the file with " + board::FW_TAG +
                    " in its name.";
        Update.abort();
      }
      if (_otaError.isEmpty() && !Update.end(true)) _otaError = Update.errorString();
      Serial.printf("[OTA] End: %u bytes, tag %s, %s\n", (unsigned)up.totalSize,
                    _otaTag.isEmpty() ? "none" : _otaTag.c_str(),
                    _otaError.isEmpty() ? "OK" : _otaError.c_str());
      if (_otaError.length()) _otaActive = false;
      break;

    case UPLOAD_FILE_ABORTED:
      Update.abort();
      _otaError = "Upload aborted.";
      _otaActive = false;
      break;
  }
}

void NetManager::handleUpdateDone() {
  if (_otaError.length() || !Update.isFinished()) {
    _otaActive = false;
    _server.send(500, "text/html; charset=utf-8",
                 "<b>Update failed:</b> " + htmlEscape(_otaError.length() ? _otaError : String("incomplete")) +
                 "<br>The current firmware keeps running.");
    return;
  }
  _server.send(200, "text/html; charset=utf-8",
               "<b>Update successful.</b> The clock restarts, this page reloads in 15 s.");
  _otaPercent = 100;
  _restartPending = true;
  _restartAt = millis() + 1500;
}

// --------------------------- Touch-Justierung -----------------------------

void NetManager::logTouch(const String &line) {
  _touchLog = line + "\n" + _touchLog;
  int cut = 0;
  for (int i = 0, n = 0; i < (int)_touchLog.length(); i++) {
    if (_touchLog[i] == '\n' && ++n == 8) { cut = i; break; }
  }
  if (cut) _touchLog = _touchLog.substring(0, cut);
}

static String rangeField(const char *name, const char *label, int val, int lo, int hi, const char *unit,
                         const char *hint) {
  String n(name);
  return "<label for=" + n + ">" + label + ": <output id=o" + n + ">" + String(val) + "</output> " + unit +
         "</label><input type=range id=" + n + " name=" + n + " min=" + String(lo) + " max=" + String(hi) +
         " value=" + String(val) + " oninput=\"document.getElementById('o" + n + "').value=this.value\">"
         "<small>" + hint + "</small>";
}

void NetManager::handleTouchForm() {
  if (captiveRedirect()) return;
  const TouchCfg &t = _s.touch;
  String b;
  b += "<h1>Touch &amp; swipe</h1><form method=post action=/touch><div class=box>";
  b += rangeField("sw", "Swipe from", t.swipeMin, 15, 120, "pixels",
                  "Horizontal distance from which a movement counts as a swipe. Smaller = swiping is "
                  "easier, but taps are more likely to be taken as swipes.");
  b += rangeField("tp", "Tap up to", t.tapMax, 5, 60, "pixels",
                  "How far the finger may move during a tap. Larger = tapping is easier. "
                  "Movements in between are ignored (neither tap nor swipe).");
  b += rangeField("rl", "Release after", t.releaseMs, 20, 250, "ms",
                  "How long the finger must be lifted before the clock detects ‘released’. Bridges short "
                  "dropouts of the touch chip that would otherwise split a swipe into two taps.");
  b += "</div><button type=submit>Save</button>";
  b += "<button class=sec type=submit name=reset value=1>Defaults</button></form>";
  b += "<div class=box><h2>Recent gestures</h2><small>Swipe or tap on the clock, the list updates "
       "itself. dx/dy = movement in pixels.</small><pre id=lg>…</pre></div>";
  b += "<script>function l(){fetch('/touchlog').then(r=>r.text()).then(t=>document.getElementById('lg')"
       ".textContent=t).catch(()=>{})}l();setInterval(l,1000)</script>";
  _server.send(200, "text/html; charset=utf-8", page(b));
}

void NetManager::handleTouchSave() {
  TouchCfg t;
  if (!_server.hasArg("reset")) {
    t.swipeMin  = constrain(_server.arg("sw").toInt(), 15, 120);
    t.tapMax    = constrain(_server.arg("tp").toInt(), 5, 60);
    t.releaseMs = constrain(_server.arg("rl").toInt(), 20, 250);
    if (t.tapMax >= t.swipeMin) t.tapMax = t.swipeMin - 1;   // Tippen muss unter Wischen liegen
  }
  _s.touch = t;
  settings::saveTouch(t);
  _server.sendHeader("Location", "/touch", true);
  _server.send(303, "text/plain", "");
}
