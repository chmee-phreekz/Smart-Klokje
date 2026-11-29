#include "ha_client.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/queue.h>

namespace ha {

static constexpr uint16_t TIMEOUT_MS   = 4000;
static constexpr uint32_t POLL_MS      = 4000;   // sichtbare Buttons so oft abfragen
static constexpr uint32_t AFTER_CMD_MS = 700;    // nach einem Befehl den neuen Zustand holen
static constexpr uint32_t FADER_HOLD_MS = 2500;  // eingestellten Fader-Wert so lange halten (Übergänge in HA)
static constexpr int      MAX_BODY     = 16384;  // größere Antworten werden nicht ausgewertet

// ------------------------------------------------------------------ Zustand

struct Conf {
  String url, token;
  ButtonCfg b[BUTTON_COUNT];
};

struct Cmd {
  int8_t idx;
  bool   fader;
  float  frac;
};

static SemaphoreHandle_t mtx;
static QueueHandle_t     queue;
static Conf     conf;                       // Kopie der Einstellungen (Schutz: mtx)
static View     views[BUTTON_COUNT];        // Schutz: mtx
static String   lastState[BUTTON_COUNT];    // roher Zustand, z. B. für lock/unlock (nur Task)
static uint32_t due[BUTTON_COUNT];          // nächste Abfrage (millis), 0 = sofort
static uint32_t holdUntil[BUTTON_COUNT];
static volatile uint8_t visible = 0;

static bool   resFresh = false;             // Schutz: mtx
static int    resIdx = -1;
static bool   resOk = false;
static String resText;

struct Lock {
  Lock() { xSemaphoreTake(mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(mtx); }
};

// ------------------------------------------------------------------ Mini-JSON
// Home Assistant liefert kleine, wohlgeformte Objekte. Statt einer JSON-Bibliothek
// (Flash ist auf dem ESP32-C3 knapp) sucht ein kleiner Scanner gezielt einzelne Felder.

static int skipWs(const char *s, int i) {
  while (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t') i++;
  return i;
}

static int skipString(const char *s, int i) {   // s[i] == '"', liefert Index hinter dem Ende
  for (i++; s[i]; i++) {
    if (s[i] == '\\' && s[i + 1]) i++;
    else if (s[i] == '"') return i + 1;
  }
  return i;
}

static int skipValue(const char *s, int i) {
  i = skipWs(s, i);
  if (s[i] == '"') return skipString(s, i);
  if (s[i] == '{' || s[i] == '[') {
    int depth = 0;
    for (; s[i]; i++) {
      if (s[i] == '"') { i = skipString(s, i) - 1; continue; }
      if (s[i] == '{' || s[i] == '[') depth++;
      else if ((s[i] == '}' || s[i] == ']') && --depth == 0) return i + 1;
    }
    return i;
  }
  while (s[i] && s[i] != ',' && s[i] != '}' && s[i] != ']') i++;
  return i;
}

// Sucht im Objekt, das bei obj beginnt ('{'), den Schlüssel key. Liefert Start des Werts oder -1.
static int member(const char *s, int obj, const char *key) {
  if (obj < 0) return -1;
  int i = skipWs(s, obj);
  if (s[i] != '{') return -1;
  i++;
  size_t kl = strlen(key);
  while (true) {
    i = skipWs(s, i);
    if (s[i] != '"') return -1;
    int ks = i + 1, ke = skipString(s, i);
    i = skipWs(s, ke);
    if (s[i] != ':') return -1;
    i = skipWs(s, i + 1);
    if ((size_t)(ke - 1 - ks) == kl && strncmp(s + ks, key, kl) == 0) return i;
    i = skipWs(s, skipValue(s, i));
    if (s[i] != ',') return -1;
    i++;
  }
}

static bool getStr(const char *s, int v, String &out) {
  if (v < 0) return false;
  out = "";
  if (s[v] != '"') {   // Zahl, true/false/null
    int e = skipValue(s, v);
    out = String(s + v).substring(0, e - v);
    out.trim();
    return out != "null";
  }
  for (int i = v + 1; s[i] && s[i] != '"'; i++) {
    if (s[i] == '\\' && s[i + 1]) {
      i++;
      if (s[i] == 'u') { out += '?'; i += 4; continue; }   // Unicode-Escape: nicht darstellbar
      out += (s[i] == 'n') ? ' ' : s[i];
    } else {
      out += s[i];
    }
  }
  return true;
}

static bool getNum(const char *s, int v, float &out) {
  String t;
  if (!getStr(s, v, t) || t.isEmpty()) return false;
  char *end;
  out = strtof(t.c_str(), &end);
  return end != t.c_str() && *end == 0;
}

// ------------------------------------------------------------------ HTTP

static String domainOf(const String &entity) {
  int d = entity.indexOf('.');
  return d > 0 ? entity.substring(0, d) : String();
}

// Führt eine Anfrage aus. resp (optional) bekommt den Antworttext.
static int request(const String &base, const String &token, bool post, const String &path,
                   const String &body, String *resp) {
  if (base.isEmpty()) return -110;
  if (token.isEmpty() && !path.startsWith("/api/webhook/")) return -110;   // Webhooks brauchen keinen Token
  if (WiFi.status() != WL_CONNECTED) return -101;
  String url = base + path;
  bool https = url.startsWith("https://");
  HTTPClient http;
  WiFiClient plain;
  WiFiClientSecure secure;
  bool ok;
  if (https) {
    secure.setInsecure();   // keine CA-Liste auf dem Gerät (z. B. Nabu Casa / eigenes Zertifikat)
    ok = http.begin(secure, url);
  } else {
    ok = http.begin(plain, url);
  }
  if (!ok) return -102;
  http.setTimeout(TIMEOUT_MS);
  http.setConnectTimeout(TIMEOUT_MS);
  http.setUserAgent("Smart-Klokje");
  if (token.length()) http.addHeader("Authorization", "Bearer " + token);
  int code;
  if (post) {
    http.addHeader("Content-Type", "application/json");
    code = http.POST(body);
  } else {
    code = http.GET();
  }
  if (resp) {
    *resp = "";
    int size = http.getSize();
    if (code > 0 && size <= MAX_BODY) *resp = http.getString();
  }
  http.end();
  Serial.printf("[HA] %s %s -> %d\n", post ? "POST" : "GET", path.c_str(), code);
  return code;
}

static String errorText(int code) {
  if (code >= 200 && code < 300) return "OK";
  switch (code) {
    case -120: return "kein Wert";      // Fader, aber Entity liefert keinen Zahlenwert
    case -110: return "HA fehlt";        // URL/Token nicht eingerichtet
    case -101: return "kein WLAN";
    case -102: return "URL?";
    case 400:  return "Daten?";
    case 401:  return "Token?";
    case 404:  return "unbekannt";
    default:   return code > 0 ? "HTTP " + String(code) : String("keine Verb.");
  }
}

// ------------------------------------------------------------------ Domain-Logik

static bool isTimestamp(const String &s) {
  return s.length() >= 19 && s[4] == '-' && s[10] == 'T';
}

static bool isOff(const String &st) {
  static const char *OFF[] = {"off", "closed", "locked", "idle", "paused", "standby", "not_home",
                              "docked", "unavailable", "unknown", "none", "false", "below_horizon"};
  for (auto *o : OFF) if (st == o) return true;
  return false;
}

static String germanState(const String &st) {
  static const char *MAP[][2] = {
    {"on", "an"}, {"off", "aus"}, {"open", "offen"}, {"closed", "zu"}, {"opening", "oeffnet"},
    {"closing", "schliesst"}, {"locked", "zu"}, {"unlocked", "offen"}, {"playing", "spielt"},
    {"paused", "Pause"}, {"idle", "bereit"}, {"standby", "Standby"}, {"home", "daheim"},
    {"not_home", "weg"}, {"unavailable", "n/v"}, {"unknown", "?"}, {"heat", "Heizen"},
    {"cool", "Kuehlen"}, {"auto", "Auto"}, {"cleaning", "saugt"}, {"docked", "Station"},
    {"returning", "kehrt zur."}, {"above_horizon", "Tag"}, {"below_horizon", "Nacht"},
  };
  for (auto &m : MAP) if (st == m[0]) return m[1];
  return st;
}

// Nur druckbares ASCII (die Display-Schriften kennen keine Umlaute/°)
static String ascii(const String &in, int max = 12) {
  String o;
  for (unsigned char c : in) {
    if (c >= 0x20 && c < 0x7F) o += (char)c;
    if ((int)o.length() >= max) break;
  }
  o.trim();
  return o;
}

static String fmtNum(float v, float step) {
  char b[16];
  if (step >= 1 || fabsf(v - roundf(v)) < 0.001f) snprintf(b, sizeof(b), "%d", (int)roundf(v));
  else if (step >= 0.1f)                            snprintf(b, sizeof(b), "%.1f", v);
  else                                              snprintf(b, sizeof(b), "%.2f", v);
  return b;
}

// Action, die "Automatisch" beim Tippen auslöst ("" = keine, nur anzeigen)
static String autoAction(const String &entity, const String &state) {
  String d = domainOf(entity);
  if (d == "light" || d == "switch" || d == "fan" || d == "input_boolean" || d == "siren" ||
      d == "humidifier" || d == "cover" || d == "valve" || d == "climate" || d == "water_heater")
    return d + ".toggle";
  if (d == "media_player") return "media_player.media_play_pause";
  if (d == "lock") return state == "locked" ? "lock.unlock" : "lock.lock";
  if (d == "script" || d == "scene") return d + ".turn_on";
  if (d == "button" || d == "input_button") return d + ".press";
  if (d == "automation") return "automation.trigger";
  if (d == "vacuum") return state == "cleaning" ? "vacuum.return_to_base" : "vacuum.start";
  if (d == "input_select" || d == "select") return d + ".select_next";
  if (d == "sensor" || d == "binary_sensor" || d == "weather" || d == "sun" || d == "person" ||
      d == "device_tracker" || d == "zone" || d == "input_number" || d == "number" ||
      d == "input_text" || d == "input_datetime" || d == "event" || d == "update")
    return "";
  return "homeassistant.toggle";
}

// Zusätzliche JSON-Felder des Nutzers ("{...}" oder "a:1,b:2" ohne Klammern) anhängen
static String withData(const String &base, const String &data) {
  String d = data;
  d.trim();
  if (d.startsWith("{") && d.endsWith("}")) d = d.substring(1, d.length() - 1);
  d.trim();
  if (d.isEmpty()) return base + "}";
  return base.endsWith("{") ? base + d + "}" : base + "," + d + "}";
}

// Zustand einer Entity auswerten (Antwort von GET /api/states/<id>)
static void parseState(const ButtonCfg &b, const String &js, View &v, String &raw) {
  float &step = v.step;
  const char *s = js.c_str();
  int root = skipWs(s, 0);
  int attrs = member(s, root, "attributes");
  String st;
  getStr(s, member(s, root, "state"), st);
  raw = st;
  v.known = true;
  v.unavailable = (st == "unavailable" || st == "unknown");
  v.on = !isOff(st);
  v.hasValue = false;
  step = 1;

  String unit;
  getStr(s, member(s, attrs, "unit_of_measurement"), unit);
  unit = ascii(unit, 6);

  if (b.kind == KIND_HA_FADER && !v.unavailable) {
    String d = domainOf(b.entity);
    float x;
    v.min = 0; v.max = 100;
    if (d == "light") {
      v.value = (v.on && getNum(s, member(s, attrs, "brightness"), x)) ? roundf(x / 2.55f) : 0;
      v.hasValue = true;
      if (v.on && v.value < 1) v.value = 1;
      unit = "%";
    } else if (d == "cover" || d == "valve") {
      if (getNum(s, member(s, attrs, "current_position"), x)) v.value = x;
      else v.value = v.on ? 100 : 0;
      v.hasValue = true;
      unit = "%";
    } else if (d == "fan") {
      v.value = getNum(s, member(s, attrs, "percentage"), x) ? x : (v.on ? 100 : 0);
      v.hasValue = true;
      unit = "%";
    } else if (d == "media_player") {
      v.value = getNum(s, member(s, attrs, "volume_level"), x) ? roundf(x * 100) : 0;
      v.hasValue = true;
      unit = "%";
    } else if (d == "climate" || d == "water_heater") {
      v.hasValue = getNum(s, member(s, attrs, "temperature"), v.value);
      if (getNum(s, member(s, attrs, "min_temp"), x)) v.min = x; else v.min = 7;
      if (getNum(s, member(s, attrs, "max_temp"), x)) v.max = x; else v.max = 30;
      step = getNum(s, member(s, attrs, "target_temp_step"), x) && x > 0 ? x : 0.5f;
      unit = "C";
    } else {   // input_number, number und alles mit min/max
      v.hasValue = getNum(s, member(s, root, "state"), v.value);
      if (getNum(s, member(s, attrs, "min"), x)) v.min = x;
      if (getNum(s, member(s, attrs, "max"), x)) v.max = x;
      if (getNum(s, member(s, attrs, "step"), x) && x > 0) step = x;
    }
    if (v.hasValue) {
      v.on = v.value > v.min;
      v.unit = unit.length() ? " " + unit : String();
      v.text = ascii(fmtNum(v.value, step) + v.unit);
      if (d == "light" && !v.on) v.text = "aus";
      return;
    }
  }

  float num;
  if (v.unavailable)                           v.text = germanState(st);
  else if (isTimestamp(st))                    v.text = "";        // script/scene/button: Zeitpunkt
  else if (getNum(s, member(s, root, "state"), num))
    v.text = ascii(fmtNum(num, fabsf(num) >= 100 ? 1 : 0.1f) + (unit.length() ? " " + unit : ""));
  else                                         v.text = ascii(germanState(st));
  if (getNum(s, member(s, root, "state"), num)) v.on = true;   // Messwerte immer kräftig zeigen
}

// Action für einen Fader-Wert
static void faderCall(const ButtonCfg &b, float value, float step, String &path, String &body) {
  String d = domainOf(b.entity);
  String base = "{\"entity_id\":\"" + b.entity + "\"";
  String v = fmtNum(value, step);
  if (d == "light") {
    if (value <= 0) { path = "light/turn_off"; body = base + "}"; return; }
    path = "light/turn_on";            body = base + ",\"brightness_pct\":" + v + "}";
  } else if (d == "cover") {
    path = "cover/set_cover_position"; body = base + ",\"position\":" + v + "}";
  } else if (d == "valve") {
    path = "valve/set_valve_position"; body = base + ",\"position\":" + v + "}";
  } else if (d == "fan") {
    path = "fan/set_percentage";       body = base + ",\"percentage\":" + v + "}";
  } else if (d == "media_player") {
    path = "media_player/volume_set";  body = base + ",\"volume_level\":" + String(value / 100.0f, 2) + "}";
  } else if (d == "climate" || d == "water_heater") {
    path = d + "/set_temperature";     body = base + ",\"temperature\":" + v + "}";
  } else {
    path = d + "/set_value";           body = base + ",\"value\":" + v + "}";
  }
}

// Baut die Anfrage für das Tippen auf eine HA-Taste. false = nichts zu senden.
static bool pressCall(const ButtonCfg &b, const String &state, String &path, String &body) {
  if (b.haMode == HA_TRIGGER) {   // Webhook-Trigger: POST /api/webhook/<id>, Body = JSON-Daten
    if (b.haCall.isEmpty()) return false;
    path = "/api/webhook/" + b.haCall;
    body = withData("{", b.haData);
    return true;
  }
  if (b.haMode == HA_EVENT) {
    if (b.haCall.isEmpty()) return false;
    path = "/api/events/" + b.haCall;
    body = withData(b.entity.length() ? "{\"entity_id\":\"" + b.entity + "\"" : String("{"), b.haData);
    return true;
  }
  String call = (b.haMode == HA_ACTION) ? b.haCall : autoAction(b.entity, state);
  int dot = call.indexOf('.');
  if (dot <= 0) return false;
  path = "/api/services/" + call.substring(0, dot) + "/" + call.substring(dot + 1);
  String base = b.entity.length() ? "{\"entity_id\":\"" + b.entity + "\"" : String("{");
  body = withData(base, b.haMode == HA_ACTION ? b.haData : String());
  return true;
}

static float fracToValue(const View &v, float frac) {
  float step = v.step > 0 ? v.step : 1;
  float value = v.min + frac * (v.max - v.min);
  value = v.min + roundf((value - v.min) / step) * step;
  return constrain(value, v.min, v.max);
}

// ------------------------------------------------------------------ Task

static void setResult(int idx, int code) {
  Lock l;
  resIdx = idx;
  resOk = code >= 200 && code < 300;
  resText = errorText(code);
  resFresh = true;
}

static void fetchState(int idx) {
  String url, token;
  ButtonCfg b;
  {
    Lock l;
    url = conf.url; token = conf.token; b = conf.b[idx];
  }
  if (b.kind == KIND_URL || b.entity.isEmpty()) return;
  String js;
  int code = request(url, token, false, "/api/states/" + b.entity, "", &js);
  View v;
  String raw;
  if (code == 200 && js.length()) {
    parseState(b, js, v, raw);
  } else {
    v.known = true;
    v.unavailable = true;
    v.text = code == 404 ? "unbekannt" : errorText(code);
  }
  lastState[idx] = raw;
  Lock l;
  if (conf.b[idx].entity == b.entity) views[idx] = v;   // inzwischen umkonfiguriert? dann verwerfen
}

static void execute(const Cmd &c) {
  String url, token;
  ButtonCfg b;
  View v;
  {
    Lock l;
    url = conf.url; token = conf.token; b = conf.b[c.idx]; v = views[c.idx];
  }
  String path, body;
  if (c.fader) {
    if (!v.hasValue) { setResult(c.idx, -120); fetchState(c.idx); return; }
    float step = v.step > 0 ? v.step : 1;
    float value = fracToValue(v, c.frac);
    faderCall(b, value, step, path, body);
    path = "/api/services/" + path;
    {   // eingestellten Wert gleich anzeigen, bis HA ihn bestätigt
      Lock l;
      views[c.idx].value = value;
      views[c.idx].on = value > v.min;
      views[c.idx].text = ascii(fmtNum(value, step) + v.unit);
      if (domainOf(b.entity) == "light" && value <= 0) views[c.idx].text = "aus";
    }
    holdUntil[c.idx] = millis() + FADER_HOLD_MS;
    due[c.idx] = holdUntil[c.idx];
  } else if (b.haMode == HA_TRIGGER) {
    // Trigger: abschicken und fertig. Keine Rückmeldung aufs Display, kein Zustand.
    if (pressCall(b, "", path, body)) request(url, token, true, path, body, nullptr);
    return;
  } else {
    if (!pressCall(b, lastState[c.idx], path, body)) {   // reiner Anzeige-Button: nur auffrischen
      fetchState(c.idx);
      setResult(c.idx, 200);
      return;
    }
    due[c.idx] = millis() + AFTER_CMD_MS;
  }
  int code = request(url, token, true, path, body, nullptr);
  setResult(c.idx, code);
}

static void task(void *) {
  for (;;) {
    Cmd c;
    if (xQueueReceive(queue, &c, pdMS_TO_TICKS(40)) == pdTRUE) {
      if (c.idx >= 0 && c.idx < BUTTON_COUNT) execute(c);
      continue;
    }
    if (!configured() || WiFi.status() != WL_CONNECTED) continue;
    uint8_t vis = visible;
    uint32_t now = millis();
    for (int i = 0; i < BUTTON_COUNT; i++) {
      if (!(vis & (1 << i)) || (int32_t)(now - due[i]) < 0) continue;
      bool has;
      {
        Lock l;
        has = conf.b[i].kind != KIND_URL && conf.b[i].entity.length() &&
              !(conf.b[i].kind == KIND_HA_BUTTON && conf.b[i].haMode == HA_TRIGGER);
      }
      due[i] = now + POLL_MS;
      if (has) { fetchState(i); break; }   // pro Runde nur eine Abfrage -> Befehle haben Vorrang
    }
  }
}

// ------------------------------------------------------------------ öffentlich

String formatFrac(const View &v, float frac) {
  return ascii(fmtNum(fracToValue(v, frac), v.step) + v.unit);
}

void begin() {
  if (mtx) return;
  mtx = xSemaphoreCreateMutex();
  queue = xQueueCreate(4, sizeof(Cmd));
  xTaskCreate(task, "ha", 10240, nullptr, 1, nullptr);
}

void configure(const Settings &s) {
  Lock l;
  String url = s.haUrl;
  while (url.endsWith("/")) url.remove(url.length() - 1);
  conf.url = url;
  conf.token = s.haToken;
  for (int i = 0; i < BUTTON_COUNT; i++) {
    if (conf.b[i].entity != s.buttons[i].entity || conf.b[i].kind != s.buttons[i].kind) {
      views[i] = View();
      due[i] = 0;
    }
    conf.b[i] = s.buttons[i];
  }
}

bool configured() {
  Lock l;
  return conf.url.length() && conf.token.length();
}

void setVisible(uint8_t mask) {
  uint8_t neu = mask & ~visible;
  for (int i = 0; i < BUTTON_COUNT; i++)
    if ((neu & (1 << i)) && (int32_t)(millis() - holdUntil[i]) >= 0) due[i] = 0;   // gerade sichtbar geworden
  visible = mask;
}

void press(int idx) {
  Cmd c{(int8_t)idx, false, 0};
  xQueueSend(queue, &c, 0);
}

void setFader(int idx, float frac) {
  Cmd c{(int8_t)idx, true, constrain(frac, 0.0f, 1.0f)};
  xQueueSend(queue, &c, 0);
}

bool view(int idx, View &out) {
  if (idx < 0 || idx >= BUTTON_COUNT) return false;
  Lock l;
  out = views[idx];
  return out.known;
}

bool takeResult(int &idx, bool &ok, String &text) {
  Lock l;
  if (!resFresh) return false;
  resFresh = false;
  idx = resIdx; ok = resOk; text = resText;
  return true;
}

// ------------------------------------------------------------------ Webseite

String testConnection(const String &url, const String &token) {
  String u = url;
  while (u.endsWith("/")) u.remove(u.length() - 1);
  if (u.isEmpty() || token.isEmpty()) return "URL und Token eintragen und speichern.";
  String js;
  int code = request(u, token, false, "/api/", "", &js);
  if (code == 200 || code == 201) {
    String msg;
    getStr(js.c_str(), member(js.c_str(), skipWs(js.c_str(), 0), "message"), msg);
    return "Verbunden: " + (msg.length() ? msg : String("OK"));
  }
  if (code == 401) return "HTTP 401: Token ungültig oder abgelaufen.";
  if (code == 404) return "HTTP 404: Unter dieser Adresse läuft keine Home-Assistant-API.";
  if (code > 0)    return "HTTP " + String(code);
  return "Keine Verbindung (" + String(code) + "). Adresse und Port prüfen, z. B. http://192.168.1.10:8123";
}

String describe(const Settings &s, int idx) {
  const ButtonCfg &b = s.buttons[idx];
  if (b.kind == KIND_URL) return "Kein Home-Assistant-Button.";
  if (b.kind == KIND_HA_BUTTON && b.haMode == HA_TRIGGER)
    return b.haCall.length() ? "Trigger: Tippen sendet POST /api/webhook/" + b.haCall +
                                   " und wartet nicht auf eine Antwort. Es wird kein Zustand abgefragt."
                             : String("Trigger: keine Webhook-ID eingetragen.");
  if (b.entity.isEmpty()) return "Keine entity_id eingetragen.";
  String url = s.haUrl;
  while (url.endsWith("/")) url.remove(url.length() - 1);
  String js;
  int code = request(url, s.haToken, false, "/api/states/" + b.entity, "", &js);
  if (code == 404) return "Entity " + b.entity + " gibt es in Home Assistant nicht.";
  if (code != 200) return errorText(code) + " (" + String(code) + ")";
  const char *p = js.c_str();
  int root = skipWs(p, 0);
  String name, st;
  getStr(p, member(p, member(p, root, "attributes"), "friendly_name"), name);
  getStr(p, member(p, root, "state"), st);
  View v;
  String raw;
  parseState(b, js, v, raw);
  float step = v.step;
  String r = (name.length() ? name : b.entity) + ": " + st;
  if (b.kind == KIND_HA_FADER) {
    if (v.hasValue) r += " · Fader " + fmtNum(v.value, step) + " (" + fmtNum(v.min, step) + " bis " +
                         fmtNum(v.max, step) + ")";
    else            r += " · kein Wert für einen Fader gefunden";
  } else {
    String path, body;
    if (pressCall(b, st, path, body)) r += " · Tippen sendet " + path.substring(5);
    else                              r += " · Tippen fragt nur den Zustand ab";
  }
  return r;
}

String fire(const Settings &s, int idx) {
  const ButtonCfg &b = s.buttons[idx];
  if (b.kind != KIND_HA_BUTTON) return "Nur für Home-Assistant-Tasten.";
  String url = s.haUrl;
  while (url.endsWith("/")) url.remove(url.length() - 1);
  String st;
  if (b.haMode == HA_AUTO && b.entity.length()) {
    String js;
    if (request(url, s.haToken, false, "/api/states/" + b.entity, "", &js) == 200)
      getStr(js.c_str(), member(js.c_str(), skipWs(js.c_str(), 0), "state"), st);
  }
  String path, body;
  if (!pressCall(b, st, path, body)) return "Nichts zu senden (reine Anzeige).";
  int code = request(url, s.haToken, true, path, body, nullptr);
  due[idx] = 0;
  return errorText(code) + " · " + path.substring(5) + " " + body;
}

}  // namespace ha
