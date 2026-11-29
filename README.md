# Smart-Klokje v2.25

**Aktuelle Version: v2.25** · Baustufe 2: 8 Designs in 3 Stilen, Swipe-Buttons mit Home-Assistant-Anbindung, OTA-Update · jetzt für mehrere Geräte

Firmware „Smart-Klokje“ (früher RundUhr) für runde (und ab v2.17 auch quadratische) ESP32-Touchdisplays. Eine gemeinsame Codebasis, je Gerät ein eigenes Build; **alle Geräte tragen dieselbe Versionsnummer**.

| Gerät | Chip | Display | PlatformIO-Environment | Firmware-Dateien |
|---|---|---|---|---|
| [ESP32-2424S012C-I](#gerät-1-esp32-2424s012c-i-128-240240) | ESP32-C3 | 1,28" rund, 240×240, GC9A01 | `esp32-2424s012` | `Smart-Klokje-v2.25-ESP32-2424S012-…` |
| [Waveshare ESP32-S3-Touch-LCD-1.85C](#gerät-2-waveshare-esp32-s3-touch-lcd-185c-185-360360) | ESP32-S3 | 1,85" rund, 360×360, ST77916 | `ws-s3-touch-lcd-185c` | `Smart-Klokje-v2.25-ESP32-S3-Touch-LCD-1.85C-…` |
| [Sunton/Guition ESP32-4848S040C](#gerät-3-sunton--guition-esp32-4848s040c-40-480480) | ESP32-S3 | 4,0" quadratisch, 480×480, ST7701S | `esp32-4848s040c` | `Smart-Klokje-v2.25-ESP32-4848S040C-…` |

![Vorschau (PC-Simulation der Zeichenroutinen)](docs/vorschau-v2.png)

## Eckdaten

| | |
|---|---|
| Projekt | Smart-Klokje: WLAN-Uhr mit rundem Touchdisplay, 8 Zifferblättern und 8 frei belegbaren Buttons (URL oder Home Assistant, auch als Fader) |
| Stand | Baustufe 2, Firmware v2.25 (siehe `smart-klokje/version.h`), gleiche Version für alle Geräte |
| Geräte | ESP32-2424S012C-I (1,28", 240×240), Waveshare ESP32-S3-Touch-LCD-1.85C (1,85", 360×360) und Sunton/Guition ESP32-4848S040C (4,0", 480×480) |
| Firmware | Arduino-Framework, gebaut mit PlatformIO (`espressif32@6.9.0` = Arduino-ESP32 2.0.17) |
| Speicherbedarf | ESP32-2424S012: ca. 1,22 MB Flash (App-Image 1.275.712 von 1.310.720 Byte, ca. 34 KB frei), ca. 50 KB RAM statisch + 115 KB Bildpuffer · ESP32-S3-1.85C: ca. 1,19 MB Flash (18 %), Bildpuffer 253 KB im PSRAM · ESP32-4848S040C: ca. 1,20 MB Flash (18 %), Bildpuffer und Bildspeicher des Panels je 450 KB im PSRAM |
| Bedienung | Touch (Tippen, Halten, Wischen) und Webseite im Heimnetz |

Alle Zifferblätter, Button-Seiten und Meldungen sind für 240×240 entworfen und werden auf größeren Displays maßstäblich umgerechnet (bei 360×360 Faktor 1,5, bei 480×480 Faktor 2,0, mit größeren Schriften statt hochgezogener Pixel). So sieht es auf dem 1,85"-Display aus:

![Vorschau 360x360 (PC-Simulation der Zeichenroutinen)](bilder/vorschau-360x360.png)

Eckige Displays (ab v2.19, derzeit das ESP32-4848S040C) bekommen eigene, rechteckige Layouts, die die ganze Fläche nutzen (in `board.h` steht dafür `BOARD_RECT 1`):

- **Zifferblätter:** Rand, Lünette und Sekunden-Fortschritt sind ein Rechteck mit abgerundeten Ecken. Bei den analogen Designs liegen Striche, Ziffern und Indizes im gleichen Abstand zum Rand wie beim runden Zifferblatt und laufen so in die Ecken hinaus; die Zeiger zeigen weiter von der Mitte aus.
- **Linke Button-Seite (Buttons 1–4):** vier Dreiecke von der Mitte zu den Kanten, gegenüber den Vierteln um 45° gedreht: oben 10:30–1:30 Uhr (Button 1), rechts 1:30–4:30 (Button 2), unten 4:30–7:30 (Button 3), links 7:30–10:30 (Button 4).
- **Rechte Button-Seite (Buttons 5–8):** vier Viertel bis in die Ecken (12–3, 3–6, 6–9, 9–12 Uhr).
- **Fader** werden auf beiden Seiten im Uhrzeigersinn über das Tortenstück gezogen und füllen es im Uhrzeigersinn.

Runde Displays bleiben unverändert. So sieht es auf dem 4"-Display aus (oben die 6 Zifferblätter, unten rechts die beiden Button-Seiten mit Beispielen, „Rollo“ und „Heizung“ als Fader):

![Vorschau 480x480 (PC-Simulation der Zeichenroutinen)](bilder/vorschau-480x480.png)

## Gerät 1: ESP32-2424S012C-I (1,28", 240×240)

Im Handel als „1,28 Zoll ESP32 IPS Rundes Display ESP32-2424S012C-I“. Environment `esp32-2424s012`, Code in `smart-klokje/board_2424s012.*`.

### Board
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

Die Pins stehen in `smart-klokje/board_2424s012.h`.

## Gerät 2: Waveshare ESP32-S3-Touch-LCD-1.85C (1,85", 360×360)

Rundes Gehäuse mit Display, Akkuanschluss, Lautsprecher und Mikrofon. Environment `ws-s3-touch-lcd-185c`, Code in `smart-klokje/board_ws_s3_185c.cpp`. Doku des Herstellers: <https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85C>.

### Board
| Merkmal | Wert |
|---|---|
| Prozessor | ESP32-S3R8, 32-Bit Xtensa LX7, 2 Kerne, bis 240 MHz |
| RAM | 512 KB SRAM + 8 MB PSRAM (Octal) |
| Flash | 16 MB |
| Funk | WLAN 802.11 b/g/n (2,4 GHz), Bluetooth LE 5.0 |
| USB | USB-C, direkt am ESP32-S3 (USB-Serial/JTAG) |
| Versorgung | 5 V über USB-C oder LiPo-Akku (3,7 V), Akkuspannung an GPIO 8 messbar |
| Bedienelemente | Taster RST und BOOT |
| Weitere Bausteine | IO-Expander TCA9554 (`0x20`), RTC PCF85063, 6-Achsen-IMU QMI8658, Micro-SD-Slot, Audio-Codec ES8311 mit Lautsprecher-Verstärker und Mikrofon |
| Erweiterung | Stiftleiste mit GPIO 0–9, 12, 13, 19, 20, RX/TX, 3,3 V, 5 V, BAT; Stecker I²C (GPIO 11/10) und UART (GPIO 43/44) |

Von der Firmware genutzt werden Display, Touch, Hintergrundbeleuchtung und IO-Expander. RTC, IMU, SD-Karte und Audio sind vorhanden, aber (noch) nicht eingebunden.

### Display
| Merkmal | Wert |
|---|---|
| Typ | 1,85" IPS-LCD, rund |
| Auflösung | 360 × 360 Pixel |
| Farben | 65 K genutzt (RGB565, 16 Bit), Panel kann 262 K |
| Controller | ST77916, QSPI (4 Datenleitungen, 40 MHz) |
| Hintergrundbeleuchtung | per PWM dimmbar (GPIO 5) |
| Reset | über IO-Expander (EXIO2) |

Waveshare liefert das Board mit zwei Panel-Varianten aus. Die Firmware liest beim Start die Kennung des Displays (Register `0x04`) und wählt wie Waveshares Demo die passende Init-Sequenz; die serielle Ausgabe zeigt sie an (`[Display] ST77916 Kennung …, Init A/B`).

Beim Start erscheinen kurz drei Farbbalken (rot, grün, blau), direkt ins Display geschrieben. Bleibt das Display dunkel, zeigt die Webseite (Statusseite bzw. Einrichtungsseite im Setup-Modus) unter „Hardware“, woran es liegt: Display-Kennung, Bildpuffer, PSRAM, IO-Expander und Touch.

### Touch
| Merkmal | Wert |
|---|---|
| Typ | kapazitiv, 1 Finger |
| Controller | CST816T, I²C-Adresse `0x15` (gemeinsamer Bus mit Expander, RTC und Audio-Codec) |
| Reset | über IO-Expander (EXIO1) |

### Pinbelegung
| Funktion | GPIO |
|---|---|
| LCD QSPI CS | 21 |
| LCD QSPI CLK | 40 |
| LCD QSPI D0 / D1 / D2 / D3 | 46 / 45 / 42 / 41 |
| LCD TE | 18 (nicht genutzt) |
| LCD Backlight | 5 |
| LCD Reset | EXIO2 (TCA9554) |
| I²C SDA / SCL | 11 / 10 |
| Touch INT | 4 |
| Touch RST | EXIO1 (TCA9554) |
| SD-Karte CS | EXIO3 (TCA9554) |

Die Pins stehen in `smart-klokje/board_ws_s3_185c.cpp`, Quelle sind Waveshares Arduino-Demo und Schaltplan.

## Gerät 3: Sunton / Guition ESP32-4848S040C (4,0", 480×480)

Quadratisches 4"-Touchdisplay im Format einer 86er-Unterputzdose, auch mit 1 oder 3 Relais erhältlich. Environment `esp32-4848s040c`, Code in `smart-klokje/board_4848s040c.*`. Beschreibung des Boards: <https://lcdultrapro.com/boards/sunton-esp32-4848s040-4-0>.

**Noch nicht auf echter Hardware getestet** (gebaut und am PC simuliert). Rückmeldungen zu Display und Touch bitte mit der Zeile „Hardware“ von der Statusseite.

### Board
| Merkmal | Wert |
|---|---|
| Modul | ESP32-S3-WROOM-1 (N16R8) |
| Prozessor | ESP32-S3, 32-Bit Xtensa LX7, 2 Kerne, bis 240 MHz |
| RAM | 512 KB SRAM + 8 MB PSRAM (Octal) |
| Flash | 16 MB |
| Funk | WLAN 802.11 b/g/n (2,4 GHz), Bluetooth LE 5.0 |
| USB | USB-C über USB-Seriell-Wandler an UART0 (GPIO 43/44), daher ohne „USB CDC On Boot“ |
| Abmessungen | 86 × 86 mm, ca. 25 mm tief |
| Erweiterung | Stiftleiste H1 (GPIO 40, 2, 1, 44, 43), UART-Stecker P1 (GPIO 43/44), Micro-SD-Slot |
| Varianten | ohne Relais oder mit 1 bzw. 3 Relais (GPIO 40 / 2 / 1) |

Von der Firmware genutzt werden Display, Touch und Hintergrundbeleuchtung. Relais und SD-Karte sind (noch) nicht eingebunden.

### Display
| Merkmal | Wert |
|---|---|
| Typ | 4,0" IPS-LCD, quadratisch |
| Auflösung | 480 × 480 Pixel |
| Farben | 65 K (RGB565, 16 Bit) |
| Controller | ST7701S, Pixel über 16-Bit-RGB-Parallelbus (DPI), Init-Befehle über 3-Draht-SPI |
| Pixeltakt | 12 MHz (ca. 40 Bilder/s), H-Sync 10/8/50, V-Sync 10/8/20 (Front-Porch/Puls/Back-Porch) |
| Hintergrundbeleuchtung | per PWM dimmbar (GPIO 38) |

Das Panel liest sein Bild laufend aus einem Bildspeicher im PSRAM; die Uhr zeichnet in einen zweiten Puffer und kopiert ihn je Bild hinüber (flackerfrei). Die Ansteuerung kommt aus LovyanGFX (`Panel_ST7701_guition_esp32_4848S040` mit der passenden Init-Sequenz, `Bus_RGB`).

### Touch
| Merkmal | Wert |
|---|---|
| Typ | kapazitiv |
| Controller | GT911, I²C-Adresse `0x5D` (oder `0x14`, wird automatisch probiert) |
| INT / Reset | nicht angeschlossen |

### Pinbelegung
| Funktion | GPIO |
|---|---|
| RGB Rot R0–R4 | 11, 12, 13, 14, 0 |
| RGB Grün G0–G5 | 8, 20, 3, 46, 9, 10 |
| RGB Blau B0–B4 | 4, 5, 6, 7, 15 |
| DE / VSYNC / HSYNC / PCLK | 18 / 17 / 16 / 21 |
| SPI für Init: CS / SCK / MOSI | 39 / 48 / 47 |
| LCD Backlight | 38 |
| Touch SDA / SCL | 19 / 45 |

Die Pins stehen in `smart-klokje/board_4848s040c.h`. Quelle ist die oben verlinkte Beschreibung; der Hersteller veröffentlicht kein offizielles Pinout, Board-Revisionen können abweichen.

## Benötigte Libraries

| Library | Version | Wofür |
|---|---|---|
| [LovyanGFX](https://github.com/lovyan03/LovyanGFX) | ab 1.2.0 (gebaut mit 1.3.1) | Bildpuffer (Sprite), Kreise, Bögen und Zeiger mit Kantenglättung; beim ESP32-2424S012 außerdem Display- (GC9A01) und Touchtreiber (CST816S), beim ESP32-4848S040C RGB-Bus, ST7701S und Touchtreiber (GT911) |
| [GFX Library for Arduino](https://github.com/moononournation/Arduino_GFX) | 1.4.9 (nur ESP32-S3-1.85C) | QSPI-Ansteuerung des ST77916 (`Arduino_ESP32QSPI`) |
| Arduino-ESP32 | 2.0.x (über `espressif32@6.9.0`) | Board-Unterstützung, bringt die übrigen Bibliotheken mit |

Aus Arduino-ESP32 werden außerdem genutzt, ohne extra Installation: `WiFi`, `WebServer`, `DNSServer` (Captive Portal), `ESPmDNS` (`<hostname>.local`), `Preferences` (Einstellungen im Flash), `HTTPClient` und `WiFiClientSecure` (Button-URLs und Home Assistant per HTTP/HTTPS), beim ESP32-S3-1.85C zusätzlich `Wire` (I²C) und der SPI-Treiber von ESP-IDF (Lesen der Display-Kennung).

Mit PlatformIO werden alle Libraries über `platformio.ini` automatisch geladen. In der Arduino IDE LovyanGFX und für das ESP32-S3-1.85C zusätzlich **GFX Library for Arduino** über den Bibliotheksverwalter installieren.

## Funktionen
- 8 Zifferblatt-Designs, wählbar unter `http://SmartKlokje-XXXX.local/design` über Vorschaubilder, die die Uhr selbst in den eingestellten Farben zeichnet:
  Analog klassisch, Analog modern, Analog Luxus (Taucheruhr-Stil mit Lünette und Datumsfenster),
  Digital hh:mm, Digital hh / mm / ss untereinander, Unix-Timestamp, Neon, Kacheln
- **Drei Stile (ab v2.21):** Die Button-Seiten folgen dem gewählten Design.
  - *Standard* (die ersten 6 Designs): volle Farbflächen, ab v2.21 mit Glanz-Verlauf und kantengeglätteten Ringen, Bögen und Kanten.
  - *Neon*: analoge Uhr mit Leuchtzeigern und einem Kometenschweif als Sekunde; Buttons als Leuchtringe bzw. getönte Flächen mit leuchtendem Rand, Fader auf der linken Seite als Drehregler-Bogen. Auf der Design-Seite setzt „Neon-Farben“ ein passendes Farbschema (Nachtblau, Cyan, Pink).
  - *Kacheln*: große Digitalzeit (kantengeglättete Inter-Ziffern), Minutenpunkte am Rand; Buttons als 2×2-Kacheln, Fader als Füllstand von unten nach oben. Die Kacheln liegen im Uhrzeigersinn um 45° gedreht: links 1 oben links, 2 oben rechts, 3 unten rechts, 4 unten links; rechts 5 oben rechts, 6 unten rechts, 7 unten links, 8 oben links.

  ![Stil Standard](bilder/vorschau-stil-standard.png)
  ![Stil Neon](bilder/vorschau-stil-neon.png)
  ![Stil Kacheln](bilder/vorschau-stil-kacheln.png)
- **Geglättete Schrift überall (Button-Seiten ab v2.23, Uhr-Designs und Meldungen ab v2.24):** Alle Texte erscheinen in kantengeglätteter Inter-Schrift statt in 1-Bit-Pixelschrift: Beschriftungen, Zustände, Fader-Werte, Rückmeldungen, Datum, Ziffern des Zifferblatts, Unix-Zeit, Statuszeile und Vollbild-Meldungen. Umlaute (ä ö ü ß) sowie ° € … – „ “ werden dargestellt, unbekannte Zeichen als „?“. Die 7-Segment-Ziffern der Digital-Designs werden ab v2.24 als geglättete Linien gezeichnet.

  ![Button-Seiten mit geglätteter Schrift, 360×360 (PC-Simulation)](bilder/vorschau-button-schrift.png)
  ![Uhr-Designs mit geglätteter Schrift, 360×360 (PC-Simulation)](bilder/vorschau-uhr-schrift.png)
- Alle Farben frei wählbar (gleiche Seite), gelten für jedes Design
- Display-Drehung in 90°-Schritten (gleiche Seite), Touch und Wischrichtungen drehen automatisch mit
- **Swipe-Buttons:** Auf der Uhr nach rechts wischen → linke Seite mit 4 runden Buttons (oben/rechts/unten/links; auf eckigen Displays 4 Dreiecke, siehe oben).
  Nach links wischen → rechte Seite mit 4 Viertel-Kuchenstücken (12–3, 3–6, 6–9, 9–12 Uhr).
  In Gegenrichtung wischen oder 20 s nichts tun → zurück zur Uhr.
- Jeder Button ist wahlweise eine **URL** oder spricht **Home Assistant** an (ab v2.18, siehe unten). Die Mitte zeigt nach dem Tippen kurz „OK“ oder den Fehler.
- Belegung unter `http://SmartKlokje-XXXX.local/buttons`: Beschriftung, Farbe und Art für alle 8 Buttons, mit Test-Knöpfen.
  Unbelegte Buttons werden blass dargestellt. HTTPS-Zertifikate werden nicht geprüft.
- URL-Buttons senden ihre URL per HTTP/HTTPS (GET oder POST).

### Home Assistant (ab v2.18)
Die Uhr spricht die [REST-API von Home Assistant](https://developers.home-assistant.io/docs/api/rest/) direkt an, ohne Add-on oder Integration auf HA-Seite.

1. In Home Assistant: Profil → Sicherheit → **Long-Lived Access Token** erstellen.
2. Auf der Uhr unter `/buttons`, Kasten „Home Assistant“: Adresse (z. B. `http://homeassistant.local:8123` oder `http://192.168.1.10:8123`) und Token eintragen, speichern, „Verbindung testen“. Der Token wird nie wieder angezeigt; leer lassen = unverändert.
3. Bei einem Button die Art „Home Assistant: Taste“ oder „Home Assistant: Fader“ wählen und die `entity_id` eintragen. „Zustand abfragen“ zeigt, was die Uhr sieht und was ein Tippen senden würde.

**Taste:** zeigt unter der Beschriftung den Zustand (z. B. „an“, „zu“, „21.5 C“); ist die Entity aus, wird der Button gedämpft. Beim Tippen:

| Einstellung | Was gesendet wird |
|---|---|
| automatisch | passend zur Domain: `light`, `switch`, `fan`, `cover`, `valve`, `input_boolean`, `climate`, `siren`, `humidifier` → `toggle`; `script`, `scene` → `turn_on`; `button`, `input_button` → `press`; `automation` → `trigger`; `lock` → auf-/zuschließen; `media_player` → Play/Pause; `vacuum` → Start/zurück zur Station; `select`, `input_select` → nächste Option; Sensoren nur anzeigen; alles andere `homeassistant.toggle` |
| Action senden | eigene Action, z. B. `light.turn_on`, mit `entity_id` und optionalen JSON-Daten, z. B. `{"brightness_pct":40,"color_name":"red"}` |
| Event senden | Event mit frei wählbarem Typ (z. B. `klokje_taste`), Daten = JSON-Feld plus `entity_id`, falls eingetragen. In HA per Automation mit Auslöser „Event“ auswerten. |
| Trigger (Webhook, ohne Antwort) | ab v2.20: `POST /api/webhook/<Webhook-ID>` mit den JSON-Daten als Body. Die Uhr zeigt sofort „gesendet“, wartet nicht auf eine Antwort und fragt keinen Zustand ab; `entity_id` kann leer bleiben, ein Token ist dafür nicht nötig. In HA eine Automation mit Auslöser „Webhook“ und dieser ID anlegen (Standard: nur aus dem lokalen Netz, Methode POST). |

**Fader:** stellt einen Wert ein und zeigt ihn als Füllstand. Runder Button: von unten nach oben ziehen (oder an die gewünschte Höhe tippen), Viertel: im Uhrzeigersinn entlang des Bogens. Auf eckigen Displays bei allen Buttons im Uhrzeigersinn über das Tortenstück. Gesendet wird beim Loslassen; wer auf einem Fader beginnt, wechselt dabei nicht die Seite (zum Wischen außerhalb anfangen, auf der Viertel-Seite z. B. in der Mitte).

| Domain | Wert | Action |
|---|---|---|
| `light` | Helligkeit 0–100 % (0 = aus) | `light.turn_on` mit `brightness_pct` bzw. `light.turn_off` |
| `cover`, `valve` | Position 0–100 % | `cover.set_cover_position` / `valve.set_valve_position` |
| `fan` | Geschwindigkeit 0–100 % | `fan.set_percentage` |
| `media_player` | Lautstärke 0–100 % | `media_player.volume_set` |
| `climate`, `water_heater` | Solltemperatur, Bereich und Schritt aus HA | `…set_temperature` |
| `input_number`, `number` und Ähnliche | Wert, `min`/`max`/`step` aus HA | `…set_value` |

Abgefragt wird nur, was gerade zu sehen ist: Die Uhr holt den Zustand der 4 sichtbaren Buttons beim Öffnen einer Button-Seite und dann alle 4 s, nach einem Befehl sofort. Alle Anfragen laufen in einem eigenen Task, Anzeige und Touch stocken dabei nicht.

- **Firmware-Update über WLAN (OTA)** unter `http://SmartKlokje-XXXX.local/update`: die `…-app.bin` auswählen, hochladen, die Uhr installiert sie und startet neu. Einstellungen bleiben erhalten; schlägt es fehl, läuft die alte Firmware weiter. Die -full.bin wird abgelehnt. Ab v2.25 zeigt die Seite oben den Gerätenamen und den passenden Dateinamen (z. B. `Smart-Klokje-v…-ESP32-2424S012-app.bin`) und fragt nach, wenn die gewählte Datei nicht zum Gerät passt.
- **Touch justieren** unter `/touch`: Schwellen für Wischen und Tippen sowie die Loslass-Verzögerung (überbrückt Aussetzer des Touch-Chips) per Schieberegler, mit Live-Anzeige der letzten Gesten
- **Hostname** unter `/wifi` frei wählbar. Standard ist `SmartKlokje-XXXX`, wobei XXXX die letzten 4 Stellen der MAC-Adresse sind (steht auf der Statusseite und im Router). Erreichbar unter `http://<name>.local`
- Der Browser-Tab zeigt ab v2.25 den Hostnamen der Uhr (z. B. „SmartKlokje-1A2B · Smart-Klokje“), so lassen sich mehrere Uhren auseinanderhalten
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
Projektordner in VS Code mit PlatformIO öffnen. `platformio.ini` enthält je Gerät ein Environment; unten in der Statusleiste das passende wählen und **Upload** drücken. Auf der Kommandozeile:

    pio run -e esp32-2424s012 -t upload          # ESP32-2424S012C-I
    pio run -e ws-s3-touch-lcd-185c -t upload    # Waveshare ESP32-S3-Touch-LCD-1.85C
    pio run -e esp32-4848s040c -t upload         # Sunton/Guition ESP32-4848S040C
    pio run                                      # alle bauen

### Arduino IDE
1. Boardverwalter: **esp32 by Espressif** installieren.
2. Bibliotheksverwalter: **LovyanGFX** installieren.
3. `smart-klokje/smart-klokje.ino` öffnen (die übrigen Dateien im Ordner werden automatisch mitkompiliert).
4. Board wählen, das Gerät erkennt die Firmware am Chip (Ausnahme ESP32-4848S040C, siehe unten):
   - ESP32-2424S012C-I: **ESP32C3 Dev Module**, **USB CDC On Boot: Enabled**
   - ESP32-S3-Touch-LCD-1.85C: **ESP32S3 Dev Module**, **USB CDC On Boot: Enabled**, **Flash Size: 16MB**, **PSRAM: OPI PSRAM**, **Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS)**
   - ESP32-4848S040C: wie das 1.85C, aber **USB CDC On Boot: Disabled**. Weil beide Geräte ESP32-S3 sind, vorher in `smart-klokje/board.h` die Zeile `// #define BOARD_ESP32_4848S040C` aktivieren (`//` entfernen).
5. Port wählen, hochladen.

Falls das Board nicht in den Upload-Modus geht: **Boot** gedrückt halten, kurz **Reset** drücken, Boot loslassen.

### Fertige Firmware
Liegt in `firmware/`, je Gerät eine eigene Datei mit Gerätenamen (siehe `firmware/README.md`). Über WLAN (`/update`) nimmt die Uhr nur die `…-app.bin` für ihr eigenes Gerät an: geprüft werden die Chip-Kennung und ab v2.17 zusätzlich eine Gerätekennung in der Datei (`SK-BOARD:<Gerät>;`), weil das 1.85C und das 4848S040C beide ESP32-S3 sind.

## Aufbau
| Datei | Aufgabe |
|---|---|
| `smart-klokje.ino` | Ablauf, Touch (Tippen, Halten, Wischen), Seitenwechsel |
| `board.h` | Geräteneutrale Schnittstelle (Bildpuffer, Anzeige, Touch, Drehung, Helligkeit) und Auswahl des Geräts |
| `board_2424s012.*` | ESP32-2424S012C-I: Pins, Display GC9A01 und Touch CST816S über LovyanGFX |
| `board_4848s040c.*` | Sunton/Guition ESP32-4848S040C: Pins, ST7701S über RGB-Bus und Touch GT911 über LovyanGFX |
| `board_ws_s3_185c.cpp` | Waveshare ESP32-S3-Touch-LCD-1.85C: ST77916 über QSPI (Arduino_GFX-Bus), Touch CST816, IO-Expander TCA9554, Pins, Diagnose |
| `clock_face.*` | Zeichnet die 8 Designs und die beiden Button-Seiten in drei Stilen in jeder Displaygröße, Trefferprüfung |
| `aa_text.h`, `font_aa.h` | Kantengeglättete Schrift (ab v2.23, Inter SemiBold, OFL): je Gerät eine Textschrift (ASCII und ÄÖÜäöüß°€…–„“) und große Ziffern, 4 Bit Graustufen, lauflängenkomprimiert; erzeugt mit `tools/make_aa_fonts.py`. Gezeichnet wird mit eigenem Code in `clock_face.cpp` direkt aus dem Flash, verkleinert per Flächenmittel und nur mit Ganzzahlen (der ESP32-C3 hat keine Gleitkomma-Einheit). Nicht mit dem VLW-Font von LovyanGFX, der jede Glyphe auf den Stack kopiert und so in v2.21 Abstürze verursachte |
| `button_action.*` | Sendet die URL eines Buttons (HTTP/HTTPS, GET/POST) |
| `ha_client.*` | Home-Assistant-REST-API: Zustände abfragen, Actions/Events senden, Fader-Werte je Domain; eigener Task, kleiner JSON-Scanner statt Bibliothek |
| `settings.*` | Speichert WLAN, Farben (`Theme`), Design, Buttons und Home-Assistant-Zugang im Flash |
| `net_manager.*` | WLAN, Setup-AP mit Captive Portal, Webserver mit allen Seiten |

## Versionsnummer
Die Firmware-Version steht in `smart-klokje/version.h` (`FW_VERSION`) und wird mit **jedem Pull Request um 1 erhöht** (2.10 → 2.11 → 2.12 …). Eine neue Baustufe bekommt eine neue Hauptversion (3.0). Alle Geräte tragen immer dieselbe Versionsnummer. Bei jedem Versionssprung werden mit angepasst: die Überschrift, die Zeile „Aktuelle Version“ und die Gerätetabelle oben in dieser README, die Zeile „Stand“ in den Eckdaten und die Firmware-Dateien in `firmware/` (je Gerät `Smart-Klokje-v<Version>-<Gerät>-app.bin` und `-full.bin`). Angezeigt wird die Version auf der Statusseite, in der Fußzeile jeder Webseite, beim WLAN-Verbindungsaufbau und nach kurzem Tippen auf dem Display und in der seriellen Ausgabe.

## Neues Gerät ergänzen
1. `smart-klokje/board_<gerät>.cpp` anlegen, die Funktionen aus `board.h` umsetzen und den Inhalt mit `#ifdef BOARD_<GERÄT>` einklammern.
2. In `board.h` das Build-Flag eintragen.
3. In `platformio.ini` ein Environment mit `-D BOARD_<GERÄT>` anlegen.
4. README um einen Geräte-Abschnitt ergänzen. Zifferblätter und Seiten skalieren automatisch mit der Displaygröße (rund, quadratisch).

## Hinweise
- Der Quellordner heißt seit v2.16 `smart-klokje/` (vorher `RundUhr/`), der Sketch entsprechend `smart-klokje.ino`; die Arduino IDE verlangt, dass Ordner und `.ino` gleich heißen. Die gespeicherten Einstellungen bleiben beim Update erhalten.
- Die Touch-Schwellen unter `/touch` gelten in Pixeln des 240er-Displays und werden beim 360er-Display automatisch um 1,5, beim 480er-Display um 2 vergrößert.
- Steht die Anzeige gedreht, unter `http://SmartKlokje-XXXX.local/design` die Drehung einstellen.
- Serielle Ausgabe (115200 Baud) zeigt WLAN-Status, IP und Fehler.
- Sind Wischrichtung oder Button-Treffer vertauscht (Touch anders ausgerichtet als das Display), gibt die serielle Ausgabe bei jedem Tipp die Koordinaten aus (`[Touch] Tipp x,y -> Button n`).
