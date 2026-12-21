W10 OUI DETECTION car companion for Termux (car unit or phone)
================================================================

What it does
  * Joins (or waits for) the W10-OUI WiFi, starts a small local server and opens the
    browser at http://127.0.0.1:8080. That address shows the W10's own page, with the
    dark street map taken from a map file in the unit's storage: no internet needed.
  * Mirrors every session log of the W10 into /sdcard/W10/sessions (read-only toward
    the W10), including sessions the W10 later overwrites. Snapshots of status, device
    names and settings go to /sdcard/W10/unit.
  * When the W10 is off, the same address still shows the mirrored sessions on the map.

Install (once)
  1. Install Termux from F-Droid or GitHub (not the Play Store build). For the WiFi
     check also install the Termux:API app; for start at power-up, Termux:Boot.
  2. Copy this folder (w10car, w10car_server.py, lib/) to the unit, for example to
     /sdcard/Download/w10car, then in Termux:
        cp -r /sdcard/Download/w10car ~/w10car    (after: termux-setup-storage)
        chmod +x ~/w10car/w10car
        ~/w10car/w10car setup
  3. Map file: with internet,   ~/w10car/w10car map socal      (about 400 MB)
                             or ~/w10car/w10car map oc-la      (about 110 MB)
     or build it on the PC (W10 Companion > Offline map file) and copy the .pmtiles
     into /sdcard/W10/maps. 32-bit units have to use the PC route.
  4. Join the W10-OUI WiFi once in Android settings (password w10detect) so Android
     remembers it. Then:   ~/w10car/w10car start
  5. Autostart:   ~/w10car/w10car autostart on
     Every time Termux opens (for example from the head unit's startup app setting,
     the 8888 menu), the server starts and the browser opens the page.

Commands
  w10car start | stop | status | log | wifi
  w10car map socal|oc-la|oc | map custom MINLON,MINLAT,MAXLON,MAXLAT
  w10car autostart on|off

Settings: ~/.w10car.conf (W10 address, WiFi name and password, port, folders,
browser package, mirror interval).

Notes
  * Open the page only through http://127.0.0.1:8080 on this unit. Opening 192.168.4.1
    directly still works but then the map needs internet.
  * With the W10 on a phone hotspot instead of its own WiFi, set W10_URL in the config
    to the address shown on the W10 screen and W10_SSID to the hotspot name.
  * Android does not let an app join a WiFi network by itself. The script uses root
    where the unit has it; otherwise it relies on Android auto-joining the saved
    W10-OUI network and opens the WiFi panel if that has not happened after 90 s.
  * lib/ holds Leaflet 1.9.4 (BSD-2), leaflet.heat (MIT) and protomaps-leaflet 5.1.0
    (BSD-3). Map data: OpenStreetMap contributors (ODbL), Protomaps basemap build.
