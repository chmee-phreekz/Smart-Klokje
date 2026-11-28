#include "button_action.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

static constexpr uint16_t HTTP_TIMEOUT_MS = 4000;

int sendButtonRequest(const ButtonCfg &b, String &text) {
  if (b.url.isEmpty()) { text = "keine URL"; return -100; }
  if (WiFi.status() != WL_CONNECTED) { text = "kein WLAN"; return -101; }

  bool https = b.url.startsWith("https://");
  if (!https && !b.url.startsWith("http://")) { text = "URL?"; return -102; }

  HTTPClient http;
  WiFiClient plain;
  WiFiClientSecure secure;
  bool ok;
  if (https) {
    secure.setInsecure();   // keine Zertifikatsprüfung (keine CA-Liste auf dem Gerät)
    ok = http.begin(secure, b.url);
  } else {
    ok = http.begin(plain, b.url);
  }
  if (!ok) { text = "URL?"; return -102; }

  http.setTimeout(HTTP_TIMEOUT_MS);
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setUserAgent("Smart-Klokje");

  int code;
  if (b.post) {
    http.addHeader("Content-Type", "text/plain");
    code = http.POST("");
  } else {
    code = http.GET();
  }
  http.end();

  Serial.printf("[Button] %s %s -> %d\n", b.post ? "POST" : "GET", b.url.c_str(), code);
  if (code >= 200 && code < 300)      text = "OK";
  else if (code > 0)                  text = "HTTP " + String(code);
  else                                text = "Fehler";
  return code;
}
