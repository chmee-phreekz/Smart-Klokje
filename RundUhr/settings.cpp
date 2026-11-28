#include "settings.h"
#include <Preferences.h>

static const char *NS = "runduhr";

namespace settings {

void load(Settings &s) {
  Preferences p;
  p.begin(NS, true);
  s.wifiSsid = p.getString("ssid", "");
  s.wifiPass = p.getString("pass", "");
  Theme def;
  if (p.getBytesLength("theme") == sizeof(Theme)) {
    p.getBytes("theme", &s.theme, sizeof(Theme));
  } else {
    s.theme = def;
  }
  p.end();
}

void saveWifi(const String &ssid, const String &pass) {
  Preferences p;
  p.begin(NS, false);
  p.putString("ssid", ssid);
  p.putString("pass", pass);
  p.end();
}

void saveTheme(const Theme &t) {
  Preferences p;
  p.begin(NS, false);
  p.putBytes("theme", &t, sizeof(Theme));
  p.end();
}

void clearAll() {
  Preferences p;
  p.begin(NS, false);
  p.clear();
  p.end();
}

}  // namespace settings
