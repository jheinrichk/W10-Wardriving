![Meshnology W10 running OUI Detection firmware](docs/images/w10-hardware.jpg)

# W10 OUI Detection

ESP32-S3 BLE detection, SX1262 sub GHz RADIO and LoRa reception, GPS logging and browser mapping for the Meshnology W10.

Current release: v0.4.25 · BLE detection rules: 86 · Hardware: Meshnology W10 (ESP32-S3 + SX1262) · [Changelog](CHANGELOG.md)

W10 OUI Detection combines BLE signature detection with receive only SX1262 radio activity monitoring and LoRa packet reception, GPS tagged logging on the unit itself and a browser page it serves over its own WiFi. Since 0.4.21 the unit remembers stable identities across power cycles, announces repeats with a count ("RPT x3 LATER"), takes operator names for devices, keeps everyday trackers quiet until they return, and manages its own log storage. Two companions add a permanent archive, analysis and an offline vector map: a Windows PowerShell app and a Termux script for an Android car unit or phone. The BLE/GPS detector has been used on real wardrives (43 power-ups, Nov 12 to Dec 20 2026, in the author's archive); the SX1262 paths run against a simulated radio in the test harness and are not yet measured against known transmitters.

## What is new since 0.4.20

- **Repeats and names.** Stable identities (public or random-static BLE addresses, LoRa ids) are stored in flash with count, last place and time. Seen again on the way home: `RPT x3 LATER`; 250 m or more away: `RPT x3 AWAY`. `NAME <id> | FLOCK_1` labels a device; the name shows on the LCD, list and map. [Identity memory](docs/IDENTITY_MEMORY.md).
- **Quiet-first categories.** TRACKER and OTHER record a first sighting silently and alert only when the same stable device comes back later or elsewhere, so Apple and other everyday devices stop producing constant notifications.
- **86 built-in rules.** December 2026 community review of oui-spy upstream, friendorfoe, flock-you and the Bluetooth SIG registry: Motorola Solutions body cameras and radios, Flipper, DJI and HoverAir manufacturer IDs, SmartTag and Find My services, Meta and TCL, Verkada, Rhombus, Axis and Hikvision cameras; Flock Safety's IEEE block raised to High; a Raven UUID-band validator. [Identifiers](docs/DETECTION_IDENTIFIERS.md).
- **RADIO off by default with narrowband confirmation.** The 7/800 MHz sweep fired on ordinary phone uplinks; when enabled it now requires a 12.5 kHz carrier confirmed on two sweeps. [SX1262 guide](docs/SX1262_RADIO_LORA.md).
- **Storage ring.** Oldest sessions are replaced when flash runs low; the LCD shows free space and how many were replaced; `DATA CLEAR YES` resets.
- **Dark map page.** One dot per device and place with the repeat count inside, category colours as on the LCD, fading of one-time sightings, list linked to the map, names from the page, storage readout. Esri street tiles online; fully offline vector map through the car-unit companion.
- **Companions.** Windows: download (read-only), summary, devices, names, "Push history" into the W10's memory, offline map file builder. Termux: local server on the car unit that passes the W10 page through, serves the map from the unit's storage and mirrors every session. [Companions](docs/COMPANIONS.md).
- **History import.** The companion can push its complete archive back into a freshly flashed or cleared W10, so known devices are repeats from the first pass.
- **Boot-loop fix (0.4.24)** and **page hardening (0.4.25)**; see the [changelog](CHANGELOG.md).

Included speaker: The W10 includes a speaker. Although it is not shown in the hardware photo above, the firmware uses it for audible detection alerts through the ES8311 codec and I2S audio.

## Detection controls and alerts

- Physical button selection menu: Use the W10's BOOT and PWR keys to configure detection behavior on its TFT display.
- Eleven detection categories: AXON, FLOCK, RAVEN, RING, DRONE, TRACKER, GLASSES, FLIPPER, RADIO, LORA and OTHER. RADIO and LORA appear before OTHER on the W10 menu, USB SELECT and browser Select panel.
- Per category mode: Cycle SHOW+REC → SHOW → REC → OFF, plus FLASH and QUIET switches. Settings persist in NVS across restarts. RADIO starts OFF.
- Startup menu: Displays for 8 seconds at startup; a key press keeps it open. It automatically closes after 25 seconds without a key press.
- Repeat suppression: A tracked device produces another report no sooner than 60 seconds after the previous report. Incoming packets still update signal strength. Across power cycles, stable identities are remembered and repeats are announced with their count.
- Flash alerts: Optional two second category colored screen flashes; enabled by default for AXON, FLOCK, RAVEN and RADIO. Low confidence LoRa matches do not trigger sound or screen flash.
- Long text ticker: Strings exceeding 19 characters hold for 1.2 seconds, then scroll one character every 220 milliseconds, with a gap before repeating.
- Controls everywhere: Change category modes through the W10 screen, the browser's Select menu or USB serial.
- Clear hits: Two step confirmation on the device; clears current counts, hit bar and device table, and removes the current startup session log. `DATA CLEAR YES` (serial or web) removes every session and resets identity counts, keeping names.

### W10 display: selection menu

The screenshots below illustrate the menu design during development. They show the earlier nine category arrangement; the current firmware includes RADIO and LORA before OTHER, bringing the total to 11 categories.

| Menu at startup | Menu scrolled to lower categories |
|:---:|:---:|
| [![W10 SELECT screen on startup](docs/images/W10_menu_powerup.png)](docs/images/W10_menu_powerup.png) | [![W10 SELECT screen scrolled to lower options](docs/images/W10_menu_scrolled.png)](docs/images/W10_menu_scrolled.png) |

### Browser page

| Dark map, repeats with counts | Street level | Repeat popup with name button |
|:---:|:---:|:---:|
| [![Phone map overview](docs/images/w10-phone-map-overview.png)](docs/images/w10-phone-map-overview.png) | [![Phone map streets](docs/images/w10-phone-map-streets.png)](docs/images/w10-phone-map-streets.png) | [![Repeat popup](docs/images/w10-phone-map-repeat-popup.png)](docs/images/w10-phone-map-repeat-popup.png) |

Rendered with sample data. The earlier Select panel, kept for reference:

[![Phone browser showing the earlier detection selection interface, recording modes and flash toggles](docs/images/W10_web_detection_selection.png)](docs/images/W10_web_detection_selection.png)

W10 buttons: BOOT = next row · hold BOOT = previous row · press PWR = select/toggle · hold PWR about 1 second = exit menu · hold PWR about 4 seconds = power off.

The per category modes mean:

| Mode | Device display, sound and hit bar | USB JSON, flash log and plotted map |
|---|---|---|
| SHOW+REC | Yes | Yes |
| SHOW | Yes | No |
| REC | No | Yes |
| OFF | No; match discarded before tracking | No |

Counter behavior: The HITS and hit bar show reports generated for categories with SHOW enabled; the hits field in logged events counts reports for a tracked device, while packets counts raw packets. The 60 second repeat window prevents several packets received in quick succession from inflating reported hits.

Read the [complete menu, flash and ticker guide](docs/USER_INTERFACE.md).

## SX1262 RADIO and LoRa monitoring

The W10's SX1262 is operated in receive only mode alongside the ESP32-S3 BLE scanner. RADIO and LORA have their own saved SHOW+REC, SHOW, REC and OFF selections.

### RADIO: nearby transmitter activity

- Default state: OFF since 0.4.21 (`SELECT RADIO ON`). When on, a hot 0.4 MHz block is re-swept at 12.5 kHz and reported only if one narrow carrier stands 12 dB above the block on two consecutive sweeps, which rejects wideband phone uplinks.
- Default monitored bands: 799.5–805.5 MHz and 806.0–813.5 MHz, sampled at 0.4 MHz intervals. The firmware alternates RF energy sampling with LoRa channel activity checks and BLE processing; approximately ten sweeps per second is the intended operating cadence, not a guaranteed measured rate; the actual rate depends on activity and scheduling.
- Detection condition: a measured RSSI of at least −70 dBm, also at least 20 dB above the learned floor for that frequency step, after the initial floor learning sweeps.
- Reporting: a RADIO hit such as Radio keyed 810.212 MHz, displayed in violet. It uses priority audio and screen flashing by default, is suppressed to one report per frequency per 60 seconds, and may be saved with GPS to USB/LittleFS JSON and plotted on the map.
- Interpretation: a hit signifies possible nearby RF transmission, not confirmed police presence, a decoded voice call or a verified radio identity. Police, fire, transit, public works and other users may share nearby allocations. For example, Southern California users may consult frequency listings for San Diego County RCS or Orange County systems in [RadioReference](https://www.radioreference.com/), but the firmware does not automatically query that database or identify the agency.
- Tuning: SUBG SCAN prints recent RSSI and learned noise floor by step; SUBG THRESHOLD &lt;dBm&gt; adjusts the threshold; SUBG BAND ADD &lt;lo&gt; &lt;hi&gt; [name] adds a monitored range (within the chip's configured 150–960 MHz limit).

### LORA: passive channel activity and packet reception

- Meshtastic US LongFast: default profile 906.875 MHz (250 kHz bandwidth, SF11). When a compatible frame is received, the detector can read the originating node ID from its unencrypted header; it does not decrypt protected message payloads.
- LoRaWAN US915 subband 2: default profiles for 903.9–905.3 MHz (125 kHz uplink channels) and 904.6 MHz (500 kHz). Compatible join requests can expose a DevEUI and its apparent maker prefix; data frame headers can expose a DevAddr.
- Detection behavior: channel activity detection (CAD) precedes packet reception. LORA observations are low confidence and can be logged and GPS plotted without audible alerts or screen flash.
- Configuration: SUBG LORA ADD accepts other profiles, including frequency, bandwidth, spreading factor, coding rate, sync word and decoder type. SUBG, STATUS and web status show the SX1262 state.

Both functions are passive receive and observation only. RADIO energy detection does not decode public safety P25 voice or prove a transmitter's role; LoRa reception covers only the profiles scanned and packets actually captured.

See [SX1262 scanning and command reference](docs/SX1262_RADIO_LORA.md).

## Field screenshots

| Live browser detections | Regional GPS detection map |
|:---:|:---:|
| [![Browser view of W10 detections](docs/images/w10-browser-live-detections.png)](docs/images/w10-browser-live-detections.png) | [![Regional map of GPS plotted W10 detections](docs/images/w10-map-overview.png)](docs/images/w10-map-overview.png) |

| Camp Pendleton wardrive | Costa Mesa detection heat map |
|:---:|:---:|
| [![Camp Pendleton GPS detection map](docs/images/w10-map-camp-pendleton.png)](docs/images/w10-map-camp-pendleton.png) | [![Costa Mesa GPS detection heat map](docs/images/w10-map-costa-mesa.png)](docs/images/w10-map-costa-mesa.png) |

| Car unit: offline vector map from the unit's storage | Car unit with the W10 off: mirrored sessions |
|:---:|:---:|
| [![Car unit vector map](docs/images/w10-car-unit-vector-map.png)](docs/images/w10-car-unit-vector-map.png) | [![Car unit offline mirror](docs/images/w10-car-unit-offline-mirror.png)](docs/images/w10-car-unit-offline-mirror.png) |

## Connect to the W10

| Item | Default |
|---|---|
| Wi-Fi network (SSID) | W10-OUI |
| Wi-Fi password | w10detect |
| Browser dashboard and GPS map | http://192.168.4.1 |

Power on the W10, connect a phone or computer to W10-OUI using w10detect, then open http://192.168.4.1. In the browser, choose Select to change category modes and flash settings. You can also connect the W10 to a phone hotspot and open the IP displayed on the W10, or http://w10.local if mDNS resolves.

The W10 itself hosts the dashboard. Street tiles come from Esri and need internet on the phone; the map library can be installed into the W10's flash from the page's "map cache" panel, and the Termux companion makes the whole map offline on a car unit. Change the default Wi-Fi password for personal use (`WIFI AP W10-OUI | <password>`): access to the network also allows access to its web interface, recorded detections and stored names.

## Companions

- **Windows** (`companion/windows`): double-click `W10 Companion.cmd`. Downloads every session (read-only, resumed), writes `summary.md`/`summary.html`, `devices.csv` and `map.html`, lists every identity, stores names on the W10, numbers repeats (`FLOCK_1`, `AXON_1` ...), pushes the archive back into the W10 memory, and builds the offline map file (Southern California about 400 MB, Orange County and LA basin about 110 MB).
- **Termux car unit or phone** (`companion/termux`): `w10car setup`, `w10car map socal`, `w10car start`, `w10car autostart on`. Local server at `http://127.0.0.1:8080` passes the W10 page through, serves the dark vector map and libraries from `/sdcard/W10/maps` and `lib/`, mirrors every session to `/sdcard/W10/sessions`, and shows the mirror when the W10 is off.
- **Python** (`tools/`): `w10_download.py` and `w10_analyze.py` for Linux and macOS.

Details in [docs/COMPANIONS.md](docs/COMPANIONS.md).

## Features

- Receive only SX1262 scanning: RF energy monitoring in configured public safety mobile transmit ranges, with LoRa CAD and packet reception.
- Passive BLE scanning: Watchlist matcher supports OUI, MAC, CID, service UUID, 128 bit UUID, advertised name and composite Meta signatures.
- 86 built in rules: 30 original entries, 4 Flock related additions, 2 Axon service additions, 28 SquachWatch BLE signatures and 22 from the December 2026 community review; maximum watchlist capacity 160. Six payload validators (BWCDEVICE tag, FS-hex and ten-digit Flock names, Raven UUID band, Apple Find My, Google FMDN) plus ASTM Remote ID decoding.
- Identity memory: 384 stable identities with counts, places, times and names in flash; repeat kinds SOON, LATER, ELSEWHERE; quiet-first categories; history import from the companion.
- GPS tagged detections: Location, UTC time, speed, heading, satellites and fix diagnostics when available.
- Local JSON records: USB serial NDJSON and LittleFS logs with session listing and export commands; storage ring replaces the oldest sessions when flash runs low and says so on the LCD.
- Mapped history: Browser detections, saved sessions, one dot per device and place with the repeat count, heat layer, fading, list linked to the map; offline vector map on a car unit.
- Display/audio alerts: TFT, RGB indicators and W10 speaker with configurable per category appearance and sound behavior, including RADIO priority alerts.
- Diagnostics and configuration: Scan watchdog, BLE quality metrics, self tests, saved aliases, watchlists and Wi-Fi settings.

## Hardware and software

Target: Meshnology W10 development kit with ESP32-S3, 16 MB flash, TFT display, GNSS, SX1262 radio and onboard power/audio hardware. This is a W10 specific build, not a direct replacement sketch for generic ESP32-S3 boards.

### Required libraries and versions

| Library | Version | Source |
|---|---|---|
| ESP32 Arduino core (esp32 by Espressif) | 3.3.12 (not 4.0.0: untested) | Boards Manager, URL https://espressif.github.io/arduino-esp32/package_esp32_index.json |
| NimBLE-Arduino (h2zero) | 2.5.1 (2.6.1 also compiles) | Library Manager |
| TinyGPSPlus (Mikal Hart) | 1.0.3 | Library Manager |
| GFX Library for Arduino (Moon On Our Nation) | 1.6.9 | Library Manager |
| Adafruit MCP23017 Arduino Library | 2.3.2 | Library Manager (pulls in Adafruit BusIO) |
| es8311 | Meshnology W10 vendor release | Add .ZIP Library, from the W10 wiki libraries package |

Bundled with the ESP32 core (no separate installation): WiFi, WebServer, ESPmDNS, ESP_I2S, LittleFS, FS, Preferences, Wire, SPI.

Do not install a separate AudioI2S or XPowersLib. The sketch drives the AXP2101 directly.

### Arduino IDE Tools menu: ESP32S3 Dev Module

| Setting | Value |
|---|---|
| Board | ESP32S3 Dev Module |
| USB CDC On Boot | Enabled |
| USB Mode | Hardware CDC and JTAG |
| CPU Frequency | 240 MHz |
| Flash Mode | QIO 80 MHz |
| Flash Size | 16 MB (128 Mb) |
| Partition Scheme | Custom (reads partitions.csv from the sketch folder; the IDE resets this to "Default 4MB" after a core change, re-select it or the build fails with "text section exceeds available space") |
| PSRAM | OPI PSRAM |
| Upload Speed | 921600 (drop to 460800 if uploads fail) |
| Upload Mode | UART0 / Hardware CDC |
| Core Debug Level | None |
| Erase All Flash Before Sketch Upload | Disabled |
| Arduino Runs On / Events Run On | Core 1 (default) |
| JTAG Adapter, Zigbee Mode | default / Disabled |

### Open in Arduino IDE

1. Download or clone this repository.
2. Open W10_OUI_DETECTION_0_4_25/W10_OUI_DETECTION_0_4_25.ino in Arduino IDE. Keep partitions.csv in that same sketch folder.
3. Install the specified ESP32 core and libraries, select ESP32S3 Dev Module, and apply the settings above.
4. Compile and upload the sketch. Open Serial Monitor at 115200 baud.
5. Use HELP, STATUS, SELECT, SUBG or SCAN QA for status and commands, or connect to W10-OUI and open http://192.168.4.1.
6. A healthy boot prints `WATCH: 86 built-in rules active`, `DEVICES: n identities remembered`, `MEMORY: internal heap ... PSRAM ...` and a `{"event":"boot"...}` line.

Partition caution: The supplied partitions.csv is intended for the 16 MB flash configuration. Flash formatting or partition changes may erase saved logs.

## Serial commands: quick examples

```text
SELECT
SELECT FLOCK SHOW
SELECT TRACKER REC
SELECT ALL ON
SELECT FLASH RADIO ON
SELECT QUIET TRACKER OFF
NAME c4:8c:27:f3:21:ac | FLOCK_1
NAME LIST
DATA CLEAR YES
SUBG
SUBG SCAN
SUBG THRESHOLD -70
SUBG BAND ADD 450 470 UHF
SUBG LORA ADD 915.0 125 10 5 34 2 Example
HITS CLEAR
MENU
WATCH LIST
WATCH REPO MERGE
WIFI STATUS
LOG LIST
```

See [all serial commands](docs/SERIAL_COMMANDS.md), [identity memory](docs/IDENTITY_MEMORY.md), [SX1262 radio/LoRa reference](docs/SX1262_RADIO_LORA.md), [user interface guide](docs/USER_INTERFACE.md), [86 BLE detection identifiers](docs/DETECTION_IDENTIFIERS.md), [companions](docs/COMPANIONS.md) and the [security review](docs/SECURITY_REVIEW.md).

## Repository contents

```text
W10-Wardriving/
├── README.md
├── CHANGELOG.md
├── .gitignore
├── W10_OUI_DETECTION_0_4_25/
│   ├── W10_OUI_DETECTION_0_4_25.ino
│   └── partitions.csv
├── companion/
│   ├── windows/            W10Companion.ps1, W10 Companion.cmd, README.txt
│   └── termux/             w10car, w10car_server.py, README.txt, lib/ (Leaflet, leaflet.heat, protomaps-leaflet)
├── tools/                  w10_download.py, w10_analyze.py
└── docs/
    ├── DETECTION_IDENTIFIERS.md
    ├── IDENTITY_MEMORY.md
    ├── COMPANIONS.md
    ├── SERIAL_COMMANDS.md
    ├── USER_INTERFACE.md
    ├── SX1262_RADIO_LORA.md
    ├── SECURITY_REVIEW.md
    └── images/
```

## Detection accuracy and privacy

Detection is based on possible BLE signature matches, not independently verified identification of a particular product or device. Randomized MACs, reused manufacturer IDs and spoofed BLE payloads can affect interpretation. In particular CID 09C8 identifies XUNTONG, not proof of Flock Safety hardware. Priority tiers are rule labels, not calibrated accuracy percentages.

The default W10 AP password is shared across fresh devices, and the HTTP API permits reading location logs, the identity memory and names, and changing modes, names and history or clearing data, all without authentication. Only connect from trusted devices and change the default password on your own W10. Never publish raw GPS .jsonl captures casually. The dashboard fetches Esri street tiles that reveal the browser's viewed map area to that provider unless the map library is installed on the W10 and the car-unit companion serves the map offline. Read [security and personal privacy notes](docs/SECURITY_REVIEW.md).
