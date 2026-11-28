# RundUhr – Baustufe 1: analoge Uhr

Firmware für das **ESP32-2424S012C-I** (ESP32-C3, 1,28" rundes GC9A01-Display 240×240, CST816S-Touch).

## Funktionen
- Analoge Uhr mit gleitendem Sekundenzeiger, flackerfrei über einen Bildpuffer
- Uhrzeit per NTP, Zeitzone Europa/Berlin, Sommer-/Winterzeit automatisch
- WLAN-Zugangsdaten werden dauerhaft im Flash gespeichert
- Keine oder falsche Zugangsdaten → nach 20 s öffnet die Uhr den Access Point **`RundUhr-Setup`** (offen, ohne Passwort). Handy verbinden, die Einrichtungsseite öffnet sich meist von selbst, sonst `http://192.168.4.1` aufrufen. Netzwerk auswählen, Passwort eingeben, speichern: die Uhr startet neu und verbindet sich.
- Ist niemand 5 min lang mit dem Setup-AP verbunden und es gibt gespeicherte Daten (z. B. Router war nur kurz aus), startet die Uhr neu und versucht es erneut.
- Im normalen Betrieb ist die Uhr unter `http://runduhr.local` bzw. ihrer IP erreichbar (Statusseite, WLAN ändern).
- Touch kurz tippen: IP-Adresse wird 5 s eingeblendet
- Touch 5 s halten: Setup-AP manuell öffnen

## Bauen und Flashen

### PlatformIO (empfohlen)
Ordner `RundUhr` in VS Code mit PlatformIO öffnen, dann **Upload**. Bibliotheken werden automatisch geladen.

### Arduino IDE
1. Boardverwalter: **esp32 by Espressif** installieren.
2. Bibliotheksverwalter: **LovyanGFX** installieren.
3. `RundUhr/RundUhr.ino` öffnen (die übrigen Dateien im Ordner werden automatisch mitkompiliert).
4. Board **ESP32C3 Dev Module**, **USB CDC On Boot: Enabled**, Port wählen, hochladen.

Falls das Board nicht in den Upload-Modus geht: **Boot** gedrückt halten, kurz **Reset** drücken, Boot loslassen.

## Aufbau (vorbereitet für Baustufe 2)
| Datei | Aufgabe |
|---|---|
| `RundUhr.ino` | Ablauf, Touch, Anzeige je nach Zustand |
| `board.h` | Pins und Display/Touch-Treiber (LovyanGFX) |
| `clock_face.*` | Zeichnet das Zifferblatt, alle Farben kommen aus `Theme` |
| `settings.*` | Speichert WLAN-Daten und Farbschema (`Theme`) im Flash |
| `net_manager.*` | WLAN, Setup-AP mit Captive Portal, Webserver |

Für die Farbwahl in Baustufe 2 fehlt nur noch eine Webseite: in `NetManager::registerRoutes()` eine Route `/farben` anlegen, die Werte in ein `Theme` schreibt, `settings::saveTheme()` aufruft und `face.setTheme()` aktualisiert.

## Hinweise
- Steht die Anzeige gedreht, in `setup()` nach `tft.init()` z. B. `tft.setRotation(2);` ergänzen.
- Serielle Ausgabe (115200 Baud) zeigt WLAN-Status, IP und Fehler.
- Der Code wurde nicht auf echter Hardware getestet und konnte hier nicht kompiliert werden (siehe Projekt-Thread).
