#pragma once
#include "settings.h"

// Sendet die URL eines Buttons per HTTP(S) (GET oder POST mit leerem Body).
// Rückgabe: HTTP-Statuscode (> 0) oder negativer Fehlercode.
// text: kurze Beschreibung für Display/Webseite, z. B. "OK 200" oder "keine URL".
int sendButtonRequest(const ButtonCfg &b, String &text);
