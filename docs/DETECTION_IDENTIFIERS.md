# Detection identifier reference: v0.4.25 (86 built-in rules)

These identifiers are present in the unmodified sketch. The table documents what the firmware matches, not independent proof that an identifier belongs only to the named product. `Possible` marks a candidate signature. Manufacturer identifiers, service UUIDs and advertised names are not device proof; addresses may be randomized or spoofed, and a match does not confirm that a device is nearby and working as described.

## Confidence tiers

The tier belongs to the rule, not to the signal. It says how specific the matched identifier is to the target:

- **High**: an identifier registered to the target company itself, or a combination only it uses (Axon's IEEE block and manufacturer ID, the TASER/Axon service UUIDs, Flock Safety's IEEE block, the Flock accessory GATT service, the Meta glasses composite, Flipper Devices' manufacturer ID).
- **Med**: an identifier of the maker or product family that fits the target but could be another product of the same maker (Ring, DJI, Parrot and Skydio address blocks, Motorola Solutions, Tile/Chipolo/SmartTag services, Flock battery names, Remote ID).
- **Low**: brand only or a weak pattern (XUNTONG manufacturer ID, brand-only company IDs, ten-digit names, the Raven UUID band). Low hits are logged and plotted but make no sound and do not flash.

The log record carries `confidence` (the tier) and `match_evidence` (what matched: `oui_prefix` on a verified public address, `address_prefix_unverified` when the same prefix appears on a random-type address, `company_id`, `service_uuid`, `service_range`, `device_name`, `name_pattern`, `payload_tag`, `payload_structure`, `composite_or_name`).

Types: `OUI` = public MAC address prefix; `MAC` = full device address (custom entries); `CID` = Bluetooth SIG company identifier; `SVC` = 16-bit service UUID; `NAME` = advertised name pattern; `META` = composite signature; `UUID128` = 128-bit service UUID.

## Core device rules (30)

| Type | Identifier | Description in firmware | Tier |
|---|---|---|---|
| `OUI` | `187F88` | Possible Ring doorbell, security camera or chime | Med |
| `OUI` | `242BD6` | Possible Ring doorbell, security camera or chime | Med |
| `OUI` | `343EA4` | Possible Ring doorbell, security camera or chime | Med |
| `OUI` | `54E019` | Possible Ring doorbell, security camera or chime | Med |
| `OUI` | `5C475E` | Possible Ring doorbell, security camera or chime | Med |
| `OUI` | `649A63` | Possible Ring doorbell, security camera or chime | Med |
| `OUI` | `90486C` | Possible Ring doorbell, security camera or chime | Med |
| `OUI` | `9C7613` | Possible Ring doorbell, security camera or chime | Med |
| `OUI` | `AC9FC3` | Possible Ring doorbell, security camera or chime | Med |
| `OUI` | `C4DBAD` | Possible Ring doorbell, security camera or chime | Med |
| `OUI` | `CC3BFB` | Possible Ring doorbell, security camera or chime | Med |
| `OUI` | `0025DF` | Possible Axon body camera or fleet device (IEEE OUI) | High |
| `CID` | `034D` | Possible Axon body camera or TASER (manufacturer ID) | High |
| `SVC` | `FC81` | Possible Axon device (advertised service UUID) | High |
| `META` | `META` | Possible Ray-Ban or Oakley Meta smart glasses (composite) | High |
| `OUI` | `B41E52` | Possible Flock Safety ALPR camera (IEEE OUI) | High |
| `OUI` | `0C9AE6` | Possible DJI drone or related device | Med |
| `OUI` | `8C5823` | Possible DJI drone or related device | Med |
| `OUI` | `04A85A` | Possible DJI drone or related device | Med |
| `OUI` | `58B858` | Possible DJI drone or related device | Med |
| `OUI` | `E47A2C` | Possible DJI drone or related device | Med |
| `OUI` | `60601F` | Possible DJI drone or related device | Med |
| `OUI` | `481CB9` | Possible DJI drone or related device | Med |
| `OUI` | `34D262` | Possible DJI drone or related device | Med |
| `OUI` | `00121C` | Possible Parrot drone or related device | Med |
| `OUI` | `00267E` | Possible Parrot drone or related device | Med |
| `OUI` | `9003B7` | Possible Parrot drone or related device | Med |
| `OUI` | `903AE6` | Possible Parrot drone or related device | Med |
| `OUI` | `A0143D` | Possible Parrot drone or related device | Med |
| `OUI` | `381D14` | Possible Skydio drone or related device | Med |

## Flock BLE additions (4)

| Type | Identifier | Description in firmware | Tier |
|---|---|---|---|
| `CID` | `09C8` | XUNTONG manufacturer ID (NOT proof of Flock hardware) | Low |
| `NAME` | `Penguin-` | Possible Flock Penguin battery | Med |
| `NAME` | `FS Ext Battery` | Possible Flock external battery | Med |
| `UUID128` | `E8CCBB38953246A89FE51814DF172E6F` | Possible Flock accessory GATT service | High |

## Axon service additions (2)

| Type | Identifier | Description in firmware | Tier |
|---|---|---|---|
| `SVC` | `FE6B` | Possible Axon or TASER device (FE6B service UUID) | High |
| `SVC` | `FE6C` | Possible Axon or TASER device (FE6C service UUID) | High |

## SquachWatch BLE signatures (28)

| Type | Identifier | Description in firmware | Tier |
|---|---|---|---|
| `SVC` | `FD5A` | Possible Samsung SmartTag | Med |
| `SVC` | `FEED` | Possible Tile tracker | Med |
| `SVC` | `FEEC` | Possible Tile tracker | Med |
| `SVC` | `FD84` | Possible Tile tracker | Med |
| `SVC` | `FCB2` | DULT compatible tracker signal | Med |
| `SVC` | `FE33` | Possible Chipolo tracker | Med |
| `SVC` | `FE65` | Possible Chipolo tracker | Med |
| `SVC` | `FD5F` | Possible Ray-Ban Meta service | Med |
| `SVC` | `FEB7` | Possible Meta radio service | Med |
| `SVC` | `FEB8` | Possible Meta radio service | Med |
| `SVC` | `FE45` | Possible Snap radio service | Med |
| `SVC` | `3081` | Possible Flipper Zero service | High |
| `SVC` | `3082` | Possible Flipper Zero service | High |
| `SVC` | `3083` | Possible Flipper Zero service | High |
| `SVC` | `FFFA` | Drone Remote ID broadcast (ASTM F3411) | Med |
| `SVC` | `3100` | Possible Raven gunshot sensor service | High |
| `SVC` | `3200` | Possible Raven gunshot sensor service | High |
| `SVC` | `3300` | Possible Raven gunshot sensor service | High |
| `SVC` | `3400` | Possible Raven gunshot sensor service | High |
| `SVC` | `3500` | Possible Raven gunshot sensor service | High |
| `NAME` | `Pigvision` | Possible Flock accessory by name | Med |
| `NAME` | `Flock_Setup` | Possible Flock setup mode by name | High |
| `NAME` | `BodyWorn` | Possible body camera by name | Med |
| `NAME` | `Axon` | Possible Axon device by name | Med |
| `CID` | `060C` | Vuzix Bluetooth manufacturer (brand only) | Low |
| `CID` | `03C2` | Snap Bluetooth manufacturer (brand only) | Low |
| `CID` | `01AB` | Meta Bluetooth manufacturer (brand only, not glasses) | Low |
| `CID` | `08C3` | Chipolo manufacturer ID (brand only) | Low |

## Community review, December 2026 (22)

| Type | Identifier | Description in firmware | Tier |
|---|---|---|---|
| `NAME` | `Axon Body` | Possible Axon Body camera by name | High |
| `NAME` | `WGVISTA` | Possible Motorola WatchGuard Vista body camera | High |
| `CID` | `04EC` | Motorola Solutions manufacturer ID (body camera or radio) | Med |
| `SVC` | `FD8E` | Possible Motorola Solutions body camera or radio (service UUID) | Med |
| `SVC` | `FE04` | Possible Motorola Solutions body camera or radio (FE04 service UUID) | Med |
| `CID` | `0E29` | Flipper Zero (Flipper Devices manufacturer ID) | High |
| `CID` | `08AA` | Possible DJI drone or handheld (DJI manufacturer ID) | Med |
| `CID` | `2CA5` | Possible DJI drone (unregistered DJI manufacturer ID seen on air) | Med |
| `CID` | `09F3` | Possible HoverAir drone (Zero Zero manufacturer ID) | Med |
| `SVC` | `FD59` | Possible Samsung SmartTag (not yet registered) | Med |
| `SVC` | `FD69` | Possible Samsung SmartTag in lost mode | Med |
| `SVC` | `FD44` | Apple Find My service (pairing or Find My accessory) | Low |
| `CID` | `03EE` | Cube tracker manufacturer ID (brand only) | Low |
| `CID` | `0E45` | Filo tracker manufacturer ID (brand only) | Low |
| `CID` | `058E` | Meta Platforms Technologies manufacturer ID (brand only) | Low |
| `CID` | `0BC6` | TCL manufacturer ID (RayNeo glasses, brand only) | Low |
| `SVC` | `FD3A` | Possible Verkada surveillance camera | Med |
| `SVC` | `FD3B` | Possible Verkada surveillance camera | Med |
| `SVC` | `FDA9` | Possible Rhombus surveillance camera | Med |
| `CID` | `075D` | Rhombus Systems manufacturer ID (surveillance cameras, brand only) | Low |
| `CID` | `0D5B` | Axis Communications manufacturer ID (surveillance cameras, brand only) | Low |
| `CID` | `0E25` | Hikvision manufacturer ID (surveillance cameras, brand only) | Low |

## Payload validators (always on unless `WATCH VALIDATORS OFF`)

| Evidence | Description in firmware | Tier |
|---|---|---|
| `BWCDEVICE` (payload_tag) | Axon body camera advertisement tag (BWCDEVICE) | High |
| `FS-hex` (name_pattern) | Possible Flock accessory (FS-hex name) | Med |
| `10-digit` (name_pattern) | Ten-digit name (possible Flock battery serial, weak) | Low |
| `31xx-35xx` (service_range) | Service UUID in the Raven sensor range (0x3100-0x3500, weak) | Low |
| `4C00-12-19` (payload_structure) | Apple Find My network advertisement (AirTag or other Find My device) | Med |
| `FEAA-40/41` (payload_structure) | Google Find Hub tracker frame (FMDN) | Med |

## Sources of the December 2026 additions

- oui-spy-unified-blue upstream (colonelpanichacks), commit 5b989c4 of Dec 20 2026: Flock BLE matcher (Penguin and ten-digit names, FS Ext Battery, XUNTONG 09C8, accessory GATT service), Raven 0x3100 to 0x3500 band.
- lnxgod/friendorfoe (Dec 2026): Motorola Solutions 04EC / FD8E / FE04, WatchGuard Vista name, Flipper Devices 0E29, DJI 08AA / 2CA5, Zero Zero 09F3, SmartTag FD59 / FD69, Find My FD44, Cube and Filo, Meta Platforms Technologies 058E, TCL 0BC6, Verkada FD3A / FD3B, Rhombus FDA9 / 075D, Axis 0D5B, Hikvision 0E25.
- flock-you BLE protocol notes (virtuallyscott): Raven GATT services 0x3100 (firmware 1.2.0+), 0x3200 to 0x3500, legacy 0x1809 / 0x1819.
- Bluetooth SIG assigned numbers (company identifiers and member service UUIDs, fetched Dec 21 2026): every CID and SVC above was checked there; 2CA5 is an unregistered value observed on DJI products.
- IEEE registry: B4:1E:52 is assigned to Flock Safety (Atlanta, May 2024), hence High like Axon's 00:25:DF.

Field notes: Axon Body 3/4 firmware 1.2619 (July 2026) and later randomize the Bluetooth address, so the 00:25:DF match appears less often while 034D / FC81 / FE6B / FE6C remain. Flock cameras largely stopped Bluetooth beaconing in spring 2026; the community moved to WiFi probe fingerprints, which this firmware does not scan.
