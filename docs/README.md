# Smart-Klokje Web-Flasher

Eine statische Webseite, die die Smart-Klokje-Firmware per **Web Serial** direkt aus dem Browser auf das ESP32-2424S012C-I (ESP32-C3) schreibt. Kein esptool, kein Python, keine Treiber.

## Funktionen
Die Seite führt in drei Schritten durch:

1. **Board verbinden.** Eine Statusanzeige zeigt, ob die Verbindung steht: grau „Nicht verbunden“, gelb „Verbinde …“, grün „Verbunden mit ESP32-C3“ samt MAC-Adresse und Flash-Größe, rot bei Fehler, falschem Chip oder abgezogenem Kabel. Mit „Trennen“ startet das Board wieder normal.
2. **Firmware wählen.**
   - *Quelle:* die mitgelieferte Smart-Klokje-Firmware oder eine **eigene .bin-Datei** von deinem Computer (Dateiauswahl oder per Drag & Drop).
   - *Flash-Art:* **Full-Flash** (Bootloader + Partitionstabelle + App an `0x0`) oder **Nur App** (an `0x10000`).
   - Eigene Dateien werden geprüft: Full- oder App-Image, für welchen Chip gebaut. Die Flash-Art wird passend vorgewählt, und eine Kombination, nach der das Board nicht mehr starten würde (z. B. App-Image an `0x0`), wird gesperrt. Unter „Erweitert“ lässt sich eine Adresse erzwingen.
   - Optional Flash komplett löschen (löscht auch WLAN-Daten und Farben).
3. **Flashen** mit Fortschrittsbalken und Protokoll. Danach startet das Board neu. Ein **serieller Monitor** (115200 Baud) zeigt z. B. die IP-Adresse.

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
2. In `docs/firmware/firmware.json` unter `releases` den neuen Eintrag **an erster Stelle** einfügen (`name`, `full`, `app`). Die Seite bietet immer den ersten Eintrag an, am HTML muss nichts geändert werden.

## Wenn es nicht klappt
- **Kein Gerät in der Liste:** anderes USB-Kabel probieren (viele sind reine Ladekabel), anderen USB-Port nehmen.
- **Verbindung schlägt fehl / Timeout:** **BOOT** gedrückt halten, kurz **RST** drücken, BOOT loslassen, dann erneut „Flashen“. Das Board ist danach im Download-Modus.
- **Nach dem Flashen bleibt das Display schwarz:** einmal RST drücken oder das Kabel ab- und wieder anstecken.
- **Port ist belegt:** Arduino IDE / PlatformIO Serial Monitor schließen, nur ein Programm darf den Port gleichzeitig öffnen.

## Dateien
| Datei | Aufgabe |
|---|---|
| `index.html` | Oberfläche |
| `flasher.js` | Ablauf: verbinden, Image prüfen, flashen, Monitor |
| `firmware/firmware.json` | Mitgelieferte Firmware (Full- und App-Datei) |
| `firmware/*.bin` | Kopien der Images aus `/firmware` |
| `vendor/esptool-js-0.7.1.js` | esptool-js-Bundle (unverändert von npm) |
