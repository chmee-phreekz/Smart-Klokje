# Fertige Firmware-Images

Gebaut mit `pio run` (espressif32@6.9.0, Board esp32-c3-devkitm-1, 4 MB Flash).

| Datei | Inhalt | Flash-Adresse |
|---|---|---|
| `Smart-Klokje-v2.1-full.bin` | v2.1 (Display-Drehung, Zeitzone): komplett | `0x0` |
| `Smart-Klokje-v2.1-app.bin` | v2.1: nur die App | `0x10000` |
| `Smart-Klokje-v2-full.bin` | v2: Bootloader + Partitionstabelle + boot_app0 + App | `0x0` |
| `Smart-Klokje-v2-app.bin` | v2: nur die App | `0x10000` |
| `RundUhr-v1-full.bin` | v1 (nur analoge Uhr), komplett | `0x0` |
| `RundUhr-v1-app.bin` | v1, nur die App | `0x10000` |

Von v1 oder v2 auf v2.1 reicht das App-Image: WLAN-Daten und Farben bleiben erhalten.

    esptool.py --chip esp32c3 write_flash 0x10000 Smart-Klokje-v2.1-app.bin

Komplett flashen (z. B. bei neuem Board):

    esptool.py --chip esp32c3 write_flash 0x0 Smart-Klokje-v2.1-full.bin

Alternativ im Browser mit dem Smart-Klokje Web-Flasher im Ordner `docs/` (siehe `docs/README.md`).
