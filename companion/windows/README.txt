W10 OUI DETECTION Companion 1.3 (Windows)
==========================================

Files
  W10 Companion.cmd   double-click to open the window
  W10Companion.ps1    the program (Windows PowerShell 5.1, built into Windows 10/11; PowerShell 7 also works)
  README.txt          this file

Put both files in one folder (on the IDS work PC: C:\Temp). No installation, no Python.

What it does
  Download logs      copies every session file off the W10 into <data folder>\sessions.
                     Later runs fetch only the new bytes. Nothing on the W10 is changed or erased.
                     When the W10 has replaced old sessions to make room, your copies stay,
                     so the data folder is the complete archive.
  Analyze            summary.md / summary.html (Summary tab), devices.csv, map.html.
  Devices tab        every identity with reports, days, span, spread; select a stable one,
                     type a name, "Set label on W10" stores it on the unit.
                     "Name repeats" numbers every stable identity seen on 2 or more reports
                     (FLOCK_1, FLOCK_2, AXON_1, RING_1 ...; most days first) and stores the names.
                     "Push history to W10" sends every stable identity with its lifetime count,
                     first/last time, last place and name into the W10 identity memory
                     (firmware 0.4.23+), so the next sighting is announced as a repeat.
  Offline map file   cuts the dark vector street map for the car unit (.pmtiles) into
                     <data folder>\maps. Internet needed while building. Copy the file to the
                     car unit folder /sdcard/W10/maps for the Termux companion.
  Check connection   hits this power-up, GPS, storage left, old logs replaced, log file name.

Connecting
  WiFi    join the W10-OUI network (password w10detect); address http://192.168.4.1.
          With the W10 on your phone hotspot, use the address shown on the W10 screen.
  USB     plug the W10 in, press "Refresh ports", pick its COM port (115200).

Command line (for a Windows scheduled task; no window)
  powershell -NoProfile -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -Wifi http://192.168.4.1 -Out "C:\W10 data"
  powershell -NoProfile -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -Serial COM5
  powershell -NoProfile -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -AnalyzeOnly -Out "C:\W10 data"
  powershell -NoProfile -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -BuildMap socal
  powershell -NoProfile -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -Wifi http://192.168.4.1 -NameRepeats -PushHistory
      presets: socal (Southern California, about 400 MB), oc-la (Orange County and LA basin,
      about 110 MB), oc (Orange County, about 90 MB); or -BuildMap myarea -Bbox minLon,minLat,maxLon,maxLat

Data folder layout (default: Documents\W10 Companion)
  sessions\session_0001.jsonl ...   mirror of the W10 logs
  archive\<time>\...                 copies kept when the W10 restarted its numbering (after DATA CLEAR)
  unit\status_<time>.json ...        unit state at each download (status, select, devices)
  devices.json                       identity memory with your names, as read from the W10
  summary.md, summary.html, map.html, devices.csv
  maps\<name>.pmtiles + <name>.json  offline map files
  tools\pmtiles.exe                  go-pmtiles, downloaded once for the map build

Read-only toward the W10
  WiFi: GET /api/status, /api/select, /api/devices, /api/sessions, /api/tail.
  USB:  STATUS, LOG LIST, LOG DUMP.
  Never LOG OFF, HITS CLEAR, DATA CLEAR or FORMATFS. The writes are names (NAME, /api/name) and
  the history push (SEED, /api/seed), which only add to the identity memory.

Settings are kept in %APPDATA%\W10Companion\settings.json.
