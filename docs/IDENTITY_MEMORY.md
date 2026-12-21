# Identity memory, repeats, names and quiet-first categories (v0.4.21 and later)

## Stable and rotating identities

A detection has a **stable identity** when it can be recognised again: a public BLE address, a random-static BLE address (top two bits set, kept until the device reboots or longer), or a sub-GHz id such as a Meshtastic node id or a LoRaWAN DevEUI. Rotating and private BLE addresses (most phones, Apple Find My, Google FMDN) change every few minutes and are never stored.

Each log record carries `unique_id` (true for a stable identity), `total` (lifetime count in the memory) and `repeat_kind`.

## The memory

Up to 384 stable identities live in `/devices.bin` on the W10's flash with: category, count, first and last time (GPS UTC), last position, the operator's name and the power-up time of the last sighting. It survives power cycles and `HITS CLEAR`. `DATA CLEAR YES` resets counts and times but keeps names.

## Repeat kinds

| Kind | Condition | LCD | Log |
|---|---|---|---|
| first | identity not in the memory | normal detection line | `repeat_kind:"first"` |
| soon | same power-up, seen again within 10 minutes and less than 250 m away | `RPT x2` | `"soon"` |
| later | 10 minutes or more since the last sighting, or last seen in an earlier power-up | `RPT x3 LATER` | `"later"`, `last_gap_s` |
| elsewhere | 250 m or more from the last position | `RPT x3 AWAY` | `"elsewhere"`, `last_dist_m` |

The 60-second report rule from 0.4.19 still applies inside a power-up: packets within 60 seconds of a report refresh the signal and do not count again.

On the map (web page) a stable identity is one dot per place with the count inside; a first sighting fades from one hour to 24 hours down to 35 percent and never disappears, a repeat restores full opacity.

## Names

```
NAME c4:8c:27:f3:21:ac | FLOCK_1
NAME LIST
NAME REMOVE c4:8c:27:f3:21:ac
```

Up to 19 characters. The same is available on the web page (name button in a dot's popup, `GET /api/name?id=&label=`) and from the Windows companion (Devices tab). A name on a rotating address is accepted with a warning; it matches only while the device keeps that address.

## Quiet-first categories

TRACKER and OTHER are quiet-first by default: a first sighting is recorded (log, map) without screen line, sound or flash. The unit notifies only when a stable identity in such a category is seen again later or elsewhere. Rotating identities in a quiet category never notify.

```
SELECT QUIET TRACKER OFF    # treat trackers like other categories again
SELECT QUIET RING ON        # make Ring quiet-first as well
SELECT                      # shows mode, flash and quiet per category
```

The web Select panel has a QUIET button per category. Records suppressed by the rule carry `"quiet":true`.

## History import from the companion (v0.4.23 and later)

The W10 keeps the last sessions that fit in its flash; the companion on the PC or car unit keeps every session ever copied. The companion can push that history back:

```
GET /api/seed?id=<id>&cat=<category>&count=<n>&first=<utc>&last=<utc>&lat=<lat>&lon=<lon>&label=<name>
SEED <id> | <category> | <count> | <first utc> | <last utc> | <lat> | <lon> | <label>
```

Counts only grow and times only widen, so pushing twice changes nothing. After a push the next sighting of an imported identity is announced as `RPT x<n+1> LATER` (or `AWAY`) with its name, and `/api/devices` shows the count and place at once. The Windows companion does this with "Push history to W10" and proposes names with "Name repeats" (`FLOCK_1`, `AXON_1`, `RING_1` ... ordered by days seen, then reports).

## Storage ring

Session logs live in `/logs/session_NNNN.jsonl` on the 7.9 MB LittleFS partition. Below 160 KB free the oldest files are deleted until 320 KB is free; the running session is never deleted. The LCD alternates the WiFi address with `LOG 61% FREE` and adds `OLDEST xN OVERWRITTEN` once that has happened; the start-up menu header shows `OLD LOGS REPLACED xN`. `DATA CLEAR YES` (serial) or the web "CLEAR ALL DATA" button removes every session, resets the counter and the identity counts, and keeps names. A companion that mirrors the sessions keeps the deleted ones.
