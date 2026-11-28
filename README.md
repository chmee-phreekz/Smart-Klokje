# Smart-Klokje – Baustufe 2: 6 Designs und Swipe-Buttons

Firmware „Smart-Klokje“ (früher RundUhr) für das **ESP32-2424S012C-I** (ESP32-C3, 1,28" rundes GC9A01-Display 240×240, CST816S-Touch).

![Vorschau (PC-Simulation der Zeichenroutinen)](docs/vorschau-v2.png)

## Funktionen
- 6 Zifferblatt-Designs, wählbar unter `http://smart-klokje.local/design`:
  Analog klassisch, Analog modern, Analog Luxus (Taucheruhr-Stil mit Lünette und Datumsfenster),
  Digital hh:mm, Digital hh / mm / ss untereinander, Unix-Timestamp
- Alle Farben frei wählbar (gleiche Seite), gelten für jedes Design
- **Swipe-Buttons:** Auf der Uhr nach rechts wischen → linke Seite mit 4 runden Buttons (oben/rechts/unten/links).
  Nach links wischen → rechte Seite mit 4 Viertel-Kuchenstücken (12–3, 3–6, 6–9, 9–12 Uhr).
  In Gegenrichtung wischen oder 20 s nichts tun → zurück zur Uhr.
- Tippen auf einen Button sendet dessen URL per HTTP/HTTPS (GET oder POST). Die Mitte zeigt kurz „OK“ oder den Fehler.
- Belegung unter `http://smart-klokje.local/buttons`: Beschriftung, Farbe, GET/POST und URL für alle 8 Buttons, mit Test-Knopf.
  Buttons ohne URL werden blass dargestellt. HTTPS-Zertifikate werden nicht geprüft.
- Gleitender Sekundenzeiger, flackerfrei über einen Bildpuffer
- Uhrzeit per NTP, Zeitzone Europa/Berlin, Sommer-/Winterzeit automatisch
- WLAN-Zugangsdaten werden dauerhaft im Flash gespeichert
- Keine oder falsche Zugangsdaten → nach 20 s öffnet die Uhr den Access Point **`Smart-Klokje-Setup`** (offen, ohne Passwort). Handy verbinden, die Einrichtungsseite öffnet sich meist von selbst, sonst `http://192.168.4.1` aufrufen. Netzwerk auswählen, Passwort eingeben, speichern: die Uhr startet neu und verbindet sich.
- Ist niemand 5 min lang mit dem Setup-AP verbunden und es gibt gespeicherte Daten (z. B. Router war nur kurz aus), startet die Uhr neu und versucht es erneut.
- Im normalen Betrieb ist die Uhr unter `http://smart-klokje.local` bzw. ihrer IP erreichbar (Status, Design & Farben, Buttons, WLAN).
- Auf der Uhr kurz tippen: IP-Adresse wird 5 s eingeblendet
- Auf der Uhr 5 s halten: Setup-AP manuell öffnen

## Bauen und Flashen

### PlatformIO (empfohlen)
Ordner `RundUhr` in VS Code mit PlatformIO öffnen, dann **Upload**. Bibliotheken werden automatisch geladen.

### Arduino IDE
1. Boardverwalter: **esp32 by Espressif** installieren.
2. Bibliotheksverwalter: **LovyanGFX** installieren.
3. `RundUhr/RundUhr.ino` öffnen (die übrigen Dateien im Ordner werden automatisch mitkompiliert).
4. Board **ESP32C3 Dev Module**, **USB CDC On Boot: Enabled**, Port wählen, hochladen.

Falls das Board nicht in den Upload-Modus geht: **Boot** gedrückt halten, kurz **Reset** drücken, Boot loslassen.

## Aufbau
| Datei | Aufgabe |
|---|---|
| `RundUhr.ino` | Ablauf, Touch (Tippen, Halten, Wischen), Seitenwechsel |
| `board.h` | Pins und Display/Touch-Treiber (LovyanGFX) |
| `clock_face.*` | Zeichnet die 6 Designs und die beiden Button-Seiten, Trefferprüfung |
| `button_action.*` | Sendet die URL eines Buttons (HTTP/HTTPS, GET/POST) |
| `settings.*` | Speichert WLAN, Farben (`Theme`), Design und Buttons im Flash |
| `net_manager.*` | WLAN, Setup-AP mit Captive Portal, Webserver mit allen Seiten |

## Hinweise
- Der Quellordner heißt weiterhin `RundUhr/` (die Arduino IDE verlangt, dass Ordner und `.ino` gleich heißen); die gespeicherten Einstellungen von v1 bleiben beim Update erhalten.
- Steht die Anzeige gedreht, in `setup()` nach `tft.init()` z. B. `tft.setRotation(2);` ergänzen.
- Serielle Ausgabe (115200 Baud) zeigt WLAN-Status, IP und Fehler.
- Sind Wischrichtung oder Button-Treffer vertauscht (Touch anders ausgerichtet als das Display), gibt die serielle Ausgabe bei jedem Tipp die Koordinaten aus (`[Touch] Tipp x,y -> Button n`).
