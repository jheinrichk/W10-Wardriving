# Changelog

All firmware versions are single-file Arduino sketches for the Meshnology W10 (ESP32-S3). Dates are the build dates.

## 0.4.25 (2026-12-21)

- Web page: every string that comes from the unit or from the air (rule labels, names, identities, repeat kinds, RSSI) is HTML-escaped before it reaches the list, a popup or the Select panel. Closes the stored-script path noted in the security review.
- HELP lists RADIO and LORA among the SELECT categories.

## 0.4.24 (2026-12-21)

- Boot-loop fix. 0.4.21 to 0.4.23 restarted about 120 ms after `DEVICES:` on every boot (Guru Meditation LoadProhibited in `ieee80211_hostap_attach`). The static identity memory (24 KB) and track table (53 KB) added since 0.4.20 left the internal DRAM heap too small for the access-point start, and the WiFi driver does not check that allocation. Both tables are now allocated in PSRAM at boot (static RAM 81 KB, was 159 KB; 0.4.20 used 134 KB), and WiFi starts before the Bluetooth host.
- `MEMORY:` boot line reports free internal heap, largest free block and free PSRAM.

## 0.4.23 (2026-12-21)

- History import: `GET /api/seed` and serial `SEED` let the companion push every stable identity from its complete archive (lifetime count, first and last time, last place, optional name) into the identity memory. The next sighting is announced as a repeat with the full count. Counts only grow and times only widen.

## 0.4.22 (2026-12-21)

- 86 built-in rules (was 64). 22 additions from the December 2026 community review (oui-spy upstream 5b989c4, friendorfoe, flock-you notes), each checked against the Bluetooth SIG registry: Axon Body and WatchGuard Vista names; Motorola Solutions 04EC, FD8E, FE04; Flipper Devices 0E29; DJI 08AA and 2CA5; HoverAir 09F3; SmartTag FD59 and FD69; Find My FD44; Cube and Filo; Meta Platforms Technologies 058E; TCL 0BC6; Verkada FD3A and FD3B; Rhombus FDA9 and 075D; Axis 0D5B; Hikvision 0E25.
- Flock Safety's own IEEE block B4:1E:52 and the Flock accessory GATT service are now High, like Axon's identifiers.
- Validator: any other 16-bit service UUID inside 0x3100 to 0x3500 is weak Raven evidence (Low).
- Web page: online street tiles come from Esri (openstreetmap.org refuses tiles to pages it cannot attribute). When the page arrives through the car-unit companion it renders a dark vector map from a Protomaps file in the unit's storage, fully offline.

## 0.4.21 (2026-12-21)

- Identity memory: stable identities (public BLE addresses, random-static addresses, Meshtastic and LoRaWAN ids) are remembered across power cycles in `/devices.bin` with count, last place and time. Repeats are classified SOON (same place within 10 min), LATER (10 min or more, or an earlier power-up) or ELSEWHERE (250 m or more away). The LCD shows `RPT x3 LATER`.
- Names: `NAME <id> | <label>` over serial or from the web page; shown on the LCD, in the list and on the map.
- Quiet-first categories: TRACKER and OTHER record a first sighting silently and notify only when a stable identity returns later or elsewhere. `SELECT QUIET <category> ON|OFF`.
- RADIO starts OFF. When on, a hot block must contain one narrow 12.5 kHz carrier 12 dB over the block on two consecutive sweeps; wideband energy such as a phone's LTE uplink is rejected.
- Storage ring: below 160 KB free the oldest session files are deleted (never the running one). LCD and web show free space; LCD and start-up menu say how many old logs were replaced until `DATA CLEAR YES`.
- Web page: dark map, one dot per device and place with the repeat count inside, category colours as on the LCD, fading from 1 h to 24 h down to 35 percent, list rows colour coded and linked to the map, storage readout, map library install and tile cache panel for phones.
- Web API: `/api/devices`, `/api/name`, `/api/libs`, `/api/upload`, `/lib/*`, `/api/clear?yes=1&all=1`.

## 0.4.20 (2026-11-04)

Initial public release. See the repository history for the full text.
