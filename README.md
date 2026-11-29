# Smart-Klokje v2.26

**Current version: v2.26** · Stage 2: 8 designs in 3 styles, swipe buttons with Home Assistant integration, OTA update · now for several devices

"Smart-Klokje" firmware (formerly RundUhr) for round (and since v2.17 also square) ESP32 touch displays. One shared code base, one build per device; **all devices carry the same version number**.

| Device | Chip | Display | PlatformIO environment | Firmware files |
|---|---|---|---|---|
| [ESP32-2424S012C-I](#device-1-esp32-2424s012c-i-128-240240) | ESP32-C3 | 1.28" round, 240×240, GC9A01 | `esp32-2424s012` | `Smart-Klokje-v2.26-ESP32-2424S012-…` |
| [Waveshare ESP32-S3-Touch-LCD-1.85C](#device-2-waveshare-esp32-s3-touch-lcd-185c-185-360360) | ESP32-S3 | 1.85" round, 360×360, ST77916 | `ws-s3-touch-lcd-185c` | `Smart-Klokje-v2.26-ESP32-S3-Touch-LCD-1.85C-…` |
| [Sunton/Guition ESP32-4848S040C](#device-3-sunton--guition-esp32-4848s040c-40-480480) | ESP32-S3 | 4.0" square, 480×480, ST7701S | `esp32-4848s040c` | `Smart-Klokje-v2.26-ESP32-4848S040C-…` |

![Preview (PC simulation of the drawing routines)](docs/vorschau-v2.png)

## Key facts

| | |
|---|---|
| Project | Smart-Klokje: Wi-Fi clock with a round touch display, 8 clock faces and 8 freely assignable buttons (URL or Home Assistant, also as faders) |
| Status | Stage 2, firmware v2.26 (see `smart-klokje/version.h`), same version for all devices |
| Devices | ESP32-2424S012C-I (1.28", 240×240), Waveshare ESP32-S3-Touch-LCD-1.85C (1.85", 360×360) and Sunton/Guition ESP32-4848S040C (4.0", 480×480) |
| Firmware | Arduino framework, built with PlatformIO (`espressif32@6.9.0` = Arduino-ESP32 2.0.17) |
| Memory | ESP32-2424S012: approx. 1.22 MB flash (app image 1,275,136 of 1,310,720 bytes, approx. 35 KB free), approx. 50 KB static RAM + 115 KB frame buffer · ESP32-S3-1.85C: approx. 1.19 MB flash (18 %), 253 KB frame buffer in PSRAM · ESP32-4848S040C: approx. 1.20 MB flash (18 %), frame buffer and panel frame memory 450 KB each in PSRAM |
| Operation | Touch (tap, hold, swipe) and web pages on the home network |
| Language | Since v2.26 all texts on the display, on the web pages and in this README are in English |

All clock faces, button pages and messages are designed for 240×240 and scaled up on larger displays (factor 1.5 at 360×360, factor 2.0 at 480×480, with larger fonts instead of enlarged pixels). This is how it looks on the 1.85" display:

![Preview 360x360 (PC simulation of the drawing routines)](bilder/vorschau-360x360.png)

Square displays (since v2.19, currently the ESP32-4848S040C) get their own rectangular layouts that use the whole area (`board.h` sets `BOARD_RECT 1` for this):

- **Clock faces:** edge, bezel and seconds progress are a rectangle with rounded corners. In the analog designs, ticks, numerals and markers keep the same distance from the edge as on the round face and therefore run out into the corners; the hands still point outwards from the center.
- **Left button page (buttons 1–4):** four triangles from the center to the edges, rotated by 45° relative to the quarters: top 10:30–1:30 (button 1), right 1:30–4:30 (button 2), bottom 4:30–7:30 (button 3), left 7:30–10:30 (button 4).
- **Right button page (buttons 5–8):** four quarters reaching into the corners (12–3, 3–6, 6–9, 9–12 o'clock).
- **Faders** are dragged clockwise across the wedge on both pages and fill it clockwise.

Round displays are unchanged. This is how it looks on the 4" display (top: the 6 clock faces, bottom right: both button pages with examples, "Rollo" and "Heizung" as faders):

![Preview 480x480 (PC simulation of the drawing routines)](bilder/vorschau-480x480.png)

The preview images were rendered before v2.26 and still show German texts.

## Device 1: ESP32-2424S012C-I (1.28", 240×240)

Sold as "1.28 inch ESP32 IPS round display ESP32-2424S012C-I". Environment `esp32-2424s012`, code in `smart-klokje/board_2424s012.*`.

### Board
| Feature | Value |
|---|---|
| Module | ESP32-C3-MINI-1U |
| Processor | ESP32-C3, 32-bit RISC-V, 1 core, up to 160 MHz |
| RAM | 400 KB SRAM |
| Flash | 4 MB |
| Radio | Wi-Fi 802.11 b/g/n (2.4 GHz), Bluetooth LE 5.0 |
| USB | USB-C, directly on the ESP32-C3 (USB Serial/JTAG, no separate USB-serial chip) |
| Power | 5 V via USB-C or LiPo battery (3.7 V) via 1.25 mm connector (2-pin) |
| Controls | Reset and Boot buttons, on/off switch |
| Expansion | 1.0 mm connector (4-pin) with 3.3 V, GND, TX, RX |

### Display
| Feature | Value |
|---|---|
| Type | 1.28" IPS TFT, round |
| Resolution | 240 × 240 pixels |
| Colors | 65 K (RGB565, 16 bit) |
| Controller | GC9A01, SPI (3-wire, up to 80 MHz) |
| Backlight | dimmable via PWM |

### Touch
| Feature | Value |
|---|---|
| Type | capacitive, single finger |
| Controller | CST816S, I²C address `0x15` |

### Pinout
| Function | GPIO |
|---|---|
| LCD SCLK | 6 |
| LCD MOSI | 7 |
| LCD DC | 2 |
| LCD CS | 10 |
| LCD Backlight | 3 |
| LCD Reset | – (not connected) |
| Touch SDA | 4 |
| Touch SCL | 5 |
| Touch INT | 0 |
| Touch RST | 1 |

The pins are defined in `smart-klokje/board_2424s012.h`.

## Device 2: Waveshare ESP32-S3-Touch-LCD-1.85C (1.85", 360×360)

Round housing with display, battery connector, speaker and microphone. Environment `ws-s3-touch-lcd-185c`, code in `smart-klokje/board_ws_s3_185c.cpp`. Manufacturer documentation: <https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85C>.

### Board
| Feature | Value |
|---|---|
| Processor | ESP32-S3R8, 32-bit Xtensa LX7, 2 cores, up to 240 MHz |
| RAM | 512 KB SRAM + 8 MB PSRAM (octal) |
| Flash | 16 MB |
| Radio | Wi-Fi 802.11 b/g/n (2.4 GHz), Bluetooth LE 5.0 |
| USB | USB-C, directly on the ESP32-S3 (USB Serial/JTAG) |
| Power | 5 V via USB-C or LiPo battery (3.7 V), battery voltage measurable on GPIO 8 |
| Controls | RST and BOOT buttons |
| Other components | IO expander TCA9554 (`0x20`), RTC PCF85063, 6-axis IMU QMI8658, micro SD slot, audio codec ES8311 with speaker amplifier and microphone |
| Expansion | Pin header with GPIO 0–9, 12, 13, 19, 20, RX/TX, 3.3 V, 5 V, BAT; I²C (GPIO 11/10) and UART (GPIO 43/44) connectors |

The firmware uses display, touch, backlight and IO expander. RTC, IMU, SD card and audio are present but not (yet) used.

### Display
| Feature | Value |
|---|---|
| Type | 1.85" IPS LCD, round |
| Resolution | 360 × 360 pixels |
| Colors | 65 K used (RGB565, 16 bit), panel supports 262 K |
| Controller | ST77916, QSPI (4 data lines, 40 MHz) |
| Backlight | dimmable via PWM (GPIO 5) |
| Reset | via IO expander (EXIO2) |

Waveshare ships the board with two panel variants. At startup the firmware reads the display ID (register `0x04`) and, like Waveshare's demo, picks the matching init sequence; the serial output shows it (`[Display] ST77916 ID …, Init A/B`).

At startup three color bars (red, green, blue) appear briefly, written straight to the display. If the display stays dark, the web page (status page, or setup page in setup mode) shows the cause under "Hardware": display ID, frame buffer, PSRAM, IO expander and touch.

### Touch
| Feature | Value |
|---|---|
| Type | capacitive, single finger |
| Controller | CST816T, I²C address `0x15` (shared bus with expander, RTC and audio codec) |
| Reset | via IO expander (EXIO1) |

### Pinout
| Function | GPIO |
|---|---|
| LCD QSPI CS | 21 |
| LCD QSPI CLK | 40 |
| LCD QSPI D0 / D1 / D2 / D3 | 46 / 45 / 42 / 41 |
| LCD TE | 18 (not used) |
| LCD Backlight | 5 |
| LCD Reset | EXIO2 (TCA9554) |
| I²C SDA / SCL | 11 / 10 |
| Touch INT | 4 |
| Touch RST | EXIO1 (TCA9554) |
| SD card CS | EXIO3 (TCA9554) |

The pins are defined in `smart-klokje/board_ws_s3_185c.cpp`; sources are Waveshare's Arduino demo and schematic.

## Device 3: Sunton / Guition ESP32-4848S040C (4.0", 480×480)

Square 4" touch display in the format of a European 86 mm wall box, also available with 1 or 3 relays. Environment `esp32-4848s040c`, code in `smart-klokje/board_4848s040c.*`. Board description: <https://lcdultrapro.com/boards/sunton-esp32-4848s040-4-0>.

### Board
| Feature | Value |
|---|---|
| Module | ESP32-S3-WROOM-1 (N16R8) |
| Processor | ESP32-S3, 32-bit Xtensa LX7, 2 cores, up to 240 MHz |
| RAM | 512 KB SRAM + 8 MB PSRAM (octal) |
| Flash | 16 MB |
| Radio | Wi-Fi 802.11 b/g/n (2.4 GHz), Bluetooth LE 5.0 |
| USB | USB-C via USB-serial converter on UART0 (GPIO 43/44), therefore without "USB CDC On Boot" |
| Dimensions | 86 × 86 mm, approx. 25 mm deep |
| Expansion | Pin header H1 (GPIO 40, 2, 1, 44, 43), UART connector P1 (GPIO 43/44), micro SD slot |
| Variants | without relay or with 1 or 3 relays (GPIO 40 / 2 / 1) |

The firmware uses display, touch and backlight. Relays and SD card are not (yet) used.

### Display
| Feature | Value |
|---|---|
| Type | 4.0" IPS LCD, square |
| Resolution | 480 × 480 pixels |
| Colors | 65 K (RGB565, 16 bit) |
| Controller | ST7701S, pixels via 16-bit RGB parallel bus (DPI), init commands via 3-wire SPI |
| Pixel clock | 12 MHz (approx. 40 frames/s), H-sync 10/8/50, V-sync 10/8/20 (front porch/pulse/back porch) |
| Backlight | dimmable via PWM (GPIO 38) |

The panel continuously reads its image from a frame memory in PSRAM; the clock draws into a second buffer and copies it over once per frame (flicker-free). The driver comes from LovyanGFX (`Panel_ST7701_guition_esp32_4848S040` with the matching init sequence, `Bus_RGB`).

### Touch
| Feature | Value |
|---|---|
| Type | capacitive |
| Controller | GT911, I²C address `0x5D` (or `0x14`, tried automatically) |
| INT / Reset | not connected |

### Pinout
| Function | GPIO |
|---|---|
| RGB red R0–R4 | 11, 12, 13, 14, 0 |
| RGB green G0–G5 | 8, 20, 3, 46, 9, 10 |
| RGB blue B0–B4 | 4, 5, 6, 7, 15 |
| DE / VSYNC / HSYNC / PCLK | 18 / 17 / 16 / 21 |
| SPI for init: CS / SCK / MOSI | 39 / 48 / 47 |
| LCD Backlight | 38 |
| Touch SDA / SCL | 19 / 45 |

The pins are defined in `smart-klokje/board_4848s040c.h`. Source is the description linked above; the manufacturer publishes no official pinout, board revisions may differ.

## Required libraries

| Library | Version | Purpose |
|---|---|---|
| [LovyanGFX](https://github.com/lovyan03/LovyanGFX) | 1.2.0 or later (built with 1.3.1) | Frame buffer (sprite), anti-aliased circles, arcs and hands; on the ESP32-2424S012 also display (GC9A01) and touch driver (CST816S), on the ESP32-4848S040C RGB bus, ST7701S and touch driver (GT911) |
| [GFX Library for Arduino](https://github.com/moononournation/Arduino_GFX) | 1.4.9 (ESP32-S3-1.85C only) | QSPI driver for the ST77916 (`Arduino_ESP32QSPI`) |
| Arduino-ESP32 | 2.0.x (via `espressif32@6.9.0`) | Board support, brings the remaining libraries |

Also used from Arduino-ESP32, without extra installation: `WiFi`, `WebServer`, `DNSServer` (captive portal), `ESPmDNS` (`<hostname>.local`), `Preferences` (settings in flash), `HTTPClient` and `WiFiClientSecure` (button URLs and Home Assistant via HTTP/HTTPS), and on the ESP32-S3-1.85C additionally `Wire` (I²C) and the ESP-IDF SPI driver (reading the display ID).

With PlatformIO all libraries are fetched automatically via `platformio.ini`. In the Arduino IDE install LovyanGFX, and for the ESP32-S3-1.85C also **GFX Library for Arduino**, via the Library Manager.

## Features
- 8 clock face designs, selectable at `http://SmartKlokje-XXXX.local/design` via preview images that the clock draws itself in the configured colors:
  Analog classic, Analog modern, Analog luxury (diver style with bezel and date window),
  Digital hh:mm, Digital hh / mm / ss stacked, Unix timestamp, Neon, Tiles
- **Three styles (since v2.21):** the button pages follow the selected design.
  - *Standard* (the first 6 designs): solid color areas, since v2.21 with a gloss gradient and anti-aliased rings, arcs and edges.
  - *Neon*: analog clock with glowing hands and a comet tail as the second hand; buttons as glowing rings or tinted areas with a glowing edge, faders on the left page as a rotary arc. On the design page, "Neon colors" applies a matching color scheme (midnight blue, cyan, pink).
  - *Tiles*: large digital time (anti-aliased Inter digits), minute dots along the edge; buttons as 2×2 tiles, faders as a fill level from bottom to top. The tiles are rotated clockwise by 45°: left page 1 top left, 2 top right, 3 bottom right, 4 bottom left; right page 5 top right, 6 bottom right, 7 bottom left, 8 top left.

  ![Standard style](bilder/vorschau-stil-standard.png)
  ![Neon style](bilder/vorschau-stil-neon.png)
  ![Tiles style](bilder/vorschau-stil-kacheln.png)
- **Smooth font everywhere (button pages since v2.23, clock designs and messages since v2.24):** all texts use an anti-aliased Inter font instead of a 1-bit pixel font: labels, states, fader values, feedback, date, clock face numerals, Unix time, status line and full-screen messages. Umlauts (ä ö ü ß) as well as ° € … – „ " are supported (useful for your own button labels), unknown characters show as "?". Since v2.24 the 7-segment digits of the digital designs are drawn as smooth lines.

  ![Button pages with smooth font, 360×360 (PC simulation)](bilder/vorschau-button-schrift.png)
  ![Clock designs with smooth font, 360×360 (PC simulation)](bilder/vorschau-uhr-schrift.png)
- Date on the clock in English since v2.26, e.g. "MO 29 NOV" (weekday SU MO TU WE TH FR SA, month JAN … DEC)
- All colors freely selectable (same page), they apply to every design
- Display rotation in 90° steps (same page), touch and swipe directions rotate along automatically
- **Swipe buttons:** swipe right on the clock → left page with 4 round buttons (top/right/bottom/left; 4 triangles on square displays, see above).
  Swipe left → right page with 4 quarter pie slices (12–3, 3–6, 6–9, 9–12 o'clock).
  Swipe in the opposite direction or do nothing for 20 s → back to the clock.
- Each button either calls a **URL** or talks to **Home Assistant** (since v2.18, see below). After a tap the center briefly shows "OK" or the error.
- Configuration at `http://SmartKlokje-XXXX.local/buttons`: label, color and type for all 8 buttons, with test buttons.
  Unassigned buttons are shown faded. HTTPS certificates are not verified.
- URL buttons send their URL via HTTP/HTTPS (GET or POST).

### Home Assistant (since v2.18)
The clock talks directly to the [Home Assistant REST API](https://developers.home-assistant.io/docs/api/rest/), without any add-on or integration on the HA side.

1. In Home Assistant: Profile → Security → create a **Long-Lived Access Token**.
2. On the clock under `/buttons`, box "Home Assistant": enter the address (e.g. `http://homeassistant.local:8123` or `http://192.168.1.10:8123`) and the token, save, then "Test connection". The token is never shown again; leave empty = unchanged.
3. For a button, choose the type "Home Assistant: button" or "Home Assistant: fader" and enter the `entity_id`. "Query state" shows what the clock sees and what a tap would send.

**Button:** shows the state below the label (e.g. "on", "closed", "21.5 C"); if the entity is off, the button is dimmed. On tap:

| Setting | What is sent |
|---|---|
| automatic | depending on the domain: `light`, `switch`, `fan`, `cover`, `valve`, `input_boolean`, `climate`, `siren`, `humidifier` → `toggle`; `script`, `scene` → `turn_on`; `button`, `input_button` → `press`; `automation` → `trigger`; `lock` → lock/unlock; `media_player` → play/pause; `vacuum` → start/return to base; `select`, `input_select` → next option; sensors are display only; everything else `homeassistant.toggle` |
| Send action | custom action, e.g. `light.turn_on`, with `entity_id` and optional JSON data, e.g. `{"brightness_pct":40,"color_name":"red"}` |
| Send event | event with a freely chosen type (e.g. `klokje_button`), data = JSON field plus `entity_id` if set. Handle it in HA with an automation using the "Event" trigger. |
| Trigger (webhook, no response) | since v2.20: `POST /api/webhook/<webhook ID>` with the JSON data as body. The clock shows "sent" right away, does not wait for a response and does not query any state; `entity_id` may stay empty, no token is needed. In HA create an automation with the "Webhook" trigger and this ID (default: local network only, method POST). |

**Fader:** sets a value and shows it as a fill level. Round button: drag from bottom to top (or tap at the desired height); quarter: drag clockwise along the arc. On square displays, drag clockwise across the wedge for all buttons. The value is sent on release; a gesture that starts on a fader never switches pages (to swipe, start outside, e.g. in the center of the quarter page).

| Domain | Value | Action |
|---|---|---|
| `light` | brightness 0–100 % (0 = off) | `light.turn_on` with `brightness_pct` or `light.turn_off` |
| `cover`, `valve` | position 0–100 % | `cover.set_cover_position` / `valve.set_valve_position` |
| `fan` | speed 0–100 % | `fan.set_percentage` |
| `media_player` | volume 0–100 % | `media_player.volume_set` |
| `climate`, `water_heater` | target temperature, range and step from HA | `…set_temperature` |
| `input_number`, `number` and similar | value, `min`/`max`/`step` from HA | `…set_value` |

Only what is visible gets queried: the clock fetches the state of the 4 visible buttons when a button page opens and then every 4 s, and immediately after a command. All requests run in a separate task, so display and touch never stall.

- **Firmware update over Wi-Fi (OTA)** at `http://SmartKlokje-XXXX.local/update`: choose the `…-app.bin`, upload, the clock installs it and restarts. Settings are kept; if it fails, the old firmware keeps running. The -full.bin is rejected. Since v2.25 the page shows the device name and the matching file name at the top (e.g. `Smart-Klokje-v…-ESP32-2424S012-app.bin`) and asks for confirmation if the chosen file does not match the device.
- **Touch tuning** at `/touch`: thresholds for swipe and tap and the release delay (bridges dropouts of the touch chip) via sliders, with a live view of the latest gestures
- **Hostname** freely selectable at `/wifi`. Default is `SmartKlokje-XXXX`, where XXXX are the last 4 digits of the MAC address (shown on the status page and in the router). Reachable at `http://<name>.local`
- Since v2.25 the browser tab shows the clock's hostname (e.g. "SmartKlokje-1A2B · Smart-Klokje"), so several clocks can be told apart
- Web pages in their own layout (light/dark scheme following the system setting), fully embedded, nothing is loaded from the internet
- Firmware version on the status page and in the footer of every web page
- Sweeping second hand, flicker-free via a frame buffer
- Time via NTP, time zone selectable at `http://SmartKlokje-XXXX.local/time` (20 zones to choose from or a custom POSIX string, default Europe/Berlin), daylight saving time automatic. The old address `/zeit` (up to v2.25) redirects to `/time`.
- Wi-Fi credentials are stored permanently in flash
- No or wrong credentials → after 20 s the clock opens the access point **`Smart-Klokje-Setup`** (open, no password). Connect your phone; the setup page usually opens by itself, otherwise go to `http://192.168.4.1`. Select the network, enter the password, save: the clock restarts and connects.
- If nobody connects to the setup AP for 5 min and credentials are stored (e.g. the router was only off briefly), the clock restarts and tries again.
- In normal operation the clock is reachable at `http://SmartKlokje-XXXX.local` or its IP (status, design & colors, buttons, time zone, Wi-Fi).
- Tap the clock briefly: the IP address and below it the version number are shown for 5 s
- Hold the clock for 5 s: open the setup AP manually

## Building and flashing

### PlatformIO (recommended)
Open the project folder in VS Code with PlatformIO. `platformio.ini` contains one environment per device; pick the right one in the status bar at the bottom and press **Upload**. On the command line:

    pio run -e esp32-2424s012 -t upload          # ESP32-2424S012C-I
    pio run -e ws-s3-touch-lcd-185c -t upload    # Waveshare ESP32-S3-Touch-LCD-1.85C
    pio run -e esp32-4848s040c -t upload         # Sunton/Guition ESP32-4848S040C
    pio run                                      # build all

### Arduino IDE
1. Boards Manager: install **esp32 by Espressif**.
2. Library Manager: install **LovyanGFX**.
3. Open `smart-klokje/smart-klokje.ino` (the other files in the folder are compiled automatically).
4. Select the board; the firmware detects the device by its chip (except the ESP32-4848S040C, see below):
   - ESP32-2424S012C-I: **ESP32C3 Dev Module**, **USB CDC On Boot: Enabled**
   - ESP32-S3-Touch-LCD-1.85C: **ESP32S3 Dev Module**, **USB CDC On Boot: Enabled**, **Flash Size: 16MB**, **PSRAM: OPI PSRAM**, **Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS)**
   - ESP32-4848S040C: like the 1.85C, but **USB CDC On Boot: Disabled**. Because both devices are ESP32-S3, first enable the line `// #define BOARD_ESP32_4848S040C` in `smart-klokje/board.h` (remove the `//`).
5. Select the port, upload.

If the board does not enter upload mode: hold **Boot**, briefly press **Reset**, release Boot.

### Prebuilt firmware
Located in `firmware/`, one file per device with the device name (see `firmware/README.md`). Over Wi-Fi (`/update`) the clock only accepts the `…-app.bin` for its own device: it checks the chip ID and, since v2.17, also a device tag inside the file (`SK-BOARD:<device>;`), because the 1.85C and the 4848S040C are both ESP32-S3.

## Structure
| File | Purpose |
|---|---|
| `smart-klokje.ino` | Main flow, touch (tap, hold, swipe), page switching |
| `board.h` | Device-neutral interface (frame buffer, output, touch, rotation, brightness) and device selection |
| `board_2424s012.*` | ESP32-2424S012C-I: pins, GC9A01 display and CST816S touch via LovyanGFX |
| `board_4848s040c.*` | Sunton/Guition ESP32-4848S040C: pins, ST7701S via RGB bus and GT911 touch via LovyanGFX |
| `board_ws_s3_185c.cpp` | Waveshare ESP32-S3-Touch-LCD-1.85C: ST77916 via QSPI (Arduino_GFX bus), CST816 touch, TCA9554 IO expander, pins, diagnostics |
| `clock_face.*` | Draws the 8 designs and both button pages in three styles at any display size, hit testing |
| `aa_text.h`, `font_aa.h` | Anti-aliased font (since v2.23, Inter SemiBold, OFL): per device one text font (ASCII and ÄÖÜäöüß°€…–„") and large digits, 4-bit grayscale, run-length encoded; generated with `tools/make_aa_fonts.py`. Drawn by our own code in `clock_face.cpp` straight from flash, downscaled by area averaging using integers only (the ESP32-C3 has no floating-point unit). Not via LovyanGFX's VLW font, which copies each glyph onto the stack and caused crashes in v2.21 |
| `button_action.*` | Sends a button's URL (HTTP/HTTPS, GET/POST) |
| `ha_client.*` | Home Assistant REST API: query states, send actions/events, fader values per domain; own task, small JSON scanner instead of a library |
| `settings.*` | Stores Wi-Fi, colors (`Theme`), design, buttons and Home Assistant access in flash |
| `net_manager.*` | Wi-Fi, setup AP with captive portal, web server with all pages |

## Version number
The firmware version is in `smart-klokje/version.h` (`FW_VERSION`) and is **increased by 1 with every pull request** (2.10 → 2.11 → 2.12 …). A new stage gets a new major version (3.0). All devices always carry the same version number. On every version bump the following are updated too: the heading, the "Current version" line and the device table at the top of this README, the "Status" line in the key facts and the firmware files in `firmware/` (per device `Smart-Klokje-v<version>-<device>-app.bin` and `-full.bin`). The version is shown on the status page, in the footer of every web page, while connecting to Wi-Fi and after a short tap on the display, and in the serial output.

## Adding a new device
1. Create `smart-klokje/board_<device>.cpp`, implement the functions from `board.h` and wrap the contents in `#ifdef BOARD_<DEVICE>`.
2. Add the build flag in `board.h`.
3. Add an environment with `-D BOARD_<DEVICE>` in `platformio.ini`.
4. Add a device section to this README. Clock faces and pages scale automatically with the display size (round, square).

## Notes
- Since v2.16 the source folder is called `smart-klokje/` (previously `RundUhr/`), the sketch accordingly `smart-klokje.ino`; the Arduino IDE requires folder and `.ino` to have the same name. Stored settings are kept across updates.
- Switching the texts to English in v2.26 does not touch the stored settings: Wi-Fi, colors, buttons, Home Assistant access and time zone stay as they are.
- The touch thresholds at `/touch` are in pixels of the 240 display and are automatically scaled by 1.5 on the 360 display and by 2 on the 480 display.
- If the display is rotated, set the rotation at `http://SmartKlokje-XXXX.local/design`.
- The serial output (115200 baud) shows Wi-Fi status, IP and errors.
- If swipe direction or button hits are swapped (touch oriented differently from the display), the serial output prints the coordinates on every tap (`[Touch] Tap x,y -> button n`).
