# W10 v0.4.25: two-button menu, category modes and alerts

The W10 is operated through the BOOT and PWR keys; the hardware display is not a touch panel. The mobile browser provides a separate touch friendly Select menu.

## On-device keys

| Input | Menu behavior |
|---|---|
| Press `BOOT` | Open the menu from scan view; otherwise move to the next row |
| Hold `BOOT` | Move to the previous menu row |
| Short press `PWR` | Open the menu from scan view, or select/toggle the highlighted row |
| Hold `PWR` ~1 second | Exit menu to scanning |
| Hold `PWR` ~4 seconds | Power off the W10 through its existing power management behavior |

The menu opens automatically at boot with a SCAN IN 8s countdown and shows the saved modes. If no key is pressed, scanning view replaces it after eight seconds. Any key interaction cancels the countdown. It closes after 25 seconds of inactivity; BOOT or PWR opens it again later.

These developmental screenshots show the previous nine category layout; the current firmware has 11 categories.

| Top of menu | Bottom of menu |
|---|---|
| ![Menu on power up](images/W10_menu_powerup.png) | ![Menu scrolled](images/W10_menu_scrolled.png) |

## Categories and modes

The eleven categories are AXON, FLOCK, RAVEN, RING, DRONE, TRACKER, GLASSES, FLIPPER, RADIO, LORA, OTHER. Each category cycles SHOW+REC → SHOW → REC → OFF.

| Mode | Screen, speaker, bar and displayed HITS | JSON to USB and LittleFS, viewable on web map |
|---|---|---|
| `SHOW+REC` | On | On |
| `SHOW` | On | Off |
| `REC` | Off | On |
| `OFF` | Off, match rejected before tracking | Off |

Mode, flash and quiet selections are saved immediately in ESP32 NVS and survive reboot. On first use all categories except RADIO default to SHOW+REC (RADIO starts OFF since 0.4.21); the example browser screenshot shows user-adjusted selections in an earlier nine category interface. RADIO and LORA sit before OTHER.

## Scan screen (v0.4.21 and later)

The head line shows the latest report: `NEW -72dBm` for a first sighting, `RPT x3 LATER -85dBm` or `RPT x3 AWAY` for a stable identity seen again (cyan unless the category has priority colour). The label line shows the operator's name when one is stored (`FLOCK_1`), otherwise the rule label. The bottom line alternates every 4 s between the WiFi address and `LOG 61% FREE`, with `, OLDEST xN OVERWRITTEN` appended once the storage ring has replaced old sessions. The start-up menu header shows `OLD LOGS REPLACED xN` in amber during the countdown until `DATA CLEAR YES`.

TRACKER and OTHER are quiet-first by default: a first sighting goes to the log and map only; the screen, speaker and flash react when a stable identity in those categories comes back later or elsewhere. `SELECT QUIET <category> ON|OFF` changes this per category, as does the QUIET button in the web Select panel.

## Clear hits

Select CLEAR HITS; the W10 asks CLEAR? PWR=YES. Press PWR a second time to clear current counters, the bar and device table, and delete the current startup session log file. Previously saved sessions are not intentionally deleted by this command. The equivalent serial command is `HITS CLEAR`. The browser has a CLEAR HITS button with a confirmation dialog. Clearing hits is destructive for the active session and cannot be undone from the device.

## 60 second repeat rule

A tracked device is reported again only when at least 60 seconds have elapsed since its last report. Packets arriving sooner refresh signal readings without creating another report. Thus eight advertisement packets received in twenty seconds generally contribute only one report for that tracked device. Logs distinguish `hits` (per-device reports) and `packets` (raw packets received).

The visible total HITS indicator and hit bar reflect reports from categories with display enabled, not the total number of raw BLE packets and not necessarily all REC-only logged events.

## Category-colored screen flash

Per category FLASH controls are available in the web Select panel or by serial. AXON, FLOCK, RAVEN and RADIO have FLASH enabled by default; all others default off. A repeat flashes again only after the 60 second rule, and never for a quiet-first first sighting.

A qualifying report alternates the whole display between the category color and black every 125 ms, for two seconds, and then redraws the scan screen. This amounts to eight color transitions per second (four complete color/black cycles per second). Flash follows the 60 second report rule. Low confidence detections can still count/log but do not flash or play a detection sound.

## Scrolling ticker

Text longer than 19 display characters is held at the beginning for 1.2 seconds and then scrolls one character every 220 ms. The ticker loops after a three-character gap. Updated detection text restarts its scroll from the beginning.

## Web interface

The browser page works on a phone or computer after connecting to Wi-Fi W10-OUI with default password w10detect, then opening http://192.168.4.1. Select opens the categories with mode, FLASH and QUIET buttons; CLEAR HITS and CLEAR ALL DATA sit below them. The dark map shows one dot per device and place with the repeat count inside, in the LCD category colours; a dot fades from one hour to 24 hours down to 35 percent and a repeat restores it. Tap a list row to centre the map on its dot and open the popup (name button, show in list); tap a dot to highlight its row. The status bar shows hits, remembered devices, GPS, storage left and the map source.

| Overview | Street level | Repeat popup |
|:---:|:---:|:---:|
| ![Phone map overview](images/w10-phone-map-overview.png) | ![Phone map streets](images/w10-phone-map-streets.png) | ![Repeat popup](images/w10-phone-map-repeat-popup.png) |

Street tiles come from Esri while the phone has internet. The "map cache" panel can install the map library on the W10 and keep tiles in the phone browser for offline use; the car unit gets a fully offline vector map through the Termux companion (see [companions](COMPANIONS.md)).

Earlier Select panel, nine categories, kept for reference:

![Browser selections](images/W10_web_detection_selection.png)

Privacy: Web selection changes and clearing actions are not authenticated in the current firmware. Anyone with network access to the dashboard can perform them. Changing the AP password helps restrict casual nearby access.

## USB serial equivalents

At 115200 baud, send one command per line:

```text
SELECT                     # view categories and selections
SELECT FLOCK SHOW          # visual + sound only, not logged
SELECT TRACKER REC         # USB JSON and flash log only
SELECT ALL ON              # every category SHOW+REC
SELECT FLASH RADIO ON      # enable RF activity flashes
SELECT RADIO SHOW+REC      # display, alert and record RF observations
SELECT LORA REC            # log LoRa frames without sounds
SELECT FLASH FLOCK OFF     # disable Flock flash
SELECT QUIET TRACKER OFF   # trackers notify on first sighting again
NAME aa:bb:cc:dd:ee:ff | mother
HITS CLEAR                 # clear this power-up
DATA CLEAR YES             # every session and the identity counts
MENU                       # open/close the W10 display menu
```

See [serial commands](SERIAL_COMMANDS.md) and [SX1262 guide](SX1262_RADIO_LORA.md) for remaining commands.
