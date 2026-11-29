# Fertige Firmware-Images

Gebaut mit `pio run` (espressif32@6.9.0). Ab v2.14 gibt es je Gerät eigene Dateien, alle mit derselben Versionsnummer:

| Gerät | Chip | Kennung im Dateinamen | Environment |
|---|---|---|---|
| ESP32-2424S012C-I (1,28", 240×240) | ESP32-C3, 4 MB Flash | `ESP32-2424S012` | `esp32-2424s012` |
| Waveshare ESP32-S3-Touch-LCD-1.85C (1,85", 360×360) | ESP32-S3, 16 MB Flash | `ESP32-S3-Touch-LCD-1.85C` | `ws-s3-touch-lcd-185c` |
| Sunton/Guition ESP32-4848S040C (4,0", 480×480) | ESP32-S3, 16 MB Flash | `ESP32-4848S040C` | `esp32-4848s040c` |

Ältere Dateien ohne Gerätenamen (bis v2.13) sind für den ESP32-2424S012C-I.

| Datei | Inhalt | Flash-Adresse |
|---|---|---|
| `Smart-Klokje-v2.25-ESP32-2424S012-full.bin` | v2.25 für ESP32-2424S012 (Update-Seite zeigt Gerätenamen und passende Datei, Hostname im Seitentitel): komplett | `0x0` |
| `Smart-Klokje-v2.25-ESP32-2424S012-app.bin` | v2.25 für ESP32-2424S012: nur die App | `0x10000` |
| `Smart-Klokje-v2.25-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.25 für ESP32-S3-Touch-LCD-1.85C (Gerätename auf Update-Seite, Hostname im Seitentitel): komplett | `0x0` |
| `Smart-Klokje-v2.25-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.25 für ESP32-S3-Touch-LCD-1.85C: nur die App | `0x10000` |
| `Smart-Klokje-v2.25-ESP32-4848S040C-full.bin` | v2.25 für ESP32-4848S040C (Gerätename auf Update-Seite, Hostname im Seitentitel): komplett | `0x0` |
| `Smart-Klokje-v2.25-ESP32-4848S040C-app.bin` | v2.25 für ESP32-4848S040C: nur die App | `0x10000` |
| `Smart-Klokje-v2.24-ESP32-2424S012-full.bin` | v2.24 für ESP32-2424S012 (geglättete Schrift auch in allen Uhr-Designs, Datum und Meldungen; 7-Segment geglättet): komplett | `0x0` |
| `Smart-Klokje-v2.24-ESP32-2424S012-app.bin` | v2.24 für ESP32-2424S012: nur die App | `0x10000` |
| `Smart-Klokje-v2.24-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.24 für ESP32-S3-Touch-LCD-1.85C (geglättete Schrift überall): komplett | `0x0` |
| `Smart-Klokje-v2.24-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.24 für ESP32-S3-Touch-LCD-1.85C: nur die App | `0x10000` |
| `Smart-Klokje-v2.24-ESP32-4848S040C-full.bin` | v2.24 für ESP32-4848S040C (geglättete Schrift überall): komplett | `0x0` |
| `Smart-Klokje-v2.24-ESP32-4848S040C-app.bin` | v2.24 für ESP32-4848S040C: nur die App | `0x10000` |
| `Smart-Klokje-v2.23-ESP32-2424S012-full.bin` | v2.23 für ESP32-2424S012 (geglättete Schrift auf den Button-Seiten, mit Umlauten): komplett | `0x0` |
| `Smart-Klokje-v2.23-ESP32-2424S012-app.bin` | v2.23 für ESP32-2424S012: nur die App | `0x10000` |
| `Smart-Klokje-v2.23-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.23 für ESP32-S3-Touch-LCD-1.85C (geglättete Schrift auf den Button-Seiten): komplett | `0x0` |
| `Smart-Klokje-v2.23-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.23 für ESP32-S3-Touch-LCD-1.85C: nur die App | `0x10000` |
| `Smart-Klokje-v2.23-ESP32-4848S040C-full.bin` | v2.23 für ESP32-4848S040C (geglättete Schrift auf den Button-Seiten): komplett | `0x0` |
| `Smart-Klokje-v2.23-ESP32-4848S040C-app.bin` | v2.23 für ESP32-4848S040C: nur die App | `0x10000` |
| `Smart-Klokje-v2.22-ESP32-2424S012-full.bin` | v2.22 für ESP32-2424S012 (Absturz-Fix für Kachel-Design und Designwechsel): komplett | `0x0` |
| `Smart-Klokje-v2.22-ESP32-2424S012-app.bin` | v2.22 für ESP32-2424S012: nur die App | `0x10000` |
| `Smart-Klokje-v2.22-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.22 für ESP32-S3-Touch-LCD-1.85C (Absturz-Fix): komplett | `0x0` |
| `Smart-Klokje-v2.22-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.22 für ESP32-S3-Touch-LCD-1.85C: nur die App | `0x10000` |
| `Smart-Klokje-v2.22-ESP32-4848S040C-full.bin` | v2.22 für ESP32-4848S040C (Absturz-Fix): komplett | `0x0` |
| `Smart-Klokje-v2.22-ESP32-4848S040C-app.bin` | v2.22 für ESP32-4848S040C: nur die App | `0x10000` |
| `Smart-Klokje-v2.21-ESP32-2424S012-full.bin` | v2.21 für ESP32-2424S012 (Stile Neon und Kacheln, Glanz und Kantenglättung): komplett | `0x0` |
| `Smart-Klokje-v2.21-ESP32-2424S012-app.bin` | v2.21 für ESP32-2424S012: nur die App | `0x10000` |
| `Smart-Klokje-v2.21-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.21 für ESP32-S3-Touch-LCD-1.85C (Stile Neon und Kacheln, Glanz und Kantenglättung): komplett | `0x0` |
| `Smart-Klokje-v2.21-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.21 für ESP32-S3-Touch-LCD-1.85C: nur die App | `0x10000` |
| `Smart-Klokje-v2.21-ESP32-4848S040C-full.bin` | v2.21 für ESP32-4848S040C (Stile Neon und Kacheln, Glanz und Kantenglättung): komplett | `0x0` |
| `Smart-Klokje-v2.21-ESP32-4848S040C-app.bin` | v2.21 für ESP32-4848S040C: nur die App | `0x10000` |
| `Smart-Klokje-v2.20-ESP32-2424S012-full.bin` | v2.20 für ESP32-2424S012 (Home-Assistant-Trigger per Webhook): komplett | `0x0` |
| `Smart-Klokje-v2.20-ESP32-2424S012-app.bin` | v2.20 für ESP32-2424S012: nur die App | `0x10000` |
| `Smart-Klokje-v2.20-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.20 für ESP32-S3-Touch-LCD-1.85C (Home-Assistant-Trigger per Webhook): komplett | `0x0` |
| `Smart-Klokje-v2.20-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.20 für ESP32-S3-Touch-LCD-1.85C: nur die App | `0x10000` |
| `Smart-Klokje-v2.20-ESP32-4848S040C-full.bin` | v2.20 für ESP32-4848S040C (Home-Assistant-Trigger per Webhook): komplett | `0x0` |
| `Smart-Klokje-v2.20-ESP32-4848S040C-app.bin` | v2.20 für ESP32-4848S040C: nur die App | `0x10000` |
| `Smart-Klokje-v2.19-ESP32-2424S012-full.bin` | v2.19 für ESP32-2424S012C-I (unverändert rund, nur Versionssprung): komplett | `0x0` |
| `Smart-Klokje-v2.19-ESP32-2424S012-app.bin` | v2.19 für ESP32-2424S012C-I: nur die App | `0x10000` |
| `Smart-Klokje-v2.19-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.19 für ESP32-S3-Touch-LCD-1.85C (unverändert rund): komplett | `0x0` |
| `Smart-Klokje-v2.19-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.19 für ESP32-S3-Touch-LCD-1.85C: nur die App | `0x10000` |
| `Smart-Klokje-v2.19-ESP32-4848S040C-full.bin` | v2.19 für ESP32-4848S040C (rechteckige Zifferblätter und Button-Seiten): komplett | `0x0` |
| `Smart-Klokje-v2.19-ESP32-4848S040C-app.bin` | v2.19 für ESP32-4848S040C: nur die App | `0x10000` |
| `Smart-Klokje-v2.18-ESP32-2424S012-full.bin` | v2.18 für ESP32-2424S012C-I (Home-Assistant-Anbindung, Fader): komplett | `0x0` |
| `Smart-Klokje-v2.18-ESP32-2424S012-app.bin` | v2.18 für ESP32-2424S012C-I: nur die App | `0x10000` |
| `Smart-Klokje-v2.18-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.18 für ESP32-S3-Touch-LCD-1.85C: komplett | `0x0` |
| `Smart-Klokje-v2.18-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.18 für ESP32-S3-Touch-LCD-1.85C: nur die App | `0x10000` |
| `Smart-Klokje-v2.18-ESP32-4848S040C-full.bin` | v2.18 für ESP32-4848S040C: komplett | `0x0` |
| `Smart-Klokje-v2.18-ESP32-4848S040C-app.bin` | v2.18 für ESP32-4848S040C: nur die App | `0x10000` |
| `Smart-Klokje-v2.17-ESP32-2424S012-full.bin` | v2.17 für ESP32-2424S012C-I (Gerätekennung für OTA): komplett | `0x0` |
| `Smart-Klokje-v2.17-ESP32-2424S012-app.bin` | v2.17 für ESP32-2424S012C-I: nur die App | `0x10000` |
| `Smart-Klokje-v2.17-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.17 für ESP32-S3-Touch-LCD-1.85C: komplett | `0x0` |
| `Smart-Klokje-v2.17-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.17 für ESP32-S3-Touch-LCD-1.85C: nur die App | `0x10000` |
| `Smart-Klokje-v2.17-ESP32-4848S040C-full.bin` | v2.17 für ESP32-4848S040C (neu, ungetestet): komplett | `0x0` |
| `Smart-Klokje-v2.17-ESP32-4848S040C-app.bin` | v2.17 für ESP32-4848S040C: nur die App | `0x10000` |
| `Smart-Klokje-v2.16-ESP32-2424S012-full.bin` | v2.16 für ESP32-2424S012C-I (Quellordner heißt jetzt `smart-klokje/`): komplett | `0x0` |
| `Smart-Klokje-v2.16-ESP32-2424S012-app.bin` | v2.16 für ESP32-2424S012C-I: nur die App | `0x10000` |
| `Smart-Klokje-v2.16-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.16 für ESP32-S3-Touch-LCD-1.85C: komplett | `0x0` |
| `Smart-Klokje-v2.16-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.16 für ESP32-S3-Touch-LCD-1.85C: nur die App | `0x10000` |
| `Smart-Klokje-v2.15-ESP32-2424S012-full.bin` | v2.15 für ESP32-2424S012C-I: komplett | `0x0` |
| `Smart-Klokje-v2.15-ESP32-2424S012-app.bin` | v2.15 für ESP32-2424S012C-I: nur die App | `0x10000` |
| `Smart-Klokje-v2.15-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.15 für ESP32-S3-Touch-LCD-1.85C (Display-Fix, Farbbalken beim Start, Diagnose): komplett | `0x0` |
| `Smart-Klokje-v2.15-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.15 für ESP32-S3-Touch-LCD-1.85C: nur die App | `0x10000` |
| `Smart-Klokje-v2.14-ESP32-2424S012-full.bin` | v2.14 für ESP32-2424S012C-I: komplett | `0x0` |
| `Smart-Klokje-v2.14-ESP32-2424S012-app.bin` | v2.14 für ESP32-2424S012C-I: nur die App | `0x10000` |
| `Smart-Klokje-v2.14-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.14 für ESP32-S3-Touch-LCD-1.85C: komplett | `0x0` |
| `Smart-Klokje-v2.14-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.14 für ESP32-S3-Touch-LCD-1.85C: nur die App | `0x10000` |
| `Smart-Klokje-v2.13-full.bin` | v2.13 (Vorschaubilder, Touch-Justierung, Hostname): komplett | `0x0` |
| `Smart-Klokje-v2.13-app.bin` | v2.13: nur die App | `0x10000` |
| `Smart-Klokje-v2.12-full.bin` | v2.12 (OTA-Update repariert): komplett | `0x0` |
| `Smart-Klokje-v2.12-app.bin` | v2.12: nur die App | `0x10000` |
| `Smart-Klokje-v2.11-full.bin` | v2.11 (Version bei IP-Anzeige): komplett | `0x0` |
| `Smart-Klokje-v2.11-app.bin` | v2.11: nur die App | `0x10000` |
| `Smart-Klokje-v2.10-full.bin` | v2.10 (Drehung, Zeitzone, OTA-Update): komplett | `0x0` |
| `Smart-Klokje-v2.10-app.bin` | v2.10: nur die App | `0x10000` |
| `Smart-Klokje-v2-full.bin` | v2: Bootloader + Partitionstabelle + boot_app0 + App | `0x0` |
| `Smart-Klokje-v2-app.bin` | v2: nur die App | `0x10000` |
| `RundUhr-v1-full.bin` | v1 (nur analoge Uhr), komplett | `0x0` |
| `RundUhr-v1-app.bin` | v1, nur die App | `0x10000` |

Von älteren Versionen auf v2.17 reicht das App-Image: WLAN-Daten und Farben bleiben erhalten.

    esptool.py --chip esp32c3 write_flash 0x10000 Smart-Klokje-v2.17-ESP32-2424S012-app.bin

Komplett flashen (z. B. bei neuem Board):

    esptool.py --chip esp32c3 write_flash 0x0 Smart-Klokje-v2.17-ESP32-2424S012-full.bin
    esptool.py --chip esp32s3 write_flash 0x0 Smart-Klokje-v2.17-ESP32-S3-Touch-LCD-1.85C-full.bin
    esptool.py --chip esp32s3 write_flash 0x0 Smart-Klokje-v2.17-ESP32-4848S040C-full.bin

Das Waveshare-Board und das ESP32-4848S040C beim ersten Mal immer mit der **-full.bin** flashen (andere Partitionstabelle als die Werks-Firmware). Die Update-Seite der Uhr lehnt Dateien für ein anderes Gerät ab; zwischen den beiden ESP32-S3-Geräten gelingt das erst mit Dateien ab v2.17, die eine Gerätekennung tragen.

**Ab v2.12 geht es auch ohne Kabel** (in v2.10 und v2.11 lehnt die Update-Seite wegen eines Fehlers jede Datei ab, dort einmal per USB/Web-Flasher auf v2.12 gehen): `http://SmartKlokje-XXXX.local/update` öffnen und die `…-app.bin` hochladen.

**Wichtig nach einem Update über WLAN:** Die Uhr läuft dann eventuell aus dem zweiten App-Bereich (`app1`). Ein späteres USB-Update nur mit der App-Datei an `0x10000` würde dann ignoriert. Per USB deshalb die **-full.bin** an `0x0` flashen; sie setzt auch die Auswahl des App-Bereichs zurück. Einstellungen bleiben dabei erhalten.

Alternativ im Browser mit dem allgemeinen ESP Web-Flasher im Ordner `docs/` (siehe `docs/README.md`): Datei aus diesem Ordner wählen, `…-full.bin` per Full-Flash, `…-app.bin` per App-Flash.
