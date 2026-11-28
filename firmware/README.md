# Fertige Firmware-Images (RundUhr v1)

Gebaut mit `pio run` (espressif32@6.9.0, Board esp32-c3-devkitm-1, 4 MB Flash). Noch nicht auf Hardware getestet.

| Datei | Inhalt | Flash-Adresse |
|---|---|---|
| `RundUhr-v1-full.bin` | Bootloader + Partitionstabelle + boot_app0 + App | `0x0` |
| `RundUhr-v1-app.bin` | nur die App | `0x10000` |

Komplett flashen (empfohlen, z. B. bei neuem Board):

    esptool.py --chip esp32c3 write_flash 0x0 RundUhr-v1-full.bin

Nur die App aktualisieren:

    esptool.py --chip esp32c3 write_flash 0x10000 RundUhr-v1-app.bin

Alternativ im Browser mit dem RundUhr Web-Flasher im Ordner `docs/` (siehe `docs/README.md`).
