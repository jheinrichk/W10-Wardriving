# Companions: Windows PC and Termux car unit

The W10 works alone: it detects, alerts on its screen and speaker and keeps the session logs in its flash. The companions add a permanent archive, analysis, names and the offline map.

| | Windows companion | Termux car-unit companion |
|---|---|---|
| Runs on | Windows 10/11, built-in PowerShell 5.1 (or 7), no Python | Termux on an Android head unit or phone (F-Droid build), Python 3 |
| Connection | W10 WiFi (`W10-OUI`, 192.168.4.1), hotspot address, or USB serial | W10 WiFi |
| Copies logs | On demand, resumed, never trims | Every 60 s while the W10 answers, never trims |
| Analysis | summary.md / summary.html, devices.csv, map.html | none (the W10 page is the viewer) |
| Names and history | Set label, Name repeats, Push history | none |
| Offline map | builds the `.pmtiles` file for the car unit | serves the file and the libraries to the W10 page |
| Writes to the W10 | names (`/api/name`) and history (`/api/seed`) only | nothing |

## Windows companion (`companion/windows`)

Unzip or copy `W10Companion.ps1`, `W10 Companion.cmd` and `README.txt` into one folder and double-click the `.cmd`. Steps: Check connection, Download logs, Analyze, then the Devices tab for names and history. The data folder (default `Documents\W10 Companion`) holds `sessions\` (mirror of the W10 logs, archive of everything the W10 later deletes), `unit\` (status, settings and device snapshots), `summary.md`, `summary.html`, `devices.csv`, `map.html` and `maps\` (offline map files).

![Summary tab](images/w10-companion-summary.png)

Command line, for a scheduled task:

```
powershell -NoProfile -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -Wifi http://192.168.4.1 -Out "C:\W10 data"
powershell -NoProfile -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -Serial COM5
powershell -NoProfile -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -AnalyzeOnly -Out "C:\W10 data"
powershell -NoProfile -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -BuildMap socal
powershell -NoProfile -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -Wifi http://192.168.4.1 -NameRepeats -PushHistory
```

The Python scripts in `tools/` (`w10_download.py`, `w10_analyze.py`) do the download and the summary on Linux or macOS.

## Termux car-unit companion (`companion/termux`)

Copy the folder to the unit (for example `/sdcard/Download/w10car`), then in Termux:

```
termux-setup-storage
cp -r /sdcard/Download/w10car ~/w10car && chmod +x ~/w10car/w10car
~/w10car/w10car setup
~/w10car/w10car map socal          # about 400 MB, internet once; or oc-la (about 110 MB)
~/w10car/w10car start
~/w10car/w10car autostart on
```

`w10car start` checks that the unit is on the W10 WiFi (root `cmd wifi connect-network` where available, otherwise Android's auto-join of the saved network, else the WiFi panel opens), starts the local server on `http://127.0.0.1:8080` and opens the browser there. That address is the W10's own page passed straight through, with the dark vector street map served from the unit's storage (`/sdcard/W10/maps`). Every session file is mirrored to `/sdcard/W10/sessions`. When the W10 is off, the same address shows the mirrored sessions on the map.

| Street level, vector map from the unit's storage | W10 off: the mirror |
|:---:|:---:|
| ![Car unit vector map](images/w10-car-unit-vector-map.png) | ![Car unit offline mirror](images/w10-car-unit-offline-mirror.png) |

The map file is a Protomaps extract of OpenStreetMap data (ODbL). It can also be built on the PC (Windows companion, "Offline map file" tab) and copied over USB; 32-bit head units have to use that route because go-pmtiles has no 32-bit ARM build. `lib/` holds Leaflet 1.9.4 (BSD-2), leaflet.heat (MIT) and protomaps-leaflet 5.1.0 (BSD-3).

## Phone without Termux

The W10 page at `http://192.168.4.1` works on any phone browser. Street tiles come from Esri while the phone has mobile data; the "map cache" panel can install the map library on the W10 (about 190 KB of flash) and keep tiles in the phone browser's storage for later offline use. Open the page from the same address every time, since the browser's cache belongs to that address.
