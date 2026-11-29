# Prebuilt firmware images

Built with `pio run` (espressif32@6.9.0). Since v2.14 there are separate files per device, all with the same version number:

| Device | Chip | Tag in file name | Environment |
|---|---|---|---|
| ESP32-2424S012C-I (1.28", 240×240) | ESP32-C3, 4 MB flash | `ESP32-2424S012` | `esp32-2424s012` |
| Waveshare ESP32-S3-Touch-LCD-1.85C (1.85", 360×360) | ESP32-S3, 16 MB flash | `ESP32-S3-Touch-LCD-1.85C` | `ws-s3-touch-lcd-185c` |
| Sunton/Guition ESP32-4848S040C (4.0", 480×480) | ESP32-S3, 16 MB flash | `ESP32-4848S040C` | `esp32-4848s040c` |

Older files without a device name (up to v2.13) are for the ESP32-2424S012C-I.

| File | Contents | Flash address |
|---|---|---|
| `Smart-Klokje-v2.26-ESP32-2424S012-full.bin` | v2.26 for ESP32-2424S012 (all texts in English: display, web pages, README): complete | `0x0` |
| `Smart-Klokje-v2.26-ESP32-2424S012-app.bin` | v2.26 for ESP32-2424S012: app only | `0x10000` |
| `Smart-Klokje-v2.26-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.26 for ESP32-S3-Touch-LCD-1.85C (all texts in English): complete | `0x0` |
| `Smart-Klokje-v2.26-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.26 for ESP32-S3-Touch-LCD-1.85C: app only | `0x10000` |
| `Smart-Klokje-v2.26-ESP32-4848S040C-full.bin` | v2.26 for ESP32-4848S040C (all texts in English): complete | `0x0` |
| `Smart-Klokje-v2.26-ESP32-4848S040C-app.bin` | v2.26 for ESP32-4848S040C: app only | `0x10000` |
| `Smart-Klokje-v2.25-ESP32-2424S012-full.bin` | v2.25 for ESP32-2424S012 (update page shows device name and matching file, hostname in page title): complete | `0x0` |
| `Smart-Klokje-v2.25-ESP32-2424S012-app.bin` | v2.25 for ESP32-2424S012: app only | `0x10000` |
| `Smart-Klokje-v2.25-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.25 for ESP32-S3-Touch-LCD-1.85C (device name on update page, hostname in page title): complete | `0x0` |
| `Smart-Klokje-v2.25-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.25 for ESP32-S3-Touch-LCD-1.85C: app only | `0x10000` |
| `Smart-Klokje-v2.25-ESP32-4848S040C-full.bin` | v2.25 for ESP32-4848S040C (device name on update page, hostname in page title): complete | `0x0` |
| `Smart-Klokje-v2.25-ESP32-4848S040C-app.bin` | v2.25 for ESP32-4848S040C: app only | `0x10000` |
| `Smart-Klokje-v2.24-ESP32-2424S012-full.bin` | v2.24 for ESP32-2424S012 (smooth font in all clock designs, date and messages; smooth 7-segment): complete | `0x0` |
| `Smart-Klokje-v2.24-ESP32-2424S012-app.bin` | v2.24 for ESP32-2424S012: app only | `0x10000` |
| `Smart-Klokje-v2.24-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.24 for ESP32-S3-Touch-LCD-1.85C (smooth font everywhere): complete | `0x0` |
| `Smart-Klokje-v2.24-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.24 for ESP32-S3-Touch-LCD-1.85C: app only | `0x10000` |
| `Smart-Klokje-v2.24-ESP32-4848S040C-full.bin` | v2.24 for ESP32-4848S040C (smooth font everywhere): complete | `0x0` |
| `Smart-Klokje-v2.24-ESP32-4848S040C-app.bin` | v2.24 for ESP32-4848S040C: app only | `0x10000` |
| `Smart-Klokje-v2.23-ESP32-2424S012-full.bin` | v2.23 for ESP32-2424S012 (smooth font on the button pages, with umlauts): complete | `0x0` |
| `Smart-Klokje-v2.23-ESP32-2424S012-app.bin` | v2.23 for ESP32-2424S012: app only | `0x10000` |
| `Smart-Klokje-v2.23-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.23 for ESP32-S3-Touch-LCD-1.85C (smooth font on the button pages): complete | `0x0` |
| `Smart-Klokje-v2.23-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.23 for ESP32-S3-Touch-LCD-1.85C: app only | `0x10000` |
| `Smart-Klokje-v2.23-ESP32-4848S040C-full.bin` | v2.23 for ESP32-4848S040C (smooth font on the button pages): complete | `0x0` |
| `Smart-Klokje-v2.23-ESP32-4848S040C-app.bin` | v2.23 for ESP32-4848S040C: app only | `0x10000` |
| `Smart-Klokje-v2.22-ESP32-2424S012-full.bin` | v2.22 for ESP32-2424S012 (crash fix for Tiles design and design switching): complete | `0x0` |
| `Smart-Klokje-v2.22-ESP32-2424S012-app.bin` | v2.22 for ESP32-2424S012: app only | `0x10000` |
| `Smart-Klokje-v2.22-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.22 for ESP32-S3-Touch-LCD-1.85C (crash fix): complete | `0x0` |
| `Smart-Klokje-v2.22-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.22 for ESP32-S3-Touch-LCD-1.85C: app only | `0x10000` |
| `Smart-Klokje-v2.22-ESP32-4848S040C-full.bin` | v2.22 for ESP32-4848S040C (crash fix): complete | `0x0` |
| `Smart-Klokje-v2.22-ESP32-4848S040C-app.bin` | v2.22 for ESP32-4848S040C: app only | `0x10000` |
| `Smart-Klokje-v2.21-ESP32-2424S012-full.bin` | v2.21 for ESP32-2424S012 (Neon and Tiles styles, gloss and anti-aliasing): complete | `0x0` |
| `Smart-Klokje-v2.21-ESP32-2424S012-app.bin` | v2.21 for ESP32-2424S012: app only | `0x10000` |
| `Smart-Klokje-v2.21-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.21 for ESP32-S3-Touch-LCD-1.85C (Neon and Tiles styles, gloss and anti-aliasing): complete | `0x0` |
| `Smart-Klokje-v2.21-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.21 for ESP32-S3-Touch-LCD-1.85C: app only | `0x10000` |
| `Smart-Klokje-v2.21-ESP32-4848S040C-full.bin` | v2.21 for ESP32-4848S040C (Neon and Tiles styles, gloss and anti-aliasing): complete | `0x0` |
| `Smart-Klokje-v2.21-ESP32-4848S040C-app.bin` | v2.21 for ESP32-4848S040C: app only | `0x10000` |
| `Smart-Klokje-v2.20-ESP32-2424S012-full.bin` | v2.20 for ESP32-2424S012 (Home Assistant trigger via webhook): complete | `0x0` |
| `Smart-Klokje-v2.20-ESP32-2424S012-app.bin` | v2.20 for ESP32-2424S012: app only | `0x10000` |
| `Smart-Klokje-v2.20-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.20 for ESP32-S3-Touch-LCD-1.85C (Home Assistant trigger via webhook): complete | `0x0` |
| `Smart-Klokje-v2.20-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.20 for ESP32-S3-Touch-LCD-1.85C: app only | `0x10000` |
| `Smart-Klokje-v2.20-ESP32-4848S040C-full.bin` | v2.20 for ESP32-4848S040C (Home Assistant trigger via webhook): complete | `0x0` |
| `Smart-Klokje-v2.20-ESP32-4848S040C-app.bin` | v2.20 for ESP32-4848S040C: app only | `0x10000` |
| `Smart-Klokje-v2.19-ESP32-2424S012-full.bin` | v2.19 for ESP32-2424S012 (unchanged round layout, version bump only): complete | `0x0` |
| `Smart-Klokje-v2.19-ESP32-2424S012-app.bin` | v2.19 for ESP32-2424S012: app only | `0x10000` |
| `Smart-Klokje-v2.19-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.19 for ESP32-S3-Touch-LCD-1.85C (unchanged round layout): complete | `0x0` |
| `Smart-Klokje-v2.19-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.19 for ESP32-S3-Touch-LCD-1.85C: app only | `0x10000` |
| `Smart-Klokje-v2.19-ESP32-4848S040C-full.bin` | v2.19 for ESP32-4848S040C (rectangular clock faces and button pages): complete | `0x0` |
| `Smart-Klokje-v2.19-ESP32-4848S040C-app.bin` | v2.19 for ESP32-4848S040C: app only | `0x10000` |
| `Smart-Klokje-v2.18-ESP32-2424S012-full.bin` | v2.18 for ESP32-2424S012 (Home Assistant integration, faders): complete | `0x0` |
| `Smart-Klokje-v2.18-ESP32-2424S012-app.bin` | v2.18 for ESP32-2424S012: app only | `0x10000` |
| `Smart-Klokje-v2.18-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.18 for ESP32-S3-Touch-LCD-1.85C: complete | `0x0` |
| `Smart-Klokje-v2.18-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.18 for ESP32-S3-Touch-LCD-1.85C: app only | `0x10000` |
| `Smart-Klokje-v2.18-ESP32-4848S040C-full.bin` | v2.18 for ESP32-4848S040C: complete | `0x0` |
| `Smart-Klokje-v2.18-ESP32-4848S040C-app.bin` | v2.18 for ESP32-4848S040C: app only | `0x10000` |
| `Smart-Klokje-v2.17-ESP32-2424S012-full.bin` | v2.17 for ESP32-2424S012 (device tag for OTA): complete | `0x0` |
| `Smart-Klokje-v2.17-ESP32-2424S012-app.bin` | v2.17 for ESP32-2424S012: app only | `0x10000` |
| `Smart-Klokje-v2.17-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.17 for ESP32-S3-Touch-LCD-1.85C: complete | `0x0` |
| `Smart-Klokje-v2.17-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.17 for ESP32-S3-Touch-LCD-1.85C: app only | `0x10000` |
| `Smart-Klokje-v2.17-ESP32-4848S040C-full.bin` | v2.17 for ESP32-4848S040C (new, untested): complete | `0x0` |
| `Smart-Klokje-v2.17-ESP32-4848S040C-app.bin` | v2.17 for ESP32-4848S040C: app only | `0x10000` |
| `Smart-Klokje-v2.16-ESP32-2424S012-full.bin` | v2.16 for ESP32-2424S012 (source folder is now `smart-klokje/`): complete | `0x0` |
| `Smart-Klokje-v2.16-ESP32-2424S012-app.bin` | v2.16 for ESP32-2424S012: app only | `0x10000` |
| `Smart-Klokje-v2.16-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.16 for ESP32-S3-Touch-LCD-1.85C: complete | `0x0` |
| `Smart-Klokje-v2.16-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.16 for ESP32-S3-Touch-LCD-1.85C: app only | `0x10000` |
| `Smart-Klokje-v2.15-ESP32-2424S012-full.bin` | v2.15 for ESP32-2424S012: complete | `0x0` |
| `Smart-Klokje-v2.15-ESP32-2424S012-app.bin` | v2.15 for ESP32-2424S012: app only | `0x10000` |
| `Smart-Klokje-v2.15-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.15 for ESP32-S3-Touch-LCD-1.85C (display fix, color bars at startup, diagnostics): complete | `0x0` |
| `Smart-Klokje-v2.15-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.15 for ESP32-S3-Touch-LCD-1.85C: app only | `0x10000` |
| `Smart-Klokje-v2.14-ESP32-2424S012-full.bin` | v2.14 for ESP32-2424S012: complete | `0x0` |
| `Smart-Klokje-v2.14-ESP32-2424S012-app.bin` | v2.14 for ESP32-2424S012: app only | `0x10000` |
| `Smart-Klokje-v2.14-ESP32-S3-Touch-LCD-1.85C-full.bin` | v2.14 for ESP32-S3-Touch-LCD-1.85C: complete | `0x0` |
| `Smart-Klokje-v2.14-ESP32-S3-Touch-LCD-1.85C-app.bin` | v2.14 for ESP32-S3-Touch-LCD-1.85C: app only | `0x10000` |
| `Smart-Klokje-v2.13-full.bin` | v2.13 (preview images, touch tuning, hostname): complete | `0x0` |
| `Smart-Klokje-v2.13-app.bin` | v2.13: app only | `0x10000` |
| `Smart-Klokje-v2.12-full.bin` | v2.12 (OTA update fixed): complete | `0x0` |
| `Smart-Klokje-v2.12-app.bin` | v2.12: app only | `0x10000` |
| `Smart-Klokje-v2.11-full.bin` | v2.11 (version shown with IP): complete | `0x0` |
| `Smart-Klokje-v2.11-app.bin` | v2.11: app only | `0x10000` |
| `Smart-Klokje-v2.10-full.bin` | v2.10 (rotation, time zone, OTA update): complete | `0x0` |
| `Smart-Klokje-v2.10-app.bin` | v2.10: app only | `0x10000` |
| `Smart-Klokje-v2-full.bin` | v2: bootloader + partition table + boot_app0 + app | `0x0` |
| `Smart-Klokje-v2-app.bin` | v2: app only | `0x10000` |
| `RundUhr-v1-full.bin` | v1 (analog clock only), complete | `0x0` |
| `RundUhr-v1-app.bin` | v1, app only | `0x10000` |

Coming from an older version, the app image is enough: Wi-Fi credentials and colors are kept.

    esptool.py --chip esp32c3 write_flash 0x10000 Smart-Klokje-v2.26-ESP32-2424S012-app.bin

Full flash (e.g. for a new board):

    esptool.py --chip esp32c3 write_flash 0x0 Smart-Klokje-v2.26-ESP32-2424S012-full.bin
    esptool.py --chip esp32s3 write_flash 0x0 Smart-Klokje-v2.26-ESP32-S3-Touch-LCD-1.85C-full.bin
    esptool.py --chip esp32s3 write_flash 0x0 Smart-Klokje-v2.26-ESP32-4848S040C-full.bin

Always flash the Waveshare board and the ESP32-4848S040C with the **-full.bin** the first time (different partition table than the factory firmware). The clock's update page rejects files for a different device; between the two ESP32-S3 devices this only works with files from v2.17 on, which carry a device tag.

**Since v2.12 it also works without a cable** (in v2.10 and v2.11 the update page rejects every file because of a bug; there, move to v2.12 once via USB/web flasher): open `http://SmartKlokje-XXXX.local/update` and upload the `…-app.bin`.

**Important after an update over Wi-Fi:** the clock may then run from the second app partition (`app1`). A later USB update with only the app file at `0x10000` would then be ignored. Via USB, therefore, flash the **-full.bin** at `0x0`; it also resets the app partition selection. Settings are kept.

Alternatively in the browser with the generic ESP web flasher in the `docs/` folder (see `docs/README.md`): choose a file from this folder, `…-full.bin` via full flash, `…-app.bin` via app flash.
