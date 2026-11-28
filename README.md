# Smart-Klokje v2.13

**Aktuelle Version: v2.13** · Baustufe 2: 6 Designs, Swipe-Buttons, OTA-Update

Firmware „Smart-Klokje“ (früher RundUhr) für das **ESP32-2424S012C-I** (ESP32-C3, 1,28" rundes GC9A01-Display 240×240, CST816S-Touch).

![Vorschau (PC-Simulation der Zeichenroutinen)](docs/vorschau-v2.png)

## Eckdaten

| | |
|---|---|
| Projekt | Smart-Klokje: WLAN-Uhr mit rundem Touchdisplay, 6 Zifferblättern und 8 frei belegbaren URL-Buttons |
| Stand | Baustufe 2, Firmware v2.13 (siehe `RundUhr/version.h`) |
| Board | ESP32-2424S012C-I („1,28 Zoll ESP32 IPS Rundes Display ESP32-2424S012C-I“) |
| Firmware | Arduino-Framework, gebaut mit PlatformIO (`espressif32@6.9.0` = Arduino-ESP32 2.0.17) |
| Speicherbedarf v2 | ca. 1,13 MB Flash (86 % der App-Partition), ca. 45 KB RAM statisch + 115 KB Bildpuffer |
| Bedienung | Touch (Tippen, Halten, Wischen) und Webseite im Heimnetz |

## Hardware

### Board ESP32-2424S012C-I
| Merkmal | Wert |
|---|---|
| Modul | ESP32-C3-MINI-1U |
| Prozessor | ESP32-C3, 32-Bit RISC-V, 1 Kern, bis 160 MHz |
| RAM | 400 KB SRAM |
| Flash | 4 MB |
| Funk | WLAN 802.11 b/g/n (2,4 GHz), Bluetooth LE 5.0 |
| USB | USB-C, direkt am ESP32-C3 (USB-Serial/JTAG, kein separater USB-Seriell-Chip) |
| Versorgung | 5 V über USB-C oder LiPo-Akku (3,7 V) über 1,25-mm-Stecker (2-polig) |
| Bedienelemente | Taster Reset und Boot, Ein/Aus-Schalter |
| Erweiterung | 1,0-mm-Stecker (4-polig) mit 3,3 V, GND, TX, RX |

### Display
| Merkmal | Wert |
|---|---|
| Typ | 1,28" IPS-TFT, rund |
| Auflösung | 240 × 240 Pixel |
| Farben | 65 K (RGB565, 16 Bit) |
| Controller | GC9A01, SPI (3-Draht, bis 80 MHz) |
| Hintergrundbeleuchtung | per PWM dimmbar |

### Touch
| Merkmal | Wert |
|---|---|
| Typ | kapazitiv, 1 Finger |
| Controller | CST816S, I²C-Adresse `0x15` |

### Pinbelegung
| Funktion | GPIO |
|---|---|
| LCD SCLK | 6 |
| LCD MOSI | 7 |
| LCD DC | 2 |
| LCD CS | 10 |
| LCD Backlight | 3 |
| LCD Reset | – (nicht angeschlossen) |
| Touch SDA | 4 |
| Touch SCL | 5 |
| Touch INT | 0 |
| Touch RST | 1 |

Die Pins stehen in `RundUhr/board.h`.

## Benötigte Libraries

| Library | Version | Wofür |
|---|---|---|
| [LovyanGFX](https://github.com/lovyan03/LovyanGFX) | ab 1.2.0 (gebaut mit 1.3.0) | Displaytreiber GC9A01, Touchtreiber CST816S, Bildpuffer (Sprite), Schriften (FreeSans, 7-Segment), Kreise, Bögen und Zeiger mit Kantenglättung |
| Arduino-ESP32 | 2.0.x (über `espressif32@6.9.0`) | Board-Unterstützung, bringt die übrigen Bibliotheken mit |

Aus Arduino-ESP32 werden außerdem genutzt, ohne extra Installation: `WiFi`, `WebServer`, `DNSServer` (Captive Portal), `ESPmDNS` (`<hostname>.local`), `Preferences` (Einstellungen im Flash), `HTTPClient` und `WiFiClientSecure` (Button-URLs per HTTP/HTTPS).

Mit PlatformIO werden alle Libraries über `platformio.ini` automatisch geladen. In der Arduino IDE muss nur LovyanGFX über den Bibliotheksverwalter installiert werden.

## Funktionen
- 6 Zifferblatt-Designs, wählbar unter `http://SmartKlokje-XXXX.local/design` über Vorschaubilder, die die Uhr selbst in den eingestellten Farben zeichnet:
  Analog klassisch, Analog modern, Analog Luxus (Taucheruhr-Stil mit Lünette und Datumsfenster),
  Digital hh:mm, Digital hh / mm / ss untereinander, Unix-Timestamp
- Alle Farben frei wählbar (gleiche Seite), gelten für jedes Design
- Display-Drehung in 90°-Schritten (gleiche Seite), Touch und Wischrichtungen drehen automatisch mit
- **Swipe-Buttons:** Auf der Uhr nach rechts wischen → linke Seite mit 4 runden Buttons (oben/rechts/unten/links).
  Nach links wischen → rechte Seite mit 4 Viertel-Kuchenstücken (12–3, 3–6, 6–9, 9–12 Uhr).
  In Gegenrichtung wischen oder 20 s nichts tun → zurück zur Uhr.
- Tippen auf einen Button sendet dessen URL per HTTP/HTTPS (GET oder POST). Die Mitte zeigt kurz „OK“ oder den Fehler.
- Belegung unter `http://SmartKlokje-XXXX.local/buttons`: Beschriftung, Farbe, GET/POST und URL für alle 8 Buttons, mit Test-Knopf.
  Buttons ohne URL werden blass dargestellt. HTTPS-Zertifikate werden nicht geprüft.
- **Firmware-Update über WLAN (OTA)** unter `http://SmartKlokje-XXXX.local/update`: die `…-app.bin` auswählen, hochladen, die Uhr installiert sie und startet neu. Einstellungen bleiben erhalten; schlägt es fehl, läuft die alte Firmware weiter. Die -full.bin wird abgelehnt.
- **Touch justieren** unter `/touch`: Schwellen für Wischen und Tippen sowie die Loslass-Verzögerung (überbrückt Aussetzer des Touch-Chips) per Schieberegler, mit Live-Anzeige der letzten Gesten
- **Hostname** unter `/wifi` frei wählbar. Standard ist `SmartKlokje-XXXX`, wobei XXXX die letzten 4 Stellen der MAC-Adresse sind (steht auf der Statusseite und im Router). Erreichbar unter `http://<name>.local`
- Webseite im eigenen Layout (helles/dunkles Schema nach Systemeinstellung), komplett eingebettet, lädt nichts aus dem Internet
- Firmware-Version auf Statusseite und in der Fußzeile jeder Webseite
- Gleitender Sekundenzeiger, flackerfrei über einen Bildpuffer
- Uhrzeit per NTP, Zeitzone unter `http://SmartKlokje-XXXX.local/zeit` wählbar (20 Zonen zur Auswahl oder eigene POSIX-Angabe, Standard Europa/Berlin), Sommer-/Winterzeit automatisch
- WLAN-Zugangsdaten werden dauerhaft im Flash gespeichert
- Keine oder falsche Zugangsdaten → nach 20 s öffnet die Uhr den Access Point **`Smart-Klokje-Setup`** (offen, ohne Passwort). Handy verbinden, die Einrichtungsseite öffnet sich meist von selbst, sonst `http://192.168.4.1` aufrufen. Netzwerk auswählen, Passwort eingeben, speichern: die Uhr startet neu und verbindet sich.
- Ist niemand 5 min lang mit dem Setup-AP verbunden und es gibt gespeicherte Daten (z. B. Router war nur kurz aus), startet die Uhr neu und versucht es erneut.
- Im normalen Betrieb ist die Uhr unter `http://SmartKlokje-XXXX.local` bzw. ihrer IP erreichbar (Status, Design & Farben, Buttons, Zeitzone, WLAN).
- Auf der Uhr kurz tippen: IP-Adresse und darunter die Versionsnummer werden 5 s eingeblendet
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

## Versionsnummer
Die Firmware-Version steht in `RundUhr/version.h` (`FW_VERSION`) und wird mit **jedem Pull Request um 1 erhöht** (2.10 → 2.11 → 2.12 …). Eine neue Baustufe bekommt eine neue Hauptversion (3.0). Bei jedem Versionssprung werden mit angepasst: die Überschrift und die Zeile „Aktuelle Version“ oben in dieser README, die Zeile „Stand“ in den Eckdaten und die Namen der Firmware-Dateien in `firmware/`. Angezeigt wird die Version auf der Statusseite, in der Fußzeile jeder Webseite, beim WLAN-Verbindungsaufbau und nach kurzem Tippen auf dem Display und in der seriellen Ausgabe.

## Hinweise
- Der Quellordner heißt weiterhin `RundUhr/` (die Arduino IDE verlangt, dass Ordner und `.ino` gleich heißen); die gespeicherten Einstellungen von v1 bleiben beim Update erhalten.
- Steht die Anzeige gedreht, unter `http://SmartKlokje-XXXX.local/design` die Drehung einstellen.
- Serielle Ausgabe (115200 Baud) zeigt WLAN-Status, IP und Fehler.
- Sind Wischrichtung oder Button-Treffer vertauscht (Touch anders ausgerichtet als das Display), gibt die serielle Ausgabe bei jedem Tipp die Koordinaten aus (`[Touch] Tipp x,y -> Button n`).
