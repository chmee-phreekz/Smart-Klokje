# ESP Web-Flasher

Eine statische Webseite, die eine beliebige `.bin`-Datei per **Web Serial** direkt aus dem Browser auf ein ESP32-Board schreibt. Kein esptool, kein Python, keine Treiber. Die Seite ist an kein Projekt gebunden.

## Funktionen
Die Seite führt in drei Schritten durch:

1. **Board verbinden.** Eine Statusanzeige zeigt, ob die Verbindung steht: grau „Nicht verbunden“, gelb „Verbinde …“, grün „Verbunden mit ESP32-…“ samt MAC-Adresse und Flash-Größe, rot bei Fehler oder abgezogenem Kabel. Mit „Trennen“ startet das Board wieder normal.
2. **Firmware wählen.**
   - *Datei:* eigene `.bin` per Dateiauswahl oder Drag & Drop. Sie wird nicht hochgeladen, alles bleibt im Browser.
   - *Chip:* „Automatisch“ (vom verbundenen Board, sonst aus dem Image-Header der Datei) oder von Hand gewählt.
   - *Flash-Art:* **Full-Flash** (komplettes Image, meist an `0x0`) oder **App-Flash** (nur die App an `0x10000`).
   - Die Datei wird geprüft: Full- oder App-Image, für welchen Chip gebaut, an welcher Adresse der Bootloader landet. Die Flash-Art wird passend vorgewählt, und Kombinationen, nach denen das Board nicht mehr starten würde, werden gesperrt. Unter „Erweitert“ lässt sich eine Adresse erzwingen.
   - Optional Flash komplett löschen.
3. **Flashen** mit Fortschrittsbalken und Protokoll. Danach startet das Board neu. Ein **serieller Monitor** (115200 Baud) zeigt die Ausgabe.

Technisch steckt [esptool-js](https://github.com/espressif/esptool-js) 0.7.1 (Apache-2.0) dahinter, als einzelne Datei unter `vendor/` mitgeliefert, damit die Seite nicht von einem CDN abhängt.

## Adressen je Chip
Der Bootloader liegt je nach Chip an einer anderen Stelle. Die App liegt mit der Standard-Partitionstabelle von ESP-IDF, Arduino und PlatformIO überall an `0x10000`.

| Chip | Bootloader | Full-Image (`merged`/`factory`) | App |
|---|---|---|---|
| ESP32, ESP32-S2 | `0x1000` | `0x0` | `0x10000` |
| ESP32-C2, C3, C6, C61, H2, S3 | `0x0` | `0x0` | `0x10000` |
| ESP32-C5, ESP32-P4 | `0x2000` | `0x0` | `0x10000` |

Ein Full-Image aus `esptool merge_bin` bzw. PlatformIO enthält den Versatz schon als Füllbytes und kommt deshalb immer an `0x0`. Beginnt eine Full-Datei ohne Füllbytes direkt mit dem Bootloader, erkennt die Seite das an der Lage der Partitionstabelle und schlägt die Bootloader-Adresse vor (z. B. `0x1000` beim ESP32). ESP8266 wird nicht unterstützt.

## Voraussetzungen
- **Chrome, Edge oder Opera am Computer** (Windows, macOS, Linux, ChromeOS). Firefox und Safari können kein Web Serial, Handys auch nicht.
- Die Seite muss über **HTTPS** oder `http://localhost` laufen, sonst sperrt der Browser den USB-Zugriff.
- Linux: Benutzer muss Zugriff auf `/dev/ttyACM*` bzw. `/dev/ttyUSB*` haben (meist Gruppe `dialout` bzw. `uucp`).

## Hosting

### GitHub Pages (empfohlen)
GitHub Pages liefert automatisch über HTTPS aus, das passt genau.

1. Im Repo auf **Settings → Pages** gehen.
2. Unter *Build and deployment* bei **Source** „Deploy from a branch“ wählen.
3. Branch wählen und Ordner **`/docs`**, dann **Save**.
4. Nach ein bis zwei Minuten ist die Seite erreichbar unter
   `https://chmee-phreekz.github.io/ESP32-C3-1.28-Display/`

Hinweis: Für **private** Repos gibt es GitHub Pages nur mit einem bezahlten Plan (Pro/Team). Bei einem öffentlichen Repo ist es kostenlos.

### Lokal ohne Internet
Im Ordner `docs` einen kleinen Webserver starten und `http://localhost:8000` in Chrome öffnen:

    cd docs
    python3 -m http.server 8000

`localhost` zählt für den Browser als sicher, Web Serial funktioniert also auch so. `index.html` per Doppelklick (`file://`) geht nicht, weil das Modul `flasher.js` dann nicht geladen wird.

### Anderer Webspace
Die Dateien `index.html`, `flasher.js` und den Ordner `vendor/` auf einen beliebigen Webspace mit HTTPS kopieren. Es braucht keine Serverlogik.

## Wenn es nicht klappt
- **Kein Gerät in der Liste:** anderes USB-Kabel probieren (viele sind reine Ladekabel), anderen USB-Port nehmen. Boards mit CH340- oder CP210x-Chip brauchen unter Windows ggf. deren Treiber.
- **Verbindung schlägt fehl / Timeout:** **BOOT** gedrückt halten, kurz **RST** (bzw. **EN**) drücken, BOOT loslassen, dann erneut „Verbinden“. Das Board ist danach im Download-Modus.
- **Nach dem Flashen startet das Board nicht:** einmal RST drücken oder das Kabel ab- und wieder anstecken.
- **Port ist belegt:** Arduino IDE / PlatformIO Serial Monitor schließen, nur ein Programm darf den Port gleichzeitig öffnen.

## Dateien
| Datei | Aufgabe |
|---|---|
| `index.html` | Oberfläche |
| `flasher.js` | Ablauf: verbinden, Image prüfen, Adresse bestimmen, flashen, Monitor |
| `vendor/esptool-js-0.7.1.js` | esptool-js-Bundle (unverändert von npm) |
| `vorschau-v2.png` | Bild für das Projekt-README, gehört nicht zum Flasher |
