# RundUhr Web-Flasher

Eine statische Webseite, die die RundUhr-Firmware per **Web Serial** direkt aus dem Browser auf das ESP32-2424S012C-I (ESP32-C3) schreibt. Kein esptool, kein Python, keine Treiber.

## Funktionen
- Mitgelieferte Images mit einem Klick flashen: `RundUhr-v1-full.bin` an `0x0` (komplett) oder `RundUhr-v1-app.bin` an `0x10000` (nur App).
- **Eigene .bin-Datei** hochladen, mit wählbarer Adresse (`0x0`, `0x10000` oder frei). Dateinamen mit `app`/`firmware` schlagen automatisch `0x10000` vor, `full`/`merged`/`factory` schlagen `0x0` vor.
- Optional Flash komplett löschen (löscht auch WLAN-Daten und Farben).
- Prüft, ob wirklich ein ESP32-C3 dran hängt, und ob die Datei mit dem ESP-Magic-Byte `0xE9` beginnt.
- Fortschrittsbalken, Protokoll und ein **serieller Monitor** (115200 Baud), z. B. um nach dem Flashen die IP-Adresse zu sehen.

Die Datei wird nirgendwohin hochgeladen: alles läuft lokal im Browser. Technisch steckt [esptool-js](https://github.com/espressif/esptool-js) 0.7.1 (Apache-2.0) dahinter, als einzelne Datei unter `vendor/` mitgeliefert, damit die Seite nicht von einem CDN abhängt.

## Voraussetzungen
- **Chrome, Edge oder Opera am Computer** (Windows, macOS, Linux, ChromeOS). Firefox und Safari können kein Web Serial, Handys auch nicht.
- Die Seite muss über **HTTPS** oder `http://localhost` laufen, sonst sperrt der Browser den USB-Zugriff.
- Linux: Benutzer muss Zugriff auf `/dev/ttyACM*` haben (meist Gruppe `dialout` bzw. `uucp`).

## Hosting

### GitHub Pages (empfohlen)
GitHub Pages liefert automatisch über HTTPS aus, das passt genau.

1. Im Repo auf **Settings → Pages** gehen.
2. Unter *Build and deployment* bei **Source** „Deploy from a branch“ wählen.
3. Branch wählen (z. B. `main`, sobald es den gibt) und Ordner **`/docs`**, dann **Save**.
4. Nach ein bis zwei Minuten ist die Seite erreichbar unter
   `https://chmee-phreekz.github.io/ESP32-C3-1.28-Display/`

Hinweis: Für **private** Repos gibt es GitHub Pages nur mit einem bezahlten Plan (Pro/Team). Bei einem öffentlichen Repo ist es kostenlos.

### Lokal ohne Internet
Im Ordner `docs` einen kleinen Webserver starten und `http://localhost:8000` in Chrome öffnen:

    cd docs
    python3 -m http.server 8000

`localhost` zählt für den Browser als sicher, Web Serial funktioniert also auch so. Einfach `index.html` per Doppelklick öffnen (`file://`) geht dagegen nicht, weil die Firmware-Dateien dann nicht geladen werden können.

### Anderer Webspace
Den kompletten Ordner `docs/` auf einen beliebigen Webspace mit HTTPS kopieren. Es braucht keine Serverlogik.

## Neue Firmware-Version hinzufügen
1. `.bin` nach `docs/firmware/` kopieren.
2. In `docs/firmware/firmware.json` einen Eintrag ergänzen (`name`, `hint`, `file`, `address`). Die Seite liest die Liste beim Laden, am HTML muss nichts geändert werden.

## Wenn es nicht klappt
- **Kein Gerät in der Liste:** anderes USB-Kabel probieren (viele sind reine Ladekabel), anderen USB-Port nehmen.
- **Verbindung schlägt fehl / Timeout:** **BOOT** gedrückt halten, kurz **RST** drücken, BOOT loslassen, dann erneut „Flashen“. Das Board ist danach im Download-Modus.
- **Nach dem Flashen bleibt das Display schwarz:** einmal RST drücken oder das Kabel ab- und wieder anstecken.
- **Port ist belegt:** Arduino IDE / PlatformIO Serial Monitor schließen, nur ein Programm darf den Port gleichzeitig öffnen.

## Dateien
| Datei | Aufgabe |
|---|---|
| `index.html` | Oberfläche |
| `flasher.js` | Ablauf: Image laden, verbinden, flashen, Monitor |
| `firmware/firmware.json` | Liste der mitgelieferten Images |
| `firmware/*.bin` | Kopien der Images aus `/firmware` |
| `vendor/esptool-js-0.7.1.js` | esptool-js-Bundle (unverändert von npm) |
