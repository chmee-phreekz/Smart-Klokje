# Fertige Firmware-Images

Gebaut mit `pio run` (espressif32@6.9.0, Board esp32-c3-devkitm-1, 4 MB Flash).

| Datei | Inhalt | Flash-Adresse |
|---|---|---|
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

Von älteren Versionen auf v2.13 reicht das App-Image: WLAN-Daten und Farben bleiben erhalten.

    esptool.py --chip esp32c3 write_flash 0x10000 Smart-Klokje-v2.13-app.bin

Komplett flashen (z. B. bei neuem Board):

    esptool.py --chip esp32c3 write_flash 0x0 Smart-Klokje-v2.13-full.bin

**Ab v2.12 geht es auch ohne Kabel** (in v2.10 und v2.11 lehnt die Update-Seite wegen eines Fehlers jede Datei ab, dort einmal per USB/Web-Flasher auf v2.12 gehen): `http://SmartKlokje-XXXX.local/update` öffnen und die `…-app.bin` hochladen.

**Wichtig nach einem Update über WLAN:** Die Uhr läuft dann eventuell aus dem zweiten App-Bereich (`app1`). Ein späteres USB-Update nur mit der App-Datei an `0x10000` würde dann ignoriert. Per USB deshalb die **-full.bin** an `0x0` flashen; sie setzt auch die Auswahl des App-Bereichs zurück. Einstellungen bleiben dabei erhalten.

Alternativ im Browser mit dem allgemeinen ESP Web-Flasher im Ordner `docs/` (siehe `docs/README.md`): Datei aus diesem Ordner wählen, `…-full.bin` per Full-Flash, `…-app.bin` per App-Flash.
