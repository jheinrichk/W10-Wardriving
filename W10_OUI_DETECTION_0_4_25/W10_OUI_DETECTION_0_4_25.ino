/*
  W10 OUI DETECTION 0.4.25 CLOUD / 86 BUILT-IN BLE RULES + PAYLOAD VALIDATORS + SUB-GHZ
  Single-file paste edition for Arduino Cloud Editor.

  0.4.25 (Dec 21 2026): web page hardening.
  - Every string the page takes from the unit (rule labels, names, identities,
    repeat kinds, RSSI) is HTML-escaped before it reaches the list or a popup,
    closing the stored-script path noted in the repository's security review.
    No firmware behaviour change.

  0.4.24 (Dec 21 2026): boot-loop fix.
  - 0.4.21 to 0.4.23 crashed about 120 ms after "DEVICES: ..." on every start
    (Guru Meditation LoadProhibited in ieee80211_hostap_attach, from the
    WiFi task). The static identity memory (24 KB) and track table (53 KB)
    added since 0.4.20 left the internal DRAM heap too small for the access
    point start; the WiFi driver does not check that allocation. Both tables
    are now allocated in PSRAM at boot, and WiFi starts before the Bluetooth
    host. A MEMORY line at boot reports the free internal heap and PSRAM.

  0.4.23 (Dec 21 2026): history import.
  - /api/seed and serial SEED: the PC or car companion pushes every stable
    identity from its complete archive (lifetime count, first and last time,
    last place, optional name) into the identity memory. The next sighting of
    such a device is announced as a repeat ("RPT x6 LATER") with the full
    count, and the map shows the remembered count and place at once. Counts
    only grow and times only widen, so pushing twice changes nothing.

  0.4.22 (Dec 21 2026): rule table refresh, local vector map for the car unit.
  - 22 new built-in rules from the Dec 2026 community review (oui-spy upstream
    5b989c4, friendorfoe, flock-you notes, Bluetooth SIG registry): Axon Body
    and WatchGuard Vista names, Motorola Solutions 04EC / FD8E / FE04 (body
    cameras and radios, AXON category), Flipper Devices 0E29, DJI 08AA / 2CA5
    and HoverAir 09F3 (DRONE), SmartTag FD59 / FD69 and Find My FD44, Cube and
    Filo tracker IDs, Meta Platforms Technologies 058E and TCL 0BC6 (GLASSES),
    Verkada FD3A / FD3B, Rhombus FDA9 / 075D, Axis 0D5B, Hikvision 0E25
    (surveillance cameras, OTHER). Flock Safety's own IEEE block B4:1E:52 and
    the Flock accessory GATT service are now HIGH like Axon's identifiers.
    Validator: any other 16-bit service UUID inside 0x3100-0x3500 is weak
    Raven evidence (LOW). Axon Body 3/4 firmware 1.2619+ randomizes the
    Bluetooth address, so 00:25:DF matches become rarer; 034D / FC81 / FE6B /
    FE6C stay.
  - Web page: when served through the car unit's local companion
    (http://127.0.0.1:8080, Termux), /local/map.json is present and the page
    renders the dark vector map (Protomaps file, protomaps-leaflet) from the
    car unit's own storage, fully offline. Nothing changes on the W10 side;
    without the companion the page behaves as in 0.4.21.

  0.4.21 (Dec 21 2026): identity memory, repeat notifications, quiet-first
  categories, offline dark map, storage ring.
  - Identity memory (/devices.bin, 384 entries): stable identities (public or
    random-static BLE addresses, Meshtastic/LoRaWAN ids) keep a lifetime count,
    first/last GPS time, last position and an operator label across power
    cycles. Repeats are classified SOON (same place within 10 min), LATER
    (10 min or more, or an earlier power session) or ELSEWHERE (250 m or more
    away) and notify on the screen as "RPT x3 LATER -85dBm" with the label.
    Rotating private addresses (most phones, Apple Find My, FMDN) are never
    remembered; they cannot be recognised again. JSON: unique_id, total,
    repeat_kind, last_gap_s, last_dist_m, label, first_seen, quiet.
  - Labels: NAME <mac or id> | <label>, NAME LIST, NAME REMOVE; web: "name"
    button in a marker popup (/api/name). Shown on the LCD, list and map.
  - Quiet-first categories (default TRACKER and OTHER; SELECT QUIET): the
    first sighting is recorded only; a stable identity seen again LATER or
    ELSEWHERE notifies; rotating addresses in these categories never notify.
  - RADIO starts OFF (SELECT RADIO ON to evaluate) and now needs a narrow
    carrier: a hot 400 kHz block is re-scanned in 25 kHz steps with a 23.4 kHz
    receiver; the peak must stand 12 dB over the block median on two
    consecutive sweeps. Wideband energy (own phone's LTE uplink) is rejected.
  - Log ring: below 160 KB free the oldest session files are deleted until
    320 KB is free (never the running session); the count persists in NVS,
    shows on the LCD storage line and in the power-up menu header
    ("OLD LOGS REPLACED xN") until DATA CLEAR YES, which removes every
    session, resets identity counts (labels kept) and restarts logging.
    LCD storage line: "LOG 61% FREE"; STATUS/web: storage_total_kb,
    storage_free_kb, log_wrapped.
  - Web page rewritten: dark street map (OpenStreetMap tiles through a dark
    CSS filter), one marker per identity and place with the repeat count
    inside, colours matching the LCD categories, fading from 1 h to 24 h
    down to 35 % (repeats restore it), list rows colour coded and linked both
    ways with the markers, name prompt, storage readout. Offline: the map
    library installs into /www on the W10 (/lib/... served from flash,
    /api/upload, /api/libs) and tiles are cached in the phone's browser
    (IndexedDB) while online or with the cache buttons (SoCal overview z8-13,
    current view 4 levels down). The W10 itself cannot hold Southern
    California street tiles (hundreds of MB against 8 MB of flash).
  - Selection keys moved to cat_modes3 / cat_flash3 / cat_quiet.

  0.4.20 (Nov 4 2026): sub-GHz scanner on the SX1262 (E22 module), receive only.
  - RADIO category: energy sweep of the 700/800 MHz public-safety MOBILE
    transmit bands (799.5-805.5 and 806-813.5 MHz, 0.4 MHz steps, ~0.1 s per
    sweep). Towers never transmit there, so a burst above -70 dBm and 20 dB
    over that step's noise floor is a two-way radio keyed close by: reported
    with its frequency (RadioReference maps it to the agency), flash on by
    default, 60 s repeat rule per frequency. SUBG THRESHOLD, SUBG BAND ADD.
  - LORA category: LoRa channel-activity detection on a profile list, one
    profile per sweep cycle, reception and decode on detection. Defaults:
    Meshtastic LongFast US (906.875 MHz, SF11/250 kHz, sync 0x2B; node ID
    from the clear header) and LoRaWAN US915 sub-band 2 (903.9-905.3 MHz
    SF10 plus 904.6 MHz 500 kHz SF8; join requests give the DevEUI and its
    maker prefix, uplinks the DevAddr). Low confidence: logged and plotted,
    no sound. SUBG LORA ADD for other profiles.
  - Driver mirrors the vendor LoRa demo: same FSPI bus as the display with
    NSS on GPIO14, reset and BUSY through the MCP23017, DIO2 as RF switch.
    A TCXO module is detected from XOSC_START_ERR and DIO3 is then enabled.
    Nothing is transmitted; STATUS and the web status carry a "subg" block.
  - Eleven categories now (RADIO and LORA before OTHER); selection keys moved
    to cat_modes2/cat_flash2 so the new categories start enabled.

  0.4.19 (Nov 3 2026): operator selection, repeat rule, flash alert, ticker.
  - The W10 V1.2 screen has no touch panel (vendor demo: "no touch function";
    TP lines exist only on the FPC for the optional LCD module). The on-screen
    big-button menu is driven by the two keys: BOOT (SW2, GPIO0) moves down,
    hold BOOT moves up, power key (SW3, read from the AXP2101 key IRQ flags)
    short press toggles, hold power key exits. Holding the power key 4 s still
    powers the board off (hardware).
  - Nine detection categories (AXON, FLOCK, RAVEN, RING, DRONE, TRACKER,
    GLASSES, FLIPPER, OTHER). Each is SHOW+REC, SHOW, REC or OFF: SHOW is
    screen, sound, bar segment and hit count; REC is the JSON line on USB and
    flash (what the web page plots). Saved in NVS; the menu opens for 8 s at
    power-up so the saved selection can be changed, and any key opens it later.
    Serial: SELECT, SELECT <CAT|ALL> ON|SHOW|REC|OFF, SELECT FLASH <CAT> ON|OFF.
    Web page: "select" panel with the same buttons (real touch on the phone).
  - Repeat rule: a device is reported again no sooner than 60 s after its last
    report. Advertisements inside the window only update its RSSI statistics:
    no line, no sound, no segment, no count. The hit count and the bar count
    reports, so eight packets in twenty seconds are one hit. JSON "hits" is the
    report count, "packets" the raw matched advertisements.
  - Screen flash: AXON, FLOCK and RAVEN hits (configurable) flash the whole
    screen in the category color at 8 Hz for 2 s, then the screen is redrawn.
    Follows the 60 s rule, so a lingering device flashes once per minute.
  - CLEAR HITS (menu item, HITS CLEAR over serial, web button): zeroes the hit
    count, bar, device table and deletes this power-up's session log file.
  - Ticker: any screen line longer than 19 characters holds its start for
    1.2 s, scrolls one character every 220 ms, repeats after a gap, and
    restarts when a detection changes the text.
  - The REPEATS list still shows devices currently advertising (two or more
    packets, seen within 8 s), independent of the report rule.

  0.4.18 (Nov 3 2026): SquachWatch-CYD catalog review incorporated (BLE only):
  - 28 new built-in rules: Samsung SmartTag, Tile, DULT, Chipolo, Meta/Snap
    services, Flipper Zero services, Drone Remote ID, Raven sensor services,
    Flock/Axon names, brand company IDs (64 built-ins total).
  - Confidence tiers per rule (high/medium/low); low-confidence hits (brand-
    only company IDs, weak name patterns) log and plot without sound.
  - Payload validators: Axon BWCDEVICE tag, "FS-"+hex names, ten-digit
    names (low), Apple Find My 4C00-12-19, Google FMDN FEAA 0x40/0x41.
    WATCH VALIDATORS ON|OFF.
  - Remote ID (ASTM F3411) decode: aircraft serial, type and broadcast
    position/altitude in the JSON "remote_id" object.
  - Excluded on purpose: all Wi-Fi OUI/SSID rows (BLE-only firmware), bare
    Apple CID 004C, bare Eddystone FEAA, broad "Flipper"/"FS-" name rules.

  0.4.17 (Nov 3 2026): AXP2101 input limits set as in the vendor demos
  (VBUS 4.36 V / 1500 mA, VOFF 2.6 V). The PMU's power-on current limit is
  lower; WiFi transmit bursts could sag the supply and fail association.
  STATUS reports vbus_current_limit_ma.

  0.4.16 (Nov 2 2026): access point mode runs BLE at a 20% window (review
  mode); hotspot mode 50%; WIFI OFF 100%. Station-count poll backs up the
  association event for the BLE quiet window. STATUS reports heap.

  0.4.15 (Nov 2 2026): BLE scanning pauses up to 8 s while a phone associates
  with the access point or the W10 joins a hotspot (WPA2 handshake needs the
  radio); resumes when an IP is assigned. WIFI STATUS shows station count.

  0.4.14 (Nov 2 2026):
  - BLE scan window 50% while WiFi is enabled (100% with WIFI OFF): a 100%
    window starved WiFi association, which is why the phone could not join
    the W10-OUI access point. Scan restart failures are retried by a loop()
    watchdog; a stalled scanner shows as a red frame around the hit bar.
  - TFT: "HITS:n" (rule hits since power-up) beside a detection bar: one
    colored segment per detection event (category color), always full,
    segments shrink as events are added. No advertisement counter anywhere.

  0.4.10 (Oct 30 2026): compile fix for Arduino IDE / Cloud prototype
  generation (survey functions moved below the type declarations; web page
  stored as plain string literals). No functional change from 0.4.9.

  0.4.9 (Oct 30 2026):
  - Freeway scan profile: 100 ms window == interval (no listening gaps).
  - Audio: ES8311 volume default 70 (vendor reference) instead of 44, digital
    gain -1.9 dBFS, new-match cue x2, priority cue x3, READY cue when scanning
    starts, SOUND VOLUME 0..85 persisted in NVS.
  - Red AXP2101 charge LED turned off at boot (LED CHARGE ON/OFF). Blue EN LED
    and GPS 1PPS LED are hardware driven; see LED notes near RGB_STATUS_PIN.
  - TFT: no full-screen clear; cached lines redrawn only on change, opaque
    text, no flicker. Before the first hit the second detail line shows the
    PMU power state (battery %, charging/USB) instead of a packet counter.
  - Web heat map: WIFI SET <ssid> | <password> joins the phone hotspot (or an
    access point without credentials); http://<ip>/ serves a Leaflet heat map
    of logged hits with live tail updates. WIFI OFF for BLE-only runs.

  0.4.8 (Oct 28 2026): SCAN TOP aggregate RF survey (OUI/CID/UUID/name counts,
  no addresses stored) to explain zero-match locations; USB CDC write timeout
  capped at 20 ms so a stalled terminal cannot drop BLE queue entries.

  0.4.7 (plug-and-play, Oct 27 2026):
  - The 36 built-in rules are live on every power-up, before and independent
    of NVS. Saved custom rules (added over USB) are appended. No NVS state can
    leave the device with zero rules; nothing is written to NVS at boot.
    (0.4.6 discarded the whole saved list on one bad line and then refused to
    install defaults, which left the device with zero rules and no hits.)
  - BLE matching runs on NimBLE onDiscovered (every advertisement, immediate).
    onResult only adds scan response data; a scan response completing an
    already-counted sighting is merged, never counted twice.
  - Scan cycle 10 s (was 30 s). TFT shows BLE ADV count until the first hit.
  - Flash logging is armed at boot (FLASH_LOG_AT_BOOT). The session file is
    created on the first detection; the log partition is formatted once if it
    has never been mounted; logging stops below 64 KB free. USB NDJSON always
    streams; LOG OFF over USB keeps serial only. No SD slot on the W10 V1.2
    mainboard (SD signals exist only on the J2 FPC for the 3.5" LCD module).
  - STATUS/SCAN QA report scan_rsp_queued, scan_rsp_merged, watch_rules_custom,
    flash_free_bytes, log_file.
  Combines W10_OUISPY_Types.h + W10_OUISPY_Audio.h with the v0.4.5 sketch.
  External Arduino libraries are still required; see included instructions.
  CID 0x09C8 identifies XUNTONG, NOT a confirmed Flock camera.
  No WiFi sniffing. The LittleFS log partition is formatted once at boot only
  if it cannot be mounted (never-formatted or unreadable); NVS is never formatted.
*/

/*
  W10 OUI DETECTION Field Station 0.4.6 (October 26 published-ID sync)
  Meshnology W10 V1.2, ESP32-S3R8 16 MB flash / 8 MB OPI PSRAM

  GNSS + BLE active scanning (standard scan requests) + W10 1.54" ST7789 + NDJSON USB output.
  W10 board support from Meshnology W10 manufacturer examples.
  XIAO Detector Mode six-type signature matcher and Axon/Meta presets
  ported from github.com/jheinrichk/oui-spy-unified-blue at
  master 0d67d145a5444b70a53061bb4ab00f0765cad245, plus upstream
  colonelpanichacks/oui-spy-unified-blue master
  9643165a3c6bebf610924955c4102ba0ffeeefbe (Oct 26 2026).
  Includes the 30 fork Detector Mode signatures, four Flock BLE candidate
  signatures and two newly published upstream Axon/TASER service UUIDs:
  0xFE6B and 0xFE6C (36 total). Saved 30/34-rule lists migrate to 36.
  Existing custom NVS watchlists are preserved; WATCH REPO MERGE fills gaps.

  External libraries, Arduino IDE Library Manager:
    NimBLE-Arduino 2.5.1 (h2zero)
    TinyGPSPlus 1.0.3 (Mikal Hart)
    GFX Library for Arduino 1.6.9 (Moon On Our Nation)
    Adafruit MCP23017 Arduino Library 2.3.x (Adafruit)

  WATCHLIST FILTER FIRST: unmatched BLE packets are discarded without raw
  payload serialization, USB reporting, device tracking or flash logging.
  Compact repeat list shows only configured watchlist matches; each item
  brightens/dims independently with RSSI and vanishes after 8s of silence.
  60s continuous presence is a visual + log alert, never RF disruption.
  V0.4 adds transactional bulk rule import/export, full XIAO filter semantics,
  scan response collection, aliases, stronger classifier and legacy migration.

  W10 speaker event alerts use the onboard ES8311 codec and NS4150B amplifier.
  Optional audio TEST/ON/OFF/VOLUME commands; audio runs in a low-priority
  task so BLE/GPS/display continue processing. Official W10 wiring reused.
  RGB alert output uses actual W10 V1.2 TX1812D5 LED on GPIO48.
  Blue UART (GPS) and GPS 1PPS LEDs are hardware indicators and cannot
  be recolored in software. RGB cycles active repeat matches at 2s slots.
  All TFT text uses font size 2 (same as heading); no speed, coordinates,
  total scanned or dropped count on screen. GPS JSON retains speed_kmh
  and speed_mph for offline analysis. LittleFS logging is armed at boot by
  default (FLASH_LOG_AT_BOOT) and can be stopped over USB with LOG OFF.

  NO LORA TRANSMIT. WiFi is used only to serve the heat map page of logged
  hits to the operator's phone; no sniffing, no uplink. Serial commands remain
  available on USB.
  Serial Monitor: 115200 baud, newline. Commands: HELP, STATUS,
  LOG ON, LOG OFF, LOG LIST, LOG DUMP <path>, FORMATFS YES. See README.
*/

#include <Arduino.h>
#include <Wire.h>
#include <FS.h>
#include <LittleFS.h>
#include <Arduino_GFX_Library.h>
#include <Adafruit_MCP23X17.h>
#include <TinyGPS++.h>
#include <Preferences.h>
#include <NimBLEDevice.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <SPI.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <cstring>
#include <cctype>
#include <strings.h>
// Defined before Arduino's generated function prototypes.
// Arduino IDE 2.3.10 preprocessor otherwise emits function declarations
// referencing AdvFields before its original in-sketch declaration.


struct AdvFields {
  uint16_t companyId=0xFFFF;
  uint16_t serviceId=0;
  bool hasMetaService=false;
  bool hasName=false;
  uint16_t serviceIds[20]={};
  uint8_t serviceCount=0;
  char name[48]="";
  bool malformed=false;
  char service128[4][33]={};
  uint8_t service128Count=0;
  // Payload-structure validators (SquachWatch catalog, Nov 3 2026 review).
  bool appleFindMy=false;      // manufacturer 4C 00, type 0x12, length 0x19
  bool googleFmdn=false;       // service data FEAA with frame type 0x40/0x41
  bool axonBwcTag=false;       // ASCII BWCDEVICE forward or reversed in raw data
  // ASTM F3411 Remote ID over BLE (service data FFFA, app code 0x0D).
  bool ridPresent=false;
  bool ridHasLocation=false;
  uint8_t ridIdType=0, ridUaType=0;
  char ridSerial[21]="";
  double ridLat=0, ridLon=0;
  float ridAltM=0;
};

#include <cmath>
#include <stdint.h>
#include <ESP_I2S.h>
#include <es8311.h>
#include <esp_heap_caps.h>
#include <esp_memory_utils.h>
// All user-defined types appear before the final include so Arduino's
// automatic prototype generation can resolve AdvFields in a single .ino.
// AdvFields definition is injected below this header cluster.

// Meshnology W10 ES8311 + NS4150B sound engine, based on official demo wiring.
// Requires manufacturer's `es8311` Arduino library; ESP_I2S is built into ESP32 core 3.3.12.
// Does not transmit over BLE/Wi-Fi/LoRa and never processes unmatched BLE advertisements.

namespace W10Audio {
enum Kind : uint8_t { NEW_MATCH=1, REACQUIRED=2, PRIORITY=3, SUSTAINED=4, READY=5 };
struct Event { uint8_t kind; };
static constexpr unsigned SAMPLE_RATE = 44100;
static constexpr float W10_AUDIO_TWO_PI = 6.2831853071795864769f;
static I2SClass i2s;
static es8311_handle_t codec = nullptr;
static QueueHandle_t queue = nullptr;
static volatile bool enabled = true;
static bool ready = false;
// Loudness. ES8311 DAC volume (esp-bsp mapping): 100 = +32 dB, 75 = 0 dB,
// 70 = -6.5 dB (vendor demo reference), 44 = -40 dB. 0.4.8 shipped 44 with a
// -12.6 dBFS digital gain: inaudible over road noise even though SOUND TEST
// at a desk seemed to work. Default now matches the vendor demo and the
// digital gain sits at -1.9 dBFS. SOUND VOLUME 0..85 persists in NVS.
static constexpr uint8_t VOLUME_DEFAULT = 70;
static constexpr uint8_t VOLUME_MAX = 85;
static constexpr float DIGITAL_GAIN = 26000.0f;   // of 32767 full scale
static uint8_t volume = VOLUME_DEFAULT;
// Cue repeats: a single 0.6 s chime is easy to miss in a moving car.
static uint8_t repeatsFor(Kind k) { return k == PRIORITY ? 3 : k == NEW_MATCH ? 2 : 1; }
static volatile uint32_t played=0, suppressed=0;
static float sineTable[256];
static inline float fastSin(float angle){
  float x=angle*(256.0f/W10_AUDIO_TWO_PI);
  uint32_t i=(uint32_t)x;float frac=x-(float)i;
  float a=sineTable[i&255],b=sineTable[(i+1)&255];
  return a+(b-a)*frac;
}
static Adafruit_MCP23X17* amplifierGpio = nullptr;

// FM synth with a fast soft attack, descending sparkle and faint echo.
// Samples are streamed as 16-bit stereo PCM; no WAV files, network or flash needed.
// Both channels duplicate the mono voice (single loudspeaker connected).
static void renderOnce(Kind kind) {
  float seconds = kind == PRIORITY ? 0.76f : kind == SUSTAINED ? 0.91f :
                  kind == REACQUIRED ? 0.47f : kind == READY ? 0.55f : 0.62f;
  const uint32_t total = (uint32_t)(seconds * SAMPLE_RATE);
  int16_t pcm[256*2];
  float phi=0, phi2=0, phi3=0;
  for(uint32_t offset=0; offset<total; offset+=256){
    const uint32_t n = min((uint32_t)256, total-offset);
    for(uint32_t i=0;i<n;i++){
      float t=(float)(offset+i)/SAMPLE_RATE;
      float u=t/seconds;
      float attack=fminf(1.0f,t/0.018f);
      float decay=(1.0f-u)*(1.0f-u);
      float env=attack*decay;
      float hz=660.0f, h2=990.0f, h3=1320.0f;
      if(kind==NEW_MATCH){
        // Sparkling bell: descending fifth, with a delayed octave.
        hz=850.0f-300.0f*u; h2=1275.0f-450.0f*u;h3=1700.0f-620.0f*u;
      }else if(kind==REACQUIRED){
        // Gentle sonar echo: mellow mid-range sweep, never a shrill repeat beep.
        hz=520.0f-140.0f*u;h2=780.0f-210.0f*u;h3=1040.0f-300.0f*u;
        env*=0.57f;
      }else if(kind==PRIORITY){
        // Sci-fi alert: two distinct rising swells and an overtone shimmer.
        hz=430.0f+440.0f*u;h2=645.0f+660.0f*u;h3=860.0f+880.0f*u;
        float swell=(fastSin(fmodf(W10_AUDIO_TWO_PI*2.6f*t,W10_AUDIO_TWO_PI))*0.30f+0.70f);
        env*=swell;
      }else if(kind==READY){
        // Boot cue once scanning starts: three ascending steps (XIAO fork parity).
        const float step = u < 0.33f ? 523.0f : u < 0.66f ? 659.0f : 784.0f;
        hz=step; h2=step*1.5f; h3=step*2.0f;
        env=fminf(1.0f,fmodf(t,0.1833f)/0.012f)*(1.0f-0.35f*u);
      }else{
        // After 60s: slower tritone-like rising signal, played ONCE per encounter.
        hz=380.0f+280.0f*u;h2=554.0f+400.0f*u;h3=760.0f+560.0f*u;
        env*=(0.82f+0.18f*fastSin(fmodf(W10_AUDIO_TWO_PI*3.2f*t,W10_AUDIO_TWO_PI)));
      }
      phi+=W10_AUDIO_TWO_PI*hz/SAMPLE_RATE;phi2+=W10_AUDIO_TWO_PI*h2/SAMPLE_RATE;phi3+=W10_AUDIO_TWO_PI*h3/SAMPLE_RATE;
      if(phi>W10_AUDIO_TWO_PI)phi-=W10_AUDIO_TWO_PI;
      if(phi2>W10_AUDIO_TWO_PI)phi2-=W10_AUDIO_TWO_PI;
      if(phi3>W10_AUDIO_TWO_PI)phi3-=W10_AUDIO_TWO_PI;
      float echo= (t>0.13f) ? 0.12f*fastSin(phi*0.5f) : 0.0f;
      float sample=(0.69f*fastSin(phi)+0.22f*fastSin(phi2)+0.08f*fastSin(phi3)+echo)*env;
      int16_t v=(int16_t)(fmaxf(-1.0f,fminf(1.0f,sample))*DIGITAL_GAIN);
      pcm[2*i]=v;pcm[2*i+1]=v;
    }
    if(!enabled)break;
    i2s.write((uint8_t*)pcm,(size_t)n*2*sizeof(int16_t));
  }
  // Send a short silence tail to avoid audible edge clicks.
  memset(pcm,0,sizeof(pcm));
  i2s.write((uint8_t*)pcm,sizeof(pcm));
}
static void render(Kind kind) {
  const uint8_t repeats = repeatsFor(kind);
  for (uint8_t i = 0; i < repeats && enabled; ++i) {
    renderOnce(kind);
    if (i + 1 < repeats) {
      // ~90 ms of silence between repeats (16 blocks of 256 stereo frames).
      int16_t gap[256*2]; memset(gap, 0, sizeof(gap));
      for (unsigned b = 0; b < 16; ++b) i2s.write((uint8_t*)gap, sizeof(gap));
    }
  }
}

static void worker(void*) {
  Event event;
  while(true){
    if(xQueueReceive(queue,&event,portMAX_DELAY)==pdTRUE){
      if(ready && enabled){ render((Kind)event.kind); ++played; }
    }
  }
}

static bool begin(Adafruit_MCP23X17& mcp) {
  amplifierGpio=&mcp;
  for(unsigned i=0;i<256;i++)sineTable[i]=sinf(W10_AUDIO_TWO_PI*i/256.0f);
  // Official W10 demo: expander GPA7 enables NS4150B speaker amplifier.
  amplifierGpio->pinMode(7,OUTPUT);
  amplifierGpio->digitalWrite(7,LOW); // mute amp until codec/I2S are configured.
  codec=es8311_create(I2C_NUM_0,ES8311_ADDRESS_0);
  if(!codec){Serial.println("AUDIO ERROR: ES8311 handle unavailable");return false;}
  const es8311_clock_config_t clock={false,false,true,SAMPLE_RATE*256,SAMPLE_RATE};
  esp_err_t ret=es8311_init(codec,&clock,ES8311_RESOLUTION_16,ES8311_RESOLUTION_16);
  if(ret!=ESP_OK){Serial.printf("AUDIO ERROR: codec init %d\n",(int)ret);return false;}
  es8311_voice_volume_set(codec,volume,nullptr);
  es8311_voice_mute(codec,false);
  // W10 audio amplifier uses LINE OUT, not headphone mode.
  Wire.beginTransmission(ES8311_ADDRESS_0);
  Wire.write((uint8_t)0x13);Wire.write((uint8_t)0x00);
  if(Wire.endTransmission()!=0){Serial.println("AUDIO ERROR: ES8311 line out config");return false;}
  i2s.setPins(2,4,5,-1,1);  // BCLK, LRCLK, DOUT, no mic, MCLK.
  if(!i2s.begin(I2S_MODE_STD,SAMPLE_RATE,I2S_DATA_BIT_WIDTH_16BIT,
                I2S_SLOT_MODE_STEREO,I2S_STD_SLOT_BOTH)) {
    Serial.println("AUDIO ERROR: I2S failed");return false;
  }
  queue=xQueueCreate(6,sizeof(Event));
  if(!queue){Serial.println("AUDIO ERROR: queue unavailable");return false;}
  ready=true;
  amplifierGpio->digitalWrite(7,HIGH);
  if(xTaskCreatePinnedToCore(worker,"w10_sound",6144,nullptr,1,nullptr,0)!=pdPASS) {
    ready=false;amplifierGpio->digitalWrite(7,LOW);
    Serial.println("AUDIO ERROR: task allocation failed");return false;
  }
  Serial.printf("AUDIO READY: ES8311 + I2S, %u%% volume. SOUND TEST NEW to preview\n",(unsigned)volume);
  return true;
}

static bool schedule(Kind sound){
  if(!ready || !enabled || !queue)return false;
  // Intentional loss on overload prevents endless sound queueing.
  Event ev={(uint8_t)sound};
  if(xQueueSend(queue,&ev,0)==pdTRUE)return true;
  ++suppressed;return false;
}
static void setEnabled(bool on) {
  enabled=on;
  if(queue && !on) xQueueReset(queue);
}
static bool setVolume(int v) {
  if(v<0||v>(int)VOLUME_MAX||!ready||!codec)return false;
  volume=(uint8_t)v;
  return es8311_voice_volume_set(codec,volume,nullptr)==ESP_OK;
}
// Applied before begin() so the first cue already uses the saved level.
static void presetVolume(int v) { if (v >= 0 && v <= (int)VOLUME_MAX) volume = (uint8_t)v; }
static const char* kindName(Kind k){
  switch(k){case NEW_MATCH:return "new";case REACQUIRED:return "repeat";
             case PRIORITY:return "priority";case SUSTAINED:return "sustained";case READY:return "ready";}
  return "invalid";
}
} // namespace W10Audio

static constexpr int GPS_RX = 44, GPS_TX = 43;
static constexpr int I2C_SDA = 8, I2C_SCL = 7;
static constexpr int SPI_MISO_PIN = 11, SPI_SCLK_PIN = 12, SPI_MOSI_PIN = 13;
static constexpr int LORA_CS = 14, TFT_CS = 10, TFT_DC = 16;
static constexpr int TFT_RST = 10, TFT_BL = 6;
// W10 V1.2 schematic, U35 TX1812D5 addressable RGB pixel DATA=GPIO48.
// Do not drive the blue GPS TX/RX (LED4/LED5) or GPS 1PPS (LED3) indicators.
static constexpr uint8_t RGB_STATUS_PIN = 48;
// Board LEDs (W10 V1.2 schematic sheet 2/3):
//   LED1 red  = AXP2101 CHGLED (charge indicator). Software: AXP2101 I2C 0x34,
//               register 0x69 manual mode hi-Z turns it off (XPowersLib OFF path).
//   LED2 blue = VSYS through Q1, gate on ESP_EN: lit whenever the ESP32 is
//               enabled. Hardware only; no firmware control.
//   LED3 blue = L76K 1PPS pin through R78: pulses once per second while the
//               GNSS has a fix. Driven by the GNSS module; no firmware control
//               short of reconfiguring the module's time pulse (not done).
static constexpr uint8_t AXP2101_I2C_ADDR = 0x34;
static constexpr uint8_t AXP2101_REG_CHGLED = 0x69;
static constexpr bool CHARGE_LED_OFF_AT_BOOT = true;
static constexpr uint32_t RGB_SLOT_MS = 2000; // One repeating match every 2s.
static constexpr uint32_t RGB_ON_MS = 350;    // Brief flash, then dark.
static constexpr uint32_t RGB_NEW_MS = 650;   // Short new-match indication.
static constexpr uint8_t RGB_MAX_BRIGHTNESS = 96;
static constexpr uint32_t GPS_BAUD = 9600;
static constexpr uint32_t GPS_MAX_AGE_MS = 5000;
static constexpr uint32_t DISPLAY_PERIOD_MS = 1000;
static constexpr uint32_t WATCH_TIMEOUT_MS = 8000;
// Freeway profile: window == interval means the receiver never pauses between
// windows (100% listening duty; 0.4.8 had a 30 ms gap every 300 ms). A 100 ms
// interval rotates the three advertising channels every 100 ms, so a device
// advertising at 100 ms to 1 s is heard within its first one or two events.
// Shorter values do not add reception; BLE itself is the limit, not the sketch.
static constexpr uint16_t BLE_SCAN_INTERVAL_MS = 100;
static constexpr uint16_t BLE_SCAN_WINDOW_FULL_MS = 100; // WiFi off: receiver never pauses
// WiFi and BLE share one radio. A 100% BLE scan window starves WiFi of air
// time: the phone cannot complete association with the access point and the
// hotspot join times out. With WiFi enabled the window is held at 50%, which
// Espressif's coexistence guidance recommends for scanning alongside WiFi.
static constexpr uint16_t BLE_SCAN_WINDOW_COEX_MS = 50;   // joined to a hotspot (live map while driving)
// The W10's own access point is the review mode (parked, no internet for
// tiles). A soft-AP shares the radio worse than a station link, so BLE runs at
// 20% there to keep association and the page responsive. Driving: hotspot
// mode or WIFI OFF.
static constexpr uint16_t BLE_SCAN_WINDOW_AP_MS = 20;
static constexpr uint32_t BLE_SCAN_STALL_MS = 10000;      // no advertisement for this long = scanner stalled
// WPA2 association and the four-way handshake fail (phone reports "invalid
// password") when BLE scanning keeps the radio busy. Scanning is paused for
// this long when a station associates with the access point or the W10 joins
// a hotspot, and resumes early once an IP has been assigned.
static constexpr uint32_t BLE_QUIET_FOR_WIFI_MS = 8000;
static constexpr uint32_t SUSTAINED_MS = 60000;
static constexpr uint16_t MAX_WATCH_RULES = 160;
// RGB565 colors. No extra W10 GPIO pins are driven for alerting.
static constexpr uint16_t UI_BLACK = 0x0000;
static constexpr uint16_t UI_WHITE = 0xFFFF;
static constexpr uint16_t UI_CYAN = 0x07FF;
static constexpr uint16_t UI_GREEN = 0x07E0;
static constexpr uint16_t UI_AMBER = 0xFD20;
static constexpr uint16_t UI_RED = 0xF800;
static constexpr uint16_t UI_BLUE = 0x001F;
static constexpr uint16_t UI_DARK_BLUE = 0x0010;
static constexpr uint16_t UI_DARK_RED = 0x3000;
static constexpr uint16_t UI_DIM = 0x8410;
static constexpr uint16_t UI_DARK_AMBER = 0x4100;
static constexpr uint16_t UI_ORANGE = 0xFC00;
static constexpr uint16_t UI_MAGENTA = 0xF81F;
static constexpr uint16_t UI_LIGHT_BLUE = 0x3DFF;
static constexpr uint16_t UI_YELLOW = 0xFFE0;
// Hit bar: one colored segment per detection event (new device, or a device
// reacquired after 8 s of silence; the same events that play a cue). The bar
// is always full: segments share the width equally and shrink as events are
// added. Colors follow the device category. Frame turns red if the scanner
// has delivered nothing for BLE_SCAN_STALL_MS.
// Row layout: "HITS:n" text in the first 9 character cells, the bar in the rest.
static constexpr int HIT_BAR_X = 118, HIT_BAR_Y = 53, HIT_BAR_W = 116, HIT_BAR_H = 12;
static uint16_t hitBarColors[HIT_BAR_W];
static unsigned hitBarCount = 0, hitBarHead = 0;
static uint32_t hitBarVersion = 0;
static constexpr uint32_t STATUS_PERIOD_MS = 5000;
// Repeat rule: the same device is reported again (JSON line, screen update,
// sound, bar segment, hit count, flash) no sooner than this after its last
// report. Advertisements inside the window only refresh its RSSI statistics.
static constexpr uint32_t REPEAT_REPORT_MIN_MS = 60000;
// Screen flash for surveillance / law-enforcement categories: the whole screen
// alternates between the category color and black every FLASH_PERIOD_MS for
// FLASH_TOTAL_MS, then the normal screen is redrawn in full.
static constexpr uint32_t FLASH_TOTAL_MS = 2000;
static constexpr uint32_t FLASH_PERIOD_MS = 125;
// Ticker: a line longer than its field holds its start for TICKER_HOLD_MS,
// then scrolls one character every TICKER_STEP_MS and repeats after a gap.
static constexpr uint32_t TICKER_STEP_MS = 220;
static constexpr uint32_t TICKER_HOLD_MS = 1200;
// Keys: BOOT (SW2, GPIO0, external 10 k pull-up R19) and the AXP2101 power key
// (SW3 -> PMU PWRON; short/long press flags in IRQ status register 0x49).
// Holding the power key for the PMU OFFLEVEL (4 s) still powers off: hardware.
static constexpr int BOOT_KEY_PIN = 0;
static constexpr uint32_t KEY_DEBOUNCE_MS = 40;
static constexpr uint32_t KEY_LONG_MS = 1000;
static constexpr uint32_t PMU_KEY_POLL_MS = 100;
static constexpr uint8_t AXP2101_REG_INTEN2 = 0x41, AXP2101_REG_INTSTS2 = 0x49;   // bit3 short press, bit2 long press
// Selection menu: open for STARTUP_MENU_MS at power-up (a key keeps it open),
// closes by itself after MENU_IDLE_MS without a key.
static constexpr uint32_t STARTUP_MENU_MS = 8000;
static constexpr uint32_t MENU_IDLE_MS = 25000;
static constexpr int MENU_ROW_Y0 = 22, MENU_ROW_H = 33;
static constexpr uint16_t MAX_DEVICES = 256;
static constexpr uint16_t BLE_QUEUE_DEPTH = 192; // Fall back to 128 if heap is tight.
static constexpr uint16_t BLE_RAW_MAX = 128;
// Scan cycle. NimBLE 2.x reports a scannable advertiser's complete result only
// after its scan response or at scan end. 10 s bounds how long non-responding
// advertisers accumulate in NimBLE's result vector (XIAO fork restarts every 3 s).
static constexpr uint32_t BLE_SCAN_CYCLE_MS = 10000; // restart gap is a few ms; bounds NimBLE's result vector
// A scan response record arriving this soon after the advertisement record of
// the same device is the same sighting, not a second hit.
static constexpr uint32_t SCAN_RSP_MERGE_MS = 1000;

static HardwareSerial gpsSerial(2);
static TinyGPSPlus gps;
static Adafruit_MCP23X17 expander;
static Arduino_DataBus* tftBus = new Arduino_ESP32SPI(TFT_DC, TFT_CS,
                             SPI_SCLK_PIN, SPI_MOSI_PIN, SPI_MISO_PIN);
static Arduino_GFX* tft = new Arduino_ST7789(tftBus, TFT_RST, 0, true,
                                             240, 240, 0, 0);
static bool tftOK = false;
static bool expanderOK = false;

struct AdvRecord {
  char mac[18];
  int8_t rssi;
  uint8_t addrType;
  uint8_t payloadLength;
  bool truncated;
  // true: record carries advertisement + scan response (from onResult).
  // false: advertisement only (from onDiscovered, immediate).
  bool scanRsp;
  uint8_t bytes[BLE_RAW_MAX];
  uint32_t timeMs;
};

struct TrackRecord {
  char mac[24];        // BLE address, or a sub-GHz identity such as RF:810.4 / MT:1A2B3C4D / LW:<DevEUI>
  uint8_t addrType;
  uint32_t id;
  uint32_t hits;       // reports (one per REPEAT_REPORT_MIN_MS window)
  uint32_t packets;    // matched advertisements, all of them
  bool shown;          // category had SHOW when last seen (REPEATS list)
  uint32_t lastReported;
  uint32_t lastSeen;
  int8_t minRssi;
  int8_t maxRssi;
  bool used;
  bool priority;
  bool presenceEscalated;
  uint32_t continuousStart;
  int8_t recentRssi;
  char label[72];
  char method[24];
  char identifier[44];
};

// Identity memory: stable identities (public BLE addresses, random-static
// addresses, Meshtastic/LoRaWAN ids) remembered across power cycles in
// /devices.bin, with the operator's name label ("mother", "drone 1"). A
// repeat is classified against this memory: SOON (same place, within ten
// minutes), LATER (ten minutes or more, or an earlier power session) or
// ELSEWHERE (250 m or more from the last position). Rotating/private BLE
// addresses never enter the memory: they cannot be recognised again.
struct KnownDev {
  char id[18];
  uint8_t cat;
  uint8_t flags;            // KNOWN_USED, KNOWN_HASPOS
  uint16_t count;           // lifetime reports
  uint32_t firstEpoch, lastEpoch;   // GPS UTC seconds, 0 when the GPS had no time
  uint32_t lastUptimeMs;    // runtime only: 0 means "from a previous power session"
  float lastLat, lastLon;
  char label[20];
};
static constexpr uint8_t KNOWN_USED = 1, KNOWN_HASPOS = 2;
static constexpr unsigned KNOWN_MAX = 384;
static constexpr const char* KNOWN_PATH = "/devices.bin";
static constexpr uint32_t KNOWN_MAGIC = 0x44303157u;   // "W10D"
static constexpr uint16_t KNOWN_VERSION = 1;
static constexpr uint32_t KNOWN_SAVE_INTERVAL_MS = 15000;
static constexpr uint32_t REPEAT_LATER_S = 600;        // ten minutes
static constexpr float REPEAT_ELSEWHERE_M = 250.0f;
enum RepeatKind : uint8_t { REP_FIRST = 0, REP_SOON = 1, REP_LATER = 2, REP_ELSEWHERE = 3 };
struct ReportInfo { bool unique; uint8_t kind; uint32_t total; uint32_t gapS; float distM; bool quiet; char label[20]; };
// 0.4.24: the identity memory and the track table live in PSRAM (allocated at
// boot by allocateTables), not in the 320 KB internal DRAM. In 0.4.21-0.4.23
// the static tables left too little internal heap for the WiFi driver, whose
// access-point start then dereferenced a failed allocation
// (ieee80211_hostap_attach, LoadProhibited) and the unit rebooted every second.
static KnownDev* known = nullptr;
static unsigned knownCount = 0;
static bool knownDirty = false, knownLoaded = false;
static uint32_t knownLastSaveMs = 0, knownSaves = 0, knownEvictions = 0;
static uint8_t latestRepeatKind = REP_FIRST;
static uint32_t latestTotal = 0;
static char latestName[20] = "";
// Log ring: when the log partition runs low the oldest session files are
// deleted (the running session is never touched) and a counter is kept in
// NVS so the screen can say so at the next power-up until DATA CLEAR.
static constexpr size_t LOG_RING_LOW = 160 * 1024, LOG_RING_HIGH = 320 * 1024;
static uint16_t logWrapCount = 0;
static uint32_t logSpaceCheckMs = 0;
static unsigned logLinesSinceCheck = 0;
static void ensureLogSpace();   // defined with the identity memory, used by the logging functions above it

static QueueHandle_t bleQueue = nullptr;
static NimBLEScan* bleScanner = nullptr;
static TrackRecord* tracks = nullptr;   // MAX_DEVICES records, PSRAM (see known)
static uint32_t nextId = 1;
static uint32_t seenReports = 0;
static uint32_t matchedReports = 0;
static uint32_t duplicateSuppressed = 0;
static volatile uint32_t droppedQueue = 0;
static uint32_t tableEvictions = 0;
// Only watchlist matches enter the tracking table or generate BLE events.
static uint32_t scanPackets = 0;
static uint32_t unmatchedPackets = 0;
static uint32_t prolongedEvents = 0;
// Privacy-conscious QA counters: aggregate AD-field types only; no unknown MACs,
// BLE payloads or identities are saved or emitted.
static volatile uint32_t scanCallbackCount = 0;   // onResult calls
static volatile uint32_t scanDiscoveredCount = 0; // onDiscovered calls (one per advertisement)
static volatile uint32_t scanRspQueued = 0;       // onResult records that carried scan response data
static volatile uint32_t scanEndEvents = 0;
static volatile uint32_t scanRestartFailures = 0;   // start() refused inside onScanEnd
static volatile bool scanRestartPending = false;    // loop() retries the restart
static uint32_t scanWatchdogRestarts = 0;
static uint32_t scanLastAliveMs = 0;                // last time scanDiscoveredCount advanced
static uint32_t scanLastDiscoveredSeen = 0;
static uint16_t bleScanWindowMs = BLE_SCAN_WINDOW_FULL_MS;
static volatile uint32_t bleQuietUntilMs = 0;   // set from WiFi events
static volatile bool bleQuietActive = false;     // scan stopped for a WiFi handshake
static uint32_t bleQuietEvents = 0;
static volatile uint32_t scanEmptyPackets = 0;
static uint32_t scanRspMerged = 0;                // scan response records folded into an existing sighting
static uint32_t qaMalformed = 0;
static uint32_t qaTruncated = 0;
static uint32_t qaNameFields = 0;
static uint32_t qaCompanyFields = 0;
static uint32_t qaServiceFields = 0;
static uint32_t qaQueueHigh = 0;
static uint16_t actualQueueDepth = 0;
static uint32_t qaMatchTypes[7] = {};
// Survey storage (functions live after the type declarations, see surveyBump).
struct SurveyEntry { uint32_t key; uint32_t count; };
struct SurveyName { char name[24]; uint32_t count; };
static constexpr unsigned SURVEY_SLOTS = 96;
static constexpr unsigned SURVEY_NAME_SLOTS = 48;
static SurveyEntry surveyOui[SURVEY_SLOTS];   static unsigned surveyOuiCount = 0;
static SurveyEntry surveyCid[SURVEY_SLOTS];   static unsigned surveyCidCount = 0;
static SurveyEntry surveyUuid[SURVEY_SLOTS];  static unsigned surveyUuidCount = 0;
static SurveyName  surveyNames[SURVEY_NAME_SLOTS]; static unsigned surveyNameCount = 0;
static uint32_t surveyPublicAdv = 0, surveyRandomAdv = 0, surveyOverflow = 0;
static uint32_t latestDeviceId = 0;
static bool latestWasPriority = false;
static bool latestWasRepeat = false;
static char latestLabel[38] = "Waiting for BLE";
static char latestMac[24] = "";
static int latestRSSI = -127;
static unsigned long lastTftMs = 0, lastStatusMs = 0;
static unsigned long lastRgbMs = 0;
static uint32_t rgbNewMatchTime = 0;
static uint32_t rgbNewMatchId = 0;
static uint8_t rgbNewMatchRssiPercent = 0;
static bool rgbNewMatchPriority = false;
static uint8_t rgbLastR = 255, rgbLastG = 255, rgbLastB = 255;
// Logging policy (plug-and-play): detections are always streamed as NDJSON on
// USB and, by default, also appended to a LittleFS session file so a run with
// nothing connected is still recorded. LOG OFF over USB stops the flash copy.
static constexpr bool FLASH_LOG_AT_BOOT = true;
static constexpr size_t FLASH_LOG_MIN_FREE = 65536; // stop appending below this much free space
static bool flashMounted = false;
static bool flashLogging = false;   // armed; the session file is created on the first logged line
static bool flashFull = false;
static File logFile;
static String serialBuffer;
static unsigned long lastLogFlush = 0;
static char logFilename[64] = "";
// WiFi / web heat map state (implementation further below, after the matcher).
static constexpr bool WIFI_ON_DEFAULT = true;
static constexpr const char* WIFI_AP_SSID_DEFAULT = "W10-OUI";
static constexpr const char* WIFI_AP_PASS_DEFAULT = "w10detect";   // WPA2, change with WIFI AP
static constexpr const char* WIFI_MDNS_NAME = "w10";               // http://w10.local where mDNS works
static constexpr size_t WEB_TAIL_CHUNK = 12288;
static WebServer webServer(80);
static bool wifiEnabled = WIFI_ON_DEFAULT;
static bool wifiStaMode = false;        // true: joining the phone hotspot
static bool wifiUp = false;             // IP acquired (STA connected or AP started)
static bool webServerStarted = false;
static String wifiStaSsid, wifiStaPass, wifiApSsid, wifiApPass;
static uint32_t wifiLastCheckMs = 0;
static uint32_t wifiConnectStartMs = 0;
static uint32_t webRequests = 0;
static char wifiIpText[20] = "";
// Map library files the page loads from /lib/ (served from /www in flash when
// installed, otherwise redirected to the CDN). Declared here, with the other
// types, so the IDE's generated prototypes compile.
struct WebLib { const char* name; const char* cdn; const char* type; };
static const WebLib WEB_LIBS[] = {
  {"leaflet.js", "https://unpkg.com/leaflet@1.9.4/dist/leaflet.js", "application/javascript"},
  {"leaflet.css", "https://unpkg.com/leaflet@1.9.4/dist/leaflet.css", "text/css"},
  {"leaflet-heat.js", "https://unpkg.com/leaflet.heat@0.2.0/dist/leaflet-heat.js", "application/javascript"},
};
static constexpr size_t WEB_LIB_MAX_BYTES = 400 * 1024;
static File uploadFile;
static size_t uploadBytes = 0;
static bool uploadOk = false;

// Detection categories. Every rule and validator label maps to one category
// (categoryOf, keyword based, so custom rules sort themselves by their text).
// Per category the operator selects what a hit does:
//   SHOW: screen, sound, bar segment, hit count (and flash where enabled)
//   REC : JSON line on USB and the flash session file (what the web page plots)
//   both, one of them, or OFF (the match is dropped before tracking).
// Two bits per category in catModes, saved in NVS as "cat_modes"; the flash
// set is a bit mask saved as "cat_flash". Defaults: everything SHOW+REC,
// flash for AXON, FLOCK and RAVEN.
// RADIO = a two-way radio keyed near the W10 on the 7/800 MHz public-safety
// mobile bands (sub-GHz energy sweep); LORA = decoded LoRa traffic
// (Meshtastic nodes, LoRaWAN joins/uplinks). Both come from the SX1262.
enum DetCat : uint8_t { CAT_AXON=0, CAT_FLOCK=1, CAT_RAVEN=2, CAT_RING=3, CAT_DRONE=4,
                        CAT_TRACKER=5, CAT_GLASSES=6, CAT_FLIPPER=7, CAT_RADIO=8, CAT_LORA=9,
                        CAT_OTHER=10, CAT_COUNT=11 };
static constexpr uint8_t CAT_SHOW = 1, CAT_REC = 2, CAT_BOTH = 3;
struct CatInfo { const char* name; const char* key; uint16_t color; };
static constexpr uint16_t UI_VIOLET = 0x801F, UI_PINK = 0xFC9F;
static const CatInfo CATS[CAT_COUNT] = {
  {"AXON",    "axon",    UI_RED},
  {"FLOCK",   "flock",   UI_ORANGE},
  {"RAVEN",   "raven",   UI_WHITE},
  {"RING",    "ring",    UI_GREEN},
  {"DRONE",   "drone",   UI_LIGHT_BLUE},
  {"TRACKER", "tracker", UI_CYAN},
  {"GLASSES", "glasses", UI_MAGENTA},
  {"FLIPPER", "flipper", UI_YELLOW},
  {"RADIO",   "radio",   UI_VIOLET},
  {"LORA",    "lora",    UI_PINK},
  {"OTHER",   "other",   UI_AMBER},
};
// All categories SHOW+REC except RADIO, which starts OFF: the 7/800 MHz energy
// sweep proved too eager in a car (own phone's LTE uplink next to the unit).
// It now needs a narrow, persistent carrier before it reports; turn it on with
// SELECT RADIO ON to evaluate.
static constexpr uint32_t CAT_MODES_DEFAULT = 0x3FFFFFu & ~(3u << (2 * CAT_RADIO));
static constexpr uint16_t CAT_FLASH_DEFAULT = (1u << CAT_AXON) | (1u << CAT_FLOCK) | (1u << CAT_RAVEN) | (1u << CAT_RADIO);
// Quiet-first categories: the first sighting of an identity is recorded but
// not shown; only a stable identity seen again LATER or ELSEWHERE notifies.
// Rotating addresses in these categories never notify. Default: trackers
// (Apple Find My, FMDN, Tile ...) and OTHER, which are everywhere.
static constexpr uint16_t CAT_QUIET_DEFAULT = (1u << CAT_TRACKER) | (1u << CAT_OTHER);
static uint32_t catModes = CAT_MODES_DEFAULT;
static uint16_t catFlashMask = CAT_FLASH_DEFAULT;
static uint16_t catQuietMask = CAT_QUIET_DEFAULT;
static uint32_t quietSuppressed = 0;     // reports recorded without screen/sound by the quiet-first rule
static uint32_t selectionFiltered = 0;   // matches dropped because their category is OFF
static uint32_t sessionEpoch = 1;        // incremented by CLEAR HITS; the web page reloads on change
// Screen state: scanning screen or the selection menu, plus the flash overlay.
enum UiMode : uint8_t { UI_SCAN=0, UI_MENU=1 };
enum UiKey : uint8_t { KEY_BOOT_SHORT=1, KEY_BOOT_LONG=2, KEY_PWR_SHORT=3, KEY_PWR_LONG=4 };
static constexpr unsigned MENU_ITEMS = CAT_COUNT + 2;   // the categories, CLEAR HITS, EXIT
static constexpr unsigned MENU_ROWS = 6;                 // rows visible at once (the list scrolls)
static UiMode uiMode = UI_SCAN;
static unsigned menuCursor = 0, menuTop = 0;
static bool menuDirty = true, menuConfirmClear = false;
static uint32_t menuCountdownUntil = 0, menuLastKeyMs = 0, menuClearedMs = 0;
static bool flashActive = false;
static uint32_t flashStartMs = 0;
static uint16_t flashColor = 0;
static int flashPhase = -1;
static uint32_t flashEvents = 0;
// Key input, polled from loop().
static bool bootRaw = false, bootDown = false, bootLongFired = false;
static uint32_t bootRawSinceMs = 0, bootDownMs = 0, pmuKeyLastPollMs = 0;
static bool pmuKeyOK = false;
static uint32_t keyEvents = 0;

// XIAO stores user filters inside ITS own NVS (namespace "ouispy").
// The GitHub repository supplies matching semantics, not the user's NVS data.
// Import exported XIAO config with the included Windows import tool.
// Type values retain the original XIAO Detector Mode filter codes 0..5.
enum WatchType : uint8_t { WT_OUI=0, WT_MAC=1, WT_CID=2, WT_SVC=3, WT_NAME=4, WT_META=5, WT_UUID128=6 };
// Confidence tiers (evidence weight, not probability): LOW hits are logged,
// plotted and shown but never sound an alert; MED and HIGH alert normally.
enum RuleTier : uint8_t { TIER_LOW=0, TIER_MED=1, TIER_HIGH=2 };
struct WatchRule {
  WatchType type = WT_OUI;
  String ident;
  String description; // User-supplied plain-English device inference.
  uint8_t tier = TIER_MED;
};
struct SigMatch {
  bool matched=false;
  bool priority=false;
  String label;
  const char* method="";
  String identifier;
  const char* confidence="";
  uint8_t tier=TIER_MED;
};
static WatchRule watchRules[MAX_WATCH_RULES];
static uint16_t watchCount = 0;
static bool validatorsEnabled = true;   // payload validators; WATCH VALIDATORS ON|OFF (saved)
// Saved custom rules appended after the built-ins at the last boot.
static uint16_t customRuleCount = 0;
static WatchRule importRules[MAX_WATCH_RULES];
static uint16_t importCount = 0;
static bool importingRules = false;
static Preferences watchPrefs;

struct DeviceAlias { String mac; String label; };
static constexpr unsigned MAX_ALIASES = 48;
static DeviceAlias deviceAliases[MAX_ALIASES];
static unsigned aliasCount = 0;

static const char* tierName(uint8_t t) { return t==TIER_HIGH ? "high" : t==TIER_LOW ? "low" : "medium"; }
static const char* watchTypeName(WatchType t) {
  switch (t) { case WT_OUI: return "OUI"; case WT_MAC: return "MAC";
    case WT_CID: return "CID"; case WT_SVC: return "SVC";
    case WT_NAME: return "NAME"; case WT_META: return "META";
    case WT_UUID128: return "UUID128"; }
  return "INVALID";
}
static String hexOnly(const String& input) {
  String result;
  for (size_t i = 0; i < input.length(); ++i) {
    char c = toupper((unsigned char)input[i]);
    if (isxdigit((unsigned char)c)) result += c;
  }
  return result;
}
static void resetWatchTracks() {
  if (tracks) memset(tracks, 0, sizeof(TrackRecord) * MAX_DEVICES);
  nextId = 1;
  latestDeviceId = 0;
  latestLabel[0] = 0;
  latestMac[0] = 0;
}
static String safeRuleText(String s) {
  s.replace("\r", " "); s.replace("\n", " "); s.replace("\t", " ");
  s.replace("|", "/"); s.trim(); return s;
}
static bool validRule(WatchType type, String& id, String& label) {
  id.trim(); label=safeRuleText(label);
  if (label.length()==0 || label.length()>70) return false;
  if (type == WT_META) { id="META"; return true; }
  if (type == WT_NAME) return id.length()>=2 && id.length()<=40;
  if (type == WT_UUID128) { id=hexOnly(id); return id.length()==32; }
  if (id.startsWith("0x") || id.startsWith("0X")) id=id.substring(2);
  id=hexOnly(id);
  const unsigned expected=type==WT_OUI ? 6 : type==WT_MAC ? 12 : 4;
  return id.length()==expected;
}
static bool parseWatchType(String s, WatchType& t) {
  s.toUpperCase(); s.trim();
  if (s=="OUI" || s=="0") t=WT_OUI;
  else if (s=="MAC" || s=="1") t=WT_MAC;
  else if (s=="CID" || s=="2") t=WT_CID;
  else if (s=="SVC" || s=="3") t=WT_SVC;
  else if (s=="NAME" || s=="4") t=WT_NAME;
  else if (s=="META" || s=="5") t=WT_META;
  else if (s=="UUID128" || s=="SVC128" || s=="6") t=WT_UUID128;
  else return false;
  return true;
}
static bool addToRuleSet(WatchRule* dest, uint16_t& n, String t, String id, String label, uint8_t tier = TIER_MED) {
  WatchType type;
  if (!parseWatchType(t,type) || !validRule(type,id,label) || n>=MAX_WATCH_RULES) return false;
  for(unsigned i=0;i<n;i++)
    if(dest[i].type==type && dest[i].ident.equalsIgnoreCase(id)) return false;
  dest[n++] = {type,id,label,tier};
  return true;
}
// Built-in Detector Mode database from the user's GitHub repository:
// jheinrichk/oui-spy-unified-blue, master 0d67d145a5444b70a53061bb4ab00f0765cad245
// src/raw/detector.cpp: OUI Database vendor cards + Axon/Meta preset entries.
// 27 OUIs + 1 CID + 1 SVC + 1 Meta composite = 30, plus 4 Flock BLE
// and two upstream 16-bit Axon/TASER service UUIDs (FE6B, FE6C).
// Some OUIs are shared by different products; labels indicate possibilities,
// never definitive hardware identification. WiFi-only Flock fingerprints
// are NOT misrepresented as BLE detections in this firmware.
struct RepoWatchRule { const char* type; const char* id; const char* label; uint8_t tier; };
static const RepoWatchRule REPO_WATCHLIST[] = {
  {"OUI", "187F88", "Possible Ring doorbell, security camera or chime", TIER_MED},
  {"OUI", "242BD6", "Possible Ring doorbell, security camera or chime", TIER_MED},
  {"OUI", "343EA4", "Possible Ring doorbell, security camera or chime", TIER_MED},
  {"OUI", "54E019", "Possible Ring doorbell, security camera or chime", TIER_MED},
  {"OUI", "5C475E", "Possible Ring doorbell, security camera or chime", TIER_MED},
  {"OUI", "649A63", "Possible Ring doorbell, security camera or chime", TIER_MED},
  {"OUI", "90486C", "Possible Ring doorbell, security camera or chime", TIER_MED},
  {"OUI", "9C7613", "Possible Ring doorbell, security camera or chime", TIER_MED},
  {"OUI", "AC9FC3", "Possible Ring doorbell, security camera or chime", TIER_MED},
  {"OUI", "C4DBAD", "Possible Ring doorbell, security camera or chime", TIER_MED},
  {"OUI", "CC3BFB", "Possible Ring doorbell, security camera or chime", TIER_MED},
  {"OUI", "0025DF", "Possible Axon body camera or fleet device (IEEE OUI)", TIER_HIGH},
  {"CID", "034D", "Possible Axon body camera or TASER (manufacturer ID)", TIER_HIGH},
  {"SVC", "FC81", "Possible Axon device (advertised service UUID)", TIER_HIGH},
  {"META", "META", "Possible Ray-Ban or Oakley Meta smart glasses (composite)", TIER_HIGH},
  {"OUI", "B41E52", "Possible Flock Safety ALPR camera (IEEE OUI)", TIER_HIGH},
  {"OUI", "0C9AE6", "Possible DJI drone or related device", TIER_MED},
  {"OUI", "8C5823", "Possible DJI drone or related device", TIER_MED},
  {"OUI", "04A85A", "Possible DJI drone or related device", TIER_MED},
  {"OUI", "58B858", "Possible DJI drone or related device", TIER_MED},
  {"OUI", "E47A2C", "Possible DJI drone or related device", TIER_MED},
  {"OUI", "60601F", "Possible DJI drone or related device", TIER_MED},
  {"OUI", "481CB9", "Possible DJI drone or related device", TIER_MED},
  {"OUI", "34D262", "Possible DJI drone or related device", TIER_MED},
  {"OUI", "00121C", "Possible Parrot drone or related device", TIER_MED},
  {"OUI", "00267E", "Possible Parrot drone or related device", TIER_MED},
  {"OUI", "9003B7", "Possible Parrot drone or related device", TIER_MED},
  {"OUI", "903AE6", "Possible Parrot drone or related device", TIER_MED},
  {"OUI", "A0143D", "Possible Parrot drone or related device", TIER_MED},
  {"OUI", "381D14", "Possible Skydio drone or related device", TIER_MED},
};
static constexpr unsigned REPO_WATCHLIST_COUNT = sizeof(REPO_WATCHLIST)/sizeof(REPO_WATCHLIST[0]);
static_assert(REPO_WATCHLIST_COUNT == 30, "Expected 30 repository Detector Mode rules");
static unsigned mergeRepositoryRules(WatchRule* dest, uint16_t& n) {
  unsigned added = 0;
  for (const RepoWatchRule& rule : REPO_WATCHLIST) {
    if (addToRuleSet(dest, n, rule.type, rule.id, rule.label, rule.tier)) ++added;
  }
  return added;
}

// Additional BLE signatures from repository's Flock-You mode.
// NOT WiFi OUI fingerprints. These are part of the 34-rule Cloud build.
// WATCH FLOCK BLE MERGE remains available and is safely idempotent.
// XUNTONG 09C8 identifies the manufacturer only; NOT proof of Flock hardware.
static const RepoWatchRule FLOCK_BLE_EXTRA[] = {
  {"CID", "09C8", "XUNTONG manufacturer ID (NOT proof of Flock hardware)", TIER_LOW},
  {"NAME", "Penguin-", "Possible Flock Penguin battery", TIER_MED},
  {"NAME", "FS Ext Battery", "Possible Flock external battery", TIER_MED},
  {"UUID128", "E8CCBB38953246A89FE51814DF172E6F", "Possible Flock accessory GATT service", TIER_HIGH},
};
static constexpr unsigned FLOCK_BLE_EXTRA_COUNT = sizeof(FLOCK_BLE_EXTRA)/sizeof(FLOCK_BLE_EXTRA[0]);
static unsigned mergeFlockBleRules(WatchRule* dest, uint16_t& n) {
  unsigned added=0;
  for (const RepoWatchRule& r : FLOCK_BLE_EXTRA)
    if(addToRuleSet(dest,n,r.type,r.id,r.label,r.tier)) ++added;
  return added;
}


// Newly published upstream Axon/TASER service UUIDs (October 2026).
// https://github.com/colonelpanichacks/oui-spy-unified-blue/blob/9643165a3c6bebf610924955c4102ba0ffeeefbe/src/raw/detector.cpp
// Bluetooth SIG assigns both FE6B and FE6C to TASER International.
// These are BLE service IDs; they do not imply an exact hardware model.
static const RepoWatchRule AXON_UPSTREAM_EXTRA[] = {
  {"SVC", "FE6B", "Possible Axon or TASER device (FE6B service UUID)", TIER_HIGH},
  {"SVC", "FE6C", "Possible Axon or TASER device (FE6C service UUID)", TIER_HIGH},
};
static constexpr unsigned AXON_UPSTREAM_EXTRA_COUNT = sizeof(AXON_UPSTREAM_EXTRA)/sizeof(AXON_UPSTREAM_EXTRA[0]);
static unsigned mergeAxonUpstreamRules(WatchRule* dest, uint16_t& n) {
  unsigned added=0;
  for (const RepoWatchRule& r : AXON_UPSTREAM_EXTRA)
    if (addToRuleSet(dest,n,r.type,r.id,r.label,r.tier)) ++added;
  return added;
}

// BLE identifiers from the SquachWatch-CYD signature catalog (repository
// tree 3e9be6c, reviewed Nov 3 2026; identifier facts only, no code copied).
// Only rows that are genuinely BLE evidence are here; Wi-Fi OUIs/SSIDs, bare
// Apple CID 004C, bare Eddystone FEAA and broad "FS-"/"Flipper" names are
// deliberately excluded (payload validators cover FindMy, FMDN, FS-hex).
// A CID alone names a brand, not a product: LOW. Specific service UUIDs: MED,
// Raven/Flipper/Flock_Setup: HIGH. None of these claims a device model.
static const RepoWatchRule SQUACH_BLE_EXTRA[] = {
  {"SVC", "FD5A", "Possible Samsung SmartTag", TIER_MED},
  {"SVC", "FEED", "Possible Tile tracker", TIER_MED},
  {"SVC", "FEEC", "Possible Tile tracker", TIER_MED},
  {"SVC", "FD84", "Possible Tile tracker", TIER_MED},
  {"SVC", "FCB2", "DULT compatible tracker signal", TIER_MED},
  {"SVC", "FE33", "Possible Chipolo tracker", TIER_MED},
  {"SVC", "FE65", "Possible Chipolo tracker", TIER_MED},
  {"SVC", "FD5F", "Possible Ray-Ban Meta service", TIER_MED},
  {"SVC", "FEB7", "Possible Meta radio service", TIER_MED},
  {"SVC", "FEB8", "Possible Meta radio service", TIER_MED},
  {"SVC", "FE45", "Possible Snap radio service", TIER_MED},
  {"SVC", "3081", "Possible Flipper Zero service", TIER_HIGH},
  {"SVC", "3082", "Possible Flipper Zero service", TIER_HIGH},
  {"SVC", "3083", "Possible Flipper Zero service", TIER_HIGH},
  {"SVC", "FFFA", "Drone Remote ID broadcast (ASTM F3411)", TIER_MED},
  {"SVC", "3100", "Possible Raven gunshot sensor service", TIER_HIGH},
  {"SVC", "3200", "Possible Raven gunshot sensor service", TIER_HIGH},
  {"SVC", "3300", "Possible Raven gunshot sensor service", TIER_HIGH},
  {"SVC", "3400", "Possible Raven gunshot sensor service", TIER_HIGH},
  {"SVC", "3500", "Possible Raven gunshot sensor service", TIER_HIGH},
  {"NAME", "Pigvision", "Possible Flock accessory by name", TIER_MED},
  {"NAME", "Flock_Setup", "Possible Flock setup mode by name", TIER_HIGH},
  {"NAME", "BodyWorn", "Possible body camera by name", TIER_MED},
  {"NAME", "Axon", "Possible Axon device by name", TIER_MED},
  {"CID", "060C", "Vuzix Bluetooth manufacturer (brand only)", TIER_LOW},
  {"CID", "03C2", "Snap Bluetooth manufacturer (brand only)", TIER_LOW},
  {"CID", "01AB", "Meta Bluetooth manufacturer (brand only, not glasses)", TIER_LOW},
  {"CID", "08C3", "Chipolo manufacturer ID (brand only)", TIER_LOW},
};
static constexpr unsigned SQUACH_BLE_EXTRA_COUNT = sizeof(SQUACH_BLE_EXTRA)/sizeof(SQUACH_BLE_EXTRA[0]);
static_assert(SQUACH_BLE_EXTRA_COUNT == 28, "Expected 28 SquachWatch BLE rules");
static unsigned mergeSquachBleRules(WatchRule* dest, uint16_t& n) {
  unsigned added=0;
  for (const RepoWatchRule& r : SQUACH_BLE_EXTRA)
    if (addToRuleSet(dest,n,r.type,r.id,r.label,r.tier)) ++added;
  return added;
}

// Community review of Dec 20 2026: oui-spy-unified-blue upstream (commit
// 5b989c4, Dec 20 2026), lnxgod/friendorfoe (Dec 12 2026), flock-you BLE
// protocol notes and the Bluetooth SIG assigned numbers (company identifiers
// and member service UUIDs, fetched Dec 21 2026). Every identifier below was
// checked against the SIG registry; labels carry the category keyword.
// Axon note: Body 3/4 firmware 1.2619 (July 2026) and later randomize the
// Bluetooth address while talking to Signal and other Axon devices, so the
// 00:25:DF address block is seen less often; the 034D manufacturer ID and the
// FC81/FE6B/FE6C service UUIDs remain the Axon evidence.
static const RepoWatchRule COMMUNITY_2026_EXTRA[] = {
  {"NAME", "Axon Body", "Possible Axon Body camera by name", TIER_HIGH},
  {"NAME", "WGVISTA", "Possible Motorola WatchGuard Vista body camera", TIER_HIGH},
  {"CID", "04EC", "Motorola Solutions manufacturer ID (body camera or radio)", TIER_MED},
  {"SVC", "FD8E", "Possible Motorola Solutions body camera or radio (service UUID)", TIER_MED},
  {"SVC", "FE04", "Possible Motorola Solutions body camera or radio (FE04 service UUID)", TIER_MED},
  {"CID", "0E29", "Flipper Zero (Flipper Devices manufacturer ID)", TIER_HIGH},
  {"CID", "08AA", "Possible DJI drone or handheld (DJI manufacturer ID)", TIER_MED},
  {"CID", "2CA5", "Possible DJI drone (unregistered DJI manufacturer ID seen on air)", TIER_MED},
  {"CID", "09F3", "Possible HoverAir drone (Zero Zero manufacturer ID)", TIER_MED},
  {"SVC", "FD59", "Possible Samsung SmartTag (not yet registered)", TIER_MED},
  {"SVC", "FD69", "Possible Samsung SmartTag in lost mode", TIER_MED},
  {"SVC", "FD44", "Apple Find My service (pairing or Find My accessory)", TIER_LOW},
  {"CID", "03EE", "Cube tracker manufacturer ID (brand only)", TIER_LOW},
  {"CID", "0E45", "Filo tracker manufacturer ID (brand only)", TIER_LOW},
  {"CID", "058E", "Meta Platforms Technologies manufacturer ID (brand only)", TIER_LOW},
  {"CID", "0BC6", "TCL manufacturer ID (RayNeo glasses, brand only)", TIER_LOW},
  {"SVC", "FD3A", "Possible Verkada surveillance camera", TIER_MED},
  {"SVC", "FD3B", "Possible Verkada surveillance camera", TIER_MED},
  {"SVC", "FDA9", "Possible Rhombus surveillance camera", TIER_MED},
  {"CID", "075D", "Rhombus Systems manufacturer ID (surveillance cameras, brand only)", TIER_LOW},
  {"CID", "0D5B", "Axis Communications manufacturer ID (surveillance cameras, brand only)", TIER_LOW},
  {"CID", "0E25", "Hikvision manufacturer ID (surveillance cameras, brand only)", TIER_LOW},
};
static constexpr unsigned COMMUNITY_2026_EXTRA_COUNT = sizeof(COMMUNITY_2026_EXTRA)/sizeof(COMMUNITY_2026_EXTRA[0]);
static_assert(COMMUNITY_2026_EXTRA_COUNT == 22, "Expected 22 community rules (Dec 2026)");
static unsigned mergeCommunity2026Rules(WatchRule* dest, uint16_t& n) {
  unsigned added=0;
  for (const RepoWatchRule& r : COMMUNITY_2026_EXTRA)
    if (addToRuleSet(dest,n,r.type,r.id,r.label,r.tier)) ++added;
  return added;
}

static bool saveRules(const WatchRule* rules, uint16_t n);
// Full built-in watchlist: 30 fork Detector + 4 Flock BLE + 2 upstream Axon UUIDs + 28 SquachWatch BLE + 22 community (Dec 2026).
static constexpr unsigned BUILTIN_RULE_COUNT = REPO_WATCHLIST_COUNT + FLOCK_BLE_EXTRA_COUNT + AXON_UPSTREAM_EXTRA_COUNT + SQUACH_BLE_EXTRA_COUNT + COMMUNITY_2026_EXTRA_COUNT;
static_assert(BUILTIN_RULE_COUNT == 86, "Cloud firmware expects 86 built-in rules");
static unsigned mergeAllRepositoryRules(WatchRule* dest, uint16_t& n) {
  const unsigned a = mergeRepositoryRules(dest, n);
  const unsigned b = mergeFlockBleRules(dest, n);
  const unsigned c = mergeAxonUpstreamRules(dest, n);
  const unsigned d = mergeSquachBleRules(dest, n);
  return a + b + c + d + mergeCommunity2026Rules(dest, n);
}
// True when (type, ident) is one of the built-in rules. Built-ins are
// reloaded on every boot, so removing one over serial lasts until power cycle.
static bool isBuiltinRule(WatchType type, const String& ident) {
  auto scan = [&](const RepoWatchRule* list, unsigned n) {
    for (unsigned i = 0; i < n; ++i) {
      WatchType t; if (!parseWatchType(String(list[i].type), t) || t != type) continue;
      String id = list[i].id;
      if (type == WT_UUID128 || type == WT_OUI || type == WT_MAC || type == WT_CID || type == WT_SVC) id = hexOnly(id);
      if (ident.equalsIgnoreCase(id)) return true;
    }
    return false;
  };
  return scan(REPO_WATCHLIST, REPO_WATCHLIST_COUNT) ||
         scan(FLOCK_BLE_EXTRA, FLOCK_BLE_EXTRA_COUNT) ||
         scan(AXON_UPSTREAM_EXTRA, AXON_UPSTREAM_EXTRA_COUNT) ||
         scan(SQUACH_BLE_EXTRA, SQUACH_BLE_EXTRA_COUNT);
}

// NVS v4 compact blob avoids the 3-per-rule key overhead of the v0.3 storage.
// Transactional importer never modifies live rules until its commit succeeds.
static String packRules(const WatchRule* rules, uint16_t n) {
  String out="W10OUI4\n";
  for(unsigned i=0;i<n;i++){
    out += String((int)rules[i].type)+"\t"+rules[i].ident+"\t"+
      safeRuleText(rules[i].description)+"\n";
  }
  return out;
}
static bool saveRules(const WatchRule* rules, uint16_t n) {
  String packed=packRules(rules,n);
  if (packed.length()>13500 || !watchPrefs.begin("w10_watch", false)) {
    Serial.println("WATCH SAVE ERROR: NVS capacity/unavailable"); return false;
  }
  size_t wrote=watchPrefs.putBytes("rules_v4",packed.c_str(),packed.length()+1);
  watchPrefs.end();
  bool ok=wrote==packed.length()+1;
  Serial.printf("WATCH SAVE: %u rules, %u bytes (%s)\n",(unsigned)n,
    (unsigned)packed.length(),ok?"OK":"FAILED");
  return ok;
}
// Tolerant decoder: one malformed, invalid or duplicate line is skipped and
// counted, never a reason to discard the whole saved list. (v0.4.6 aborted the
// entire load on the first bad line, which left the device with zero rules.)
static bool loadPackedRules(const String& packed, unsigned& skipped) {
  skipped=0;
  if (!packed.startsWith("W10OUI4\n")) return false;
  uint16_t n=0; unsigned start=8;
  while(start<packed.length()) {
    int e=packed.indexOf('\n',start);
    String line = (e<0) ? packed.substring(start) : packed.substring(start,e);
    start = (e<0) ? packed.length() : (unsigned)e+1;
    if(line.endsWith("\r")) line.remove(line.length()-1);
    if(line.length()==0)continue;
    int a=line.indexOf('\t'),b=a<0 ? -1 : line.indexOf('\t',a+1);
    if(a<1||b<=a){++skipped;continue;}
    String type=line.substring(0,a),id=line.substring(a+1,b),label=line.substring(b+1);
    if (!addToRuleSet(importRules,n,type,id,label)) ++skipped;
  }
  // Decoded lines are appended to the live list; built-ins already present are
  // skipped by addToRuleSet's duplicate check, so only true custom rules add.
  for(unsigned i=0;i<n;i++) addToRuleSet(watchRules,watchCount,String((int)importRules[i].type),
                                         importRules[i].ident,importRules[i].description);
  return true;
}
// Plug-and-play: the built-in rules are live on every boot, before and
// independent of anything in NVS. Saved custom rules (WATCH ADD / IMPORT over
// USB) are appended afterwards. Nothing is written to NVS at boot, and no NVS
// state can leave the device with an empty list.
static void loadWatchlist() {
  watchCount=0;
  const unsigned builtins = mergeAllRepositoryRules(watchRules, watchCount);
  bool decoded=false; unsigned skipped=0;
  if(!watchPrefs.begin("w10_watch",true)){
    Serial.println("WATCH: NVS read unavailable; built-ins only");
  } else {
    size_t bytes=watchPrefs.getBytesLength("rules_v4");
    if(bytes>0 && bytes<=15000) {
      char* buf=(char*)malloc(bytes+1);
      if(buf) {
        memset(buf,0,bytes+1);
        if(watchPrefs.getBytes("rules_v4",buf,bytes)==bytes)
          decoded=loadPackedRules(String(buf),skipped);
        free(buf);
      }
      if(!decoded) Serial.println("WATCH: Cannot decode saved v4 list, attempting v0.3 recovery");
    }
    if(!decoded) {
      // Backward-compatible read of v0.3 per-rule keys, appended as custom rules.
      unsigned legacy=watchPrefs.getUShort("count",0);
      for(unsigned i=0;i<legacy && watchCount<MAX_WATCH_RULES;i++){
        String t="t"+String(i),a="i"+String(i),b="d"+String(i);
        uint8_t type=watchPrefs.getUChar(t.c_str(),255);
        if(type>WT_META) continue;
        String id=watchPrefs.getString(a.c_str(),"");
        String label=watchPrefs.getString(b.c_str(),"");
        addToRuleSet(watchRules,watchCount,String(type),id,label);
      }
    }
    watchPrefs.end();
  }
  if (watchPrefs.begin("w10_watch", true)) { validatorsEnabled = watchPrefs.getUChar("validators", 1) != 0; watchPrefs.end(); }
  customRuleCount = watchCount - builtins;
  Serial.printf("WATCH: %u built-in rules active, %u saved custom rules appended",
                builtins, (unsigned)customRuleCount);
  if (skipped) Serial.printf(", %u unreadable/duplicate saved lines skipped", skipped);
  Serial.println();
}
static bool saveWatchlist(){return saveRules(watchRules,watchCount);}
static bool addWatchRule(String t,String id,String label) {
  if(importingRules) return addToRuleSet(importRules,importCount,t,id,label);
  if(!addToRuleSet(watchRules,watchCount,t,id,label))return false;
  if(!saveWatchlist()) {--watchCount;return false;}
  resetWatchTracks();return true;
}
static unsigned applyPreset(const char* name){
  unsigned added=0;
  String p=name;p.toUpperCase();
  if(p=="AXON"){
    added+=addWatchRule("OUI","0025DF","Possible Axon device (IEEE OUI)");
    added+=addWatchRule("CID","034D","Possible Axon or TASER device (CID)");
    added+=addWatchRule("SVC","FC81","Possible Axon device (service UUID)");
    added+=addWatchRule("SVC","FE6B","Possible Axon or TASER (FE6B service UUID)");
    added+=addWatchRule("SVC","FE6C","Possible Axon or TASER (FE6C service UUID)");
  }else if(p=="META"){
    added+=addWatchRule("META","META","Possible Meta smart glasses");
  }
  return added;
}
static String aliasFor(const char* mac){
  String normalized=hexOnly(String(mac));
  for(unsigned i=0;i<aliasCount;i++)
    if(deviceAliases[i].mac.equalsIgnoreCase(normalized))return deviceAliases[i].label;
  return "";
}
static void loadAliases(){
  aliasCount=0;
  if(!watchPrefs.begin("w10_watch",true))return;
  size_t bytes=watchPrefs.getBytesLength("aliases_v4");
  if(bytes && bytes<5500){
    char* buffer=(char*)malloc(bytes+1);
    if(buffer){
      memset(buffer,0,bytes+1);
      if(watchPrefs.getBytes("aliases_v4",buffer,bytes)==bytes){
        String all(buffer);unsigned at=0;
        while(at<all.length() && aliasCount<MAX_ALIASES){
          int e=all.indexOf('\n',at);if(e<0)break;
          String row=all.substring(at,e);at=e+1;
          int split=row.indexOf('\t');if(split<1)continue;
          String mac=hexOnly(row.substring(0,split));
          if(mac.length()!=12)continue;
          deviceAliases[aliasCount++]={mac,row.substring(split+1)};
        }
      }
      free(buffer);
    }
  }
  watchPrefs.end();
}
static bool saveAliases(){
  String blob;
  for(unsigned i=0;i<aliasCount;i++)blob+=deviceAliases[i].mac+"\t"+safeRuleText(deviceAliases[i].label)+"\n";
  if(!watchPrefs.begin("w10_watch",false))return false;
  bool ok=watchPrefs.putBytes("aliases_v4",blob.c_str(),blob.length()+1)==blob.length()+1;
  watchPrefs.end();return ok;
}
static void copyAscii(char* out,size_t cap,const uint8_t* data,size_t n){
  if(!out||!cap)return;
  size_t count=min(n,cap-1);
  for(size_t i=0;i<count;i++){
    char c=(char)data[i];out[i]=(c>=32 && c<=126)?c:'_';
  }
  out[count]=0;
}
static void addUUID(AdvFields& f,uint16_t id){
  f.serviceId=id;
  for(uint8_t i=0;i<f.serviceCount;i++)if(f.serviceIds[i]==id)return;
  if(f.serviceCount<20)f.serviceIds[f.serviceCount++]=id;
  f.hasMetaService|=id==0xFD5F;
}
// BLE Sig-base UUID bytes as sent on air (128-bit little endian).
static bool sigBaseUUID16(const uint8_t* b,uint16_t& id){
  const uint8_t base[12]={0xFB,0x34,0x9B,0x5F,0x80,0,0,0x80,0,0x10,0,0};
  if(memcmp(b,base,12)!=0||b[14]!=0||b[15]!=0)return false;
  id=uint16_t(b[12])|(uint16_t(b[13])<<8);return true;
}
static void addUUID128(AdvFields& f, const uint8_t* data);
static void ridParse(AdvFields& f, const uint8_t* msg, unsigned avail);
static AdvFields decodePayload(const AdvRecord& r){
  AdvFields f;
  for(unsigned pos=0;pos<r.payloadLength;){
    uint8_t len=r.bytes[pos];if(!len)break;
    if((unsigned)len+pos+1>r.payloadLength){f.malformed=true;break;}
    uint8_t type=r.bytes[pos+1];const uint8_t* d=&r.bytes[pos+2];
    const unsigned n=len-1;
    if(type==0xFF && n>=2){
      f.companyId=uint16_t(d[0]) | (uint16_t(d[1])<<8);
      // Apple Find My network advertisement: 4C 00, type 0x12, length 0x19 (25 bytes follow).
      // Candidate only: AirTag, other Find My accessories and iPhones in that state share it.
      if(f.companyId==0x004C && n>=29 && d[2]==0x12 && d[3]==0x19) f.appleFindMy=true;
    }else if((type==0x08||type==0x09) && n){
      // Complete name takes precedence over shortened name if both supplied.
      if(type==0x09 || !f.hasName){copyAscii(f.name,sizeof(f.name),d,n);f.hasName=true;}
    }else if(type==0x02||type==0x03){
      for(unsigned i=0;i+1<n;i+=2)addUUID(f,uint16_t(d[i])|(uint16_t(d[i+1])<<8));
    }else if(type==0x04||type==0x05){
      for(unsigned i=0;i+3<n;i+=4)
        if(d[i+2]==0 && d[i+3]==0)addUUID(f,uint16_t(d[i])|(uint16_t(d[i+1])<<8));
    }else if(type==0x06||type==0x07){
      for(unsigned i=0;i+15<n;i+=16){uint16_t id;
        if(sigBaseUUID16(d+i,id))addUUID(f,id);
        addUUID128(f,d+i);}
    }else if(type==0x16 && n>=2){
      const uint16_t svc=uint16_t(d[0])|(uint16_t(d[1])<<8);
      addUUID(f,svc);
      // Google Find Hub (FMDN): Eddystone UUID FEAA with frame type 0x40/0x41 only.
      // Plain Eddystone UID/URL/TLM/EID beacons (0x00..0x30) are not trackers.
      if(svc==0xFEAA && n>=3 && (d[2]==0x40 || d[2]==0x41)) f.googleFmdn=true;
      // ASTM F3411 Remote ID: FFFA, application code 0x0D, counter, message(s).
      if(svc==0xFFFA && n>=4+25 && d[2]==0x0D) ridParse(f, d+4, n-4);
    }else if(type==0x21 && n>=16){
      uint16_t id;if(sigBaseUUID16(d,id))addUUID(f,id);
      addUUID128(f,d);
    }
    pos+=(unsigned)len+1;
  }
  // Axon body camera advertisement tag, forward or reversed byte order, anywhere in raw data.
  static const char* BWC="BWCDEVICE"; static const char* BWC_REV="ECIVEDCWB";
  for(unsigned i=0;i+9<=r.payloadLength && !f.axonBwcTag;i++)
    if(memcmp(r.bytes+i,BWC,9)==0 || memcmp(r.bytes+i,BWC_REV,9)==0) f.axonBwcTag=true;
  return f;
}
// Remote ID message decode: BASIC_ID (serial, UA type) and LOCATION (position,
// geodetic altitude); message packs are walked. Other message types are ignored.
// Broadcast fields are what the aircraft sends, not a verified position.
static void ridParseOne(AdvFields& f, const uint8_t* m) {
  const uint8_t type = m[0] >> 4;
  if (type == 0x0) {
    f.ridPresent = true;
    f.ridIdType = m[1] >> 4; f.ridUaType = m[1] & 0x0F;
    unsigned k = 0;
    for (unsigned i = 0; i < 20; ++i) { const char c = (char)m[2 + i]; if (c >= 32 && c <= 126) f.ridSerial[k++] = c; }
    f.ridSerial[k] = 0;
  } else if (type == 0x1) {
    f.ridPresent = true;
    const int32_t lat = (int32_t)((uint32_t)m[5] | ((uint32_t)m[6] << 8) | ((uint32_t)m[7] << 16) | ((uint32_t)m[8] << 24));
    const int32_t lon = (int32_t)((uint32_t)m[9] | ((uint32_t)m[10] << 8) | ((uint32_t)m[11] << 16) | ((uint32_t)m[12] << 24));
    if (lat != 0 || lon != 0) {
      f.ridHasLocation = true; f.ridLat = lat * 1e-7; f.ridLon = lon * 1e-7;
      const uint16_t geo = (uint16_t)(m[15] | (m[16] << 8));
      f.ridAltM = geo * 0.5f - 1000.0f;
    }
  }
}
static void ridParse(AdvFields& f, const uint8_t* msg, unsigned avail) {
  if (avail < 25) return;
  if ((msg[0] >> 4) == 0xF) {               // message pack: header + N x 25 bytes
    const unsigned size = msg[1], count = msg[2];
    if (size != 25) return;
    for (unsigned i = 0; i < count && i < 9 && 3 + (i + 1) * 25 <= avail; ++i) ridParseOne(f, msg + 3 + i * 25);
  } else ridParseOne(f, msg);
}
// Convert on-air 128-bit UUID (little endian) to canonical 32 hex digits.
static void addUUID128(AdvFields& f, const uint8_t* data) {
  char uuid[33];
  const char* hex="0123456789ABCDEF";
  for(unsigned i=0;i<16;i++) {
    uint8_t v=data[15-i];
    uuid[i*2]=hex[v>>4];uuid[i*2+1]=hex[v&15];
  }
  uuid[32]=0;
  for(uint8_t j=0;j<f.service128Count;j++)
    if(strcmp(f.service128[j],uuid)==0) return;
  if(f.service128Count<4) strlcpy(f.service128[f.service128Count++],uuid,33);
}

static bool containsIgnoreCase(const char* haystack,const char* needle){
  if(!haystack||!needle)return false;
  String s(haystack),n(needle);s.toLowerCase();n.toLowerCase();
  return s.indexOf(n)>=0;
}
static bool hasUUID(const AdvFields& f,uint16_t id){
  for(uint8_t i=0;i<f.serviceCount;i++)if(f.serviceIds[i]==id)return true;
  return false;
}
static SigMatch matchSignature(const AdvRecord& r,const AdvFields& f){
  // XIAO six filter types plus optional UUID128 Flock signature matching.
  // Never infer device model based on unmatched nearby/random identifiers.
  String mac=hexOnly(String(r.mac));
  int best=-1; SigMatch chosen;
  for(unsigned i=0;i<watchCount;i++){
    const WatchRule& w=watchRules[i];
    bool hit=false;int weight=0;
    const char* confidence="signature";
    switch(w.type){
      case WT_OUI:
        // XIAO matcher compares MAC prefix independent of address type.
        // Randomized/local addresses are *not* reliable IEEE vendor identities.
        hit=mac.startsWith(w.ident);weight=20;
        confidence=(r.addrType==0 && ((strtoul(mac.substring(0,2).c_str(),nullptr,16)&2)==0))
          ? "oui_prefix" : "address_prefix_unverified";
        break;
      case WT_MAC:hit=mac.equalsIgnoreCase(w.ident);weight=85;confidence="mac_address";break;
      case WT_CID:hit=f.companyId!=0xFFFF && f.companyId==
          (uint16_t)strtoul(w.ident.c_str(),nullptr,16);weight=45;confidence="company_id";break;
      case WT_SVC:hit=hasUUID(f,(uint16_t)strtoul(w.ident.c_str(),nullptr,16));
        weight=55;confidence="service_uuid";break;
      case WT_NAME:hit=f.hasName && containsIgnoreCase(f.name,w.ident.c_str());
        weight=70;confidence="device_name";break;
      case WT_UUID128:
        for(uint8_t j=0;j<f.service128Count;j++)
          if(w.ident.equals(f.service128[j])) {hit=true;break;}
        weight=75;confidence="service_uuid128";break;
      case WT_META:
        hit=(f.companyId==0x0D53 && f.hasMetaService) ||
          (f.hasName && (containsIgnoreCase(f.name,"ray-ban") ||
           containsIgnoreCase(f.name,"wayfarer") ||
           containsIgnoreCase(f.name,"oakley meta")));
        weight=100;confidence="composite_or_name";break;
    }
    if(!hit || weight<=best)continue;
    best=weight;
    bool axon=(w.type==WT_OUI&&w.ident=="0025DF") ||
      (w.type==WT_CID&&w.ident=="034D") ||
      (w.type==WT_SVC&&(w.ident=="FC81"||w.ident=="FE6B"||w.ident=="FE6C"));
    const bool raven=(w.type==WT_SVC && w.ident.startsWith("3") && w.ident.endsWith("00") && w.ident.length()==4);
    chosen={true,axon||raven||w.type==WT_META||(w.type==WT_UUID128),w.description,watchTypeName(w.type),w.ident,confidence,w.tier};
  }
  // Payload validators (built in, independent of the watchlist). Each takes
  // precedence only when it outweighs the rule match above.
  if (validatorsEnabled) {
    auto take = [&](int weight, bool priority, const char* label, const char* ident, const char* evidence, uint8_t tier) {
      if (weight <= best) return;
      best = weight;
      chosen = SigMatch{true, priority, String(label), "VALIDATOR", String(ident), evidence, tier};
    };
    if (f.axonBwcTag) take(90, true, "Axon body camera advertisement tag (BWCDEVICE)", "BWCDEVICE", "payload_tag", TIER_HIGH);
    if (f.hasName) {
      // "FS-" followed by 4..12 hex characters exactly (Flock accessory naming).
      const size_t len = strlen(f.name);
      if (len >= 7 && len <= 15 && strncmp(f.name, "FS-", 3) == 0) {
        bool hex = true; for (size_t i = 3; i < len; ++i) if (!isxdigit((unsigned char)f.name[i])) { hex = false; break; }
        if (hex) take(65, false, "Possible Flock accessory (FS-hex name)", "FS-hex", "name_pattern", TIER_MED);
      }
      // Exactly ten digits: possible Flock battery serial, weak evidence.
      if (len == 10) {
        bool digits = true; for (size_t i = 0; i < 10; ++i) if (!isdigit((unsigned char)f.name[i])) { digits = false; break; }
        if (digits) take(30, false, "Ten-digit name (possible Flock battery serial, weak)", "10-digit", "name_pattern", TIER_LOW);
      }
    }
    // Raven sensors expose GATT services at 0x3100, 0x3200 ... 0x3500 (exact
    // values are HIGH rules above). Community scanners treat the whole band as
    // Raven; here any other 16-bit UUID inside it is weak evidence only.
    for (uint8_t i = 0; i < f.serviceCount; ++i) {
      const uint16_t u = f.serviceIds[i];
      if (u > 0x3100 && u < 0x3500 && (u % 0x100) != 0) { take(40, false, "Service UUID in the Raven sensor range (0x3100-0x3500, weak)", "31xx-35xx", "service_range", TIER_LOW); break; }
    }
    if (f.appleFindMy) take(50, false, "Apple Find My network advertisement (AirTag or other Find My device)", "4C00-12-19", "payload_structure", TIER_MED);
    if (f.googleFmdn) take(55, false, "Google Find Hub tracker frame (FMDN)", "FEAA-40/41", "payload_structure", TIER_MED);
  }
  return chosen;
}
static bool mountFlash(bool allowFormat) {
  if (flashMounted) return true;
  flashMounted = LittleFS.begin(false);
  if (!flashMounted && allowFormat) {
    // Only reached at boot when the log partition has never been formatted (or
    // is unreadable). The partition holds nothing but this firmware's logs.
    Serial.println("FLASH: LittleFS not mounted; formatting the log partition once");
    if (LittleFS.format()) flashMounted = LittleFS.begin(false);
    Serial.println(flashMounted ? "FLASH: LittleFS formatted and mounted" : "FLASH: format failed");
  }
  if (!flashMounted) Serial.println("FLASH: LittleFS unavailable; USB NDJSON only");
  return flashMounted;
}
static size_t flashFreeBytes() {
  if (!flashMounted) return 0;
  const size_t total = LittleFS.totalBytes(), used = LittleFS.usedBytes();
  return total > used ? total - used : 0;
}
static void stopFlashLogging() {
  if (logFile) { logFile.flush(); logFile.close(); }
  flashLogging = false;
}
// Arms flash logging. The session file is created on the first logged line, so
// a power cycle without any detection leaves no empty file behind.
static bool startFlashLogging(bool allowFormat) {
  if (!mountFlash(allowFormat)) return false;
  if (!LittleFS.exists("/logs")) LittleFS.mkdir("/logs");
  ensureLogSpace();   // ring: frees the oldest sessions when the partition runs low
  if (flashFreeBytes() < FLASH_LOG_MIN_FREE) {
    flashFull = true;
    Serial.println("FLASH: log partition full (<64 KB free); LOG LIST / LOG DUMP to read, DATA CLEAR YES or FORMATFS YES to erase");
    return false;
  }
  char pathname[48] = {0};
  for (unsigned index = 1; index < 10000; ++index) {
    snprintf(pathname, sizeof(pathname), "/logs/session_%04u.jsonl", index);
    if (!LittleFS.exists(pathname)) break;
    pathname[0] = '\0';
  }
  if (!pathname[0]) { Serial.println("FLASH: no free log filename"); return false; }
  strlcpy(logFilename, pathname, sizeof(logFilename));
  flashLogging = true; flashFull = false;
  Serial.printf("FLASH LOG ARMED: %s (file created on first detection), %u KB free\n",
                pathname, (unsigned)(flashFreeBytes() / 1024));
  return true;
}
// Third TFT line: storage state, or the web page address once WiFi is up.
static String wifiScreenLine();   // defined with the web server below
static unsigned storageFreePercent() {
  // usedBytes() walks the filesystem, so the figure is refreshed every 20 s only.
  static unsigned cached = 0; static uint32_t cachedMs = 0; static bool have = false;
  if (!flashMounted) return 0;
  if (!have || (uint32_t)(millis() - cachedMs) > 20000u) {
    const size_t total = LittleFS.totalBytes();
    cached = total ? (unsigned)((uint64_t)flashFreeBytes() * 100u / total) : 0;
    cachedMs = millis(); have = true;
  }
  return cached;
}
static String storageStatusLine() {
  const String wifi = wifiScreenLine();
  // While WiFi is up the address line and the storage line alternate every 4 s.
  if (wifi.length() && ((millis() / 4000u) & 1u) == 0) return wifi;
  String s = flashLogging ? "LOG " + String(storageFreePercent()) + "% FREE" : flashFull ? "LOG FULL" : "LOG OFF";
  if (logWrapCount) s += ", OLDEST x" + String(logWrapCount) + " OVERWRITTEN";   // scrolls
  else if (!wifi.length()) s += " USB";
  return s;
}
// Emits JSON to USB always and to the LittleFS session file while armed.
static void emitLine(const String& line) {
  Serial.println(line);
  if (!flashLogging) return;
  if (++logLinesSinceCheck >= 32 || (uint32_t)(millis() - logSpaceCheckMs) > 60000u) {
    logLinesSinceCheck = 0; logSpaceCheckMs = millis();
    ensureLogSpace();
    if (flashFull) { stopFlashLogging(); Serial.println("{\"event\":\"error\",\"message\":\"Flash log full, logging disabled\"}"); return; }
  }
  if (!logFile) {
    logFile = LittleFS.open(logFilename, FILE_APPEND);
    if (!logFile) {
      flashLogging = false;
      Serial.println("{\"event\":\"error\",\"message\":\"Flash log open failed, logging disabled\"}");
      return;
    }
  }
  if (!logFile.println(line)) {
    stopFlashLogging();
    Serial.println("{\"event\":\"error\",\"message\":\"Flash write failed, logging disabled\"}");
    return;
  }
  logFile.flush(); // hits are rare; an immediate flush lets the web tail see them at once
}

static String asJsonString(const char* str) {
  String out = "\"";
  for (const unsigned char* p = (const unsigned char*)str; p && *p; ++p) {
    if (*p == '"' || *p == '\\') { out += '\\'; out += (char)*p; }
    else if (*p == '\n') out += "\\n";
    else if (*p == '\r') out += "\\r";
    else if (*p == '\t') out += "\\t";
    else if (*p < 32) out += '?';
    else out += (char)*p;
  }
  out += '"';
  return out;
}

static String rawHex(const AdvRecord& r) {
  static const char* HEX_DIGITS = "0123456789ABCDEF";
  String s;
  s.reserve((size_t)r.payloadLength * 2);
  for (unsigned i = 0; i < r.payloadLength; ++i) {
    s += HEX_DIGITS[r.bytes[i] >> 4];
    s += HEX_DIGITS[r.bytes[i] & 15];
  }
  return s;
}

static bool validFix() {
  return gps.location.isValid() && gps.location.age() < GPS_MAX_AGE_MS;
}

static void appendGps(String& out) {
  out += ",\"gps_fix\":";
  out += validFix() ? "true" : "false";
  if (validFix()) {
    out += ",\"lat\":" + String(gps.location.lat(), 7);
    out += ",\"lon\":" + String(gps.location.lng(), 7);
    out += ",\"gps_age_ms\":" + String(gps.location.age());
    if (gps.speed.isValid() && gps.speed.age() < GPS_MAX_AGE_MS) {
      // Retain km/h for backwards compatible analysis tools and add mph.
      out += ",\"speed_kmh\":" + String(gps.speed.kmph(), 2);
      out += ",\"speed_mph\":" + String(gps.speed.mph(), 2);
    }
    if (gps.course.isValid() && gps.course.age() < GPS_MAX_AGE_MS)
      out += ",\"heading_deg\":" + String(gps.course.deg(), 1);
    if (gps.hdop.isValid())
      out += ",\"hdop\":" + String(gps.hdop.hdop(), 2);
    if (gps.satellites.isValid())
      out += ",\"sats\":" + String(gps.satellites.value());
    if (gps.date.isValid() && gps.time.isValid() && gps.date.year() >= 2020) {
      char utc[28];
      snprintf(utc, sizeof(utc), "%04d-%02d-%02dT%02d:%02d:%02dZ",
        gps.date.year(), gps.date.month(), gps.date.day(),
        gps.time.hour(), gps.time.minute(), gps.time.second());
      out += ",\"utc\":" + asJsonString(utc);
    }
  }
}

// ---------------------------------------------------------------------
// Time and distance helpers for the identity memory.
// ---------------------------------------------------------------------
static uint32_t civilToEpoch(int y, int m, int d, int hh, int mi, int ss) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153u * (unsigned)(m + (m > 2 ? -3 : 9)) + 2u) / 5u + (unsigned)d - 1u;
  const unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
  const int64_t days = (int64_t)era * 146097 + (int64_t)doe - 719468;
  return (uint32_t)(days * 86400 + hh * 3600 + mi * 60 + ss);
}
static uint32_t gpsEpoch() {
  if (!(gps.date.isValid() && gps.time.isValid() && gps.date.year() >= 2020)) return 0;
  return civilToEpoch(gps.date.year(), gps.date.month(), gps.date.day(), gps.time.hour(), gps.time.minute(), gps.time.second());
}
// "2026-11-13T09:48:00Z" (or "2026-11-13 09:48:00") -> epoch; 0 when unreadable.
static uint32_t utcToEpoch(const String& iso) {
  if (iso.length() < 19) return 0;
  const char* c = iso.c_str();
  for (int i : {0, 1, 2, 3, 5, 6, 8, 9, 11, 12, 14, 15, 17, 18}) if (!isdigit((unsigned char)c[i])) return 0;
  const int y = atoi(String(c).substring(0, 4).c_str()), m = atoi(String(c).substring(5, 7).c_str()), d = atoi(String(c).substring(8, 10).c_str());
  const int hh = atoi(String(c).substring(11, 13).c_str()), mi = atoi(String(c).substring(14, 16).c_str()), ss = atoi(String(c).substring(17, 19).c_str());
  if (y < 2020 || m < 1 || m > 12 || d < 1 || d > 31 || hh > 23 || mi > 59 || ss > 60) return 0;
  return civilToEpoch(y, m, d, hh, mi, ss);
}
static String epochToUtc(uint32_t epoch) {
  if (!epoch) return String("");
  const int64_t z = (int64_t)(epoch / 86400) + 719468;
  const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = (unsigned)(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const int64_t y = (int64_t)yoe + era * 400;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  const unsigned d = doy - (153 * mp + 2) / 5 + 1;
  const unsigned m = mp < 10 ? mp + 3 : mp - 9;
  const uint32_t s = epoch % 86400;
  char buf[24];
  snprintf(buf, sizeof(buf), "%04lld-%02u-%02uT%02lu:%02lu:%02luZ", (long long)(y + (m <= 2)), m, d,
           (unsigned long)(s / 3600), (unsigned long)((s / 60) % 60), (unsigned long)(s % 60));
  return String(buf);
}
static float haversineM(float lat1, float lon1, float lat2, float lon2) {
  const float R = 6371000.0f, toRad = 3.14159265f / 180.0f;
  const float dLat = (lat2 - lat1) * toRad, dLon = (lon2 - lon1) * toRad;
  const float a = sinf(dLat / 2) * sinf(dLat / 2) + cosf(lat1 * toRad) * cosf(lat2 * toRad) * sinf(dLon / 2) * sinf(dLon / 2);
  return 2.0f * R * asinf(sqrtf(a > 1.0f ? 1.0f : a));
}
// A stable identity can be recognised again: public BLE address, random
// static address (top two bits 11), or a sub-GHz node/device id. Resolvable
// and non-resolvable private addresses rotate and are not remembered.
static bool identityIsUnique(const char* id, uint8_t addrType) {
  if (addrType == 0) return true;
  if (addrType == 2) return strncmp(id, "RF:", 3) != 0;
  if (!id || !isxdigit((unsigned char)id[0]) || !isxdigit((unsigned char)id[1])) return false;
  const int first = (int)strtol(String(id).substring(0, 2).c_str(), nullptr, 16);
  return (first & 0xC0) == 0xC0;
}
static void normalizeIdentity(String& id) {
  id.trim();
  if (id.length() == 17 && id.indexOf(':') == 2) id.toLowerCase();   // BLE addresses are logged lower-case
}

// ---------------------------------------------------------------------
// Identity memory: /devices.bin (header + records), loaded at boot, saved
// when changed, at most every KNOWN_SAVE_INTERVAL_MS.
// ---------------------------------------------------------------------
static KnownDev* knownFind(const char* id) {
  for (unsigned i = 0; i < knownCount; ++i)
    if ((known[i].flags & KNOWN_USED) && strncmp(known[i].id, id, sizeof(known[i].id) - 1) == 0) return &known[i];
  return nullptr;
}
static KnownDev* knownAdd(const char* id, uint8_t cat) {
  KnownDev* slot = nullptr;
  if (knownCount < KNOWN_MAX) slot = &known[knownCount++];
  else {
    // Evict the least interesting entry: no label, fewest reports, oldest.
    for (unsigned i = 0; i < knownCount; ++i) {
      KnownDev& k = known[i];
      if (k.label[0]) continue;
      if (!slot || k.count < slot->count || (k.count == slot->count && k.lastEpoch < slot->lastEpoch)) slot = &k;
    }
    if (!slot) return nullptr;
    ++knownEvictions;
  }
  memset(slot, 0, sizeof(*slot));
  strlcpy(slot->id, id, sizeof(slot->id));
  slot->cat = cat; slot->flags = KNOWN_USED;
  knownDirty = true;
  return slot;
}
static bool knownLoad() {
  knownCount = 0; knownLoaded = false;
  if (!flashMounted || !LittleFS.exists(KNOWN_PATH)) { knownLoaded = flashMounted; return false; }
  File f = LittleFS.open(KNOWN_PATH, FILE_READ);
  if (!f) return false;
  uint32_t magic = 0; uint16_t version = 0, count = 0;
  const bool headerOk = f.read((uint8_t*)&magic, 4) == 4 && f.read((uint8_t*)&version, 2) == 2 && f.read((uint8_t*)&count, 2) == 2 &&
                        magic == KNOWN_MAGIC && version == KNOWN_VERSION && count <= KNOWN_MAX;
  if (headerOk) {
    for (uint16_t i = 0; i < count; ++i) {
      KnownDev k;
      if (f.read((uint8_t*)&k, sizeof(k)) != sizeof(k)) break;
      if (!(k.flags & KNOWN_USED)) continue;
      k.lastUptimeMs = 0;                 // from a previous power session
      k.id[sizeof(k.id) - 1] = 0; k.label[sizeof(k.label) - 1] = 0;
      known[knownCount++] = k;
    }
  }
  f.close();
  knownLoaded = true;
  if (!headerOk) Serial.println("DEVICES: /devices.bin unreadable, starting a new identity memory");
  return headerOk;
}
static bool knownSave() {
  if (!flashMounted) return false;
  File f = LittleFS.open(KNOWN_PATH, FILE_WRITE);
  if (!f) return false;
  uint16_t count = 0;
  for (unsigned i = 0; i < knownCount; ++i) if (known[i].flags & KNOWN_USED) ++count;
  f.write((const uint8_t*)&KNOWN_MAGIC, 4); f.write((const uint8_t*)&KNOWN_VERSION, 2); f.write((const uint8_t*)&count, 2);
  for (unsigned i = 0; i < knownCount; ++i) if (known[i].flags & KNOWN_USED) f.write((const uint8_t*)&known[i], sizeof(KnownDev));
  f.close();
  knownDirty = false; knownLastSaveMs = millis(); ++knownSaves;
  return true;
}
static void knownService(uint32_t now) {
  if (knownDirty && flashMounted && (uint32_t)(now - knownLastSaveMs) >= KNOWN_SAVE_INTERVAL_MS) knownSave();
}
static const char* repeatKindName(uint8_t k) {
  return k == REP_SOON ? "soon" : k == REP_LATER ? "later" : k == REP_ELSEWHERE ? "elsewhere" : "first";
}
static String labelFor(const char* id) {
  const KnownDev* k = knownFind(id);
  if (k && k->label[0]) return String(k->label);
  return aliasFor(id);
}
static bool setKnownLabel(const char* id, const char* label, uint8_t cat) {
  KnownDev* k = knownFind(id);
  if (!k) {
    if (!label[0]) return false;
    k = knownAdd(id, cat);
    if (!k) return false;
  }
  strlcpy(k->label, label, sizeof(k->label));
  knownDirty = true;
  knownSave();
  return true;
}
// History import (0.4.23): the companion on the PC or car unit holds every
// session ever copied, including the ones the W10 has since replaced. It can
// push each stable identity back with its lifetime count, first/last time
// and last place, so the next sighting is announced as the repeat it is
// ("RPT x6 LATER") and the map shows the remembered count. Counts only grow,
// times only widen; a label is applied when given. Saved by knownService.
static bool knownSeed(const char* id, uint8_t cat, uint16_t count, uint32_t firstEpoch, uint32_t lastEpoch,
                      bool hasPos, float lat, float lon, const char* label) {
  KnownDev* k = knownFind(id);
  if (!k) { k = knownAdd(id, cat); if (!k) return false; }
  if (count > k->count) { k->count = count; k->cat = cat; }
  if (firstEpoch && (!k->firstEpoch || firstEpoch < k->firstEpoch)) k->firstEpoch = firstEpoch;
  if (lastEpoch && lastEpoch > k->lastEpoch) {
    k->lastEpoch = lastEpoch;
    if (hasPos) { k->lastLat = lat; k->lastLon = lon; k->flags |= KNOWN_HASPOS; }
  } else if (hasPos && !(k->flags & KNOWN_HASPOS)) { k->lastLat = lat; k->lastLon = lon; k->flags |= KNOWN_HASPOS; }
  if (label && label[0]) strlcpy(k->label, label, sizeof(k->label));
  k->lastUptimeMs = 0;   // imported history: a sighting this power-up counts as LATER
  knownDirty = true;
  return true;
}
static uint8_t catByKey(const String& key) {
  for (unsigned i = 0; i < CAT_COUNT; ++i) if (key.equalsIgnoreCase(CATS[i].key) || key.equalsIgnoreCase(CATS[i].name)) return (uint8_t)i;
  return CAT_OTHER;
}
// Classifies a report against the identity memory and updates it. Called
// once per report (not per packet) by the BLE and sub-GHz paths.
static ReportInfo identityReport(const char* id, uint8_t addrType, uint8_t cat, uint32_t sessionHits) {
  ReportInfo info = {};
  info.unique = identityIsUnique(id, addrType);
  const uint32_t nowEpoch = gpsEpoch();
  const bool fix = validFix();
  const float lat = fix ? (float)gps.location.lat() : 0.0f, lon = fix ? (float)gps.location.lng() : 0.0f;
  KnownDev* k = nullptr;
  if (info.unique) { k = knownFind(id); if (!k) k = knownAdd(id, cat); }
  if (k) {
    if (k->count > 0) {
      if (fix && (k->flags & KNOWN_HASPOS)) info.distM = haversineM(k->lastLat, k->lastLon, lat, lon);
      if (nowEpoch && k->lastEpoch && nowEpoch > k->lastEpoch) info.gapS = nowEpoch - k->lastEpoch;
      if (info.distM >= REPEAT_ELSEWHERE_M) info.kind = REP_ELSEWHERE;
      else if (info.gapS >= REPEAT_LATER_S || k->lastUptimeMs == 0) info.kind = REP_LATER;
      else info.kind = REP_SOON;
    } else info.kind = REP_FIRST;
    if (k->count < 65535) ++k->count;
    k->cat = cat;
    if (nowEpoch) { if (!k->firstEpoch) k->firstEpoch = nowEpoch; k->lastEpoch = nowEpoch; }
    if (fix) { k->lastLat = lat; k->lastLon = lon; k->flags |= KNOWN_HASPOS; }
    k->lastUptimeMs = millis() ? millis() : 1;
    info.total = k->count;
    strlcpy(info.label, k->label, sizeof(info.label));
    knownDirty = true;
  } else {
    info.kind = sessionHits > 1 ? REP_SOON : REP_FIRST;
    info.total = sessionHits;
  }
  if (!info.label[0]) { const String a = aliasFor(id); strlcpy(info.label, a.c_str(), sizeof(info.label)); }
  if ((catQuietMask >> cat) & 1u) info.quiet = !(info.unique && (info.kind == REP_LATER || info.kind == REP_ELSEWHERE));
  return info;
}
static void appendReportInfo(String& line, const ReportInfo& info, uint32_t firstEpoch) {
  line += ",\"unique_id\":" + String(info.unique ? "true" : "false");
  line += ",\"total\":" + String(info.total);
  line += ",\"repeat_kind\":" + asJsonString(repeatKindName(info.kind));
  if (info.gapS) line += ",\"last_gap_s\":" + String(info.gapS);
  if (info.distM > 0.0f) line += ",\"last_dist_m\":" + String(info.distM, 0);
  if (info.label[0]) line += ",\"label\":" + asJsonString(info.label);
  if (info.quiet) line += ",\"quiet\":true";
  if (firstEpoch) line += ",\"first_seen\":" + asJsonString(epochToUtc(firstEpoch).c_str());
}
static uint32_t knownFirstEpoch(const char* id) { const KnownDev* k = knownFind(id); return k ? k->firstEpoch : 0; }

// ---------------------------------------------------------------------
// Log ring. Below LOG_RING_LOW free the oldest session files (never the
// running one) are deleted until LOG_RING_HIGH is free. The count of
// deleted files persists in NVS until DATA CLEAR.
// ---------------------------------------------------------------------
static void saveLogWrapCount() {
  if (!watchPrefs.begin("w10_watch", false)) return;
  watchPrefs.putUShort("log_wrap", logWrapCount);
  watchPrefs.end();
}
static void ensureLogSpace() {
  if (!flashMounted) return;
  size_t freeB = flashFreeBytes();
  if (freeB >= LOG_RING_LOW) { flashFull = false; return; }
  bool removedAny = false;
  while (freeB < LOG_RING_HIGH) {
    char oldest[48] = ""; unsigned best = 0xFFFFFFFFu;
    File dir = LittleFS.open("/logs");
    if (!dir) break;
    File e = dir.openNextFile();
    while (e) {
      unsigned idx = 0;
      if (sscanf(e.name(), "session_%u.jsonl", &idx) == 1 && strcmp(e.path(), logFilename) != 0 && idx < best) {
        best = idx; strlcpy(oldest, e.path(), sizeof(oldest));
      }
      e = dir.openNextFile();
    }
    if (!oldest[0]) break;
    if (!LittleFS.remove(oldest)) break;
    removedAny = true; ++logWrapCount;
    Serial.printf("{\"event\":\"log_wrap\",\"removed\":%s,\"total_removed\":%u}\n", asJsonString(oldest).c_str(), (unsigned)logWrapCount);
    freeB = flashFreeBytes();
  }
  if (removedAny) saveLogWrapCount();
  flashFull = freeB < FLASH_LOG_MIN_FREE;
}

static TrackRecord* findTrack(const AdvRecord& r) {
  for (unsigned i = 0; i < MAX_DEVICES; ++i) {
    TrackRecord& t = tracks[i];
    if (t.used && t.addrType == r.addrType && strcmp(t.mac, r.mac) == 0) return &t;
  }
  return nullptr;
}
static TrackRecord* getTrack(const AdvRecord& r) {
  TrackRecord* oldest = &tracks[0];
  for (unsigned i = 0; i < MAX_DEVICES; ++i) {
    TrackRecord& t = tracks[i];
    if (t.used && t.addrType == r.addrType && strcmp(t.mac, r.mac) == 0)
      return &t;
    if (!t.used) { oldest = &t; break; }
    if (t.lastSeen < oldest->lastSeen) oldest = &t;
  }
  if (oldest->used) ++tableEvictions;
  *oldest = {};
  oldest->used = true;
  strlcpy(oldest->mac, r.mac, sizeof(oldest->mac));
  oldest->addrType = r.addrType;
  oldest->id = nextId++;
  oldest->minRssi = r.rssi;
  oldest->maxRssi = r.rssi;
  return oldest;
}

// NimBLE 2.x active-scan delivery (verified against NimBLE-Arduino 2.5.1 NimBLEScan.cpp):
//   onDiscovered : every advertisement, immediately (duplicates enabled).
//   onResult     : scannable advertisers only after their SCAN_RSP arrives, or
//                  after the scan response timer, or at scan end. The timer is
//                  re-armed by every repeated advertisement, so a fast advertiser
//                  that never answers scan requests reaches onResult only at scan
//                  end. Matching therefore runs on onDiscovered (advertisement
//                  data, including the MAC for OUI rules, is complete there) and
//                  onResult only contributes records that add scan response data.
class AdvertisementCallbacks : public NimBLEScanCallbacks {
  static void enqueue(const NimBLEAdvertisedDevice* dev, bool scanRsp) {
    if (!bleQueue) return;
    AdvRecord r = {};
    auto mac = dev->getAddress().toString();
    strlcpy(r.mac, mac.c_str(), sizeof(r.mac));
    r.rssi = (int8_t)dev->getRSSI();
    r.addrType = dev->getAddress().getType();
    r.timeMs = millis();
    r.scanRsp = scanRsp;
    const auto& payload = dev->getPayload();
    r.payloadLength = (uint8_t)min((size_t)BLE_RAW_MAX, payload.size());
    r.truncated = payload.size() > BLE_RAW_MAX;
    if (r.payloadLength) memcpy(r.bytes, payload.data(), r.payloadLength);
    else __atomic_fetch_add(&scanEmptyPackets,1,__ATOMIC_RELAXED);
    if (xQueueSend(bleQueue, &r, 0) != pdTRUE) __atomic_fetch_add(&droppedQueue, 1, __ATOMIC_RELAXED);
  }
public:
  void onDiscovered(const NimBLEAdvertisedDevice* dev) override {
    __atomic_fetch_add(&scanDiscoveredCount,1,__ATOMIC_RELAXED);
    enqueue(dev, false);
  }
  void onResult(const NimBLEAdvertisedDevice* dev) override {
    __atomic_fetch_add(&scanCallbackCount,1,__ATOMIC_RELAXED);
    // Advertisement-only completions (passive, non-scannable, timeout, scan end)
    // were already queued by onDiscovered. Only scan response data is new here.
    if (dev->getPayload().size() <= dev->getAdvLength()) return;
    __atomic_fetch_add(&scanRspQueued,1,__ATOMIC_RELAXED);
    enqueue(dev, true);
  }
  void onScanEnd(const NimBLEScanResults& results, int reason) override {
    (void)results; (void)reason;
    __atomic_fetch_add(&scanEndEvents,1,__ATOMIC_RELAXED);
    // A refused restart (busy radio during WiFi traffic) must not end scanning
    // for good: flag it and let loop()'s watchdog retry.
    if (bleQuietActive) return; // stopped on purpose for a WiFi handshake; loop() resumes it
    if (bleScanner && !bleScanner->start(BLE_SCAN_CYCLE_MS, false, true)) {
      __atomic_fetch_add(&scanRestartFailures,1,__ATOMIC_RELAXED);
      scanRestartPending = true;
    }
  }
};
static AdvertisementCallbacks advertisementCallbacks;

static uint16_t colorBrightness(uint16_t c, uint8_t strengthPercent);
// Hit bar storage (ring of the last HIT_BAR_W events) and category colors.
static void addHitSegment(uint16_t color) {
  if (hitBarCount < (unsigned)HIT_BAR_W) {
    hitBarColors[(hitBarHead + hitBarCount) % HIT_BAR_W] = color; ++hitBarCount;
  } else {
    hitBarColors[hitBarHead] = color; hitBarHead = (hitBarHead + 1) % HIT_BAR_W;
  }
  ++hitBarVersion;
}
static uint16_t hitBarSegment(unsigned i) { return hitBarColors[(hitBarHead + i) % HIT_BAR_W]; }
// Label -> category. Order matters: specific vendors first, "Ring" last because
// it is a substring of other words.
static uint8_t categoryOf(const char* label) {
  if (containsIgnoreCase(label, "Axon") || containsIgnoreCase(label, "TASER") || containsIgnoreCase(label, "BodyWorn") ||
      containsIgnoreCase(label, "BWCDEVICE") || containsIgnoreCase(label, "body camera")) return CAT_AXON;
  if (containsIgnoreCase(label, "Flock") || containsIgnoreCase(label, "XUNTONG") || containsIgnoreCase(label, "Penguin") ||
      containsIgnoreCase(label, "FS Ext") || containsIgnoreCase(label, "FS-hex") || containsIgnoreCase(label, "Pigvision")) return CAT_FLOCK;
  if (containsIgnoreCase(label, "Raven") || containsIgnoreCase(label, "gunshot")) return CAT_RAVEN;
  if (containsIgnoreCase(label, "DJI") || containsIgnoreCase(label, "Parrot") || containsIgnoreCase(label, "Skydio") ||
      containsIgnoreCase(label, "Remote ID") || containsIgnoreCase(label, "drone")) return CAT_DRONE;
  if (containsIgnoreCase(label, "Tile") || containsIgnoreCase(label, "Chipolo") || containsIgnoreCase(label, "SmartTag") ||
      containsIgnoreCase(label, "Find My") || containsIgnoreCase(label, "Find Hub") || containsIgnoreCase(label, "tracker") ||
      containsIgnoreCase(label, "DULT")) return CAT_TRACKER;
  if (containsIgnoreCase(label, "Meta") || containsIgnoreCase(label, "Ray-Ban") || containsIgnoreCase(label, "Snap") ||
      containsIgnoreCase(label, "Vuzix") || containsIgnoreCase(label, "glasses")) return CAT_GLASSES;
  if (containsIgnoreCase(label, "Flipper")) return CAT_FLIPPER;
  if (containsIgnoreCase(label, "Meshtastic") || containsIgnoreCase(label, "LoRaWAN") || containsIgnoreCase(label, "LoRa ")) return CAT_LORA;
  if (containsIgnoreCase(label, "radio keyed")) return CAT_RADIO;
  if (containsIgnoreCase(label, "Ring")) return CAT_RING;
  return CAT_OTHER;
}
static uint8_t catMode(uint8_t cat) { return (uint8_t)((catModes >> (2 * cat)) & 3u); }
static void setCatMode(uint8_t cat, uint8_t mode) {
  if (cat >= CAT_COUNT) return;
  catModes = (catModes & ~(3u << (2 * cat))) | ((uint32_t)(mode & 3u) << (2 * cat));
}
static const char* catModeName(uint8_t mode) {
  return mode == CAT_BOTH ? "SHOW+REC" : mode == CAT_SHOW ? "SHOW" : mode == CAT_REC ? "REC" : "OFF";
}
static uint16_t catColor(uint8_t cat) { return CATS[cat < CAT_COUNT ? cat : CAT_OTHER].color; }
static uint16_t categoryColor(const char* label, bool priority) {
  const uint8_t cat = categoryOf(label);
  if (cat == CAT_OTHER) return priority ? UI_WHITE : UI_AMBER;
  return catColor(cat);
}
static void loadSelection() {
  catModes = CAT_MODES_DEFAULT; catFlashMask = CAT_FLASH_DEFAULT; catQuietMask = CAT_QUIET_DEFAULT;
  if (!watchPrefs.begin("w10_watch", true)) return;
  // Keys carry the policy version: older selections (cat_modes, cat_modes2)
  // are not read, so the 0.4.21 defaults (RADIO off, quiet trackers) apply once.
  catModes = watchPrefs.getUInt("cat_modes3", CAT_MODES_DEFAULT) & 0x3FFFFFu;
  catFlashMask = (uint16_t)(watchPrefs.getUShort("cat_flash3", CAT_FLASH_DEFAULT) & 0x7FFu);
  catQuietMask = (uint16_t)(watchPrefs.getUShort("cat_quiet", CAT_QUIET_DEFAULT) & 0x7FFu);
  watchPrefs.end();
}
static bool saveSelection() {
  if (!watchPrefs.begin("w10_watch", false)) return false;
  const bool ok = watchPrefs.putUInt("cat_modes3", catModes) == 4 && watchPrefs.putUShort("cat_flash3", catFlashMask) == 2 &&
                  watchPrefs.putUShort("cat_quiet", catQuietMask) == 2;
  watchPrefs.end();
  return ok;
}
static void startFlash(uint16_t color);   // screen flash (UI section below)
// BLE scan window policy and stall watchdog.
static void applyScanWindow(bool wifiOn) {
  bleScanWindowMs = !wifiOn ? BLE_SCAN_WINDOW_FULL_MS : (wifiStaSsid.length() ? BLE_SCAN_WINDOW_COEX_MS : BLE_SCAN_WINDOW_AP_MS);
  if (!bleScanner) return;
  bleScanner->setInterval(BLE_SCAN_INTERVAL_MS);
  bleScanner->setWindow(bleScanWindowMs);
}
static bool scanAlive(uint32_t now) { return (uint32_t)(now - scanLastAliveMs) < BLE_SCAN_STALL_MS; }
// Pause/resume BLE scanning around WiFi handshakes. Called every loop pass.
static void bleQuietService(uint32_t now) {
  if (!bleScanner) return;
  const bool quiet = (int32_t)(bleQuietUntilMs - now) > 0;
  if (quiet && !bleQuietActive) {
    bleQuietActive = true;
    bleScanner->stop();
    ++bleQuietEvents;
  } else if (!quiet && bleQuietActive) {
    bleQuietActive = false;
    bleScanner->start(BLE_SCAN_CYCLE_MS, false, true);
    scanLastAliveMs = now; // do not count the pause as a stall
  }
}
static void scanWatchdog(uint32_t now) {
  static uint32_t lastCheckMs = 0;
  if (now - lastCheckMs < 1000) return;
  lastCheckMs = now;
  const uint32_t discovered = scanDiscoveredCount;
  if (discovered != scanLastDiscoveredSeen) { scanLastDiscoveredSeen = discovered; scanLastAliveMs = now; }
  if (!bleScanner || bleQuietActive) return;
  static uint8_t idleObservations = 0;
  idleObservations = bleScanner->isScanning() ? 0 : (uint8_t)min(idleObservations + 1, 10);
  if (scanRestartPending || idleObservations >= 2) {
    if (bleScanner->start(BLE_SCAN_CYCLE_MS, false, true)) {
      idleObservations = 0;
      scanRestartPending = false;
      ++scanWatchdogRestarts;
      Serial.println("{\"event\":\"scan_restart\",\"reason\":\"watchdog\"}");
    }
  }
}

// Placed after every type declaration on purpose: the Arduino IDE inserts
// its generated prototypes at the first free function in the file.
// Aggregate RF survey for SCAN TOP: which vendor prefixes, company IDs, service
// UUIDs and names are present, by count. Keys only, never full addresses or
// payloads. OUI and CID are counted once per advertisement (adv-only records);
// names and UUIDs also from scan responses, where they usually live.
static void surveyBump(SurveyEntry* table, unsigned& n, uint32_t key) {
  for (unsigned i = 0; i < n; ++i) if (table[i].key == key) { ++table[i].count; return; }
  if (n < SURVEY_SLOTS) { table[n].key = key; table[n].count = 1; ++n; } else ++surveyOverflow;
}
static void surveyBumpName(const char* name) {
  if (!name || !name[0]) return;
  for (unsigned i = 0; i < surveyNameCount; ++i)
    if (strncmp(surveyNames[i].name, name, sizeof(surveyNames[i].name) - 1) == 0) { ++surveyNames[i].count; return; }
  if (surveyNameCount < SURVEY_NAME_SLOTS) {
    strlcpy(surveyNames[surveyNameCount].name, name, sizeof(surveyNames[0].name));
    surveyNames[surveyNameCount].count = 1; ++surveyNameCount;
  } else ++surveyOverflow;
}
static void surveyReset() {
  surveyOuiCount = surveyCidCount = surveyUuidCount = surveyNameCount = 0;
  surveyPublicAdv = surveyRandomAdv = surveyOverflow = 0;
}

static void processBle(const AdvRecord& r) {
  ++scanPackets;
  AdvFields fields = decodePayload(r);
  if(r.truncated) ++qaTruncated;
  if(fields.malformed) ++qaMalformed;
  if(fields.hasName) ++qaNameFields;
  if(fields.companyId!=0xFFFF) ++qaCompanyFields;
  if(fields.serviceCount || fields.service128Count) ++qaServiceFields;
  SigMatch sig = matchSignature(r, fields);
  if(sig.matched) {
    for(unsigned k=0;k<7;k++) if(strcmp(sig.method,watchTypeName((WatchType)k))==0) {
      ++qaMatchTypes[k];break;
    }
  }
  if (!r.scanRsp) {
    // Public, globally administered address: first octet bit 1 clear.
    const bool publicAddr = (r.addrType == 0) &&
                            (((unsigned)strtoul(String(r.mac).substring(0, 2).c_str(), nullptr, 16) & 2) == 0);
    if (publicAddr) {
      ++surveyPublicAdv;
      surveyBump(surveyOui, surveyOuiCount, (uint32_t)strtoul(hexOnly(String(r.mac)).substring(0, 6).c_str(), nullptr, 16));
    } else ++surveyRandomAdv;
    if (fields.companyId != 0xFFFF) surveyBump(surveyCid, surveyCidCount, fields.companyId);
  }
  for (uint8_t i = 0; i < fields.serviceCount; ++i) surveyBump(surveyUuid, surveyUuidCount, fields.serviceIds[i]);
  if (fields.hasName) surveyBumpName(fields.name);
  if (!sig.matched) { ++unmatchedPackets; return; }

  // Operator selection: an OFF category is dropped before tracking.
  const uint8_t cat = categoryOf(sig.label.c_str());
  const uint8_t mode = catMode(cat);
  if (mode == 0) { ++selectionFiltered; return; }
  const bool show = (mode & CAT_SHOW) != 0, rec = (mode & CAT_REC) != 0;

  // A scan response record completes a sighting whose advertisement record was
  // already counted (same device, within SCAN_RSP_MERGE_MS). It is never a second
  // hit. It only matters when the extra data selected a different rule, in which
  // case the label is upgraded and one report line marked scan_response is emitted.
  bool upgrade = false;
  if (r.scanRsp) {
    TrackRecord* existing = findTrack(r);
    if (existing && existing->hits > 0 &&
        (uint32_t)(r.timeMs - existing->lastSeen) <= SCAN_RSP_MERGE_MS) {
      ++scanRspMerged;
      existing->recentRssi = r.rssi;
      existing->minRssi = min(existing->minRssi, r.rssi);
      existing->maxRssi = max(existing->maxRssi, r.rssi);
      if (strcmp(existing->method, sig.method) == 0 &&
          sig.identifier.equals(existing->identifier)) return;
      upgrade = true;
    }
  }

  // Tracking, labeling, serialization and logging only occur AFTER matching.
  TrackRecord* t = getTrack(r);
  bool report = false, firstReport = false;
  if (!upgrade) {
    ++t->packets;
    if (t->packets > 1 && (uint32_t)(r.timeMs - t->lastSeen) > WATCH_TIMEOUT_MS) {
      t->continuousStart = r.timeMs;
      t->presenceEscalated = false;
    }
    if (t->packets == 1) t->continuousStart = r.timeMs;
    t->minRssi = min(t->minRssi, r.rssi);
    t->maxRssi = max(t->maxRssi, r.rssi);
    // Repeat rule: the first sighting is a report; after that one report per
    // REPEAT_REPORT_MIN_MS. Everything a report does (count, bar, sound, flash,
    // screen, JSON line) is skipped inside the window.
    firstReport = (t->hits == 0);
    report = firstReport || (uint32_t)(r.timeMs - t->lastReported) >= REPEAT_REPORT_MIN_MS;
    if (report) {
      ++t->hits;
      t->lastReported = r.timeMs;
    } else ++duplicateSuppressed;
  }
  // Identity memory: repeat kind (first / soon / later / elsewhere), lifetime
  // total, operator label, and the quiet-first decision for this category.
  ReportInfo info = {};
  if (report) info = identityReport(r.mac, r.addrType, cat, t->hits);
  else if (upgrade) { info.kind = t->hits > 1 ? REP_SOON : REP_FIRST; info.total = t->hits; info.unique = identityIsUnique(r.mac, r.addrType);
                      const String l = labelFor(r.mac); strlcpy(info.label, l.c_str(), sizeof(info.label)); }
  const bool notify = show && !info.quiet;
  if (report && show && info.quiet) ++quietSuppressed;
  if (report && notify) {
    ++matchedReports;
    // LOW confidence (brand-only company IDs, weak name patterns): dim
    // segment, no sound, no flash.
    if (sig.tier != TIER_LOW)
      W10Audio::schedule(sig.priority ? W10Audio::PRIORITY :
         (info.kind == REP_FIRST ? W10Audio::NEW_MATCH : W10Audio::REACQUIRED));
    const uint16_t color = categoryColor(sig.label.c_str(), sig.priority);
    addHitSegment(sig.tier == TIER_LOW ? colorBrightness(color, 40) : color);
    if (sig.tier != TIER_LOW && (catFlashMask & (1u << cat))) startFlash(catColor(cat));
    if (firstReport) {
      rgbNewMatchTime = r.timeMs;
      rgbNewMatchId = t->id;
      rgbNewMatchPriority = sig.priority;
      rgbNewMatchRssiPercent = (uint8_t)map(constrain((int)r.rssi, -100, -45), -100, -45, 22, 100);
    }
  }
  t->lastSeen = r.timeMs;
  t->recentRssi = r.rssi;
  t->priority = sig.priority;
  t->shown = notify || (show && t->shown);
  strlcpy(t->label, sig.label.c_str(), sizeof(t->label));
  strlcpy(t->method, sig.method, sizeof(t->method));
  strlcpy(t->identifier, sig.identifier.c_str(), sizeof(t->identifier));

  if (notify && (report || upgrade)) {
    latestWasRepeat = info.kind != REP_FIRST;
    latestRepeatKind = info.kind;
    latestTotal = info.total;
    latestWasPriority = sig.priority;
    latestDeviceId = t->id;
    strlcpy(latestName, info.label, sizeof(latestName));
    strlcpy(latestLabel, info.label[0] ? info.label : t->label, sizeof(latestLabel));
    strlcpy(latestMac, r.mac, sizeof(latestMac));
    latestRSSI = r.rssi;
  }

  uint32_t presentFor = r.timeMs - t->continuousStart;
  if (!upgrade && t->packets > 1 && !t->presenceEscalated && presentFor >= SUSTAINED_MS) {
    t->presenceEscalated = true;
    ++prolongedEvents;
    if (show) W10Audio::schedule(W10Audio::SUSTAINED); // one cue, not every packet
    if (rec) {
      String notice="{\"event\":\"watch_sustained\",\"device_id\":" + String(t->id);
      notice += ",\"device_guess\":" + asJsonString(t->label);
      notice += ",\"continuous_ms\":" + String(presentFor);
      notice += ",\"rssi\":" + String((int)t->recentRssi);
      appendGps(notice); notice += '}'; emitLine(notice);
    }
    // Passive visual/log escalation only: no Wi-Fi deauthentication.
  }

  // Inside the repeat window nothing is emitted. A label upgrade is not a
  // repeat: that line carries new information about the sighting just reported.
  if (!report && !upgrade) return;
  // SHOW-only category: screen and sound happened above; no record is written.
  if (!rec) return;
  ++seenReports;
  String line;
  line.reserve(900);
  line += "{\"event\":\"ble\",\"v\":2,\"watch_match\":true,\"uptime_ms\":" + String(r.timeMs);
  line += ",\"device_id\":" + String(t->id);
  line += ",\"mac\":" + asJsonString(r.mac);
  line += ",\"addr_type\":" + String(r.addrType);
  line += ",\"rssi\":" + String((int)r.rssi);
  line += ",\"rssi_min\":" + String((int)t->minRssi);
  line += ",\"rssi_max\":" + String((int)t->maxRssi);
  line += ",\"hits\":" + String(t->hits);
  line += ",\"packets\":" + String(t->packets);
  line += ",\"category\":" + asJsonString(CATS[cat].key);
  line += ",\"repeat\":" + String(t->hits > 1 ? "true" : "false");
  appendReportInfo(line, info, knownFirstEpoch(r.mac));
  line += ",\"scan_response\":" + String(r.scanRsp ? "true" : "false");
  line += ",\"label_upgrade\":" + String(upgrade ? "true" : "false");
  line += ",\"priority_match\":" + String(sig.priority ? "true" : "false");
  line += ",\"visual_alert\":" + asJsonString(t->hits > 1 ? "watched_repeat" : "watched_new");
  line += ",\"match_method\":" + asJsonString(sig.method);
  line += ",\"matched_signature\":" + asJsonString(t->label);
  line += ",\"device_guess\":" + asJsonString(t->label);
  line += ",\"matched_identifier\":" + asJsonString(t->identifier);
  line += ",\"match_evidence\":" + asJsonString(sig.confidence);
  line += ",\"confidence\":" + asJsonString(tierName(sig.tier));
  if (fields.ridPresent) {
    line += ",\"remote_id\":{\"serial\":" + asJsonString(fields.ridSerial);
    line += ",\"id_type\":" + String(fields.ridIdType) + ",\"ua_type\":" + String(fields.ridUaType);
    if (fields.ridHasLocation) {
      line += ",\"aircraft_lat\":" + String(fields.ridLat, 7) + ",\"aircraft_lon\":" + String(fields.ridLon, 7);
      line += ",\"aircraft_alt_m\":" + String(fields.ridAltM, 1);
    }
    line += "}";
  }
  if (fields.appleFindMy) line += ",\"apple_find_my\":true";
  if (fields.googleFmdn) line += ",\"google_fmdn\":true";
  { String nick=aliasFor(t->mac);
    if(nick.length() && !info.label[0]) line += ",\"alias\":" + asJsonString(nick.c_str()); }
  line += ",\"name\":" + asJsonString(fields.name);
  if (fields.companyId != 0xFFFF) {
    char cid[7]; snprintf(cid, sizeof(cid), "%04X", fields.companyId);
    line += ",\"company_id\":" + asJsonString(cid);
  }
  if (fields.serviceId) {
    char svc[7]; snprintf(svc, sizeof(svc), "%04X", fields.serviceId);
    line += ",\"service_uuid16\":" + asJsonString(svc);
  }
  line += ",\"raw_adv_hex\":" + asJsonString(rawHex(r).c_str());
  line += ",\"raw_truncated\":" + String(r.truncated ? "true" : "false");
  appendGps(line);
  line += '}';
  emitLine(line);
}

static uint16_t colorBrightness(uint16_t c, uint8_t strengthPercent) {
  // Per-item RGB565 scaling. -100 dBm -> 22%; -45 dBm -> 100%.
  uint16_t r = ((c >> 11) & 31) * strengthPercent / 100;
  uint16_t g = ((c >> 5) & 63) * strengthPercent / 100;
  uint16_t b = (c & 31) * strengthPercent / 100;
  return (r << 11) | (g << 5) | b;
}
static uint8_t rssiBrightness(int rssi) {
  return (uint8_t)map(constrain(rssi, -100, -45), -100, -45, 22, 100);
}
static unsigned activeWatchedRepeats(uint32_t now) {
  unsigned count=0;
  for (unsigned i = 0; i < MAX_DEVICES; ++i) {
    const TrackRecord& t = tracks[i];
    if (t.used && t.shown && t.packets >= 2 && (uint32_t)(now - t.lastSeen) <= WATCH_TIMEOUT_MS) ++count;
  }
  return count;
}
static uint16_t rssiBarColor(int rssi) {
  if (rssi >= -65) return UI_GREEN;
  if (rssi >= -80) return UI_AMBER;
  return UI_RED;
}
// Hardware LED display for matched watchlist observations only.
// Multi-match round robin: one device per 2-second slot, 350ms flash.
// Each device independently controls RGB intensity via its current RSSI.
// The rest of its slot is dark. Hardware GPS LEDs are left alone.
static void setAlertPixel(uint8_t r, uint8_t g, uint8_t b) {
  if (r == rgbLastR && g == rgbLastG && b == rgbLastB) return;
  rgbLastR=r; rgbLastG=g; rgbLastB=b;
  rgbLedWrite(RGB_STATUS_PIN,r,g,b); // ESP32 Arduino core v3.x, no extra library
}

// AXP2101 register access on the shared I2C bus (same bus as codec and expander).
static int axp2101Read(uint8_t reg) {
  Wire.beginTransmission(AXP2101_I2C_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom((int)AXP2101_I2C_ADDR, 1) != 1) return -1;
  return Wire.read();
}
static bool axp2101Write(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(AXP2101_I2C_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}
// mode: 0 = charger controlled (type A), 1 = off via manual hi-Z (XPowersLib OFF path),
//       2 = off via CHGLED pin function disabled (bit 0 cleared).
static bool axp2101ChargeLed(uint8_t mode) {
  const int before = axp2101Read(AXP2101_REG_CHGLED);
  if (before < 0) { Serial.println("LED: AXP2101 not reachable on I2C (0x34)"); return false; }
  uint8_t val = (uint8_t)before;
  if (mode == 0)      val = (uint8_t)((val & 0xF9) | 0x01);
  else if (mode == 1) val = (uint8_t)((val & 0xC8) | 0x05);
  else                val = (uint8_t)(val & 0xC8);
  const bool ok = axp2101Write(AXP2101_REG_CHGLED, val);
  const int after = axp2101Read(AXP2101_REG_CHGLED);
  Serial.printf("LED: AXP2101 reg 0x69 was 0x%02X, wrote 0x%02X, reads back 0x%02X (%s)\n",
                before, val, after, ok && after == val ? "OK" : "MISMATCH");
  return ok && after == val;
}

// PMU input configuration, mirrored from the vendor's W10 demos (01_AXP2101,
// 13_lvgl_AXP2101, 15_comprehensive): VBUS input limit 4.36 V / 1500 mA and
// VSYS power-down threshold 2.6 V. The AXP2101 powers up with a lower input
// current limit; WiFi transmit bursts on top of display, GPS, audio and BLE
// can then sag VBUS, which shows up as failed WiFi association/handshakes.
static constexpr uint8_t AXP2101_REG_VBUS_VLIM = 0x15, AXP2101_REG_VBUS_ILIM = 0x16, AXP2101_REG_VOFF = 0x24;
static bool axp2101ConfigureInput() {
  const int v = axp2101Read(AXP2101_REG_VBUS_VLIM), i = axp2101Read(AXP2101_REG_VBUS_ILIM), off = axp2101Read(AXP2101_REG_VOFF);
  if (v < 0 || i < 0 || off < 0) { Serial.println("PMU: AXP2101 not reachable; input limits unchanged"); return false; }
  static const char* ilimNames[] = {"100", "500", "900", "1000", "1500", "2000", "?", "?"};
  const bool ok = axp2101Write(AXP2101_REG_VBUS_VLIM, (uint8_t)((v & 0xF0) | 0x06)) &&   // 4.36 V
                  axp2101Write(AXP2101_REG_VBUS_ILIM, (uint8_t)((i & 0xF8) | 0x04)) &&   // 1500 mA
                  axp2101Write(AXP2101_REG_VOFF, (uint8_t)(off & 0xF8));                 // 2600 mV
  const int i2 = axp2101Read(AXP2101_REG_VBUS_ILIM);
  Serial.printf("PMU: VBUS current limit was %s mA, now %s mA; VBUS limit 4.36 V; VOFF 2.6 V (%s)\n",
                ilimNames[i & 7], i2 < 0 ? "?" : ilimNames[i2 & 7], ok ? "OK" : "WRITE FAILED");
  return ok;
}

// Power state for the TFT while no match has been shown yet. Read at most
// once per second; replaces the information the (now dark) charge LED gave.
static String axp2101PowerLine() {
  static uint32_t lastReadMs = 0;
  static String cached = "POWER ?";
  const uint32_t now = millis();
  if (cached.length() && now - lastReadMs < 1000) return cached;
  lastReadMs = now;
  const int st1 = axp2101Read(0x00);  // bit 5 VBUS good, bit 3 battery present
  const int st2 = axp2101Read(0x01);  // bits 6:5 01 charging, 10 discharging
  if (st1 < 0 || st2 < 0) { cached = "PMU NOT READABLE"; return cached; }
  const bool vbus = st1 & 0x20, battery = st1 & 0x08;
  const uint8_t chg = (uint8_t)((st2 >> 5) & 0x03);
  if (!battery) { cached = vbus ? "USB POWER NO BATT" : "NO USB NO BATT"; return cached; }
  const int pct = axp2101Read(0xA4);
  String line = "BAT " + String(pct < 0 ? 0 : (pct & 0x7F)) + "% ";
  line += chg == 1 ? "CHARGING" : chg == 2 ? "DISCHARGE" : (vbus ? "ON USB" : "IDLE");
  cached = line; return cached;
}

static void updateAlertPixel(uint32_t now) {
  uint8_t r=0,g=0,b=0;
  // A stable ordering by track ID keeps the cycles deterministic.
  uint16_t active[MAX_DEVICES]; unsigned count=0;
  for (uint16_t i=0;i<MAX_DEVICES;i++) {
    const TrackRecord& t=tracks[i];
    if (t.used && t.shown && t.packets>=2 && (uint32_t)(now-t.lastSeen)<=WATCH_TIMEOUT_MS)
      active[count++]=i;
  }
  if(count && now % RGB_SLOT_MS < RGB_ON_MS) {
    const TrackRecord& t=tracks[active[(now/RGB_SLOT_MS)%count]];
    const unsigned pct=rssiBrightness(t.recentRssi);
    const uint8_t peak=(uint8_t)(RGB_MAX_BRIGHTNESS*pct/100);
    if (t.priority) { r=peak; } // Red (priority watchlist match)
    else { r=peak; g=(uint8_t)(peak*56/100); } // Amber (other matches)
  } else if (!count && rgbNewMatchId &&
             (uint32_t)(now-rgbNewMatchTime)<RGB_NEW_MS) {
    const uint8_t peak=(uint8_t)(RGB_MAX_BRIGHTNESS*rgbNewMatchRssiPercent/100);
    if (rgbNewMatchPriority) r=peak;       // Red, priority first match
    else g=peak;                          // Green, first matched sighting
  }
  setAlertPixel(r,g,b);
}

// =====================================================================
// Sub-GHz detections share the BLE pipeline: device table, 60 s repeat
// rule, SHOW/REC selection, hit count, bar, sound, flash and JSON line.
// id is the tracked identity (RF:810.4, MT:1A2B3C4D, LW:<DevEUI>).
// =====================================================================
static void subgReport(const char* id, uint8_t cat, const char* label, const char* method, const char* ident, const char* evidence, uint8_t tier, bool priority, int rssi, const String& extraJson) {
  const uint8_t mode = catMode(cat);
  if (mode == 0) { ++selectionFiltered; return; }
  const bool show = (mode & CAT_SHOW) != 0, rec = (mode & CAT_REC) != 0;
  AdvRecord key = {};
  strlcpy(key.mac, id, sizeof(key.mac));
  key.addrType = 2;                                   // never collides with BLE address types 0/1
  key.rssi = (int8_t)constrain(rssi, -127, 0);
  key.timeMs = millis();
  TrackRecord* t = getTrack(key);                     // identity compared at AdvRecord.mac length (17 chars)
  ++t->packets;
  if (t->packets == 1) t->continuousStart = key.timeMs;
  t->minRssi = min(t->minRssi, key.rssi);
  t->maxRssi = max(t->maxRssi, key.rssi);
  const bool firstReport = (t->hits == 0);
  const bool report = firstReport || (uint32_t)(key.timeMs - t->lastReported) >= REPEAT_REPORT_MIN_MS;
  t->lastSeen = key.timeMs; t->recentRssi = key.rssi; t->priority = priority; t->shown = show;
  strlcpy(t->label, label, sizeof(t->label));
  strlcpy(t->method, method, sizeof(t->method));
  strlcpy(t->identifier, ident, sizeof(t->identifier));
  if (!report) { ++duplicateSuppressed; return; }
  ++t->hits;
  t->lastReported = key.timeMs;
  const ReportInfo info = identityReport(key.mac, 2, cat, t->hits);
  const bool notify = show && !info.quiet;
  if (show && info.quiet) ++quietSuppressed;
  t->shown = notify || (show && t->shown);
  if (notify) {
    ++matchedReports;
    if (tier != TIER_LOW)
      W10Audio::schedule(priority ? W10Audio::PRIORITY : (info.kind == REP_FIRST ? W10Audio::NEW_MATCH : W10Audio::REACQUIRED));
    const uint16_t color = catColor(cat);
    addHitSegment(tier == TIER_LOW ? colorBrightness(color, 40) : color);
    if (tier != TIER_LOW && (catFlashMask & (1u << cat))) startFlash(color);
    latestWasRepeat = info.kind != REP_FIRST; latestRepeatKind = info.kind; latestTotal = info.total;
    latestWasPriority = priority; latestDeviceId = t->id;
    strlcpy(latestName, info.label, sizeof(latestName));
    strlcpy(latestLabel, info.label[0] ? info.label : label, sizeof(latestLabel));
    strlcpy(latestMac, key.mac, sizeof(latestMac));
    latestRSSI = rssi;
  }
  (void)firstReport;
  if (!rec) return;
  ++seenReports;
  String line;
  line.reserve(600);
  line += "{\"event\":\"subg\",\"v\":1,\"watch_match\":true,\"uptime_ms\":" + String(key.timeMs);
  line += ",\"device_id\":" + String(t->id);
  line += ",\"mac\":" + asJsonString(key.mac);
  line += ",\"rssi\":" + String(rssi);
  line += ",\"rssi_min\":" + String((int)t->minRssi);
  line += ",\"rssi_max\":" + String((int)t->maxRssi);
  line += ",\"hits\":" + String(t->hits);
  line += ",\"packets\":" + String(t->packets);
  line += ",\"category\":" + asJsonString(CATS[cat].key);
  line += ",\"repeat\":" + String(t->hits > 1 ? "true" : "false");
  appendReportInfo(line, info, knownFirstEpoch(key.mac));
  line += ",\"priority_match\":" + String(priority ? "true" : "false");
  line += ",\"visual_alert\":" + asJsonString(t->hits > 1 ? "watched_repeat" : "watched_new");
  line += ",\"match_method\":" + asJsonString(method);
  line += ",\"matched_signature\":" + asJsonString(label);
  line += ",\"device_guess\":" + asJsonString(label);
  line += ",\"matched_identifier\":" + asJsonString(ident);
  line += ",\"match_evidence\":" + asJsonString(evidence);
  line += ",\"confidence\":" + asJsonString(tierName(tier));
  if (extraJson.length()) { line += ','; line += extraJson; }
  appendGps(line);
  line += '}';
  emitLine(line);
}

// =====================================================================
// Sub-GHz scanner on the SX1262 (E22 module). Driven with raw SX126x
// commands the way the vendor's LoRa demo does it: SPI bus shared with
// the display (same FSPI host, own NSS on GPIO14), NRST and BUSY through
// the MCP23017 expander. Two jobs, interleaved, non-blocking:
//   1. Energy sweep of the 700/800 MHz public-safety MOBILE transmit bands
//      (799.5-805.5 and 806-813.5 MHz). Towers never transmit there, so a
//      burst well above the noise floor is a two-way radio keyed close by
//      (police, fire, public works, transit). Reported as RADIO with the
//      frequency; the frequency identifies the agency on RadioReference.
//      The module's front end is matched for 900 MHz, so reach is shorter
//      than on 900 MHz, which suits a proximity alert.
//   2. LoRa channel-activity detection on a profile list, with reception
//      and decoding on detection: Meshtastic LongFast (node ID is in the
//      clear) and LoRaWAN US915 sub-band 2 (join requests carry the
//      DevEUI, uplinks the DevAddr). Reported as LORA.
// Nothing is ever transmitted.
// =====================================================================
namespace W10SubG {
static constexpr int NSS_PIN = 14;
static constexpr uint8_t EXIO_NRST = 3, EXIO_BUSY = 10, EXIO_DIO1 = 9;
static constexpr uint32_t SPI_HZ = 8000000;
static constexpr unsigned MAX_BANDS = 6, MAX_PROFILES = 16, MAX_STEPS = 96;
static constexpr float STEP_MHZ = 0.4f;            // GFSK receiver bandwidth 467 kHz per step
static constexpr uint32_t SETTLE_US = 1200;         // receiver settle before the first RSSI sample
static constexpr uint8_t RSSI_SAMPLES = 3;
static constexpr uint32_t CAD_TIMEOUT_MS = 250, RX_TIMEOUT_MS = 2500;
static constexpr int THRESHOLD_DEFAULT = -70;       // dBm; SUBG THRESHOLD
static constexpr int FLOOR_MARGIN_DB = 20;          // burst must also clear the per-step noise floor by this
static constexpr uint8_t SYNC_PRIVATE_REG = 0x14;   // LoRa sync word MSB register after reset (presence check)
// Narrowband confirmation (0.4.21): a block that bursts is re-scanned in
// 25 kHz steps with a 23.4 kHz receiver. A real two-way radio is one
// 12.5 kHz carrier, so its peak stands NARROW_PEAK_DB over the block's
// median; an LTE uplink or wideband noise fills the whole block and is
// rejected. The same narrow carrier must be confirmed on two consecutive
// sweeps before it is reported.
static constexpr float CONFIRM_STEP_MHZ = 0.025f;
static constexpr unsigned CONFIRM_STEPS = 16;
static constexpr int NARROW_PEAK_DB = 12;
static constexpr uint8_t CONFIRMS_NEEDED = 2;
enum Kind : uint8_t { KIND_GENERIC = 0, KIND_MESHTASTIC = 1, KIND_LORAWAN = 2 };
enum Phase : uint8_t { PH_OFF = 0, PH_RADIO_TUNE, PH_RADIO_SAMPLE, PH_CONFIRM_TUNE, PH_CONFIRM_SAMPLE, PH_LORA_TUNE, PH_LORA_CAD, PH_LORA_RX };
struct Band { float lo, hi; char name[12]; };
struct LoraProfile { float mhz; uint8_t bw, sf, cr, sync, kind; uint16_t preamble; char label[14]; };

static bool present = false, enabled = true, tcxo = false, busyFault = false;
static Band bands[MAX_BANDS]; static unsigned bandCount = 0;
static LoraProfile profiles[MAX_PROFILES]; static unsigned profileCount = 0;
static int threshold = THRESHOLD_DEFAULT;
static float stepFreq[MAX_STEPS]; static int8_t stepRssi[MAX_STEPS], stepFloor[MAX_STEPS]; static bool stepHot[MAX_STEPS];
static uint8_t stepConfirms[MAX_STEPS]; static float stepPeakMHz[MAX_STEPS];
static unsigned stepCount = 0, stepIndex = 0, profileIndex = 0;
static unsigned confirmIndex = 0; static int8_t confirmRssi[CONFIRM_STEPS];
static uint32_t wideRejected = 0, confirmsPending = 0;
static Phase phase = PH_OFF;
static uint32_t phaseStartUs = 0, phaseStartMs = 0;
static uint32_t sweeps = 0, bursts = 0, cadHits = 0, loraPackets = 0, loraDecoded = 0, crcErrors = 0, reinits = 0;
static int8_t samplePeak = -128; static uint8_t sampleIndex = 0;
static uint8_t packetType = 0xFF;
static float lastBurstMHz = 0; static int lastBurstDbm = -128; static uint32_t lastBurstMs = 0;
static uint8_t lastErrors = 0;
static char lastLora[40] = "";

static bool busy() { return expanderOK && expander.digitalRead(EXIO_BUSY) != 0; }
static bool waitReady(uint32_t maxUs) {
  const uint32_t start = micros();
  while (busy()) { if ((uint32_t)(micros() - start) > maxUs) { busyFault = true; return false; } }
  return true;
}
static void cmd(const uint8_t* tx, size_t n, uint8_t* rx = nullptr, size_t rxn = 0) {
  waitReady(4000);
  SPI.beginTransaction(SPISettings(SPI_HZ, MSBFIRST, SPI_MODE0));
  digitalWrite(NSS_PIN, LOW);
  delayMicroseconds(2);
  for (size_t i = 0; i < n; ++i) { const uint8_t b = SPI.transfer(tx[i]); if (rx && i < rxn) rx[i] = b; }
  for (size_t i = n; i < rxn; ++i) rx[i] = SPI.transfer(0x00);
  delayMicroseconds(2);
  digitalWrite(NSS_PIN, HIGH);
  SPI.endTransaction();
}
static void cmd1(uint8_t op) { cmd(&op, 1); }
static void cmd2(uint8_t op, uint8_t a) { const uint8_t t[2] = {op, a}; cmd(t, 2); }
static void writeReg(uint16_t reg, uint8_t v) { const uint8_t t[4] = {0x0D, (uint8_t)(reg >> 8), (uint8_t)reg, v}; cmd(t, 4); }
static uint8_t readReg(uint16_t reg) { const uint8_t t[4] = {0x1D, (uint8_t)(reg >> 8), (uint8_t)reg, 0x00}; uint8_t r[5] = {0}; cmd(t, 4, r, 5); return r[4]; }
static uint8_t getStatus() { const uint8_t t[2] = {0xC0, 0x00}; uint8_t r[2] = {0}; cmd(t, 2, r, 2); return r[1]; }
static uint16_t getIrq() { const uint8_t t[2] = {0x12, 0x00}; uint8_t r[4] = {0}; cmd(t, 2, r, 4); return (uint16_t)((r[2] << 8) | r[3]); }
static void clearIrq(uint16_t m) { const uint8_t t[3] = {0x02, (uint8_t)(m >> 8), (uint8_t)m}; cmd(t, 3); }
static uint16_t getErrors() { const uint8_t t[2] = {0x17, 0x00}; uint8_t r[4] = {0}; cmd(t, 2, r, 4); return (uint16_t)((r[2] << 8) | r[3]); }
static void clearErrors() { const uint8_t t[3] = {0x07, 0x00, 0x00}; cmd(t, 3); }
static int rssiInst() { const uint8_t t[2] = {0x15, 0x00}; uint8_t r[3] = {0}; cmd(t, 2, r, 3); return -(int)r[2] / 2; }
static void setStandbyXosc() { cmd2(0x80, 0x01); }
static void setFrequency(float mhz) {
  const uint32_t raw = (uint32_t)(((double)mhz * 1000000.0) / 32000000.0 * 33554432.0);
  const uint8_t t[5] = {0x86, (uint8_t)(raw >> 24), (uint8_t)(raw >> 16), (uint8_t)(raw >> 8), (uint8_t)raw};
  cmd(t, 5);
}
static void setRxContinuous() { const uint8_t t[4] = {0x82, 0xFF, 0xFF, 0xFF}; cmd(t, 4); }
static void calibrateImageFor(float loMHz, float hiMHz) {
  // Datasheet bands first (902-928, 863-870, 779-787), otherwise the custom pair RadioLib derives.
  uint8_t a, b;
  if (loMHz >= 902 && hiMHz <= 928) { a = 0xE1; b = 0xE9; }
  else if (loMHz >= 863 && hiMHz <= 870) { a = 0xD7; b = 0xDB; }
  else if (loMHz >= 779 && hiMHz <= 787) { a = 0xC1; b = 0xC5; }
  else {
    a = (uint8_t)((loMHz - 1.0f) / 4.0f); b = (uint8_t)((hiMHz + 1.0f) / 4.0f);
    if (!(a & 1)) --a;
    if (!(b & 1)) ++b;
  }
  const uint8_t t[3] = {0x98, a, b}; cmd(t, 3);
}
static void setPacketTypeOnce(uint8_t type) {
  if (packetType == type) return;
  packetType = type; cmd2(0x8A, type);
}
static void configGfsk(uint8_t rxBwCode) {
  setStandbyXosc();
  setPacketTypeOnce(0x00);
  // 50 kb/s, no shaping, 25 kHz deviation; the receive bandwidth sets the energy
  // window: 0x09 = 467 kHz for the sweep, 0x15 = 23.4 kHz for confirmation.
  // The packet engine is configured but never completes a frame.
  const uint8_t mod[9] = {0x8B, 0x00, 0x50, 0x00, 0x00, rxBwCode, 0x00, 0x66, 0x66}; cmd(mod, 9);
  const uint8_t pkt[10] = {0x8C, 0x00, 0x10, 0x00, 0x00, 0x00, 0x01, 0xFF, 0x01, 0x00}; cmd(pkt, 10);
}
static void configGfskSweep() { configGfsk(0x09); }
static void configGfskNarrow() { configGfsk(0x15); }
static uint8_t bwCode(uint16_t kHz) {
  switch (kHz) { case 7: return 0x00; case 10: return 0x08; case 15: return 0x01; case 20: return 0x09; case 31: return 0x02;
    case 41: return 0x0A; case 62: return 0x03; case 125: return 0x04; case 250: return 0x05; case 500: return 0x06; }
  return 0x04;
}
static uint16_t bwKHz(uint8_t code) {
  switch (code) { case 0x00: return 7; case 0x08: return 10; case 0x01: return 15; case 0x09: return 20; case 0x02: return 31;
    case 0x0A: return 41; case 0x03: return 62; case 0x04: return 125; case 0x05: return 250; case 0x06: return 500; }
  return 125;
}
static void configLora(const LoraProfile& p) {
  setStandbyXosc();
  setPacketTypeOnce(0x01);
  const uint32_t bwHz = (uint32_t)bwKHz(p.bw) * 1000u;
  const bool ldro = ((1000000u << p.sf) / bwHz) >= 16380u;       // symbol time >= 16.38 ms
  const uint8_t mod[5] = {0x8B, p.sf, p.bw, p.cr, (uint8_t)(ldro ? 1 : 0)}; cmd(mod, 5);
  const uint8_t pkt[7] = {0x8C, (uint8_t)(p.preamble >> 8), (uint8_t)p.preamble, 0x00, 0xFF, 0x01, 0x00}; cmd(pkt, 7);
  writeReg(0x0740, (uint8_t)((p.sync & 0xF0) | 0x04));
  writeReg(0x0741, (uint8_t)(((p.sync & 0x0F) << 4) | 0x04));
  calibrateImageFor(p.mhz - 1.0f, p.mhz + 1.0f);
  setFrequency(p.mhz);
  // CAD: two symbols, datasheet detection thresholds per SF, enter RX on detection.
  static const uint8_t detPeak[8] = {22, 22, 22, 22, 23, 24, 25, 28};   // SF5..SF12
  const uint32_t timeout = RX_TIMEOUT_MS * 64u;                         // 15.625 us units
  const uint8_t cad[8] = {0x88, 0x01, detPeak[constrain((int)p.sf, 5, 12) - 5], 10, 0x01,
                          (uint8_t)(timeout >> 16), (uint8_t)(timeout >> 8), (uint8_t)timeout};
  cmd(cad, 8);
  clearIrq(0xFFFF);
  cmd1(0xC5);                                                            // SetCad
}
static void rebuildSteps() {
  stepCount = 0;
  for (unsigned b = 0; b < bandCount && stepCount < MAX_STEPS; ++b)
    for (float f = bands[b].lo + STEP_MHZ / 2; f < bands[b].hi && stepCount < MAX_STEPS; f += STEP_MHZ) {
      stepFreq[stepCount] = f; stepRssi[stepCount] = -128; stepFloor[stepCount] = 0; stepHot[stepCount] = false;
      stepConfirms[stepCount] = 0; stepPeakMHz[stepCount] = f; ++stepCount;
    }
  stepIndex = 0;
}
static void addBand(float lo, float hi, const char* name) {
  if (bandCount >= MAX_BANDS || hi <= lo || lo < 150 || hi > 960) return;
  bands[bandCount].lo = lo; bands[bandCount].hi = hi;
  strlcpy(bands[bandCount].name, name, sizeof(bands[bandCount].name));
  ++bandCount;
}
static void addProfile(float mhz, uint16_t bwk, uint8_t sf, uint8_t crDenominator, uint8_t sync, uint8_t kind, uint16_t preamble, const char* label) {
  if (profileCount >= MAX_PROFILES || mhz < 150 || mhz > 960 || sf < 5 || sf > 12) return;
  LoraProfile& p = profiles[profileCount++];
  p.mhz = mhz; p.bw = bwCode(bwk); p.sf = sf; p.cr = (uint8_t)constrain((int)crDenominator - 4, 1, 4);
  p.sync = sync; p.kind = kind; p.preamble = preamble;
  strlcpy(p.label, label, sizeof(p.label));
}
static void defaultBands() {
  bandCount = 0;
  addBand(799.5f, 805.5f, "700 mobile");
  addBand(806.0f, 813.5f, "800 mobile");
  rebuildSteps();
}
static void defaultProfiles() {
  profileCount = 0;
  addProfile(906.875f, 250, 11, 5, 0x2B, KIND_MESHTASTIC, 16, "LongFast");
  for (unsigned k = 8; k < 16; ++k) addProfile(902.3f + 0.2f * k, 125, 10, 5, 0x34, KIND_LORAWAN, 8, "US915 SF10");
  addProfile(904.6f, 500, 8, 5, 0x34, KIND_LORAWAN, 8, "US915 500k");
}
static String bandsText() {
  String s;
  for (unsigned b = 0; b < bandCount; ++b) { if (b) s += ';'; s += String(bands[b].lo, 1) + "-" + String(bands[b].hi, 1) + "," + bands[b].name; }
  return s;
}
static String profilesText() {
  String s;
  for (unsigned i = 0; i < profileCount; ++i) {
    const LoraProfile& p = profiles[i];
    if (i) s += ';';
    char hex[4]; snprintf(hex, sizeof(hex), "%02X", p.sync);
    s += String(p.mhz, 3) + "," + String(bwKHz(p.bw)) + "," + String(p.sf) + "," + String(p.cr + 4) + "," + hex + "," + String(p.kind) + "," + String(p.preamble) + "," + p.label;
  }
  return s;
}
static void parseBands(const String& text) {
  bandCount = 0;
  int pos = 0;
  while (pos <= (int)text.length() && bandCount < MAX_BANDS) {
    int end = text.indexOf(';', pos); if (end < 0) end = text.length();
    String item = text.substring(pos, end); item.trim();
    const int dash = item.indexOf('-'), comma = item.indexOf(',');
    if (dash > 0) {
      const float lo = item.substring(0, dash).toFloat();
      const float hi = (comma > dash ? item.substring(dash + 1, comma) : item.substring(dash + 1)).toFloat();
      String name = comma > dash ? item.substring(comma + 1) : String("band"); name.trim();
      addBand(lo, hi, name.c_str());
    }
    pos = end + 1;
  }
  if (!bandCount) defaultBands(); else rebuildSteps();
}
static void parseProfiles(const String& text) {
  profileCount = 0;
  int pos = 0;
  while (pos <= (int)text.length() && profileCount < MAX_PROFILES) {
    int end = text.indexOf(';', pos); if (end < 0) end = text.length();
    String item = text.substring(pos, end); item.trim();
    String f[8]; unsigned n = 0; int p2 = 0;
    while (n < 8) { int c = item.indexOf(',', p2); if (c < 0) { f[n++] = item.substring(p2); break; } f[n++] = item.substring(p2, c); p2 = c + 1; }
    if (n >= 7) addProfile(f[0].toFloat(), (uint16_t)f[1].toInt(), (uint8_t)f[2].toInt(), (uint8_t)f[3].toInt(),
                           (uint8_t)strtoul(f[4].c_str(), nullptr, 16), (uint8_t)f[5].toInt(), (uint16_t)f[6].toInt(), n >= 8 ? f[7].c_str() : "custom");
    pos = end + 1;
  }
  if (!profileCount) defaultProfiles();
}
static void loadConfig() {
  enabled = true; threshold = THRESHOLD_DEFAULT; defaultBands(); defaultProfiles();
  if (!watchPrefs.begin("w10_watch", true)) return;
  enabled = watchPrefs.getUChar("subg_on", 1) != 0;
  threshold = -(int)watchPrefs.getUChar("subg_thr", (uint8_t)(-THRESHOLD_DEFAULT));
  const String b = watchPrefs.getString("subg_bands", ""), p = watchPrefs.getString("subg_lora", "");
  watchPrefs.end();
  if (b.length()) parseBands(b);
  if (p.length()) parseProfiles(p);
}
static bool saveConfig() {
  if (!watchPrefs.begin("w10_watch", false)) return false;
  watchPrefs.putUChar("subg_on", enabled ? 1 : 0);
  watchPrefs.putUChar("subg_thr", (uint8_t)constrain(-threshold, 30, 127));
  watchPrefs.putString("subg_bands", bandsText());
  watchPrefs.putString("subg_lora", profilesText());
  watchPrefs.end();
  return true;
}
// Chip bring-up, vendor sequence: reset through the expander, same-bus SPI,
// DIO2 drives the RF switch. A TCXO module shows XOSC_START_ERR after the
// first calibration; then DIO3 is enabled as the TCXO supply and calibration
// is repeated. The LoRa sync word register at its reset value proves the SPI
// link (0x14 after reset).
static bool begin() {
  present = false; tcxo = false; busyFault = false; packetType = 0xFF;
  if (!expanderOK) return false;
  expander.pinMode(EXIO_NRST, OUTPUT); expander.pinMode(EXIO_BUSY, INPUT); expander.pinMode(EXIO_DIO1, INPUT);
  pinMode(NSS_PIN, OUTPUT); digitalWrite(NSS_PIN, HIGH);
  expander.digitalWrite(EXIO_NRST, LOW); delay(20);
  expander.digitalWrite(EXIO_NRST, HIGH); delay(50);
  SPI.begin(SPI_SCLK_PIN, SPI_MISO_PIN, SPI_MOSI_PIN, NSS_PIN);
  waitReady(20000);
  cmd2(0x80, 0x00);                                  // STDBY_RC
  if (readReg(0x0740) != SYNC_PRIVATE_REG) return false;
  cmd2(0x9D, 0x01);                                  // DIO2 = RF switch control
  { const uint8_t c[2] = {0x89, 0x7F}; cmd(c, 2); } // calibrate all blocks
  delay(5);
  lastErrors = (uint8_t)getErrors();
  if (lastErrors & 0x20) {                           // XOSC_START_ERR: crystal is a TCXO fed from DIO3
    const uint8_t t[5] = {0x97, 0x02, 0x00, 0x01, 0x40};   // 1.8 V, 5 ms start-up
    cmd(t, 5); tcxo = true;
    clearErrors();
    { const uint8_t c[2] = {0x89, 0x7F}; cmd(c, 2); }
    delay(10);
    lastErrors = (uint8_t)getErrors();
  }
  cmd2(0x93, 0x30);                                  // fall back to STDBY_XOSC after RX/CAD (fast retune)
  { const uint8_t b[3] = {0x8F, 0x00, 0x00}; cmd(b, 3); }
  writeReg(0x08AC, 0x96);                            // boosted receive gain
  { const uint8_t d[9] = {0x08, 0x03, 0xE2, 0x03, 0xE2, 0x00, 0x00, 0x00, 0x00}; cmd(d, 9); }  // RX_DONE, TIMEOUT, CAD, CRC/HEADER errors
  present = true;
  phase = PH_OFF; stepIndex = 0; profileIndex = 0;
  for (unsigned i = 0; i < stepCount; ++i) { stepRssi[i] = -128; stepFloor[i] = 0; }
  return true;
}
static void reportBurst(unsigned i, int dbm) {
  // Reached only after the narrowband confirmation: one carrier, two sweeps.
  if (!stepHot[i]) { ++bursts; stepHot[i] = true; }   // one burst per key-up; the repeat rule handles long transmissions
  const float f = stepPeakMHz[i];
  lastBurstMHz = f; lastBurstDbm = dbm; lastBurstMs = millis();
  const char* band = "band";
  for (unsigned b = 0; b < bandCount; ++b) if (f >= bands[b].lo && f <= bands[b].hi) band = bands[b].name;
  char id[20], label[40], ident[16];
  snprintf(id, sizeof(id), "RF:%.3f", (double)f);
  snprintf(label, sizeof(label), "Radio keyed %.3f MHz", (double)f);
  snprintf(ident, sizeof(ident), "%.4f MHz", (double)f);
  String extra = "\"freq_mhz\":" + String(f, 4) + ",\"floor_dbm\":" + String((int)stepFloor[i]) + ",\"band\":" + asJsonString(band) +
                 ",\"narrowband\":true,\"block_mhz\":" + String(stepFreq[i], 1);
  subgReport(id, CAT_RADIO, label, "RSSI", ident, "rf_energy_narrow", TIER_MED, true, dbm, extra);
}
// Evaluates the 16 narrow samples of one block: peak must clear the threshold
// and stand NARROW_PEAK_DB above the median (a single carrier, not a wide
// signal). Returns the peak index or -1.
static int narrowPeak(int* peakDbm) {
  int8_t sorted[CONFIRM_STEPS];
  memcpy(sorted, confirmRssi, sizeof(sorted));
  for (unsigned a = 1; a < CONFIRM_STEPS; ++a) { const int8_t v = sorted[a]; int b = (int)a - 1; while (b >= 0 && sorted[b] > v) { sorted[b + 1] = sorted[b]; --b; } sorted[b + 1] = v; }
  const int median = sorted[CONFIRM_STEPS / 2];
  int best = -1, bestV = -128;
  for (unsigned k = 0; k < CONFIRM_STEPS; ++k) if (confirmRssi[k] > bestV) { bestV = confirmRssi[k]; best = (int)k; }
  *peakDbm = bestV;
  if (bestV < threshold || bestV - median < NARROW_PEAK_DB) return -1;
  return best;
}
static String hexBytes(const uint8_t* d, unsigned n) {
  static const char* H = "0123456789ABCDEF";
  String s; s.reserve(n * 2);
  for (unsigned i = 0; i < n; ++i) { s += H[d[i] >> 4]; s += H[d[i] & 15]; }
  return s;
}
static void decodePacket(const LoraProfile& p, const uint8_t* d, unsigned n, int rssi, float snr) {
  ++loraPackets;
  String extra = "\"lora_profile\":" + asJsonString(p.label) + ",\"freq_mhz\":" + String(p.mhz, 3) + ",\"sf\":" + String(p.sf) +
                 ",\"bw_khz\":" + String(bwKHz(p.bw)) + ",\"snr_db\":" + String(snr, 1) + ",\"len\":" + String(n);
  char id[24], label[64], ident[40];
  if (p.kind == KIND_MESHTASTIC && n >= 16) {
    const uint32_t to = (uint32_t)d[0] | ((uint32_t)d[1] << 8) | ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24);
    const uint32_t from = (uint32_t)d[4] | ((uint32_t)d[5] << 8) | ((uint32_t)d[6] << 16) | ((uint32_t)d[7] << 24);
    snprintf(id, sizeof(id), "MT:%08lX", (unsigned long)from);
    snprintf(label, sizeof(label), "Meshtastic node !%08lx", (unsigned long)from);
    snprintf(ident, sizeof(ident), "!%08lx", (unsigned long)from);
    char toText[12]; snprintf(toText, sizeof(toText), "%08lX", (unsigned long)to);
    extra += ",\"mesh_to\":" + asJsonString(to == 0xFFFFFFFFu ? "broadcast" : toText) +
             ",\"hop_limit\":" + String(d[12] & 7) + ",\"channel_hash\":" + String(d[13]);
    ++loraDecoded;
    strlcpy(lastLora, label, sizeof(lastLora));
    subgReport(id, CAT_LORA, label, "LORA", ident, "meshtastic_header", TIER_LOW, false, rssi, extra);
    return;
  }
  if (p.kind == KIND_LORAWAN && n >= 12 && (d[0] & 0x03) == 0) {
    const uint8_t mtype = d[0] >> 5;
    if (mtype == 0 && n >= 23) {                            // join request: JoinEUI, DevEUI little-endian
      uint8_t eui[8]; for (unsigned i = 0; i < 8; ++i) eui[i] = d[16 - i];
      const String devEui = hexBytes(eui, 8);
      snprintf(id, sizeof(id), "LW:%s", devEui.c_str());
      snprintf(label, sizeof(label), "LoRaWAN join, maker %02X-%02X-%02X", eui[0], eui[1], eui[2]);
      strlcpy(ident, devEui.c_str(), sizeof(ident));
      uint8_t join[8]; for (unsigned i = 0; i < 8; ++i) join[i] = d[8 - i];
      extra += ",\"dev_eui\":" + asJsonString(devEui.c_str()) + ",\"join_eui\":" + asJsonString(hexBytes(join, 8).c_str());
      ++loraDecoded;
      strlcpy(lastLora, label, sizeof(lastLora));
      subgReport(id, CAT_LORA, label, "LORA", ident, "lorawan_join", TIER_LOW, false, rssi, extra);
      return;
    }
    if (mtype == 2 || mtype == 4 || mtype == 1 || mtype == 3 || mtype == 5) {
      const uint32_t devAddr = (uint32_t)d[1] | ((uint32_t)d[2] << 8) | ((uint32_t)d[3] << 16) | ((uint32_t)d[4] << 24);
      const bool up = (mtype == 2 || mtype == 4);
      snprintf(id, sizeof(id), "LW:%08lX", (unsigned long)devAddr);
      snprintf(label, sizeof(label), "LoRaWAN %s %08lX", up ? "uplink" : "gateway downlink", (unsigned long)devAddr);
      snprintf(ident, sizeof(ident), "%08lX", (unsigned long)devAddr);
      extra += ",\"dev_addr\":" + asJsonString(ident) + ",\"fcnt\":" + String((unsigned)(d[6] | (d[7] << 8))) + ",\"uplink\":" + String(up ? "true" : "false");
      ++loraDecoded;
      strlcpy(lastLora, label, sizeof(lastLora));
      subgReport(id, CAT_LORA, label, "LORA", ident, "lorawan_mhdr", TIER_LOW, false, rssi, extra);
      return;
    }
  }
  // Anything else on a profile: report the frame with its first bytes.
  const String head = hexBytes(d, n < 8 ? n : 8);
  snprintf(id, sizeof(id), "LR:%s", head.substring(0, 16).c_str());
  snprintf(label, sizeof(label), "LoRa frame %s %u B", p.label, n);
  strlcpy(ident, head.c_str(), sizeof(ident));
  extra += ",\"head_hex\":" + asJsonString(head.c_str());
  strlcpy(lastLora, label, sizeof(lastLora));
  subgReport(id, CAT_LORA, label, "LORA", ident, "lora_frame", TIER_LOW, false, rssi, extra);
}
static void readPacket(const LoraProfile& p) {
  const uint8_t t[2] = {0x13, 0x00}; uint8_t r[4] = {0}; cmd(t, 2, r, 4);
  const uint8_t len = r[2], start = r[3];
  if (!len) return;
  const uint8_t ps[2] = {0x14, 0x00}; uint8_t s[5] = {0}; cmd(ps, 2, s, 5);
  const int rssi = -(int)s[2] / 2; const float snr = (float)(int8_t)s[3] / 4.0f;
  uint8_t buf[3 + 64]; const unsigned want = len > 64 ? 64 : len;
  const uint8_t rb[3] = {0x1E, start, 0x00}; cmd(rb, 3, buf, 3 + want);
  decodePacket(p, buf + 3, want, rssi, snr);
}
static bool radioWanted() { return stepCount > 0 && catMode(CAT_RADIO) != 0; }   // RADIO OFF skips the sweep entirely
static void nextPhase(uint32_t now) {
  // Each cycle: one full energy sweep (when RADIO is selected), then one LoRa profile.
  if (radioWanted() && (phase == PH_OFF || phase == PH_LORA_TUNE || phase == PH_LORA_CAD || phase == PH_LORA_RX)) {
    configGfskSweep();
    calibrateImageFor(bands[0].lo, bands[bandCount - 1].hi);
    stepIndex = 0; phase = PH_RADIO_TUNE;
  } else if (profileCount) {
    phase = PH_LORA_TUNE;
  } else phase = PH_OFF;
  phaseStartMs = now;
}
static void service(uint32_t now) {
  if (!present || !enabled) return;
  switch (phase) {
    case PH_OFF:
      nextPhase(now);
      break;
    case PH_RADIO_TUNE:
      setStandbyXosc();
      setFrequency(stepFreq[stepIndex]);
      setRxContinuous();
      phaseStartUs = micros(); samplePeak = -128; sampleIndex = 0;
      phase = PH_RADIO_SAMPLE;
      break;
    case PH_RADIO_SAMPLE: {
      if ((uint32_t)(micros() - phaseStartUs) < SETTLE_US) return;
      for (; sampleIndex < RSSI_SAMPLES; ++sampleIndex) { const int v = rssiInst(); if (v > samplePeak) samplePeak = (int8_t)v; }
      const unsigned i = stepIndex;
      stepRssi[i] = samplePeak;
      if (stepFloor[i] == 0 || samplePeak < stepFloor[i]) stepFloor[i] = samplePeak;          // floor follows the minimum
      else if ((sweeps & 7) == 7 && stepFloor[i] < -60) stepFloor[i] = (int8_t)(stepFloor[i] + 1); // and drifts up slowly
      if (sweeps >= 2 && samplePeak >= threshold && samplePeak >= stepFloor[i] + FLOOR_MARGIN_DB) {
        // Candidate: confirm with the narrow receiver before anything is reported.
        ++confirmsPending;
        configGfskNarrow();
        confirmIndex = 0; phase = PH_CONFIRM_TUNE;
        break;
      }
      stepHot[i] = false; stepConfirms[i] = 0;
      if (++stepIndex >= stepCount) { ++sweeps; stepIndex = 0; if (profileCount) { phase = PH_LORA_TUNE; phaseStartMs = now; } else phase = PH_RADIO_TUNE; }
      else phase = PH_RADIO_TUNE;
      break; }
    case PH_CONFIRM_TUNE:
      setStandbyXosc();
      setFrequency(stepFreq[stepIndex] - STEP_MHZ / 2 + CONFIRM_STEP_MHZ / 2 + CONFIRM_STEP_MHZ * confirmIndex);
      setRxContinuous();
      phaseStartUs = micros(); samplePeak = -128; sampleIndex = 0;
      phase = PH_CONFIRM_SAMPLE;
      break;
    case PH_CONFIRM_SAMPLE: {
      if ((uint32_t)(micros() - phaseStartUs) < SETTLE_US) return;
      for (; sampleIndex < 2; ++sampleIndex) { const int v = rssiInst(); if (v > samplePeak) samplePeak = (int8_t)v; }
      confirmRssi[confirmIndex] = samplePeak;
      if (++confirmIndex < CONFIRM_STEPS) { phase = PH_CONFIRM_TUNE; break; }
      const unsigned i = stepIndex;
      int peakDbm = -128;
      const int k = narrowPeak(&peakDbm);
      if (k >= 0) {
        const float f = stepFreq[i] - STEP_MHZ / 2 + CONFIRM_STEP_MHZ / 2 + CONFIRM_STEP_MHZ * (float)k;
        // Same carrier (within one step) as the previous sweep counts towards the confirmation.
        if (stepConfirms[i] && fabsf(f - stepPeakMHz[i]) > CONFIRM_STEP_MHZ * 1.5f) stepConfirms[i] = 0;
        stepPeakMHz[i] = f;
        if (stepConfirms[i] < 255) ++stepConfirms[i];
        if (stepConfirms[i] >= CONFIRMS_NEEDED) reportBurst(i, peakDbm);
      } else { ++wideRejected; stepHot[i] = false; stepConfirms[i] = 0; }
      configGfskSweep();
      if (++stepIndex >= stepCount) { ++sweeps; stepIndex = 0; if (profileCount) { phase = PH_LORA_TUNE; phaseStartMs = now; } else phase = PH_RADIO_TUNE; }
      else phase = PH_RADIO_TUNE;
      break; }
    case PH_LORA_TUNE:
      if (profileIndex >= profileCount) profileIndex = 0;
      configLora(profiles[profileIndex]);
      phaseStartMs = now; phase = PH_LORA_CAD;
      break;
    case PH_LORA_CAD: {
      const uint16_t irq = getIrq();
      if (irq & 0x0080) {                                  // CAD_DONE
        if (irq & 0x0100) { ++cadHits; clearIrq(0x0180); phaseStartMs = now; phase = PH_LORA_RX; }   // detected: chip is in RX
        else { clearIrq(0x0080); profileIndex = (profileIndex + 1) % profileCount; nextPhase(now); }
      } else if ((uint32_t)(now - phaseStartMs) > CAD_TIMEOUT_MS) { profileIndex = (profileIndex + 1) % profileCount; nextPhase(now); }
      break; }
    case PH_LORA_RX: {
      const uint16_t irq = getIrq();
      if (irq & 0x0002) {                                  // RX_DONE (with CRC_ERR when the CRC failed)
        if (irq & 0x0040) ++crcErrors; else readPacket(profiles[profileIndex]);
        clearIrq(0xFFFF);
        profileIndex = (profileIndex + 1) % profileCount; nextPhase(now);
      } else if ((irq & 0x0220) || (uint32_t)(now - phaseStartMs) > RX_TIMEOUT_MS) {   // TIMEOUT or HEADER_ERR
        if (irq & 0x0020) ++crcErrors;
        clearIrq(0xFFFF); setStandbyXosc();
        profileIndex = (profileIndex + 1) % profileCount; nextPhase(now);
      }
      break; }
  }
}
static const char* phaseName() {
  switch (phase) { case PH_OFF: return "off"; case PH_RADIO_TUNE: case PH_RADIO_SAMPLE: return "radio_sweep";
    case PH_CONFIRM_TUNE: case PH_CONFIRM_SAMPLE: return "radio_confirm";
    case PH_LORA_TUNE: return "lora_tune"; case PH_LORA_CAD: return "lora_cad"; case PH_LORA_RX: return "lora_rx"; }
  return "?";
}
static String statusJson() {
  String s = "\"subg\":{\"present\":" + String(present ? "true" : "false") + ",\"enabled\":" + String(enabled ? "true" : "false");
  s += ",\"tcxo\":" + String(tcxo ? "true" : "false") + ",\"busy_fault\":" + String(busyFault ? "true" : "false");
  s += ",\"phase\":" + asJsonString(phaseName()) + ",\"sweeps\":" + String(sweeps) + ",\"bursts\":" + String(bursts);
  s += ",\"cad_hits\":" + String(cadHits) + ",\"lora_packets\":" + String(loraPackets) + ",\"lora_decoded\":" + String(loraDecoded);
  s += ",\"crc_errors\":" + String(crcErrors) + ",\"threshold_dbm\":" + String(threshold) + ",\"steps\":" + String(stepCount);
  s += ",\"radio_selected\":" + String(radioWanted() ? "true" : "false") + ",\"confirms\":" + String(confirmsPending) + ",\"wide_rejected\":" + String(wideRejected);
  s += ",\"profiles\":" + String(profileCount) + ",\"chip_errors\":" + String(lastErrors);
  if (lastBurstMs) s += ",\"last_burst_mhz\":" + String(lastBurstMHz, 1) + ",\"last_burst_dbm\":" + String(lastBurstDbm);
  s += "}";
  return s;
}
static void printStatus() {
  Serial.printf("SUBG: %s, %s, tcxo %s, phase %s, sweeps %lu, bursts %lu, cad %lu, lora packets %lu (decoded %lu, crc errors %lu), busy fault %s, chip errors 0x%02X\n",
                present ? "SX1262 present" : "SX1262 NOT FOUND", enabled ? "enabled" : "disabled", tcxo ? "yes" : "no", phaseName(),
                (unsigned long)sweeps, (unsigned long)bursts, (unsigned long)cadHits, (unsigned long)loraPackets, (unsigned long)loraDecoded,
                (unsigned long)crcErrors, busyFault ? "yes" : "no", lastErrors);
  Serial.printf("SUBG: radio %s; threshold %d dBm (plus %d dB over the per-step floor, then a narrow carrier %d dB over its block on %u sweeps); bands: %s (%u steps of %.1f MHz); candidates %lu, rejected as wideband %lu\n",
                radioWanted() ? "selected" : "OFF (SELECT RADIO ON to evaluate)", threshold, FLOOR_MARGIN_DB, NARROW_PEAK_DB, (unsigned)CONFIRMS_NEEDED,
                bandsText().c_str(), stepCount, (double)STEP_MHZ, (unsigned long)confirmsPending, (unsigned long)wideRejected);
  for (unsigned i = 0; i < profileCount; ++i) {
    const LoraProfile& p = profiles[i];
    Serial.printf("SUBG LORA %u: %.3f MHz BW%u SF%u CR4/%u sync %02X preamble %u kind %u %s\n", i + 1, (double)p.mhz, bwKHz(p.bw), p.sf, p.cr + 4, p.sync, p.preamble, p.kind, p.label);
  }
  if (lastBurstMs) Serial.printf("SUBG: last radio burst %.1f MHz at %d dBm, %lu s ago\n", (double)lastBurstMHz, lastBurstDbm, (unsigned long)((millis() - lastBurstMs) / 1000));
  if (lastLora[0]) Serial.printf("SUBG: last LoRa decode: %s\n", lastLora);
}
static void printSweep() {
  Serial.printf("SUBG SCAN: %u steps, sweep %lu (RSSI / floor, dBm)\n", stepCount, (unsigned long)sweeps);
  for (unsigned i = 0; i < stepCount; ++i)
    Serial.printf("  %.1f MHz  %4d / %4d%s\n", (double)stepFreq[i], (int)stepRssi[i], (int)stepFloor[i],
                  (stepRssi[i] >= threshold && stepRssi[i] >= stepFloor[i] + FLOOR_MARGIN_DB) ? "  BURST" : "");
}
} // namespace W10SubG

// The ST7789 is just 240x240. At 2x built-in font each character is 12px
// wide and 16px high: 19 readable characters fit on a line with margins.
// Every screen text draw stays at the heading's font size (2). The display
// emphasizes likely device names instead of counts, location or speed.
static String shortWatchLabel(const String& source) {
  String label = source;
  label.trim();
  if (label.startsWith("Possible ")) label.remove(0, 9);
  // Compact, cautious human labels drawn from the REPOSITORY rule description.
  // Aliases provided by the user take precedence and are not reclassified.
  // Weak signals must not be represented as confirmed Flock hardware.
  if (containsIgnoreCase(label.c_str(), "XUNTONG")) return "XUNTONG CID only";
  if (containsIgnoreCase(label.c_str(), "Penguin")) return "Flock? Penguin batt";
  if (containsIgnoreCase(label.c_str(), "external battery") ||
      containsIgnoreCase(label.c_str(), "FS Ext Battery")) return "Flock? ext battery";
  if (containsIgnoreCase(label.c_str(), "accessory GATT")) return "Flock? GATT service";
  if (containsIgnoreCase(label.c_str(), "Ring"))   return "Ring camera/chime";
  if (containsIgnoreCase(label.c_str(), "Axon") || containsIgnoreCase(label.c_str(), "TASER"))
    return "Axon body camera";
  if (containsIgnoreCase(label.c_str(), "Meta") || containsIgnoreCase(label.c_str(), "Ray-Ban"))
    return "Meta smart glasses";
  if (containsIgnoreCase(label.c_str(), "Flock")) return "Flock? camera OUI";
  if (containsIgnoreCase(label.c_str(), "DJI")) return "DJI drone";
  if (containsIgnoreCase(label.c_str(), "Parrot")) return "Parrot drone";
  if (containsIgnoreCase(label.c_str(), "Skydio")) return "Skydio drone";
  return label;
}
static String clippedScreenText(const String& src, unsigned maxChars=19) {
  if (src.length() <= maxChars) return src;
  return src.substring(0, maxChars);
}
// Flicker-free rendering: the screen is never cleared after the first frame.
// Each text line is cached; a line is redrawn only when its text or color
// changes, and it is drawn with an opaque background padded to the full 19
// character width, so old glyphs are overwritten without a blanking step.
static constexpr unsigned TFT_SLOTS = 12;
static constexpr unsigned TFT_COLS = 19;
struct TftLine { String text; uint16_t color = 0; uint16_t bg = 0; bool valid = false; };
static TftLine tftLines[TFT_SLOTS];
static bool tftFirstFrame = true;
static int tftRssiPixels = -1;
static uint16_t tftRssiColor = 0;
// Returns true when the line was actually redrawn. cols = cells to pad/overwrite.
static bool tftText(unsigned slot, int x, int y, const String& text, uint16_t color, uint16_t bg = UI_BLACK, unsigned cols = TFT_COLS) {
  if (slot >= TFT_SLOTS) return false;
  String padded = clippedScreenText(text, cols);
  while (padded.length() < cols) padded += ' ';
  TftLine& line = tftLines[slot];
  if (line.valid && line.text == padded && line.color == color && line.bg == bg) return false;
  line.text = padded; line.color = color; line.bg = bg; line.valid = true;
  tft->setTextColor(color, bg);
  tft->setCursor(x, y);
  tft->print(padded);
  return true;
}
static void tftRowMarker(unsigned y, uint16_t ink) { tft->fillRect(0, y, 3, 16, ink); }
static uint32_t tftHitBarVersion = 0xFFFFFFFFu;
static bool tftHitBarAlive = true;
static void renderHitBar(uint32_t now) {
  const bool alive = scanAlive(now);
  if (hitBarVersion == tftHitBarVersion && alive == tftHitBarAlive) return;
  tftHitBarVersion = hitBarVersion; tftHitBarAlive = alive;
  tft->drawRect(HIT_BAR_X - 1, HIT_BAR_Y - 1, HIT_BAR_W + 2, HIT_BAR_H + 2, alive ? UI_DIM : UI_RED);
  tft->fillRect(HIT_BAR_X, HIT_BAR_Y, HIT_BAR_W, HIT_BAR_H, UI_BLACK);
  if (!hitBarCount) return;
  const unsigned base = HIT_BAR_W / hitBarCount, extra = HIT_BAR_W % hitBarCount;
  int x = HIT_BAR_X;
  for (unsigned i = 0; i < hitBarCount; ++i) {
    const unsigned w = base + (i < extra ? 1 : 0);
    // A 1 px separator while segments are wide enough to afford it.
    const unsigned fillW = (base >= 4 && i + 1 < hitBarCount) ? w - 1 : w;
    if (fillW) tft->fillRect(x, HIT_BAR_Y, (int)fillW, HIT_BAR_H, hitBarSegment(i));
    x += (int)w;
  }
}

// ---------------------------------------------------------------------
// Ticker. A line longer than its field is shown from its start for
// TICKER_HOLD_MS, then scrolls one character every TICKER_STEP_MS, with a
// three-space gap before it wraps around. A changed text restarts the cycle,
// so a new detection is read from its beginning. Lines that fit never move.
// ---------------------------------------------------------------------
struct Ticker { String full; int x = 0, y = 0; uint16_t color = 0, bg = 0; unsigned cols = TFT_COLS, offset = 0; uint32_t nextStepMs = 0; bool active = false; };
static Ticker tickers[TFT_SLOTS];
static String tickerWindow(unsigned slot) {
  const Ticker& k = tickers[slot];
  const String loop = k.full + "   ";
  String s; s.reserve(k.cols);
  for (unsigned i = 0; i < k.cols; ++i) s += loop[(k.offset + i) % loop.length()];
  return s;
}
static bool tftTicker(unsigned slot, int x, int y, const String& text, uint16_t color, uint16_t bg, unsigned cols) {
  if (slot >= TFT_SLOTS) return false;
  Ticker& k = tickers[slot];
  if (text.length() <= cols) { k.active = false; return tftText(slot, x, y, text, color, bg, cols); }
  if (!k.active || k.full != text || k.cols != cols) {
    k.full = text; k.cols = cols; k.offset = 0; k.active = true; k.nextStepMs = millis() + TICKER_HOLD_MS;
  }
  k.x = x; k.y = y; k.color = color; k.bg = bg;
  return tftText(slot, x, y, tickerWindow(slot), color, bg, cols);
}
static void tickersReset() { for (unsigned s = 0; s < TFT_SLOTS; ++s) tickers[s].active = false; }
static void tickerService(uint32_t now) {
  if (!tftOK || flashActive) return;
  for (unsigned s = 0; s < TFT_SLOTS; ++s) {
    Ticker& k = tickers[s];
    if (!k.active || (int32_t)(now - k.nextStepMs) < 0) continue;
    k.offset = (k.offset + 1) % (k.full.length() + 3);
    k.nextStepMs = now + (k.offset == 0 ? TICKER_HOLD_MS : TICKER_STEP_MS);
    tft->setTextWrap(false); tft->setTextSize(2);
    tftText(s, k.x, k.y, tickerWindow(s), k.color, k.bg, k.cols);
  }
}

// ---------------------------------------------------------------------
// Screen flash: whole screen in the category color alternating with black.
// Non-blocking; BLE processing continues. When it ends, the current screen
// (scan or menu) is redrawn in full.
// ---------------------------------------------------------------------
static void renderScreen();
static void startFlash(uint16_t color) {
  if (!tftOK) return;
  flashColor = color; flashStartMs = millis(); flashActive = true; flashPhase = -1; ++flashEvents;
}
static void flashService(uint32_t now) {
  if (!flashActive) return;
  const uint32_t elapsed = now - flashStartMs;
  if (elapsed >= FLASH_TOTAL_MS) {
    flashActive = false;
    tftFirstFrame = true;
    renderScreen();
    return;
  }
  const int phase = (int)((elapsed / FLASH_PERIOD_MS) & 1u);
  if (phase != flashPhase) { flashPhase = phase; tft->fillScreen(phase == 0 ? flashColor : UI_BLACK); }
}

// ---------------------------------------------------------------------
// CLEAR HITS: everything counted since power-up, including the session log
// file (recreated on the next recorded hit under the same name).
// ---------------------------------------------------------------------
static void clearSessionHits() {
  resetWatchTracks();
  matchedReports = 0; seenReports = 0; duplicateSuppressed = 0; selectionFiltered = 0; prolongedEvents = 0;
  hitBarCount = 0; hitBarHead = 0; ++hitBarVersion;
  latestWasPriority = latestWasRepeat = false; latestRSSI = -127;
  rgbNewMatchId = 0;
  if (logFile) logFile.close();
  bool removed = false;
  if (flashMounted && logFilename[0] && LittleFS.exists(logFilename)) removed = LittleFS.remove(logFilename);
  ++sessionEpoch;
  Serial.printf("{\"event\":\"hits_cleared\",\"epoch\":%lu,\"log_file_removed\":%s}\n",
                (unsigned long)sessionEpoch, removed ? "true" : "false");
}
// DATA CLEAR: every session file, the identity memory (labels are kept with
// their counts reset) and the log-ring counter. Logging restarts at session_0001.
static void clearAllData() {
  clearSessionHits();
  unsigned removed = 0;
  if (flashMounted) {
    for (unsigned round = 0; round < 64; ++round) {     // 32 names per pass; repeat until the directory is empty
      File dir = LittleFS.open("/logs");
      if (!dir) break;
      String names[32]; unsigned n = 0;
      File e = dir.openNextFile();
      while (e && n < 32) { names[n++] = String(e.path()); e = dir.openNextFile(); }
      if (!n) break;
      for (unsigned i = 0; i < n; ++i) if (LittleFS.remove(names[i].c_str())) ++removed;
    }
  }
  unsigned kept = 0;
  for (unsigned i = 0; i < knownCount; ++i) {
    KnownDev& k = known[i];
    if (k.label[0]) { k.count = 0; k.firstEpoch = k.lastEpoch = 0; k.flags &= (uint8_t)~KNOWN_HASPOS; known[kept++] = k; }
  }
  knownCount = kept; knownDirty = true;
  if (flashMounted) { if (knownCount) knownSave(); else { LittleFS.remove(KNOWN_PATH); knownDirty = false; } }
  logWrapCount = 0; saveLogWrapCount();
  flashFull = false;
  if (flashMounted) { stopFlashLogging(); startFlashLogging(false); }
  Serial.printf("{\"event\":\"data_cleared\",\"sessions_removed\":%u,\"labels_kept\":%u}\n", removed, kept);
}

// ---------------------------------------------------------------------
// Selection menu: one big button per row, six rows visible, list scrolls.
// BOOT short = next row, BOOT hold = previous row, PWR short = toggle / act,
// PWR hold = exit. Mode cycle per category: SHOW+REC > SHOW > REC > OFF.
// Every change is saved to NVS at once.
// ---------------------------------------------------------------------
static void menuScrollToCursor() {
  if (menuCursor < menuTop) menuTop = menuCursor;
  else if (menuCursor >= menuTop + MENU_ROWS) menuTop = menuCursor + 1 - MENU_ROWS;
}
static void openMenu(uint32_t now) {
  uiMode = UI_MENU; menuCursor = 0; menuTop = 0; menuDirty = true; menuConfirmClear = false; menuClearedMs = 0;
  menuLastKeyMs = now; tftFirstFrame = true;
  renderScreen();
}
static void closeMenu() {
  uiMode = UI_SCAN; menuCountdownUntil = 0; menuConfirmClear = false; tftFirstFrame = true;
  renderScreen();
}
static void menuActivate(uint32_t now) {
  if (menuCursor < CAT_COUNT) {
    static const uint8_t NEXT_MODE[4] = {CAT_BOTH, CAT_REC, 0, CAT_SHOW};   // OFF>BOTH, SHOW>REC, REC>OFF, BOTH>SHOW
    setCatMode((uint8_t)menuCursor, NEXT_MODE[catMode((uint8_t)menuCursor)]);
    Serial.printf("SELECT: %s %s (%s)\n", CATS[menuCursor].name, catModeName(catMode((uint8_t)menuCursor)),
                  saveSelection() ? "saved" : "NVS SAVE FAILED");
  } else if (menuCursor == CAT_COUNT) {
    if (!menuConfirmClear) menuConfirmClear = true;
    else { menuConfirmClear = false; clearSessionHits(); menuClearedMs = now; }
  } else { closeMenu(); return; }
  menuDirty = true;
}
static void uiKey(uint8_t key, uint32_t now) {
  ++keyEvents;
  if (uiMode == UI_SCAN) { if (key != KEY_PWR_LONG) openMenu(now); return; }
  menuLastKeyMs = now;
  menuCountdownUntil = 0;   // a key during the power-up window keeps the menu open
  switch (key) {
    case KEY_BOOT_SHORT: menuCursor = (menuCursor + 1) % MENU_ITEMS; menuScrollToCursor(); menuConfirmClear = false; menuDirty = true; break;
    case KEY_BOOT_LONG:  menuCursor = (menuCursor + MENU_ITEMS - 1) % MENU_ITEMS; menuScrollToCursor(); menuConfirmClear = false; menuDirty = true; break;
    case KEY_PWR_SHORT:  menuActivate(now); break;
    default:             closeMenu(); break;
  }
}
static void menuDrawRow(unsigned row, uint32_t now) {
  const unsigned item = menuTop + row;
  const int y = MENU_ROW_Y0 + (int)row * MENU_ROW_H;
  if (item >= MENU_ITEMS) { tft->fillRect(0, y, 240, MENU_ROW_H, UI_BLACK); return; }
  const bool highlighted = (item == menuCursor);
  uint16_t bg = 0x2104, ink = UI_WHITE;   // 0x2104: dark gray
  String left, right;
  if (item < CAT_COUNT) {
    const uint8_t mode = catMode((uint8_t)item);
    bg = colorBrightness(catColor((uint8_t)item), mode ? 45 : 12);
    if (!mode) ink = UI_DIM;
    left = CATS[item].name; right = catModeName(mode);
  } else if (item == CAT_COUNT) {
    if (menuConfirmClear) { bg = UI_DARK_RED; left = "CLEAR? PWR=YES"; }
    else if (menuClearedMs && now - menuClearedMs < 3000) left = "CLEARED";
    else { left = "CLEAR HITS"; right = String(matchedReports); }
  } else left = "EXIT TO SCAN";
  tft->fillRect(3, y + 2, 234, MENU_ROW_H - 4, bg);
  tft->drawRect(1, y, 238, MENU_ROW_H, highlighted ? UI_WHITE : UI_BLACK);
  tft->drawRect(2, y + 1, 236, MENU_ROW_H - 2, highlighted ? UI_WHITE : UI_BLACK);
  const int textY = y + (MENU_ROW_H - 16) / 2;
  tft->setTextColor(ink, bg);
  tft->setCursor(10, textY); tft->print(left);
  if (right.length()) { tft->setCursor(230 - 12 * (int)right.length(), textY); tft->print(right); }
}
static void renderMenu(uint32_t now) {
  if (tftFirstFrame) {
    tftFirstFrame = false;
    tft->fillScreen(UI_BLACK);
    for (unsigned i = 0; i < TFT_SLOTS; ++i) tftLines[i].valid = false;
    tickersReset();
    tftRssiPixels = -1; tftHitBarVersion = 0xFFFFFFFFu;
    menuDirty = true;
  }
  String head = "SELECT";
  if (menuCountdownUntil) {
    const int32_t left = (int32_t)(menuCountdownUntil - now);
    head += "  SCAN IN " + String(left > 0 ? (unsigned)((left + 999) / 1000) : 0u) + "s";
    // Power-up notice: oldest session files were overwritten (until DATA CLEAR).
    if (logWrapCount && ((now / 2000u) & 1u)) head = "OLD LOGS REPLACED x" + String(logWrapCount);
  } else head += " " + String(matchedReports) + " HITS " + String(storageFreePercent()) + "%";
  tftTicker(0, 5, 3, head, logWrapCount && menuCountdownUntil ? UI_AMBER : UI_CYAN, UI_BLACK, TFT_COLS);
  tftTicker(11, 5, 222, "BOOT:NEXT PWR:SET   HOLD BOOT:UP   HOLD PWR:EXIT", UI_DIM, UI_BLACK, TFT_COLS);
  if (menuDirty) { menuDirty = false; for (unsigned r = 0; r < MENU_ROWS; ++r) menuDrawRow(r, now); }
}

static void renderScreen() {
  if (!tftOK) return;
  const uint32_t now = millis();
  if (flashActive) return;   // the flash owns the panel; a full redraw follows it
  tft->setTextWrap(false);
  tft->setTextSize(2); // 12x16 px; NEVER reduce to size 1.
  if (uiMode == UI_MENU) { renderMenu(now); return; }
  if (tftFirstFrame) {
    tftFirstFrame = false;
    tft->fillScreen(UI_BLACK);
    tft->fillRect(0, 25, 240, 22, UI_WHITE);
    tft->drawFastHLine(0, 97, 240, UI_DIM);
    tft->drawFastHLine(0, 154, 240, UI_DIM);
    for (unsigned i = 0; i < TFT_SLOTS; ++i) tftLines[i].valid = false;
    tickersReset();
    tftRssiPixels = -1;
    tftHitBarVersion = 0xFFFFFFFFu;
  }
  tftText(0, 5, 4, "OUI DETECTION", UI_CYAN);

  const bool fix = validFix();
  const int sats = gps.satellites.isValid() ? (int)gps.satellites.value() : 0;
  tftText(1, 5, 28, fix ? "GPS FIX " + String(sats) + " SAT" : String("GPS SEARCHING"), UI_BLACK, UI_WHITE);

  // Screen gets only useful at-a-glance information. GPS coordinates, mph,
  // scanned and dropped totals are retained in JSONL/status, never shown here.
  // Rule hit count (starts at zero each power-up) and the detection bar.
  tftText(2, 5, 53, matchedReports > 9999 ? String("HITS:9999+") : "HITS:" + String(matchedReports), UI_WHITE, UI_BLACK, 9);
  renderHitBar(now);
  tftTicker(3, 5, 76, storageStatusLine(), UI_CYAN, UI_BLACK, TFT_COLS);

  if (latestDeviceId) {
    // Repeats: "RPT x3 LATER -85dBm" / "RPT x2 AWAY -91dBm" (seen again later /
    // elsewhere); first sightings keep "LAST #id -85dBm".
    const uint16_t headerColor = latestWasPriority ? UI_RED : latestWasRepeat ? UI_CYAN : UI_GREEN;
    String head;
    if (latestWasRepeat) {
      head = "RPT x" + String(latestTotal);
      if (latestRepeatKind == REP_LATER) head += " LATER"; else if (latestRepeatKind == REP_ELSEWHERE) head += " AWAY";
      head += " " + String(latestRSSI) + "dBm";
    } else head = "LAST #" + String(latestDeviceId) + " " + String(latestRSSI) + "dBm";
    tftTicker(4, 5, 103, head, headerColor, UI_BLACK, TFT_COLS);
    String label = latestName[0] ? String(latestName) : aliasFor(latestMac);
    if (!label.length()) label = shortWatchLabel(String(latestLabel));
    tftTicker(5, 5, 125, label, UI_WHITE, UI_BLACK, TFT_COLS);
    // RSSI strength bar: redrawn only when its length or color changes.
    const int bounded = constrain((int)latestRSSI, -100, -30);
    const int pixels = map(bounded, -100, -30, 0, 225);
    const uint16_t barColor = rssiBarColor(latestRSSI);
    if (pixels != tftRssiPixels || barColor != tftRssiColor) {
      tftRssiPixels = pixels; tftRssiColor = barColor;
      tft->drawRect(5, 145, 229, 6, UI_DIM);
      tft->fillRect(7, 147, 225, 2, UI_BLACK);
      if (pixels > 0) tft->fillRect(7, 147, pixels, 2, barColor);
    }
  } else {
    tftText(4, 5, 103, watchCount ? "AWAITING MATCH" : "NO RULES LOADED", UI_DIM);
    // Power state (battery %, charging/USB) until the first hit takes this slot.
    tftTicker(5, 5, 125, axp2101PowerLine(), UI_DIM, UI_BLACK, TFT_COLS);
  }

  // Devices currently advertising (two or more packets, heard within 8 s) in
  // SHOW categories. Live presence, independent of the 60 s report rule.
  uint16_t ids[MAX_DEVICES];
  unsigned total = 0;
  for (uint16_t i=0;i<MAX_DEVICES;++i) {
    if (tracks[i].used && tracks[i].shown && tracks[i].packets >= 2 &&
        (uint32_t)(now - tracks[i].lastSeen) <= WATCH_TIMEOUT_MS) ids[total++] = i;
  }
  const unsigned rows = 3;
  const unsigned pages = max(1u, (total + rows - 1) / rows);
  const unsigned page = (now / 5000UL) % pages;
  String header = "REPEATS:" + String(total);
  if (pages > 1) header += " " + String(page+1) + "/" + String(pages);
  tftText(7, 5, 158, header, UI_CYAN);

  // Three independently dimmed devices at once. Larger lists page every 5s.
  // Each line uses exactly the same 2x font as OUI DETECTION.
  for (unsigned row=0;row<rows;++row) {
    const unsigned index = page*rows + row;
    const unsigned y = 179 + row*19;
    if (index >= total) {
      // Spaces carry no glyph pixels; a non-black ink keeps the opaque black
      // background active so the previous row text is overwritten.
      if (tftTicker(8 + row, 5, y, "", UI_DIM, UI_BLACK, TFT_COLS)) tftRowMarker(y, UI_BLACK);
      continue;
    }
    const TrackRecord& t = tracks[ids[index]];
    const uint8_t pct = rssiBrightness(t.recentRssi);
    const uint16_t ink = colorBrightness(t.priority ? UI_RED : UI_AMBER, pct);
    String name = aliasFor(t.mac);
    if (!name.length()) name = shortWatchLabel(String(t.label));
    const String prefix = String(t.presenceEscalated ? "!" : "#") + String(t.id) + " ";
    if (tftTicker(8 + row, 5, y, prefix + name, ink, UI_BLACK, TFT_COLS)) tftRowMarker(y, ink);
  }
}

// ---------------------------------------------------------------------
// Keys and screen service, called every loop() pass.
// ---------------------------------------------------------------------
static bool pmuKeySetup() {
  const int en = axp2101Read(AXP2101_REG_INTEN2);
  if (en < 0) return false;
  if (!axp2101Write(AXP2101_REG_INTEN2, (uint8_t)(en | 0x0C))) return false;   // short + long press flags
  axp2101Write(AXP2101_REG_INTSTS2, 0xFF);   // write-1-to-clear whatever the power-up left behind
  return true;
}
static void keysService(uint32_t now) {
  static uint32_t lastPollMs = 0;
  if (now - lastPollMs < 10) return;
  lastPollMs = now;
  const bool raw = digitalRead(BOOT_KEY_PIN) == LOW;
  if (raw != bootRaw) { bootRaw = raw; bootRawSinceMs = now; }
  else if (raw != bootDown && now - bootRawSinceMs >= KEY_DEBOUNCE_MS) {
    bootDown = raw;
    if (bootDown) { bootDownMs = now; bootLongFired = false; }
    else if (!bootLongFired) uiKey(KEY_BOOT_SHORT, now);
  }
  if (bootDown && !bootLongFired && now - bootDownMs >= KEY_LONG_MS) { bootLongFired = true; uiKey(KEY_BOOT_LONG, now); }
  if (pmuKeyOK && now - pmuKeyLastPollMs >= PMU_KEY_POLL_MS) {
    pmuKeyLastPollMs = now;
    const int st = axp2101Read(AXP2101_REG_INTSTS2);
    if (st > 0 && (st & 0x0C)) {
      axp2101Write(AXP2101_REG_INTSTS2, (uint8_t)(st & 0x0C));
      uiKey((st & 0x08) ? KEY_PWR_SHORT : KEY_PWR_LONG, now);
    }
  }
}
static void uiService(uint32_t now) {
  flashService(now);
  if (flashActive) return;
  if (uiMode == UI_MENU) {
    if (menuCountdownUntil && (int32_t)(now - menuCountdownUntil) >= 0) { closeMenu(); return; }
    if (!menuCountdownUntil && now - menuLastKeyMs >= MENU_IDLE_MS) { closeMenu(); return; }
    if (menuClearedMs && now - menuClearedMs >= 3000) { menuClearedMs = 0; menuDirty = true; }
    if (menuDirty) renderScreen();
  }
  tickerService(now);
  if (now - lastTftMs >= DISPLAY_PERIOD_MS) {
    lastTftMs = now;
    renderScreen();
  }
}

static void emitStatus() {
  String line = "{\"event\":\"status\",\"v\":1,\"uptime_ms\":" + String(millis());
  line += ",\"flash_bytes\":" + String(ESP.getFlashChipSize());
  line += ",\"psram_bytes\":" + String(ESP.getPsramSize());
  line += ",\"ble_reports\":" + String(seenReports);
  line += ",\"packets_scanned\":" + String(scanPackets);
  line += ",\"packets_discarded_unmatched\":" + String(unmatchedPackets);
  line += ",\"watch_rules\":" + String(watchCount);
  line += ",\"aliases\":" + String(aliasCount);
  line += ",\"active_repeats\":" + String(activeWatchedRepeats(millis()));
  line += ",\"prolonged_presence_events\":" + String(prolongedEvents);
  line += ",\"matched_reports\":" + String(matchedReports);
  line += ",\"track_ids\":" + String(nextId - 1);
  line += ",\"queue_dropped\":" + String(droppedQueue);
  line += ",\"scan_callbacks\":" + String(scanCallbackCount);
  line += ",\"scan_discovered\":" + String(scanDiscoveredCount);
  line += ",\"scan_rsp_queued\":" + String(scanRspQueued);
  line += ",\"scan_rsp_merged\":" + String(scanRspMerged);
  line += ",\"watch_rules_custom\":" + String(customRuleCount);
  line += ",\"scan_end_events\":" + String(scanEndEvents);
  line += ",\"scan_window_ms\":" + String(bleScanWindowMs);
  line += ",\"scan_restart_failures\":" + String(scanRestartFailures);
  line += ",\"scan_watchdog_restarts\":" + String(scanWatchdogRestarts);
  line += ",\"scan_alive\":" + String(scanAlive(millis()) ? "true" : "false");
  line += ",\"ble_quiet_for_wifi\":" + String(bleQuietActive ? "true" : "false");
  line += ",\"ble_quiet_events\":" + String(bleQuietEvents);
  { const int il = axp2101Read(AXP2101_REG_VBUS_ILIM);
    static const int ilimMa[] = {100, 500, 900, 1000, 1500, 2000, 0, 0};
    line += ",\"vbus_current_limit_ma\":" + String(il < 0 ? 0 : ilimMa[il & 7]); }
  line += ",\"free_heap\":" + String(ESP.getFreeHeap());
  line += ",\"min_free_heap\":" + String(ESP.getMinFreeHeap());
  line += ",\"ap_stations\":" + String((!wifiEnabled || wifiStaMode) ? 0u : (unsigned)WiFi.softAPgetStationNum());
  line += ",\"queue_high_water\":" + String(qaQueueHigh);
  line += ",\"queue_now\":" + String(bleQueue ? uxQueueMessagesWaiting(bleQueue) : 0);
  line += ",\"raw_malformed\":" + String(qaMalformed);
  line += ",\"ad_with_name\":" + String(qaNameFields);
  line += ",\"ad_with_company\":" + String(qaCompanyFields);
  line += ",\"ad_with_service\":" + String(qaServiceFields);
  line += ",\"duplicates_suppressed\":" + String(duplicateSuppressed);
  line += ",\"repeat_min_ms\":" + String(REPEAT_REPORT_MIN_MS);
  line += ",\"selection_filtered\":" + String(selectionFiltered);
  { String sel; for (unsigned i = 0; i < CAT_COUNT; ++i) { if (i) sel += ','; sel += String(CATS[i].key) + "=" + String(catModeName(catMode((uint8_t)i))); }
    line += ",\"selection\":" + asJsonString(sel.c_str()); }
  line += ",\"flash_mask\":" + String(catFlashMask);
  line += ",\"quiet_mask\":" + String(catQuietMask);
  line += ",\"quiet_suppressed\":" + String(quietSuppressed);
  line += ",\"known_devices\":" + String(knownCount) + ",\"known_saves\":" + String(knownSaves) + ",\"known_evictions\":" + String(knownEvictions);
  line += ",\"storage_total_kb\":" + String((unsigned long)(flashMounted ? LittleFS.totalBytes() / 1024 : 0));
  line += ",\"storage_free_kb\":" + String((unsigned long)(flashFreeBytes() / 1024));
  line += ",\"log_wrapped\":" + String(logWrapCount);
  line += ",\"flash_events\":" + String(flashEvents);
  line += ",\"key_events\":" + String(keyEvents);
  line += ",\"pmu_key\":" + String(pmuKeyOK ? "true" : "false");
  line += ",\"screen\":" + asJsonString(uiMode == UI_MENU ? "menu" : "scan");
  line += ",\"epoch\":" + String(sessionEpoch);
  line += "," + W10SubG::statusJson();
  line += ",\"track_evictions\":" + String(tableEvictions);
  line += ",\"gps_chars\":" + String(gps.charsProcessed());
  line += ",\"log_flash\":" + String(flashLogging ? "true" : "false");
  line += ",\"log_flash_full\":" + String(flashFull ? "true" : "false");
  line += ",\"flash_free_bytes\":" + String((unsigned long)flashFreeBytes());
  if (flashLogging) line += ",\"log_file\":" + asJsonString(logFilename);
  line += ",\"wifi\":" + asJsonString(!wifiEnabled ? "off" : wifiUp ? (wifiStaMode ? "sta_up" : "ap_up") : (wifiStaMode ? "sta_connecting" : "ap_down"));
  line += ",\"wifi_ip\":" + asJsonString(wifiIpText);
  line += ",\"web_requests\":" + String(webRequests);
  line += ",\"audio_ready\":" + String(W10Audio::ready ? "true" : "false");
  line += ",\"audio_enabled\":" + String(W10Audio::enabled ? "true" : "false");
  appendGps(line);
  line += '}';
  Serial.println(line); // Health telemetry, never written as a detection log.
}

static void reportScanQA() {
  Serial.printf("SCAN QA: discovered=%lu result_callbacks=%lu scan_rsp_queued=%lu scan_rsp_merged=%lu processed=%lu queue_dropped=%lu queue_now=%u queue_high=%lu queue_capacity=%u\n",
    (unsigned long)scanDiscoveredCount,(unsigned long)scanCallbackCount,
    (unsigned long)scanRspQueued,(unsigned long)scanRspMerged,(unsigned long)scanPackets,
    (unsigned long)droppedQueue,(unsigned)(bleQueue?uxQueueMessagesWaiting(bleQueue):0),
    (unsigned long)qaQueueHigh,(unsigned)actualQueueDepth);
  Serial.printf("SCAN QA: rules=%u (%u built-in + %u custom) unmatched=%lu matched=%lu\n",(unsigned)watchCount,
    (unsigned)(watchCount-customRuleCount),(unsigned)customRuleCount,
    (unsigned long)unmatchedPackets,(unsigned long)matchedReports);
  Serial.printf("SCAN QA: empty=%lu malformed=%lu truncated=%lu with_name=%lu with_company=%lu with_services=%lu scan_restarts=%lu\n",
    (unsigned long)scanEmptyPackets,(unsigned long)qaMalformed,(unsigned long)qaTruncated,
    (unsigned long)qaNameFields,(unsigned long)qaCompanyFields,(unsigned long)qaServiceFields,
    (unsigned long)scanEndEvents);
  Serial.printf("SCAN QA: matched OUI=%lu MAC=%lu CID=%lu SVC=%lu NAME=%lu META=%lu UUID128=%lu\n",
    (unsigned long)qaMatchTypes[0],(unsigned long)qaMatchTypes[1],
    (unsigned long)qaMatchTypes[2],(unsigned long)qaMatchTypes[3],
    (unsigned long)qaMatchTypes[4],(unsigned long)qaMatchTypes[5],
    (unsigned long)qaMatchTypes[6]);
  Serial.println("SCAN QA: unmatched raw advertisements are never printed or saved");
}

// =====================================================================
// Web heat map. The W10 joins the phone's hotspot (credentials saved once
// over USB with WIFI SET) or, without credentials, opens its own access
// point. A small HTTP server serves an interactive Leaflet heat map of the
// logged hits plus a byte-offset tail API, so the page updates live while
// driving. Only matched detections (already logged) are ever served.
// BLE scanning continues while WiFi is up; the shared radio costs some
// scan time, so WIFI OFF is available for pure logging runs.
// =====================================================================

static const char WEB_PAGE[] PROGMEM =
  "<!DOCTYPE html>\n"
  "<html><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">\n"
  "<title>W10 OUI DETECTION</title>\n"
  "<link rel=\"stylesheet\" href=\"/lib/leaflet.css\">\n"
  "<style>\n"
  "html,body{margin:0;height:100%;background:#0b0b0e;color:#ddd;font:14px system-ui,sans-serif}\n"
  "#map{position:absolute;top:0;left:0;right:0;bottom:0;background:#0b0b0e}\n"
  "#bar{position:absolute;top:0;left:0;right:0;z-index:1000;background:rgba(0,0,0,.8);padding:6px 10px;display:flex;flex-wrap:wrap;gap:8px;align-items:center}\n"
  "#bar b{color:#5ff}\n"
  "#st{font-size:12px;color:#bbb}\n"
  "button{background:#333;color:#eee;border:1px solid #666;border-radius:4px;padding:4px 8px}\n"
  "button.on{background:#176;border-color:#3c9}\n"
  "#list{position:absolute;bottom:0;left:0;right:0;max-height:30%;overflow:auto;z-index:1000;background:rgba(0,0,0,.85);font-size:12px}\n"
  "#list.hidden{display:none}\n"
  ".leaflet-top{top:64px}\n"
  ".leaflet-container{background:#0b0b0e}\n"
  "body:not(.vec) .leaflet-tile-pane{filter:invert(1) hue-rotate(180deg) brightness(.82) saturate(.75)}\n"
  "#localInfo{font-size:13px;color:#9f9;margin:6px 0}\n"
  ".leaflet-popup-content-wrapper,.leaflet-popup-tip{background:#1c1c22;color:#eee}\n"
  ".leaflet-popup-content button{margin-top:6px;margin-right:6px}\n"
  "#list .r{padding:4px 8px 4px 10px;border-top:1px solid #222;border-left:8px solid #888;display:flex;gap:8px;align-items:center}\n"
  "#list .r.hl{background:#243}\n"
  "#list .r .c{min-width:22px;height:22px;border-radius:11px;color:#000;font-weight:bold;font-size:12px;display:flex;align-items:center;justify-content:center}\n"
  "#list .r .t{flex:1;overflow:hidden;white-space:nowrap;text-overflow:ellipsis}\n"
  "#list .r .t b{color:#fff}\n"
  "#list .r .k{color:#5ff}\n"
  "#list .r .m{color:#999}\n"
  ".dm .dot{width:22px;height:22px;border-radius:11px;border:2px solid #fff;box-shadow:0 0 0 1px #000;color:#000;font:bold 12px system-ui,sans-serif;display:flex;align-items:center;justify-content:center;box-sizing:border-box}\n"
  ".dm .dot.hl{border-color:#5ff;box-shadow:0 0 0 3px #5ff}\n"
  ".dm .dot.rot{border-style:dashed}\n"
  "#sel,#mc{position:absolute;top:0;left:0;right:0;bottom:0;z-index:2000;background:#111;overflow:auto;padding:10px 12px 24px}\n"
  "#sel.hidden,#mc.hidden{display:none}\n"
  ".ph{display:flex;justify-content:space-between;align-items:center;gap:8px;margin-bottom:6px}\n"
  ".ph p{margin:0;font-size:13px;color:#aaa}\n"
  ".row{display:flex;gap:8px;margin:8px 0}\n"
  ".big{flex:1;display:flex;justify-content:space-between;align-items:center;min-height:60px;font-size:20px;border-left:14px solid #888;border-radius:8px;text-align:left;padding:0 14px}\n"
  ".big .st2{font-size:15px;color:#9f9}\n"
  ".big.m0{opacity:.4}\n"
  ".big.m1 .st2{color:#8df}\n"
  ".big.m2 .st2{color:#fc6}\n"
  ".fl{width:66px;min-height:60px;font-size:12px;border-radius:8px}\n"
  ".fl.on{background:#652;border-color:#fa4}\n"
  ".fl.q.on{background:#246;border-color:#4af}\n"
  ".wide{width:100%;min-height:56px;margin-top:12px;font-size:17px;border-radius:8px}\n"
  "#bClear{background:#411;border-color:#f55}\n"
  "#bClearAll{background:#511;border-color:#f33}\n"
  "#prog{height:10px;background:#333;border-radius:5px;margin:8px 0;overflow:hidden}\n"
  "#prog div{height:100%;width:0;background:#3c9}\n"
  "canvas#fallback{position:absolute;top:0;left:0;width:100%;height:100%;display:none}\n"
  "</style></head><body>\n"
  "<div id=\"map\"></div><canvas id=\"fallback\"></canvas>\n"
  "<div id=\"bar\"><b>W10 OUI</b><span id=\"st\">loading</span>\n"
  "<button id=\"bHeat\" class=\"on\">heat</button><button id=\"bDots\" class=\"on\">dots</button>\n"
  "<button id=\"bFollow\" class=\"on\">follow GPS</button><button id=\"bAll\" class=\"on\">all sessions</button><button id=\"bFit\">fit</button><button id=\"bList\" class=\"on\">list</button><button id=\"bSel\">select</button><button id=\"bMap\">map cache</button></div>\n"
  "<div id=\"list\"></div>\n"
  "<div id=\"sel\" class=\"hidden\"><div class=\"ph\"><div><b>Detections</b><p>Tap a category: SHOW+REC &gt; SHOW &gt; REC &gt; OFF. SHOW = screen, sound, bar. REC = log (this map). FLASH = 2 s screen flash. QUIET = first sighting silent; only a stable identity seen again later or elsewhere notifies.</p></div><button id=\"bSelClose\">close</button></div>\n"
  "<div id=\"selList\"></div><button id=\"bClear\" class=\"wide\">CLEAR HITS recorded since power-on</button><button id=\"bClearAll\" class=\"wide\">CLEAR ALL DATA (every session log, repeat counts; names are kept)</button></div>\n"
  "<div id=\"mc\" class=\"hidden\"><div class=\"ph\"><div><b>Offline map</b><p>Three parts make the map work with no connection. 1: the page and the detections always come from the W10. 2: the map library (Leaflet) is installed once into the W10's flash with the button below, while the phone has internet. 3: street tiles (OpenStreetMap, drawn in dark mode) are kept in this phone's browser as they are viewed; cache areas here while online. Local street names need zoom 15 and up, which caches as you pan around home and work. The tile cache belongs to this page address, so always open the page the same way (the W10's own WiFi, 192.168.4.1).</p></div><button id=\"bMcClose\">close</button></div>\n"
  "<div id=\"localInfo\"></div>\n"
  "<div id=\"libInfo\">library: checking...</div><button id=\"bLibInstall\" class=\"wide\">Install map library on the W10 (one time, needs internet)</button>\n"
  "<div id=\"mcInfo\">...</div><div id=\"prog\"><div id=\"progBar\"></div></div>\n"
  "<button id=\"bCacheView\" class=\"wide\">Cache this view, 4 zoom levels down</button>\n"
  "<button id=\"bCacheSoCal\" class=\"wide\">Cache Southern California overview (LA, OC, SD; zoom 8 to 13)</button>\n"
  "<button id=\"bCacheStop\" class=\"wide\">Stop</button><button id=\"bCacheClear\" class=\"wide\" style=\"background:#411;border-color:#f55\">Clear tile cache</button></div>\n"
  "<script src=\"/lib/leaflet.js\"></script>\n"
  "<script src=\"/lib/leaflet-heat.js\"></script>\n"
  "<script>\n"
  "const S={dev:new Map(),heatPts:[],sessions:[],cur:null,off:{},heat:true,dots:true,follow:true,all:true,map:null,hl:null,dl:null,me:null,status:{},epoch:null,dirty:false,hlId:null,cats:null,loading:false};\n"
  "const CAT_COLOR={axon:'#ff0000',flock:'#ff8100',raven:'#ffffff',ring:'#00ff00',drone:'#39beff',tracker:'#00ffff',glasses:'#ff00ff',flipper:'#ffff00',radio:'#8300ff',lora:'#ff94ff',other:'#ffa500'};\n"
  "const $=id=>document.getElementById(id);\n"
  "function catOf(l){l=(l||'').toLowerCase();const T=[['axon',['axon','taser','bodyworn','bwcdevice','body camera']],['flock',['flock','xuntong','penguin','fs ext','fs-hex','pigvision']],['raven',['raven','gunshot']],['drone',['dji','parrot','skydio','remote id','drone']],['tracker',['tile','chipolo','smarttag','find my','find hub','tracker','dult']],['glasses',['meta','ray-ban','snap','vuzix','glasses']],['flipper',['flipper']],['lora',['meshtastic','lorawan','lora ']],['radio',['radio keyed']],['ring',['ring']]];for(const [k,w] of T)if(w.some(x=>l.includes(x)))return k;return 'other';}\n"
  "function colorOf(c){return (S.cats&&S.cats[c])||CAT_COLOR[c]||'#ffa500';}\n"
  "function uniq(o){if(o.unique_id!==undefined)return !!o.unique_id;if(o.event==='subg')return !String(o.mac).startsWith('RF:');if(o.addr_type===0)return true;const f=parseInt(String(o.mac).slice(0,2),16);return (f&0xC0)===0xC0;}\n"
  "function dist(a,b,c,d){const R=6371000,p=Math.PI/180,x=(c-a)*p,y=(d-b)*p,h=Math.sin(x/2)**2+Math.cos(a*p)*Math.cos(c*p)*Math.sin(y/2)**2;return 2*R*Math.asin(Math.sqrt(h));}\n"
  "function shortLab(l){return (l||'match').replace(/^Possible /,'').replace(/ \\(.*$/,'');}\n"
  "function ago(t){if(!(t>0))return '';const s=(Date.now()-t)/1000;if(s<90)return 'now';if(s<3600)return Math.round(s/60)+' min';if(s<86400)return (s/3600).toFixed(1)+' h';return Math.round(s/86400)+' d';}\n"
  "function fade(t){if(!(t>0))return .6;const a=Date.now()-t;if(a<3600e3)return 1;return Math.max(.35,1-(a-3600e3)/(23*3600e3)*.65);}\n"
  "function addRec(o){\n"
  "  if(!(o.event==='ble'||o.event==='subg')||o.watch_match===false)return;\n"
  "  const id=o.mac;if(!id)return;const cat=o.category||catOf(o.device_guess||o.matched_signature);const t=o.utc\?Date.parse(o.utc):NaN;\n"
  "  const has=o.gps_fix&&typeof o.lat==='number'&&typeof o.lon==='number';\n"
  "  let d=S.dev.get(id);\n"
  "  if(!d){d={id,cat,lab:'',name:'',n:0,recs:0,maxTotal:0,pri:false,uniq:uniq(o),last:NaN,rssi:o.rssi,spots:[],markers:[],row:null,kind:'first',conf:'',method:''};S.dev.set(id,d);}\n"
  "  const newer=!(t<d.last);   // sessions load newest first; only a newer record updates the \"latest\" fields\n"
  "  d.recs++;d.maxTotal=Math.max(d.maxTotal,o.total||0);d.n=Math.max(d.recs,d.maxTotal);d.pri=d.pri||!!o.priority_match;\n"
  "  if(o.label)d.name=o.label;else if(o.alias&&!d.name)d.name=o.alias;\n"
  "  if(newer){d.cat=cat;d.lab=o.device_guess||o.matched_signature||d.lab;d.conf=o.confidence||d.conf;d.method=o.match_method||d.method;if(o.repeat_kind)d.kind=o.repeat_kind;d.rssi=o.rssi;if(t>0)d.last=t;}\n"
  "  if(has){let sp=d.spots.find(s=>dist(s.lat,s.lon,o.lat,o.lon)<150);\n"
  "    if(sp){sp.n++;sp.lat+=(o.lat-sp.lat)/sp.n;sp.lon+=(o.lon-sp.lon)/sp.n;if(!(t<=sp.last))sp.last=t;sp.rssi=Math.max(sp.rssi,o.rssi);}\n"
  "    else{sp={lat:o.lat,lon:o.lon,n:1,last:t,first:t,rssi:o.rssi};d.spots.push(sp);}\n"
  "    if(newer)d.lastSpot=sp;S.heatPts.push([o.lat,o.lon,.6]);if(S.hl)S.hl.addLatLng([o.lat,o.lon,.6]);}\n"
  "  d.dirty=true;S.dirty=true;\n"
  "}\n"
  "function ingest(txt){for(const line of txt.split('\\n')){if(line[0]!=='{')continue;try{addRec(JSON.parse(line))}catch(e){}}}\n"
  "function dotHtml(d){const c=colorOf(d.cat);return `<div class=\"dot${S.hlId===d.id\?' hl':''}${d.uniq\?'':' rot'}\" style=\"background:${c};opacity:${fade(d.last).toFixed(2)}\">${d.n>1\?d.n:''}</div>`;}\n"
  "// Every value that came from the unit or the air (labels, names, ids) is\n"
  "// escaped before it is placed into HTML.\n"
  "function h(v){return String(v==null\?'':v).replace(/[&<>\"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','\"':'&quot;',\"'\":'&#39;'}[c]));}\n"
  "function popupHtml(d){const sp=d.spots.length;return `<b style=\"color:${colorOf(d.cat)}\">${d.name\?h(d.name)+' &middot; ':''}${h(shortLab(d.lab))}</b><br>${h(d.cat)} &middot; ${h(d.id)}${d.uniq\?'':' (rotating address)'}<br>seen ${d.n}x${sp>1\?' at '+sp+' places':''}${d.kind!=='first'\?' &middot; last repeat: '+h(d.kind):''}<br>${h(d.rssi)} dBm &middot; ${d.last>0\?new Date(d.last).toLocaleString():'no GPS time'}<br><button data-n=\"${h(d.id)}\">name</button><button data-l=\"${h(d.id)}\">show in list</button>`;}\n"
  "function renderDevice(d){\n"
  "  for(const m of d.markers)S.dl&&S.dl.removeLayer(m);d.markers=[];\n"
  "  if(S.dl)for(const sp of d.spots){const m=L.marker([sp.lat,sp.lon],{icon:L.divIcon({className:'dm',html:dotHtml(d),iconSize:[22,22],iconAnchor:[11,11]}),zIndexOffset:d.pri\?500:0});\n"
  "    m.bindPopup(()=>popupHtml(d));m.on('click',()=>{hilite(d.id,true);});d.markers.push(m);S.dl.addLayer(m);}\n"
  "  if(!d.row){d.row=document.createElement('div');d.row.className='r';d.row.onclick=()=>{focusDev(d);};}\n"
  "  d.row.style.borderLeftColor=colorOf(d.cat);\n"
  "  d.row.innerHTML=`<span class=\"c\" style=\"background:${colorOf(d.cat)};opacity:${fade(d.last).toFixed(2)}\">${d.n}</span><span class=\"t\"><b>${h(d.name||shortLab(d.lab))}</b>${d.name\?' <span class=\"m\">'+h(shortLab(d.lab))+'</span>':''} ${d.kind!=='first'\?'<span class=\"k\">'+h(d.kind)+'</span>':''} <span class=\"m\">${h(d.rssi)}dBm ${ago(d.last)}${d.uniq\?'':' rot'}</span></span>`;\n"
  "  d.row.classList.toggle('hl',S.hlId===d.id);\n"
  "}\n"
  "function renderAll(){\n"
  "  const l=$('list');const devs=[...S.dev.values()];\n"
  "  for(const d of devs)if(d.dirty){renderDevice(d);d.dirty=false;}\n"
  "  devs.sort((a,b)=>((b.last||0)-(a.last||0)));\n"
  "  const frag=document.createDocumentFragment();for(const d of devs.slice(0,400))frag.appendChild(d.row);l.innerHTML='';l.appendChild(frag);\n"
  "  S.dirty=false;\n"
  "}\n"
  "function hilite(id,scroll){if(S.hlId&&S.dev.get(S.hlId)){const o=S.dev.get(S.hlId);S.hlId=null;o.dirty=true;}S.hlId=id;const d=S.dev.get(id);if(d){d.dirty=true;renderAll();if(scroll&&d.row)d.row.scrollIntoView({block:'nearest'});}}\n"
  "function focusDev(d){hilite(d.id,false);S.follow=false;$('bFollow').className='';const sp=d.lastSpot||d.spots[0];if(sp&&S.map){S.map.setView([sp.lat,sp.lon],Math.max(S.map.getZoom(),15),{animate:true});const m=d.markers.find(x=>x.getLatLng().lat===sp.lat&&x.getLatLng().lng===sp.lon)||d.markers[0];if(m)setTimeout(()=>m.openPopup(),250);}}\n"
  "document.addEventListener('click',async e=>{const n=e.target.getAttribute&&e.target.getAttribute('data-n'),l=e.target.getAttribute&&e.target.getAttribute('data-l');\n"
  "  if(n){const d=S.dev.get(n);if(!d)return;if(!d.uniq&&!confirm('This address rotates; a name only matches while the device keeps it. Name it anyway\?'))return;const v=prompt('Name for this device (mother, drone 1, ...). Empty removes the name.',d.name||'');if(v===null)return;\n"
  "    try{await fetch(`/api/name\?id=${encodeURIComponent(n)}&label=${encodeURIComponent(v.slice(0,19))}`,{cache:'no-store'});}catch(x){}d.name=v.slice(0,19);d.dirty=true;renderAll();S.map.closePopup();}\n"
  "  if(l){const d=S.dev.get(l);if(d){$('list').classList.remove('hidden');$('bList').className='on';hilite(l,true);}}});\n"
  "async function tail(file){let off=S.off[file]||0;\n"
  "  for(let i=0;i<60;i++){const r=await fetch(`/api/tail\?file=${encodeURIComponent(file)}&offset=${off}`,{cache:'no-store'});if(!r.ok)break;\n"
  "    const next=+r.headers.get('X-Offset');const txt=await r.text();if(txt.length)ingest(txt);\n"
  "    if(!(next>off))break;off=next;if(r.headers.get('X-End')==='1')break;}\n"
  "  S.off[file]=off;}\n"
  "function fmtKb(k){return k>=1024\?(k/1024).toFixed(1)+' MB':k+' kB';}\n"
  "async function refreshStatus(){\n"
  "  try{const r=await fetch('/api/status',{cache:'no-store'});const j=await r.json();S.status=j;\n"
  "    if(S.epoch!=null&&j.epoch!==S.epoch){location.reload();return;}S.epoch=j.epoch;\n"
  "    const pct=j.storage_total_kb\?Math.round(100*j.storage_free_kb/j.storage_total_kb):0;\n"
  "    $('st').textContent=`${j.offline\?' W10 OFF, showing the mirror |':''} hits ${j.matched_reports} | ${S.dev.size} devices | gps ${j.gps_fix\?'fix '+j.sats+' sat':'searching'} | store ${fmtKb(j.storage_free_kb||0)} free (${pct}%)${j.log_wrapped\?' | oldest logs replaced x'+j.log_wrapped:''}${j.subg&&j.subg.present&&j.subg.enabled\?' | lora '+j.subg.lora_decoded:''}${S.mapSrc\?' | '+S.mapSrc:''}`;\n"
  "    if(j.log_file&&j.log_file!==S.cur){S.cur=j.log_file;}\n"
  "    if(S.map&&j.gps_fix){const ll=[j.lat,j.lon];if(!S.me){S.me=L.circleMarker(ll,{radius:8,color:'#5ff',weight:2,fillOpacity:.4}).addTo(S.map);}else S.me.setLatLng(ll);\n"
  "      if(S.follow)S.map.setView(ll,Math.max(S.map.getZoom(),14),{animate:false});}\n"
  "  }catch(e){$('st').textContent=' no link to the W10';}\n"
  "}\n"
  "async function loadDevices(){try{const r=await fetch('/api/devices',{cache:'no-store'});const j=await r.json();for(const k of j.devices||[]){let d=S.dev.get(k.id);\n"
  "  if(!d){if(!(k.lat!==undefined))continue;d={id:k.id,cat:k.cat,lab:'',name:'',n:0,recs:0,maxTotal:0,pri:false,uniq:true,last:NaN,rssi:-99,spots:[],markers:[],row:null,kind:'first',conf:'',method:''};S.dev.set(k.id,d);\n"
  "    const t=k.last\?Date.parse(k.last):NaN;d.spots.push({lat:k.lat,lon:k.lon,n:k.count,last:t,first:t,rssi:-99});d.lastSpot=d.spots[0];d.last=t;d.lab='remembered identity (older sessions)';}\n"
  "  d.maxTotal=Math.max(d.maxTotal,k.count||0);d.n=Math.max(d.recs,d.maxTotal);if(k.label)d.name=k.label;d.dirty=true;S.dirty=true;}}catch(e){}}\n"
  "async function loadSessions(){\n"
  "  if(S.loading)return;S.loading=true;\n"
  "  try{const r=await fetch('/api/sessions',{cache:'no-store'});const j=await r.json();S.sessions=j.sessions||[];\n"
  "    const names=S.sessions.map(s=>s.name);const files=S.all\?names.slice().reverse():(S.cur\?[S.cur]:names.slice(-1));\n"
  "    for(const f of files){await tail(f);if(S.dirty)renderAll();}\n"
  "    await loadDevices();renderAll();fit();}finally{S.loading=false;}\n"
  "}\n"
  "function fit(){if(!S.map||!S.heatPts.length)return;const b=L.latLngBounds(S.heatPts.map(p=>[p[0],p[1]]));S.map.fitBounds(b.pad(.15));}\n"
  "// ---- offline tile cache (IndexedDB) ----\n"
  "const DB=(()=>{let p=null;return ()=>p||(p=new Promise((res,rej)=>{try{const r=indexedDB.open('w10tiles',1);r.onupgradeneeded=()=>r.result.createObjectStore('t');r.onsuccess=()=>res(r.result);r.onerror=()=>rej(r.error);}catch(e){rej(e)}}));})();\n"
  "async function tget(k){try{const db=await DB();return await new Promise((res,rej)=>{const q=db.transaction('t').objectStore('t').get(k);q.onsuccess=()=>res(q.result||null);q.onerror=()=>rej(q.error);});}catch(e){return null}}\n"
  "async function tput(k,b){try{const db=await DB();db.transaction('t','readwrite').objectStore('t').put(b,k);}catch(e){}}\n"
  "async function tcount(){try{const db=await DB();return await new Promise((res,rej)=>{const q=db.transaction('t').objectStore('t').count();q.onsuccess=()=>res(q.result);q.onerror=()=>rej(q.error);});}catch(e){return 0}}\n"
  "async function tclear(){try{const db=await DB();db.transaction('t','readwrite').objectStore('t').clear();}catch(e){}}\n"
  "const TILE='https://server.arcgisonline.com/ArcGIS/rest/services/World_Street_Map/MapServer/tile/{z}/{y}/{x}';   // Esri street tiles (no key), turned dark by the CSS filter; openstreetmap.org blocks pages it cannot attribute\n"
  "function tileUrl(z,x,y){return TILE.replace('{z}',z).replace('{x}',x).replace('{y}',y);}\n"
  "const Cached=L.TileLayer.extend({createTile:function(c,done){const img=document.createElement('img');img.alt='';const uz=c.z+(this.options.zoomOffset||0);const k=`${uz}/${c.x}/${c.y}`;const url=tileUrl(uz,c.x,c.y);\n"
  "  (async()=>{let b=await tget(k);if(!b){try{const r=await fetch(url);if(r.ok){b=await r.blob();tput(k,b);}}catch(e){}}\n"
  "    if(b){img.onload=()=>{URL.revokeObjectURL(img.src);done(null,img);};img.onerror=()=>done(new Error('tile'),img);img.src=URL.createObjectURL(b);}else done(new Error('offline'),img);})();\n"
  "  return img;}});\n"
  "let cacheStop=false;\n"
  "function tilesFor(b,z){const n=2**z,lon2x=l=>Math.floor((l+180)/360*n),lat2y=l=>{const r=l*Math.PI/180;return Math.floor((1-Math.log(Math.tan(r)+1/Math.cos(r))/Math.PI)/2*n);};\n"
  "  const x0=lon2x(b.getWest()),x1=lon2x(b.getEast()),y0=lat2y(b.getNorth()),y1=lat2y(b.getSouth());const out=[];for(let x=x0;x<=x1;x++)for(let y=y0;y<=y1;y++)out.push({x,y,z});return out;}\n"
  "async function cacheArea(b,zs){const all=[];for(const z of zs)all.push(...tilesFor(b,z));if(all.length>6000){alert(`${all.length} tiles is too many for one go; zoom in or pick fewer levels.`);return;}\n"
  "  cacheStop=false;let done=0,fetched=0;$('mcInfo').textContent=`caching ${all.length} tiles...`;\n"
  "  const work=all.slice();\n"
  "  async function worker(){while(work.length&&!cacheStop){const c=work.shift();const k=`${c.z}/${c.x}/${c.y}`;if(!(await tget(k))){try{const r=await fetch(tileUrl(c.z,c.x,c.y));if(r.ok){await tput(k,await r.blob());fetched++;}}catch(e){}}\n"
  "    done++;if(done%10===0){$('progBar').style.width=(100*done/all.length)+'%';$('mcInfo').textContent=`caching ${done}/${all.length} tiles (${fetched} new)`;}}}\n"
  "  await Promise.all([worker(),worker(),worker(),worker()]);$('progBar').style.width='100%';$('mcInfo').textContent=`${cacheStop\?'stopped':'done'}: ${done} tiles checked, ${fetched} downloaded. Cached tiles: ${await tcount()}`;}\n"
  "// Car-unit companion (Termux): when this page is served through the local\n"
  "// proxy, /local/map.json describes a Protomaps file in the unit's storage and\n"
  "// /local/lib/ holds protomaps-leaflet. Then the base map is rendered from that\n"
  "// file, fully offline, and the dark CSS filter is not needed.\n"
  "async function probeLocal(){try{const r=await fetch('/local/map.json',{cache:'no-store'});if(!r.ok)return null;const j=await r.json();return j&&j.file\?j:null;}catch(e){return null;}}\n"
  "function loadScript(src){return new Promise((res,rej)=>{const e=document.createElement('script');e.src=src;e.onload=res;e.onerror=rej;document.head.appendChild(e);});}\n"
  "async function initMap(){\n"
  "  if(typeof L==='undefined'||!L.heatLayer){fallback();return;}\n"
  "  S.map=L.map('map',{zoomControl:false}).setView([33.6,-117.75],9);L.control.zoom({position:'topright'}).addTo(S.map);\n"
  "  const loc=await probeLocal();let vec=false;\n"
  "  if(loc){try{if(typeof protomapsL==='undefined')await loadScript('/local/lib/protomaps-leaflet.js');\n"
  "      S.base=protomapsL.leafletLayer({url:'/local/'+loc.file,flavor:'dark',lang:'en',maxDataZoom:15,maxZoom:19,attribution:'&copy; OpenStreetMap contributors, Protomaps'}).addTo(S.map);\n"
  "      document.body.classList.add('vec');vec=true;S.local=loc;S.mapSrc=`map: ${loc.name||loc.file} (car unit)`;\n"
  "      $('localInfo').textContent=`Offline map from this unit: ${loc.name||loc.file}${loc.size\?' ('+fmtKb(Math.round(loc.size/1024))+')':''}${loc.build\?', OpenStreetMap data of '+loc.build:''}. Tile caching is not needed here.`;\n"
  "    }catch(e){vec=false;$('localInfo').textContent='Local map file announced but its library did not load; using online tiles.';}}\n"
  "  if(!vec)S.base=new Cached(TILE,{maxZoom:19,attribution:'Tiles &copy; Esri'}).addTo(S.map);\n"
  "  S.hl=L.heatLayer(S.heatPts,{radius:26,blur:18,maxZoom:17,gradient:{.2:'#2040ff',.5:'#00ffff',.8:'#ffff00',1:'#ff4000'}}).addTo(S.map);\n"
  "  S.dl=L.layerGroup().addTo(S.map);\n"
  "  for(const d of S.dev.values())d.dirty=true;renderAll();\n"
  "  S.map.on('dragstart',()=>{S.follow=false;$('bFollow').className='';});\n"
  "}\n"
  "function fallback(){\n"
  "  const c=$('fallback');c.style.display='block';$('map').style.display='none';\n"
  "  function draw(){c.width=c.clientWidth;c.height=c.clientHeight;const g=c.getContext('2d');g.fillStyle='#0b0b0e';g.fillRect(0,0,c.width,c.height);\n"
  "    g.fillStyle='#aaa';g.font='13px sans-serif';g.fillText('Map library not on the W10 yet: with internet, open \"map cache\" and tap \"Install map library\".',10,c.height*0.08);\n"
  "    const pts=S.heatPts;if(!pts.length)return;let la0=1e9,la1=-1e9,lo0=1e9,lo1=-1e9;for(const p of pts){la0=Math.min(la0,p[0]);la1=Math.max(la1,p[0]);lo0=Math.min(lo0,p[1]);lo1=Math.max(lo1,p[1]);}\n"
  "    const pad=0.0005;la0-=pad;la1+=pad;lo0-=pad;lo1+=pad;const kx=Math.cos((la0+la1)/2*Math.PI/180);const w=(lo1-lo0)*kx,h=(la1-la0),s=Math.min((c.width-40)/w,(c.height-80)/h);\n"
  "    for(const d of S.dev.values())for(const sp of d.spots){const x=20+(sp.lon-lo0)*kx*s,y=60+(la1-sp.lat)*s;g.beginPath();g.arc(x,y,6,0,7);g.fillStyle=colorOf(d.cat);g.fill();}}\n"
  "  S.fallbackDraw=draw;draw();window.addEventListener('resize',draw);\n"
  "}\n"
  "$('bHeat').onclick=e=>{S.heat=!S.heat;e.target.className=S.heat\?'on':'';if(S.hl)S.heat\?S.hl.addTo(S.map):S.map.removeLayer(S.hl);};\n"
  "$('bDots').onclick=e=>{S.dots=!S.dots;e.target.className=S.dots\?'on':'';if(S.dl)S.dots\?S.dl.addTo(S.map):S.map.removeLayer(S.dl);};\n"
  "$('bFollow').onclick=e=>{S.follow=!S.follow;e.target.className=S.follow\?'on':'';};\n"
  "$('bAll').onclick=async e=>{S.all=!S.all;e.target.className=S.all\?'on':'';location.reload();};\n"
  "$('bFit').onclick=()=>{S.follow=false;$('bFollow').className='';fit();};\n"
  "$('bList').onclick=e=>{const l=$('list');l.classList.toggle('hidden');e.target.className=l.classList.contains('hidden')\?'':'on';};\n"
  "const MODE=['OFF','SHOW','REC','SHOW+REC'],NEXT=[3,2,0,1];\n"
  "function renderSel(j){const l=$('selList');l.innerHTML='';S.cats={};\n"
  "  for(const c of j.cats){S.cats[c.name.toLowerCase()]=c.color;const r=document.createElement('div');r.className='row';\n"
  "    const b=document.createElement('button');b.className='big m'+c.mode;b.style.borderLeftColor=c.color;\n"
  "    b.innerHTML=`<span>${h(c.name)}</span><span class=\"st2\">${MODE[c.mode]}</span>`;\n"
  "    b.onclick=async()=>{await fetch(`/api/select\?cat=${c.id}&mode=${NEXT[c.mode]}`,{cache:'no-store'});loadSel();};\n"
  "    const f=document.createElement('button');f.className='fl'+(c.flash\?' on':'');f.textContent=c.flash\?'FLASH on':'flash off';\n"
  "    f.onclick=async()=>{await fetch(`/api/select\?cat=${c.id}&flash=${c.flash\?0:1}`,{cache:'no-store'});loadSel();};\n"
  "    const q=document.createElement('button');q.className='fl q'+(c.quiet\?' on':'');q.textContent=c.quiet\?'QUIET on':'quiet off';\n"
  "    q.onclick=async()=>{await fetch(`/api/select\?cat=${c.id}&quiet=${c.quiet\?0:1}`,{cache:'no-store'});loadSel();};\n"
  "    r.appendChild(b);r.appendChild(f);r.appendChild(q);l.appendChild(r);}\n"
  "  $('bClear').textContent=`CLEAR HITS recorded since power-on (${j.hits} shown)`;\n"
  "}\n"
  "async function loadSel(){try{const r=await fetch('/api/select',{cache:'no-store'});renderSel(await r.json());}catch(e){}}\n"
  "$('bSel').onclick=()=>{$('sel').classList.remove('hidden');loadSel();};\n"
  "$('bSelClose').onclick=()=>{$('sel').classList.add('hidden');for(const d of S.dev.values())d.dirty=true;renderAll();};\n"
  "$('bClear').onclick=async()=>{if(!confirm('Clear every hit recorded since power-on (count, bar, device table and this session log)\?'))return;await fetch('/api/clear\?yes=1',{cache:'no-store'});location.reload();};\n"
  "$('bClearAll').onclick=async()=>{if(!confirm('Remove ALL session logs on the W10 and reset repeat counts\? Names are kept. This cannot be undone.'))return;await fetch('/api/clear\?yes=1&all=1',{cache:'no-store'});location.reload();};\n"
  "const LIBS=[['leaflet.js','https://unpkg.com/leaflet@1.9.4/dist/leaflet.js'],['leaflet.css','https://unpkg.com/leaflet@1.9.4/dist/leaflet.css'],['leaflet-heat.js','https://unpkg.com/leaflet.heat@0.2.0/dist/leaflet-heat.js']];\n"
  "async function libStatus(){try{const r=await fetch('/api/libs',{cache:'no-store'});const j=await r.json();const inst=j.libs.filter(l=>l.installed).length;$('libInfo').textContent=`library: ${inst===j.libs.length\?'installed on the W10 (offline ready)':inst+' of '+j.libs.length+' files installed; map needs internet until installed'}; flash free ${fmtKb(j.free_kb)}`;return j;}catch(e){$('libInfo').textContent='library: W10 not reachable';}}\n"
  "$('bLibInstall').onclick=async()=>{let ok=0;for(const [name,url] of LIBS){try{$('libInfo').textContent=`fetching ${name}...`;const r=await fetch(url,{cache:'force-cache'});if(!r.ok)throw 0;const b=await r.blob();const fd=new FormData();fd.append('file',b,name);\n"
  "    const u=await fetch(`/api/upload\?name=${name}`,{method:'POST',body:fd});if(u.ok)ok++;}catch(e){}}\n"
  "  $('libInfo').textContent=`${ok} of ${LIBS.length} files stored`;await libStatus();};\n"
  "$('bMap').onclick=async()=>{$('mc').classList.remove('hidden');$('mcInfo').textContent=`Cached tiles: ${await tcount()}`;libStatus();};\n"
  "$('bMcClose').onclick=()=>$('mc').classList.add('hidden');\n"
  "$('bCacheView').onclick=()=>{if(!S.map)return;const z=S.map.getZoom();const zs=[];for(let k=z;k<=Math.min(z+3,18);k++)zs.push(k);cacheArea(S.map.getBounds(),zs);};\n"
  "$('bCacheSoCal').onclick=()=>{const zs=[8,9,10,11,12,13];cacheArea(L.latLngBounds([32.5,-119.0],[34.6,-116.6]),zs);};\n"
  "$('bCacheStop').onclick=()=>{cacheStop=true;};\n"
  "$('bCacheClear').onclick=async()=>{if(confirm('Delete all cached map tiles from this phone\?')){await tclear();$('mcInfo').textContent='tile cache cleared';}};\n"
  "(async()=>{\n"
  "  setTimeout(initMap,300);\n"
  "  await loadSel();await refreshStatus();await loadSessions();if(S.fallbackDraw)S.fallbackDraw();\n"
  "  setInterval(async()=>{await refreshStatus();if(S.cur)await tail(S.cur);if(S.dirty)renderAll();if(S.fallbackDraw)S.fallbackDraw();},2500);\n"
  "  setInterval(()=>{for(const d of S.dev.values())d.dirty=true;renderAll();},60000);\n"
  "})();\n"
  "</script></body></html>\n"
  "\n";


static void loadWifiConfig() {
  wifiStaSsid = ""; wifiStaPass = ""; wifiApSsid = WIFI_AP_SSID_DEFAULT; wifiApPass = WIFI_AP_PASS_DEFAULT;
  wifiEnabled = WIFI_ON_DEFAULT;
  if (!watchPrefs.begin("w10_watch", true)) return;
  wifiStaSsid = watchPrefs.getString("wifi_ssid", "");
  wifiStaPass = watchPrefs.getString("wifi_pass", "");
  wifiApSsid = watchPrefs.getString("wifi_ap_ssid", WIFI_AP_SSID_DEFAULT);
  wifiApPass = watchPrefs.getString("wifi_ap_pass", WIFI_AP_PASS_DEFAULT);
  wifiEnabled = watchPrefs.getUChar("wifi_on", WIFI_ON_DEFAULT ? 1 : 0) != 0;
  watchPrefs.end();
}
static bool saveWifiKey(const char* key, const String& value) {
  if (!watchPrefs.begin("w10_watch", false)) return false;
  const bool ok = watchPrefs.putString(key, value) == value.length();
  watchPrefs.end(); return ok;
}
static String wifiScreenLine() {
  if (!wifiEnabled || !wifiUp) return "";
  return String(wifiStaMode ? "IP " : "AP ") + wifiIpText;
}
static String jsonSessions() {
  String out = "{\"sessions\":[";
  bool first = true;
  if (mountFlash(false)) {
    File dir = LittleFS.open("/logs");
    if (dir && dir.isDirectory()) {
      File entry = dir.openNextFile();
      while (entry) {
        if (!entry.isDirectory()) {
          String name = entry.name();
          int slash = name.lastIndexOf('/'); if (slash >= 0) name = name.substring(slash + 1);
          if (!first) out += ',';
          first = false;
          out += "{\"name\":" + asJsonString(name.c_str()) + ",\"size\":" + String((unsigned long)entry.size()) + "}";
        }
        entry = dir.openNextFile();
      }
    }
  }
  out += "],\"current\":" + asJsonString(flashLogging ? logFilename + 6 : "") + "}";  // strip "/logs/"
  return out;
}
static void webSendStatus() {
  String line = "{\"uptime_ms\":" + String(millis());
  line += ",\"watch_rules\":" + String(watchCount);
  line += ",\"matched_reports\":" + String(matchedReports);
  line += ",\"packets_scanned\":" + String(scanPackets);
  line += ",\"last_label\":" + asJsonString(latestLabel);
  line += ",\"last_rssi\":" + String(latestRSSI);
  line += ",\"log_file\":" + asJsonString(flashLogging ? logFilename + 6 : "");
  line += ",\"wifi_mode\":" + asJsonString(wifiStaMode ? "sta" : "ap");
  line += ",\"epoch\":" + String(sessionEpoch);
  line += ",\"storage_total_kb\":" + String((unsigned long)(flashMounted ? LittleFS.totalBytes() / 1024 : 0));
  line += ",\"storage_free_kb\":" + String((unsigned long)(flashFreeBytes() / 1024));
  line += ",\"log_wrapped\":" + String(logWrapCount);
  line += ",\"known_devices\":" + String(knownCount);
  line += "," + W10SubG::statusJson();
  appendGps(line);
  line += '}';
  webServer.send(200, "application/json", line);
}
static String jsonSelection() {
  String out = "{\"cats\":[";
  for (unsigned i = 0; i < CAT_COUNT; ++i) {
    const uint16_t c = CATS[i].color;
    char color[8];
    snprintf(color, sizeof(color), "#%02x%02x%02x", (unsigned)(((c >> 11) & 31) * 255 / 31), (unsigned)(((c >> 5) & 63) * 255 / 63), (unsigned)((c & 31) * 255 / 31));
    if (i) out += ',';
    out += "{\"id\":" + String(i) + ",\"name\":" + asJsonString(CATS[i].name) + ",\"mode\":" + String(catMode((uint8_t)i));
    out += ",\"flash\":" + String((catFlashMask >> i) & 1u ? "true" : "false") + ",\"quiet\":" + String((catQuietMask >> i) & 1u ? "true" : "false") + ",\"color\":" + asJsonString(color) + "}";
  }
  out += "],\"repeat_min_ms\":" + String(REPEAT_REPORT_MIN_MS) + ",\"epoch\":" + String(sessionEpoch) + ",\"hits\":" + String(matchedReports) + "}";
  return out;
}
// GET /api/select            -> current selection
// GET /api/select?cat=N&mode=0..3[&flash=0|1] -> change one category, save, return the selection
static void webSendSelect() {
  if (webServer.hasArg("cat")) {
    const int cat = webServer.arg("cat").toInt();
    if (cat < 0 || cat >= (int)CAT_COUNT) { webServer.send(400, "text/plain", "bad cat"); return; }
    if (webServer.hasArg("mode")) {
      const int m = webServer.arg("mode").toInt();
      if (m < 0 || m > 3) { webServer.send(400, "text/plain", "bad mode"); return; }
      setCatMode((uint8_t)cat, (uint8_t)m);
    }
    if (webServer.hasArg("flash")) {
      if (webServer.arg("flash") == "1") catFlashMask |= (uint16_t)(1u << cat); else catFlashMask &= (uint16_t)~(1u << cat);
    }
    if (webServer.hasArg("quiet")) {
      if (webServer.arg("quiet") == "1") catQuietMask |= (uint16_t)(1u << cat); else catQuietMask &= (uint16_t)~(1u << cat);
    }
    const bool saved = saveSelection();
    menuDirty = true;
    Serial.printf("SELECT (web): %s %s flash %s (%s)\n", CATS[cat].name, catModeName(catMode((uint8_t)cat)),
                  (catFlashMask >> cat) & 1u ? "ON" : "OFF", saved ? "saved" : "NVS SAVE FAILED");
  }
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(200, "application/json", jsonSelection());
}
static void webSendClear() {
  if (webServer.arg("yes") != "1") { webServer.send(400, "text/plain", "add ?yes=1"); return; }
  if (webServer.arg("all") == "1") clearAllData(); else clearSessionHits();
  menuDirty = true;
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(200, "application/json", "{\"cleared\":true,\"all\":" + String(webServer.arg("all") == "1" ? "true" : "false") + ",\"epoch\":" + String(sessionEpoch) + "}");
}
// GET /api/devices -> the identity memory (labels, lifetime counts, last place).
static String jsonDevices() {
  String out = "{\"max\":" + String(KNOWN_MAX) + ",\"devices\":[";
  bool first = true;
  for (unsigned i = 0; i < knownCount; ++i) {
    const KnownDev& k = known[i];
    if (!(k.flags & KNOWN_USED)) continue;
    if (!first) out += ','; first = false;
    out += "{\"id\":" + asJsonString(k.id) + ",\"cat\":" + asJsonString(CATS[k.cat < CAT_COUNT ? k.cat : CAT_OTHER].key) + ",\"count\":" + String(k.count);
    if (k.label[0]) out += ",\"label\":" + asJsonString(k.label);
    if (k.firstEpoch) out += ",\"first\":" + asJsonString(epochToUtc(k.firstEpoch).c_str());
    if (k.lastEpoch) out += ",\"last\":" + asJsonString(epochToUtc(k.lastEpoch).c_str());
    if (k.flags & KNOWN_HASPOS) out += ",\"lat\":" + String(k.lastLat, 6) + ",\"lon\":" + String(k.lastLon, 6);
    out += "}";
  }
  out += "]}";
  return out;
}
// GET /api/name?id=<identity>&label=<text>  (empty label removes the label)
static void webSendName() {
  String id = webServer.arg("id"); normalizeIdentity(id);
  String label = webServer.arg("label"); label.trim();
  if (!id.length() || id.length() > 17) { webServer.send(400, "text/plain", "bad id"); return; }
  if (label.length() > 19) label = label.substring(0, 19);
  bool ok;
  if (!label.length()) { KnownDev* k = knownFind(id.c_str()); ok = k != nullptr; if (k) { k->label[0] = 0; knownDirty = true; knownSave(); } }
  else ok = setKnownLabel(id.c_str(), label.c_str(), CAT_OTHER);
  Serial.printf("NAME (web): %s = %s (%s)\n", id.c_str(), label.length() ? label.c_str() : "(removed)", ok ? "saved" : "FAILED");
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(ok ? 200 : 500, "application/json", "{\"ok\":" + String(ok ? "true" : "false") + ",\"id\":" + asJsonString(id.c_str()) + ",\"label\":" + asJsonString(label.c_str()) + "}");
}
// GET /api/seed?id=&cat=&count=&first=&last=&lat=&lon=&label=  (history import)
static void webSendSeed() {
  String id = webServer.arg("id"); normalizeIdentity(id);
  if (!id.length() || id.length() > 17) { webServer.send(400, "text/plain", "bad id"); return; }
  const uint8_t cat = catByKey(webServer.arg("cat"));
  long count = webServer.arg("count").toInt(); if (count < 0) count = 0; if (count > 65535) count = 65535;
  const uint32_t first = utcToEpoch(webServer.arg("first")), last = utcToEpoch(webServer.arg("last"));
  const bool hasPos = webServer.hasArg("lat") && webServer.hasArg("lon") && webServer.arg("lat").length() && webServer.arg("lon").length();
  const float lat = hasPos ? webServer.arg("lat").toFloat() : 0.0f, lon = hasPos ? webServer.arg("lon").toFloat() : 0.0f;
  String label = webServer.arg("label"); label.trim(); if (label.length() > 19) label = label.substring(0, 19);
  const bool ok = knownSeed(id.c_str(), cat, (uint16_t)count, first, last, hasPos, lat, lon, label.c_str());
  const KnownDev* k = ok ? knownFind(id.c_str()) : nullptr;
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(ok ? 200 : 500, "application/json", "{\"ok\":" + String(ok ? "true" : "false") + ",\"id\":" + asJsonString(id.c_str()) +
                 ",\"count\":" + String(k ? k->count : 0) + ",\"label\":" + asJsonString(k ? k->label : "") + ",\"known\":" + String(knownCount) + "}");
}
static void webSendTail() {
  String name = webServer.arg("file");
  if (name.indexOf('/') >= 0 || name.indexOf("..") >= 0 || !name.endsWith(".jsonl")) {
    webServer.send(400, "text/plain", "bad file"); return;
  }
  const String path = "/logs/" + name;
  if (!mountFlash(false) || !LittleFS.exists(path)) { webServer.send(404, "text/plain", "no such log"); return; }
  // The live session file is open for append; release the handle for the read.
  // emitLine reopens it lazily on the next detection.
  if (logFile && path.equals(logFilename)) logFile.close();
  File f = LittleFS.open(path, FILE_READ);
  if (!f) { webServer.send(500, "text/plain", "open failed"); return; }
  const size_t size = f.size();
  size_t offset = (size_t)strtoul(webServer.arg("offset").c_str(), nullptr, 10);
  if (offset > size) offset = size;
  String chunk;
  size_t next = offset;
  if (offset < size) {
    f.seek(offset);
    const size_t want = min(WEB_TAIL_CHUNK, size - offset);
    chunk.reserve(want + 1);
    for (size_t i = 0; i < want; ++i) { int c = f.read(); if (c < 0) break; chunk += (char)c; }
    next = offset + chunk.length();
    // Never split a line across chunks unless the chunk holds no newline at all.
    if (next < size) {
      int cut = chunk.lastIndexOf('\n');
      if (cut >= 0) { chunk.remove(cut + 1); next = offset + cut + 1; }
    }
  }
  f.close();
  webServer.sendHeader("X-Offset", String((unsigned long)next));
  webServer.sendHeader("X-End", next >= size ? "1" : "0");
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(200, "text/plain", chunk);
}
// ---------------------------------------------------------------------
// Offline map library. The page loads Leaflet from /lib/...; when the file
// has been installed into /www on the W10 (one-time "install" button on the
// page while the phone has internet) it is served from flash, otherwise the
// request is redirected to the CDN. After that the page, the data and the
// map library all come from the W10; the street tiles live in the phone's
// browser cache (IndexedDB), filled while online or by the cache buttons.
// ---------------------------------------------------------------------
static const WebLib* webLibByName(const String& name) {
  for (const WebLib& l : WEB_LIBS) if (name == l.name) return &l;
  return nullptr;
}
static String webLibPath(const char* name) { return String("/www/") + name; }
static void webSendLib() {
  String name = webServer.uri(); name = name.substring(name.lastIndexOf('/') + 1);
  const WebLib* lib = webLibByName(name);
  if (!lib) { webServer.send(404, "text/plain", "no such library"); return; }
  if (flashMounted) {
    File f = LittleFS.open(webLibPath(lib->name), FILE_READ);
    if (f && !f.isDirectory() && f.size() > 0) {
      webServer.sendHeader("Cache-Control", "public, max-age=604800");
      webServer.streamFile(f, lib->type);
      f.close();
      return;
    }
  }
  webServer.sendHeader("Location", lib->cdn);
  webServer.send(302, "text/plain", lib->cdn);
}
static String jsonLibs() {
  String out = "{\"libs\":[";
  for (unsigned i = 0; i < sizeof(WEB_LIBS) / sizeof(WEB_LIBS[0]); ++i) {
    size_t size = 0;
    if (flashMounted) { File f = LittleFS.open(webLibPath(WEB_LIBS[i].name), FILE_READ); if (f && !f.isDirectory()) size = f.size(); }
    if (i) out += ',';
    out += "{\"name\":" + asJsonString(WEB_LIBS[i].name) + ",\"installed\":" + String(size ? "true" : "false") + ",\"size\":" + String((unsigned long)size) + "}";
  }
  out += "],\"free_kb\":" + String((unsigned long)(flashFreeBytes() / 1024)) + "}";
  return out;
}
// POST /api/upload?name=<library>  (multipart file field): stores /www/<name>.
static void webHandleUpload() {
  HTTPUpload& up = webServer.upload();
  if (up.status == UPLOAD_FILE_START) {
    uploadOk = false; uploadBytes = 0;
    const WebLib* lib = webLibByName(webServer.arg("name"));
    if (!lib || !mountFlash(false) || flashFreeBytes() < WEB_LIB_MAX_BYTES + LOG_RING_LOW) return;
    if (!LittleFS.exists("/www")) LittleFS.mkdir("/www");
    uploadFile = LittleFS.open(webLibPath(lib->name) + ".part", FILE_WRITE);
    uploadOk = (bool)uploadFile;
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!uploadOk) return;
    if (uploadBytes + up.currentSize > WEB_LIB_MAX_BYTES || uploadFile.write(up.buf, up.currentSize) != up.currentSize) { uploadOk = false; uploadFile.close(); return; }
    uploadBytes += up.currentSize;
  } else if (up.status == UPLOAD_FILE_END || up.status == UPLOAD_FILE_ABORTED) {
    if (uploadFile) uploadFile.close();
    const WebLib* lib = webLibByName(webServer.arg("name"));
    if (lib) {
      const String part = webLibPath(lib->name) + ".part", fin = webLibPath(lib->name);
      if (uploadOk && up.status == UPLOAD_FILE_END && uploadBytes > 0) { LittleFS.remove(fin); uploadOk = LittleFS.rename(part, fin); }
      else { LittleFS.remove(part); uploadOk = false; }
    }
  }
}
static void webSendUploadResult() {
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(uploadOk ? 200 : 500, "application/json", "{\"ok\":" + String(uploadOk ? "true" : "false") + ",\"bytes\":" + String((unsigned long)uploadBytes) + "}");
  Serial.printf("WEB: library upload %s (%lu bytes)\n", uploadOk ? "stored" : "FAILED", (unsigned long)uploadBytes);
}
static void startWebServer() {
  if (webServerStarted) return;
  webServer.on("/", HTTP_GET, []() { ++webRequests; webServer.send_P(200, "text/html", WEB_PAGE); });
  webServer.on("/lib/leaflet.js", HTTP_GET, []() { ++webRequests; webSendLib(); });
  webServer.on("/lib/leaflet.css", HTTP_GET, []() { ++webRequests; webSendLib(); });
  webServer.on("/lib/leaflet-heat.js", HTTP_GET, []() { ++webRequests; webSendLib(); });
  webServer.on("/api/libs", HTTP_GET, []() { ++webRequests; webServer.sendHeader("Cache-Control", "no-store"); webServer.send(200, "application/json", jsonLibs()); });
  webServer.on("/api/upload", HTTP_POST, []() { ++webRequests; webSendUploadResult(); }, webHandleUpload);
  webServer.on("/api/status", HTTP_GET, []() { ++webRequests; webSendStatus(); });
  webServer.on("/api/sessions", HTTP_GET, []() { ++webRequests; webServer.send(200, "application/json", jsonSessions()); });
  webServer.on("/api/tail", HTTP_GET, []() { ++webRequests; webSendTail(); });
  webServer.on("/api/select", HTTP_GET, []() { ++webRequests; webSendSelect(); });
  webServer.on("/api/clear", HTTP_GET, []() { ++webRequests; webSendClear(); });
  webServer.on("/api/devices", HTTP_GET, []() { ++webRequests; webServer.sendHeader("Cache-Control", "no-store"); webServer.send(200, "application/json", jsonDevices()); });
  webServer.on("/api/name", HTTP_GET, []() { ++webRequests; webSendName(); });
  webServer.on("/api/seed", HTTP_GET, []() { ++webRequests; webSendSeed(); });
  webServer.onNotFound([]() { webServer.send(404, "text/plain", "W10: not found"); });
  webServer.begin();
  webServerStarted = true;
  if (MDNS.begin(WIFI_MDNS_NAME)) MDNS.addService("http", "tcp", 80);
}
static void wifiEventHandler(arduino_event_id_t event) {
  switch (event) {
    case ARDUINO_EVENT_WIFI_AP_STACONNECTED:   // phone associated; EAPOL handshake follows
    case ARDUINO_EVENT_WIFI_STA_START:         // joining the hotspot
    case ARDUINO_EVENT_WIFI_STA_CONNECTED:
      bleQuietUntilMs = millis() + BLE_QUIET_FOR_WIFI_MS; break;
    case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED:  // handshake done, DHCP done
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      bleQuietUntilMs = millis() + 1000; break;
    default: break;
  }
}
static void wifiStart() {
  static bool eventHooked = false;
  if (!eventHooked) { WiFi.onEvent(wifiEventHandler); eventHooked = true; }
  wifiUp = false; wifiIpText[0] = 0;
  if (!wifiEnabled) { WiFi.mode(WIFI_OFF); Serial.println("WIFI: off (WIFI ON to enable)"); return; }
  if (wifiStaSsid.length()) {
    wifiStaMode = true;
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(wifiStaSsid.c_str(), wifiStaPass.c_str());
    wifiConnectStartMs = millis();
    Serial.printf("WIFI: joining \"%s\" (phone hotspot); page at http://%s.local or the IP shown on the TFT\n",
                  wifiStaSsid.c_str(), WIFI_MDNS_NAME);
  } else {
    wifiStaMode = false;
    WiFi.mode(WIFI_AP);
    if (WiFi.softAP(wifiApSsid.c_str(), wifiApPass.c_str())) {
      wifiUp = true;
      strlcpy(wifiIpText, WiFi.softAPIP().toString().c_str(), sizeof(wifiIpText));
      startWebServer();
      Serial.printf("WIFI: access point \"%s\" password \"%s\", page at http://%s/ (no map tiles without internet; WIFI SET joins your phone hotspot instead)\n",
                    wifiApSsid.c_str(), wifiApPass.c_str(), wifiIpText);
    } else Serial.println("WIFI ERROR: access point did not start");
  }
}
static void wifiStop() {
  if (webServerStarted) { webServer.stop(); MDNS.end(); webServerStarted = false; }
  WiFi.disconnect(true, true);
  WiFi.mode(WIFI_OFF);
  wifiUp = false; wifiIpText[0] = 0;
}
static void wifiService(uint32_t now) {
  if (!wifiEnabled) return;
  if (webServerStarted) webServer.handleClient();
  if (now - wifiLastCheckMs < 1000) return;
  wifiLastCheckMs = now;
  if (!wifiStaMode) {
    // Backup for the association event: a new station seen by the count also opens the quiet window.
    static unsigned lastStations = 0;
    const unsigned stations = WiFi.softAPgetStationNum();
    if (stations > lastStations) bleQuietUntilMs = now + BLE_QUIET_FOR_WIFI_MS;
    lastStations = stations;
    return;
  }
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wifiUp) {
    wifiUp = true;
    strlcpy(wifiIpText, WiFi.localIP().toString().c_str(), sizeof(wifiIpText));
    startWebServer();
    Serial.printf("WIFI: connected, page at http://%s/ (http://%s.local)\n", wifiIpText, WIFI_MDNS_NAME);
  } else if (!connected && wifiUp) {
    wifiUp = false; wifiIpText[0] = 0;
    Serial.println("WIFI: hotspot lost; reconnecting in the background");
  }
}
static void processWifiCommand(const String& command, const String& raw) {
  if (command == "WIFI STATUS") {
    Serial.printf("WIFI: %s, mode %s, ssid \"%s\", %s, ip %s, stations %u, requests %lu, ble_quiet_events %lu\n",
                  wifiEnabled ? "enabled" : "disabled", wifiStaMode ? "STA" : "AP",
                  wifiStaMode ? wifiStaSsid.c_str() : wifiApSsid.c_str(),
                  wifiUp ? "up" : "down", wifiIpText[0] ? wifiIpText : "-",
                  wifiStaMode ? 0u : (unsigned)WiFi.softAPgetStationNum(), (unsigned long)webRequests, (unsigned long)bleQuietEvents);
  } else if (command == "WIFI ON" || command == "WIFI OFF") {
    wifiEnabled = command.endsWith("ON");
    if (watchPrefs.begin("w10_watch", false)) { watchPrefs.putUChar("wifi_on", wifiEnabled ? 1 : 0); watchPrefs.end(); }
    if (wifiEnabled) wifiStart(); else wifiStop();
    applyScanWindow(wifiEnabled);
    if (bleScanner) bleScanner->start(BLE_SCAN_CYCLE_MS, false, true); // restart with the new window
    Serial.println(wifiEnabled ? "WIFI: enabled (saved); BLE scan window 50%" : "WIFI: disabled (saved); BLE scan window 100%");
  } else if (command.startsWith("WIFI SET ") || command.startsWith("WIFI AP ")) {
    const bool ap = command.startsWith("WIFI AP ");
    String trimmedRaw = raw; trimmedRaw.trim();
    String args = trimmedRaw.substring(ap ? 8 : 9); args.trim();
    int sep = args.indexOf('|');
    String ssid = sep < 0 ? args : args.substring(0, sep); ssid.trim();
    String pass = sep < 0 ? "" : args.substring(sep + 1); pass.trim();
    if (!ssid.length() || ssid.length() > 32 || pass.length() > 63 || (ap && pass.length() && pass.length() < 8)) {
      Serial.println("WIFI ERROR: WIFI SET <ssid> | <password>   (AP password 8+ characters)"); return;
    }
    const bool ok = saveWifiKey(ap ? "wifi_ap_ssid" : "wifi_ssid", ssid) && saveWifiKey(ap ? "wifi_ap_pass" : "wifi_pass", pass);
    if (!ok) { Serial.println("WIFI ERROR: NVS save failed"); return; }
    loadWifiConfig();
    Serial.printf("WIFI: %s credentials saved for \"%s\"\n", ap ? "access point" : "hotspot", ssid.c_str());
    if (wifiEnabled) { wifiStop(); wifiStart(); applyScanWindow(true); if (bleScanner) bleScanner->start(BLE_SCAN_CYCLE_MS, false, true); }
  } else if (command == "WIFI CLEAR") {
    if (watchPrefs.begin("w10_watch", false)) { watchPrefs.remove("wifi_ssid"); watchPrefs.remove("wifi_pass"); watchPrefs.end(); }
    loadWifiConfig();
    Serial.println("WIFI: hotspot credentials cleared; access point mode");
    if (wifiEnabled) { wifiStop(); wifiStart(); applyScanWindow(true); if (bleScanner) bleScanner->start(BLE_SCAN_CYCLE_MS, false, true); }
  } else {
    Serial.println("WIFI: STATUS | ON | OFF | SET <ssid> | <password> | AP <ssid> | <password> | CLEAR");
  }
}

static bool matcherCheck(const char* what,const char* mac,const uint8_t* ad,unsigned len,
                         const char* expectedMethod,bool shouldMatch=true) {
  AdvRecord r={};strlcpy(r.mac,mac,sizeof(r.mac));r.addrType=0;
  if(len>BLE_RAW_MAX) return false;
  r.payloadLength=(uint8_t)len;
  if(len)memcpy(r.bytes,ad,len);
  AdvFields f=decodePayload(r);
  SigMatch found=matchSignature(r,f);
  const bool pass=(found.matched==shouldMatch) &&
                  (!shouldMatch || strcmp(found.method,expectedMethod)==0);
  Serial.printf("WATCH SELFTEST %s: %s (actual=%s)\n",
                what,pass?"PASS":"FAIL",found.matched?found.method:"none");
  return pass;
}

static void runMatcherSelfTest() {
  // These synthetic tests exercise the SAME decoder/matcher as live packets.
  // They do NOT generate detections, alerts, logs or stored device records.
  static const uint8_t axonCid[]={3,0xFF,0x4D,0x03};
  static const uint8_t axonSvc[]={3,0x03,0x81,0xFC};
  static const uint8_t axonSvcFE6B[]={3,0x03,0x6B,0xFE};
  static const uint8_t axonSvcFE6C[]={3,0x03,0x6C,0xFE};
  static const uint8_t metaBoth[]={3,0xFF,0x53,0x0D,3,0x03,0x5F,0xFD};
  static const uint8_t metaName[]={8,0x09,'R','a','y','-','B','a','n'};
  static const uint8_t irrelevant[]={3,0xFF,0x4C,0x00};
  unsigned passed=0,total=0;
  ++total;passed+=matcherCheck("Axon OUI","00:25:DF:11:22:33",nullptr,0,"OUI");
  ++total;passed+=matcherCheck("Axon CID","22:33:44:11:22:33",axonCid,sizeof(axonCid),"CID");
  ++total;passed+=matcherCheck("Axon UUID16","22:33:44:11:22:33",axonSvc,sizeof(axonSvc),"SVC");
  bool fe6bInstalled=false, fe6cInstalled=false;
  for (unsigned i=0;i<watchCount;i++) {
    if(watchRules[i].type==WT_SVC && watchRules[i].ident=="FE6B") fe6bInstalled=true;
    if(watchRules[i].type==WT_SVC && watchRules[i].ident=="FE6C") fe6cInstalled=true;
  }
  if(fe6bInstalled) { ++total;passed+=matcherCheck("Axon FE6B UUID16","22:33:44:11:22:33",axonSvcFE6B,sizeof(axonSvcFE6B),"SVC"); }
  if(fe6cInstalled) { ++total;passed+=matcherCheck("Axon FE6C UUID16","22:33:44:11:22:33",axonSvcFE6C,sizeof(axonSvcFE6C),"SVC"); }
  ++total;passed+=matcherCheck("Meta composite","22:33:44:11:22:33",metaBoth,sizeof(metaBoth),"META");
  ++total;passed+=matcherCheck("Meta name","22:33:44:11:22:33",metaName,sizeof(metaName),"META");
  ++total;passed+=matcherCheck("Unrelated BLE","22:33:44:11:22:33",irrelevant,sizeof(irrelevant),"",false);
  // Flock candidate matcher tests: names/CID/UUID are possibilities only.
  bool flockCidInstalled=false, flockPenguinInstalled=false, flockBatteryInstalled=false;
  for(unsigned i=0;i<watchCount;i++) {
    if(watchRules[i].type==WT_CID && watchRules[i].ident=="09C8") flockCidInstalled=true;
    if(watchRules[i].type==WT_NAME && watchRules[i].ident=="Penguin-") flockPenguinInstalled=true;
    if(watchRules[i].type==WT_NAME && watchRules[i].ident=="FS Ext Battery") flockBatteryInstalled=true;
  }
  if(flockCidInstalled) {
    static const uint8_t xuntongAd[]={3,0xFF,0xC8,0x09};
    ++total;passed+=matcherCheck("XUNTONG CID 09C8 (not Flock proof)",
          "22:33:44:11:22:33",xuntongAd,sizeof(xuntongAd),"CID");
  }
  if(flockPenguinInstalled) {
    const char* str="Penguin-1234567890";
    uint8_t ad[48] = {(uint8_t)(strlen(str)+1),0x09};
    memcpy(ad+2,str,strlen(str));
    ++total;passed+=matcherCheck("Possible Flock Penguin battery",
          "22:33:44:11:22:33",ad,strlen(str)+2,"NAME");
  }
  if(flockBatteryInstalled) {
    const char* str="FS Ext Battery";
    uint8_t ad[48] = {(uint8_t)(strlen(str)+1),0x09};
    memcpy(ad+2,str,strlen(str));
    ++total;passed+=matcherCheck("Possible Flock external battery",
          "22:33:44:11:22:33",ad,strlen(str)+2,"NAME");
  }
  bool flockUuidInstalled=false;
  for(unsigned i=0;i<watchCount;i++)
    if(watchRules[i].type==WT_UUID128 &&
       watchRules[i].ident=="E8CCBB38953246A89FE51814DF172E6F")
      flockUuidInstalled=true;
  if(flockUuidInstalled) {
    static const uint8_t flockUuid[]={17,0x07,0x6F,0x2E,0x17,0xDF,0x14,0x18,
      0xE5,0x9F,0xA8,0x46,0x32,0x95,0x38,0xBB,0xCC,0xE8};
    ++total;passed+=matcherCheck("Flock UUID128","22:33:44:11:22:33",
                                  flockUuid,sizeof(flockUuid),"UUID128");
  }
  // SquachWatch-derived rules and payload validators (0.4.18).
  {
    static const uint8_t tileSvc[]={3,0x03,0xED,0xFE};
    static const uint8_t smartTag[]={3,0x03,0x5A,0xFD};
    static const uint8_t raven3100[]={3,0x03,0x00,0x31};
    static const uint8_t raven3101[]={3,0x03,0x01,0x31};         // must NOT match (range trap)
    static const uint8_t flipperSvc[]={3,0x03,0x81,0x30};
    static const uint8_t chipoloCid[]={3,0xFF,0xC3,0x08};
    static const uint8_t bwcTag[]={10,0x09,'B','W','C','D','E','V','I','C','E'};
    static const uint8_t bwcRev[]={10,0x09,'E','C','I','V','E','D','C','W','B'};
    static const uint8_t fsHex[]={8,0x09,'F','S','-','1','A','2','B'};
    static const uint8_t fsBad[]={8,0x09,'F','S','-','1','G','2','B'};          // G is not hex: no validator hit
    static const uint8_t tenDigits[]={11,0x09,'1','2','3','4','5','6','7','8','9','0'};
    static const uint8_t findMy[]={30,0xFF,0x4C,0x00,0x12,0x19,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24};
    static const uint8_t airpodsLike[]={30,0xFF,0x4C,0x00,0x07,0x19,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24};
    static const uint8_t fmdn[]={6,0x16,0xAA,0xFE,0x40,0x11,0x22};
    static const uint8_t eddystoneUid[]={6,0x16,0xAA,0xFE,0x00,0x11,0x22};        // plain beacon: no hit
    static const uint8_t flockSetup[]={12,0x09,'F','l','o','c','k','_','S','e','t','u','p'};
    ++total;passed+=matcherCheck("Tile FEED","22:33:44:11:22:33",tileSvc,sizeof(tileSvc),"SVC");
    ++total;passed+=matcherCheck("SmartTag FD5A","22:33:44:11:22:33",smartTag,sizeof(smartTag),"SVC");
    ++total;passed+=matcherCheck("Raven 3100","22:33:44:11:22:33",raven3100,sizeof(raven3100),"SVC");
    ++total;passed+=matcherCheck("Raven range trap 3101","22:33:44:11:22:33",raven3101,sizeof(raven3101),"",false);
    ++total;passed+=matcherCheck("Flipper 3081","22:33:44:11:22:33",flipperSvc,sizeof(flipperSvc),"SVC");
    ++total;passed+=matcherCheck("Chipolo CID (low)","22:33:44:11:22:33",chipoloCid,sizeof(chipoloCid),"CID");
    ++total;passed+=matcherCheck("Flock_Setup name","22:33:44:11:22:33",flockSetup,sizeof(flockSetup),"NAME");
    if (validatorsEnabled) {
      ++total;passed+=matcherCheck("BWCDEVICE tag","22:33:44:11:22:33",bwcTag,sizeof(bwcTag),"VALIDATOR");
      ++total;passed+=matcherCheck("BWCDEVICE reversed","22:33:44:11:22:33",bwcRev,sizeof(bwcRev),"VALIDATOR");
      ++total;passed+=matcherCheck("FS-hex name","22:33:44:11:22:33",fsHex,sizeof(fsHex),"VALIDATOR");
      ++total;passed+=matcherCheck("FS-non-hex name rejected","22:33:44:11:22:33",fsBad,sizeof(fsBad),"",false);
      ++total;passed+=matcherCheck("Ten-digit name (low)","22:33:44:11:22:33",tenDigits,sizeof(tenDigits),"VALIDATOR");
      ++total;passed+=matcherCheck("Apple Find My 4C00-12-19","22:33:44:11:22:33",findMy,sizeof(findMy),"VALIDATOR");
      ++total;passed+=matcherCheck("Apple other type ignored","22:33:44:11:22:33",airpodsLike,sizeof(airpodsLike),"",false);
      ++total;passed+=matcherCheck("Google FMDN FEAA 0x40","22:33:44:11:22:33",fmdn,sizeof(fmdn),"VALIDATOR");
      ++total;passed+=matcherCheck("Eddystone UID ignored","22:33:44:11:22:33",eddystoneUid,sizeof(eddystoneUid),"",false);
    }
    // Remote ID: service data FFFA, app 0x0D, counter, BASIC_ID + LOCATION pack.
    uint8_t rid[4+2+3+50]={0}; unsigned k=0;
    rid[k++]=(uint8_t)(1+4+3+50); rid[k++]=0x16; rid[k++]=0xFA; rid[k++]=0xFF; rid[k++]=0x0D; rid[k++]=0x01; // AD length = type + 4 header + pack
    rid[k++]=0xF0; rid[k++]=25; rid[k++]=2;
    uint8_t* basic=rid+k; basic[0]=0x00; basic[1]=0x12; memcpy(basic+2,"1581F12345ABCD",14); k+=25;
    uint8_t* loc=rid+k; loc[0]=0x10; const int32_t lat=336846000, lon=-1178265000;
    loc[5]=lat&255; loc[6]=(lat>>8)&255; loc[7]=(lat>>16)&255; loc[8]=(lat>>24)&255;
    loc[9]=lon&255; loc[10]=(lon>>8)&255; loc[11]=(lon>>16)&255; loc[12]=(lon>>24)&255;
    const uint16_t geo=(uint16_t)((120.0f+1000.0f)*2); loc[15]=geo&255; loc[16]=geo>>8; k+=25;
    AdvRecord rr={}; strlcpy(rr.mac,"22:33:44:11:22:33",sizeof(rr.mac)); rr.payloadLength=(uint8_t)k; memcpy(rr.bytes,rid,k);
    AdvFields rf=decodePayload(rr);
    const bool ridOk = rf.ridPresent && rf.ridHasLocation && strcmp(rf.ridSerial,"1581F12345ABCD")==0 && rf.ridUaType==2 &&
                       fabs(rf.ridLat-33.6846)<1e-6 && fabs(rf.ridLon+117.8265)<1e-6 && fabs(rf.ridAltM-120.0f)<0.01f;
    ++total; passed+=ridOk; Serial.printf("WATCH SELFTEST Remote ID decode: %s\n", ridOk?"PASS":"FAIL");
    ++total;passed+=matcherCheck("Remote ID FFFA rule","22:33:44:11:22:33",rid,k,"SVC");
  }
  Serial.printf("WATCH SELFTEST SUMMARY: %u/%u PASS (synthetic input, not RF reception)\n",passed,total);
}

static void processCommand(const String& raw) {
  String command=raw;command.trim();command.toUpperCase();
  if(command=="HELP") {
    Serial.println("W10 OUI DETECTION 0.4.25 matcher: OUI MAC CID SVC NAME META UUID128 + payload validators");
    Serial.println("SELECT (show selection) | SELECT <AXON|FLOCK|RAVEN|RING|DRONE|TRACKER|GLASSES|FLIPPER|RADIO|LORA|OTHER|ALL> ON|SHOW|REC|OFF (saved)");
    Serial.println("SELECT FLASH <category> ON|OFF (2 s screen flash; saved) | SELECT QUIET <category> ON|OFF (first sighting silent, repeats later/elsewhere notify) | MENU");
    Serial.println("NAME <mac or id> | <label> (name a stable identity, e.g. NAME aa:bb:cc:dd:ee:ff | mother) | NAME LIST | NAME REMOVE <id>");
    Serial.println("SEED <id> | <category> | <count> | <first utc> | <last utc> | <lat> | <lon> | <label> (import history from the companion; next sighting = repeat)");
    Serial.println("HITS CLEAR (this power-up) | DATA CLEAR YES (all sessions, identity counts, log-ring notice; labels kept)");
    Serial.println("Keys: BOOT = next row / open menu, hold BOOT = previous row, PWR short = toggle, hold PWR 1 s = exit menu (4 s = power off)");
    Serial.println("SUBG | SUBG SCAN (last 7/800 MHz sweep) | SUBG ON|OFF | SUBG THRESHOLD <dBm> | SUBG BAND ADD/CLEAR | SUBG LORA ADD/CLEAR | SUBG RESET (SX1262 receive only)");
    Serial.println("WATCH LIST | WATCH EXPORT | WATCH SAVE | WATCH ADD TYPE ID | Likely device");
    Serial.println("WATCH REMOVE <number> | WATCH CLEAR YES | WATCH PRESET AXON/META");
    Serial.printf("WATCH REPO MERGE | WATCH REPO REPLACE (all %u built-in rules)\n", BUILTIN_RULE_COUNT);
    Serial.println("WATCH FLOCK BLE MERGE (idempotently add 4 Flock BLE signatures)");
    Serial.println("WATCH AXON BLE MERGE (idempotently add FE6B, FE6C)");
    Serial.println("WATCH SELFTEST | SCAN QA (scanner diagnostics) | SCAN TOP (aggregate OUI/CID/UUID/name survey) | SCAN TOP RESET");
    Serial.println("WATCH VALIDATORS ON|OFF (BWCDEVICE, FS-hex, 10-digit, Apple Find My, Google FMDN; Remote ID decode always on)");
    Serial.println("WATCH IMPORT BEGIN [to merge] | WATCH IMPORT REPLACE [to replace]");
    Serial.println("WATCH IMPORT COMMIT | WATCH IMPORT CANCEL (add rules during import)");
    Serial.println("ALIAS LIST | ALIAS SET MAC | Nickname | ALIAS REMOVE MAC");
    Serial.println("STATUS | LOG ON (re-arm flash) | LOG OFF (USB only) | LOG LIST | LOG DUMP /logs/<name> | FORMATFS YES");
    Serial.println("Flash logging is armed at every boot; built-in rules are live at every boot.");
    Serial.println("SOUND ON | SOUND OFF | SOUND VOLUME 0..85 (saved) | SOUND TEST NEW/REPEAT/PRIORITY/SUSTAINED/READY");
    Serial.println("LED CHARGE OFF | LED CHARGE DISABLE | LED CHARGE ON (red AXP2101 charge LED; blue EN and GPS PPS LEDs are hardware)");
    Serial.println("WIFI STATUS | WIFI SET <hotspot ssid> | <password> | WIFI AP <ssid> | <password> | WIFI CLEAR | WIFI ON | WIFI OFF");
    Serial.println("Heat map: join the W10 to your phone hotspot (WIFI SET), then open the IP shown on the TFT or http://w10.local");
    Serial.printf("NOTE: %u built-in BLE rules with confidence tiers; low-confidence hits log without sound. CID 09C8 = XUNTONG, NOT proof of Flock hardware.\n", BUILTIN_RULE_COUNT);
  } else if(command=="SELECT" || command=="SELECT LIST") {
    Serial.printf("SELECT: repeat rule %lu s; SHOW = screen/sound/bar/count, REC = USB+flash JSON (web page)\n", (unsigned long)(REPEAT_REPORT_MIN_MS / 1000));
    for (unsigned i = 0; i < CAT_COUNT; ++i)
      Serial.printf("SELECT  %-8s %-9s flash %-3s quiet-first %s\n", CATS[i].name, catModeName(catMode((uint8_t)i)), (catFlashMask >> i) & 1u ? "ON" : "OFF", (catQuietMask >> i) & 1u ? "ON" : "OFF");
    Serial.printf("SELECT: %lu matches dropped by OFF categories since power-up\n", (unsigned long)selectionFiltered);
  } else if(command.startsWith("SELECT ")) {
    String args = command.substring(7); args.trim();
    const bool flash = args.startsWith("FLASH ");
    const bool quiet = args.startsWith("QUIET ");
    if (flash || quiet) { args = args.substring(6); args.trim(); }
    const int sp = args.indexOf(' ');
    String catName = sp < 0 ? args : args.substring(0, sp); catName.trim();
    String modeName = sp < 0 ? String("") : args.substring(sp + 1); modeName.trim();
    int cat = -1;
    for (unsigned i = 0; i < CAT_COUNT; ++i) if (catName == CATS[i].name) cat = (int)i;
    int mode = -1;
    if (flash || quiet) { if (modeName == "ON") mode = 1; else if (modeName == "OFF") mode = 0; }
    else if (modeName == "ON" || modeName == "BOTH" || modeName == "SHOW+REC") mode = CAT_BOTH;
    else if (modeName == "SHOW") mode = CAT_SHOW;
    else if (modeName == "REC" || modeName == "RECORD" || modeName == "LOG") mode = CAT_REC;
    else if (modeName == "OFF") mode = 0;
    if ((cat < 0 && catName != "ALL") || mode < 0) {
      Serial.println("SELECT ERROR: SELECT <category|ALL> ON|SHOW|REC|OFF | SELECT FLASH <category|ALL> ON|OFF | SELECT QUIET <category|ALL> ON|OFF  (SELECT lists the categories)");
      return;
    }
    for (unsigned i = 0; i < CAT_COUNT; ++i) {
      if (cat >= 0 && (int)i != cat) continue;
      if (flash) { if (mode) catFlashMask |= (uint16_t)(1u << i); else catFlashMask &= (uint16_t)~(1u << i); }
      else if (quiet) { if (mode) catQuietMask |= (uint16_t)(1u << i); else catQuietMask &= (uint16_t)~(1u << i); }
      else setCatMode((uint8_t)i, (uint8_t)mode);
    }
    menuDirty = true;
    Serial.printf("SELECT: %s %s%s (%s)\n", cat < 0 ? "ALL" : CATS[cat].name, flash ? "flash " : quiet ? "quiet-first " : "",
                  (flash || quiet) ? (mode ? "ON" : "OFF") : catModeName((uint8_t)mode), saveSelection() ? "saved" : "NVS SAVE FAILED");
  } else if(command=="SUBG" || command=="SUBG STATUS") {
    W10SubG::printStatus();
  } else if(command=="SUBG SCAN") {
    W10SubG::printSweep();
  } else if(command=="SUBG ON" || command=="SUBG OFF") {
    W10SubG::enabled = command.endsWith("ON");
    if (!W10SubG::enabled && W10SubG::present) { W10SubG::setStandbyXosc(); W10SubG::phase = W10SubG::PH_OFF; }
    W10SubG::saveConfig();
    Serial.println(W10SubG::enabled ? "SUBG: enabled (saved)" : "SUBG: disabled (saved)");
  } else if(command=="SUBG RESET") {
    ++W10SubG::reinits;
    Serial.println(W10SubG::begin() ? "SUBG: SX1262 reset and configured" : "SUBG: SX1262 not responding");
  } else if(command.startsWith("SUBG THRESHOLD ")) {
    const int v = command.substring(15).toInt();
    if (v > -30 || v < -120) { Serial.println("SUBG ERROR: threshold -120..-30 dBm"); return; }
    W10SubG::threshold = v; W10SubG::saveConfig();
    Serial.printf("SUBG: radio burst threshold %d dBm (saved)\n", v);
  } else if(command=="SUBG BAND CLEAR") {
    W10SubG::defaultBands(); W10SubG::saveConfig(); W10SubG::phase = W10SubG::PH_OFF;
    Serial.println("SUBG: bands back to defaults (saved): " + W10SubG::bandsText());
  } else if(command.startsWith("SUBG BAND ADD ")) {
    String a = raw; a.trim(); a = a.substring(14); a.trim();
    const int s1 = a.indexOf(' '); if (s1 < 1) { Serial.println("SUBG ERROR: SUBG BAND ADD <lowMHz> <highMHz> [name]"); return; }
    const int s2 = a.indexOf(' ', s1 + 1);
    const float lo = a.substring(0, s1).toFloat(), hi = (s2 < 0 ? a.substring(s1 + 1) : a.substring(s1 + 1, s2)).toFloat();
    String name = s2 < 0 ? String("band") : a.substring(s2 + 1); name.trim();
    const unsigned before = W10SubG::bandCount;
    W10SubG::addBand(lo, hi, name.c_str());
    if (W10SubG::bandCount == before) { Serial.println("SUBG ERROR: band rejected (150-960 MHz, low < high, max 6 bands)"); return; }
    W10SubG::rebuildSteps(); W10SubG::saveConfig(); W10SubG::phase = W10SubG::PH_OFF;
    Serial.printf("SUBG: band added, %u steps (saved): %s\n", W10SubG::stepCount, W10SubG::bandsText().c_str());
  } else if(command=="SUBG LORA CLEAR") {
    W10SubG::defaultProfiles(); W10SubG::saveConfig();
    Serial.printf("SUBG: LoRa profiles back to defaults (saved), %u profiles\n", W10SubG::profileCount);
  } else if(command.startsWith("SUBG LORA ADD ")) {
    String a = raw; a.trim(); a = a.substring(14); a.trim();
    String f[7]; unsigned n = 0; int p = 0;
    while (n < 7) { int sp = a.indexOf(' ', p); if (sp < 0) { f[n++] = a.substring(p); break; } f[n++] = a.substring(p, sp); p = sp + 1; while (p < (int)a.length() && a[p] == ' ') ++p; }
    if (n < 6) { Serial.println("SUBG ERROR: SUBG LORA ADD <MHz> <bw kHz> <SF> <CR denominator 5..8> <sync hex> <kind 0 generic|1 meshtastic|2 lorawan> [label]"); return; }
    const unsigned before = W10SubG::profileCount;
    W10SubG::addProfile(f[0].toFloat(), (uint16_t)f[1].toInt(), (uint8_t)f[2].toInt(), (uint8_t)f[3].toInt(),
                        (uint8_t)strtoul(f[4].c_str(), nullptr, 16), (uint8_t)f[5].toInt(), 8, n >= 7 ? f[6].c_str() : "custom");
    if (W10SubG::profileCount == before) { Serial.println("SUBG ERROR: profile rejected (150-960 MHz, SF5-12, max 16 profiles)"); return; }
    W10SubG::saveConfig();
    Serial.printf("SUBG: LoRa profile %u added (saved)\n", W10SubG::profileCount);
  } else if(command.startsWith("SUBG")) {
    Serial.println("SUBG: STATUS | SCAN | ON | OFF | RESET | THRESHOLD <dBm> | BAND ADD <lo> <hi> [name] | BAND CLEAR | LORA ADD ... | LORA CLEAR");
  } else if(command=="HITS CLEAR") {
    clearSessionHits();
    menuDirty = true;
    Serial.println("HITS: count, bar, device table and this power-up's session log cleared");
  } else if(command=="DATA CLEAR YES") {
    clearAllData();
    menuDirty = true;
    Serial.println("DATA: all session logs removed, identity counts reset (labels kept), log-ring notice cleared, logging restarted");
  } else if(command=="NAME" || command=="NAME LIST") {
    unsigned shown = 0;
    for (unsigned i = 0; i < knownCount; ++i) {
      const KnownDev& k = known[i];
      if (!(k.flags & KNOWN_USED) || !k.label[0]) continue;
      ++shown;
      Serial.printf("NAME  %-17s  %-18s  %s  x%u  last %s\n", k.id, k.label, CATS[k.cat < CAT_COUNT ? k.cat : CAT_OTHER].key, (unsigned)k.count,
                    k.lastEpoch ? epochToUtc(k.lastEpoch).c_str() : "-");
    }
    Serial.printf("NAME: %u labelled identities, %u remembered in all (%u max); NAME <id> | <label> sets, NAME REMOVE <id> clears\n", shown, knownCount, (unsigned)KNOWN_MAX);
  } else if(command.startsWith("NAME REMOVE ")) {
    String id = raw; id.trim(); id = id.substring(12); normalizeIdentity(id);
    KnownDev* k = knownFind(id.c_str());
    if (!k || !k->label[0]) { Serial.println("NAME: no label on that identity"); return; }
    k->label[0] = 0; knownDirty = true; knownSave();
    Serial.printf("NAME: label removed from %s\n", id.c_str());
  } else if(command.startsWith("SEED ")) {
    // SEED <id> | <category> | <count> | <first utc> | <last utc> | <lat> | <lon> | <label>   (empty fields allowed)
    String a = raw; a.trim(); a = a.substring(5);
    String f[8]; int n = 0, start = 0;
    while (n < 8) { int sep = a.indexOf('|', start); if (sep < 0) { f[n++] = a.substring(start); break; } f[n++] = a.substring(start, sep); start = sep + 1; }
    for (int i = 0; i < 8; ++i) f[i].trim();
    normalizeIdentity(f[0]);
    if (!f[0].length() || f[0].length() > 17) { Serial.println("SEED ERROR: SEED <id> | <category> | <count> | <first utc> | <last utc> | <lat> | <lon> | <label>"); return; }
    const bool hasPos = f[5].length() && f[6].length();
    long count = f[2].toInt(); if (count < 0) count = 0; if (count > 65535) count = 65535;
    if (f[7].length() > 19) f[7] = f[7].substring(0, 19);
    const bool ok = knownSeed(f[0].c_str(), catByKey(f[1]), (uint16_t)count, utcToEpoch(f[3]), utcToEpoch(f[4]), hasPos, f[5].toFloat(), f[6].toFloat(), f[7].c_str());
    const KnownDev* k = ok ? knownFind(f[0].c_str()) : nullptr;
    if (k) Serial.printf("SEED: %s %s x%u %s%s\n", k->id, CATS[k->cat < CAT_COUNT ? k->cat : CAT_OTHER].key, (unsigned)k->count, k->label[0] ? "label " : "", k->label);
    else Serial.println("SEED ERROR: identity memory full");
  } else if(command.startsWith("NAME ")) {
    String a = raw; a.trim(); a = a.substring(5);
    const int sep = a.indexOf('|');
    if (sep < 1) { Serial.println("NAME ERROR: NAME <mac or id> | <label up to 19 characters>"); return; }
    String id = a.substring(0, sep); normalizeIdentity(id);
    String label = a.substring(sep + 1); label.trim();
    if (!id.length() || !label.length()) { Serial.println("NAME ERROR: NAME <mac or id> | <label>"); return; }
    // The serial side cannot see the address type; a locally administered first
    // byte that is not random-static is most likely a rotating private address.
    if (id.length() == 17 && id.indexOf(':') == 2) {
      const int first = (int)strtol(id.substring(0, 2).c_str(), nullptr, 16);
      if ((first & 0x02) && (first & 0xC0) != 0xC0)
        Serial.println("NAME WARNING: this looks like a rotating private address; the label will only match while the device keeps it");
    }
    if (setKnownLabel(id.c_str(), label.c_str(), CAT_OTHER)) Serial.printf("NAME: %s = %s (saved)\n", id.c_str(), label.c_str());
    else Serial.println("NAME ERROR: identity memory full of labelled entries");
  } else if(command=="MENU") {
    if (uiMode == UI_MENU) closeMenu(); else openMenu(millis());
    Serial.println(uiMode == UI_MENU ? "MENU: open on the screen" : "MENU: closed");
  } else if(command=="WATCH VALIDATORS ON" || command=="WATCH VALIDATORS OFF") {
    validatorsEnabled = command.endsWith("ON");
    if (watchPrefs.begin("w10_watch", false)) { watchPrefs.putUChar("validators", validatorsEnabled ? 1 : 0); watchPrefs.end(); }
    Serial.println(validatorsEnabled ? "WATCH: payload validators ON (saved)" : "WATCH: payload validators OFF (saved)");
  } else if(command=="WATCH SELFTEST") {
    runMatcherSelfTest();
  } else if(command=="SCAN TOP RESET") {
    surveyReset(); Serial.println("SCAN TOP: survey counters cleared");
  } else if(command=="SCAN TOP") {
    auto printTop = [](const char* title, SurveyEntry* table, unsigned n, int width, bool ouiFormat) {
      Serial.printf("SCAN TOP %s (%u distinct)\n", title, n);
      bool shown[SURVEY_SLOTS] = {};
      for (unsigned rank = 0; rank < 15 && rank < n; ++rank) {
        int best = -1;
        for (unsigned i = 0; i < n; ++i)
          if (!shown[i] && (best < 0 || table[i].count > table[best].count)) best = (int)i;
        if (best < 0) break;
        shown[best] = true;
        if (ouiFormat) Serial.printf("  %02X:%02X:%02X  %lu\n", (unsigned)(table[best].key >> 16) & 255,
                                     (unsigned)(table[best].key >> 8) & 255, (unsigned)table[best].key & 255,
                                     (unsigned long)table[best].count);
        else Serial.printf("  %0*lX  %lu\n", width, (unsigned long)table[best].key, (unsigned long)table[best].count);
      }
    };
    Serial.printf("SCAN TOP: advertisements public=%lu random/local=%lu (OUI rules only identify vendors on public addresses)\n",
                  (unsigned long)surveyPublicAdv, (unsigned long)surveyRandomAdv);
    printTop("OUI prefixes (public addresses)", surveyOui, surveyOuiCount, 6, true);
    printTop("company IDs (0xFF manufacturer data)", surveyCid, surveyCidCount, 4, false);
    printTop("service UUID16", surveyUuid, surveyUuidCount, 4, false);
    Serial.printf("SCAN TOP names (%u distinct)\n", surveyNameCount);
    {
      bool shown[SURVEY_NAME_SLOTS] = {};
      for (unsigned rank = 0; rank < 15 && rank < surveyNameCount; ++rank) {
        int best = -1;
        for (unsigned i = 0; i < surveyNameCount; ++i)
          if (!shown[i] && (best < 0 || surveyNames[i].count > surveyNames[best].count)) best = (int)i;
        if (best < 0) break;
        shown[best] = true;
        Serial.printf("  %-23s %lu\n", surveyNames[best].name, (unsigned long)surveyNames[best].count);
      }
    }
    if (surveyOverflow) Serial.printf("SCAN TOP: %lu entries not counted (tables full; SCAN TOP RESET)\n", (unsigned long)surveyOverflow);
    Serial.println("SCAN TOP: aggregate keys only; no addresses or payloads are stored");
  } else if(command=="SCAN QA") {
    reportScanQA();
  } else if(command=="WATCH LIST" || command=="WATCH EXPORT") {
    Serial.printf("BEGIN WATCHLIST V4 count=%u importing=%u\n",
      importingRules ? importCount : watchCount, importingRules?1:0);
    const WatchRule* rules=importingRules ? importRules : watchRules;
    unsigned n=importingRules ? importCount : watchCount;
    for(unsigned i=0;i<n;i++){
      Serial.printf("RULE\t%u\t%s\t%s\t%s\t%s\n",i+1,watchTypeName(rules[i].type),
        rules[i].ident.c_str(),rules[i].description.c_str(),tierName(rules[i].tier));
    }
    Serial.println("END WATCHLIST");
  } else if(command=="WATCH SAVE") {
    Serial.println(saveWatchlist()?"WATCH SAVED":"WATCH SAVE FAILED");
  } else if(command=="WATCH IMPORT BEGIN" || command=="WATCH IMPORT REPLACE") {
    importingRules=true;
    importCount=command.endsWith("REPLACE")?0:watchCount;
    for(unsigned i=0;i<importCount;i++)importRules[i]=watchRules[i];
    Serial.printf("WATCH IMPORT READY: staging=%u\n",(unsigned)importCount);
  } else if(command=="WATCH IMPORT CANCEL") {
    importingRules=false;importCount=0;
    Serial.println("WATCH IMPORT CANCELLED; saved watchlist unchanged");
  } else if(command=="WATCH IMPORT COMMIT") {
    if(!importingRules){Serial.println("WATCH IMPORT ERROR: no active import");return;}
    // Write staged rules FIRST; never replace RAM configuration on failed NVS write.
    if(!saveRules(importRules,importCount)){
      Serial.println("WATCH IMPORT ERROR: commit failed, old list retained in RAM");return;
    }
    for(unsigned i=0;i<importCount;i++)watchRules[i]=importRules[i];
    watchCount=importCount;importingRules=false;importCount=0;
    resetWatchTracks();
    Serial.printf("WATCH IMPORT COMMITTED: %u rules\n",(unsigned)watchCount);
  } else if(command.startsWith("WATCH ADD ")) {
    String args=raw.substring(10);args.trim();
    int firstSpace=args.indexOf(' '),sep=args.indexOf('|');
    if(firstSpace<1 || sep<=firstSpace){
      Serial.println("WATCH REJECTED: expected WATCH ADD TYPE ID | Description");return;
    }
    String type=args.substring(0,firstSpace),id=args.substring(firstSpace+1,sep),
           label=args.substring(sep+1);
    WatchType normalizedType;
    String normalizedID=id, normalizedLabel=label;
    if(parseWatchType(type,normalizedType) && validRule(normalizedType,normalizedID,normalizedLabel)) {
      const WatchRule* rules=importingRules?importRules:watchRules;
      unsigned count=importingRules?importCount:watchCount;
      for(unsigned i=0;i<count;i++){
        if(rules[i].type==normalizedType && rules[i].ident.equalsIgnoreCase(normalizedID)){
          Serial.println("WATCH EXISTS: duplicate skipped");return;
        }
      }
    }
    if(addWatchRule(type,id,label)){
      Serial.printf("WATCH ADDED: %u%s\n",importingRules?importCount:watchCount,
        importingRules?" staged":" saved");
    }else Serial.println("WATCH REJECTED: duplicate, invalid, too long, NVS full or capacity reached");
  } else if(command.startsWith("WATCH REMOVE ")) {
    if(importingRules){Serial.println("WATCH: Finish/cancel import first");return;}
    int index=command.substring(13).toInt();
    if(index<1||index>(int)watchCount){Serial.println("WATCH: invalid index");return;}
    WatchRule backup=watchRules[index-1];
    for(unsigned i=index-1;i+1<watchCount;i++)watchRules[i]=watchRules[i+1];
    --watchCount;
    if(!saveWatchlist()){
      for(unsigned i=watchCount;i>=(unsigned)index;i--)watchRules[i]=watchRules[i-1];
      watchRules[index-1]=backup;watchCount++;
      Serial.println("WATCH REMOVE FAILED: saved list preserved");return;
    }
    resetWatchTracks();
    Serial.println(isBuiltinRule(backup.type, backup.ident) ?
      "WATCH REMOVED (built-in rule: returns at next power-up)" : "WATCH REMOVED");
  } else if(command=="WATCH CLEAR YES") {
    if(importingRules){Serial.println("WATCH: finish/cancel import first");return;}
    // Clears saved custom rules. The 36 built-ins stay live now and at every boot.
    if(saveRules(watchRules,0)){
      watchCount=0; mergeAllRepositoryRules(watchRules,watchCount); customRuleCount=0;
      resetWatchTracks();
      Serial.printf("WATCH CLEARED: custom rules removed; %u built-in rules remain active\n",(unsigned)watchCount);
    }else Serial.println("WATCH CLEAR FAILED; old list retained");
  } else if(command=="WATCH PRESET AXON" || command=="WATCH PRESET META" || command=="WATCH DEFAULTS") {
    unsigned n=0;
    if(command.endsWith("AXON")||command=="WATCH DEFAULTS")n+=applyPreset("AXON");
    if(command.endsWith("META")||command=="WATCH DEFAULTS")n+=applyPreset("META");
    Serial.printf("WATCH PRESETS: %u added; total %u\n",n,(unsigned)watchCount);
  } else if (command=="WATCH FLOCK BLE MERGE") {
    if(importingRules){Serial.println("WATCH: finish/cancel import first");return;}
    uint16_t staged=watchCount;
    for(unsigned i=0;i<watchCount;i++)importRules[i]=watchRules[i];
    unsigned added=mergeFlockBleRules(importRules,staged);
    if(!added){Serial.printf("WATCH FLOCK BLE: all %u optional rules present\n",FLOCK_BLE_EXTRA_COUNT);}
    else if(!saveRules(importRules,staged)) {
      Serial.println("WATCH FLOCK BLE: save failed; original list unchanged");
    } else {
      for(unsigned i=0;i<staged;i++)watchRules[i]=importRules[i];
      watchCount=staged;resetWatchTracks();
      Serial.printf("WATCH FLOCK BLE: added %u rules; total %u\n",added,(unsigned)watchCount);
    }
  } else if (command=="WATCH AXON BLE MERGE") {
    if(importingRules){Serial.println("WATCH: finish/cancel import first");return;}
    uint16_t staged=watchCount;
    for(unsigned i=0;i<watchCount;i++) importRules[i]=watchRules[i];
    unsigned added=mergeAxonUpstreamRules(importRules,staged);
    if(!added) Serial.println("WATCH AXON BLE: FE6B and FE6C already present");
    else if(!saveRules(importRules,staged))
      Serial.println("WATCH AXON BLE: save failed; existing rules unchanged");
    else {
      for(unsigned i=0;i<staged;i++) watchRules[i]=importRules[i];
      watchCount=staged;resetWatchTracks();
      Serial.printf("WATCH AXON BLE: added %u rules; total %u\n",added,(unsigned)watchCount);
    }
  } else if (command=="WATCH REPO MERGE") {
    if (importingRules) { Serial.println("WATCH: finish/cancel import first"); return; }
    const uint16_t before = watchCount;
    const unsigned added = mergeAllRepositoryRules(watchRules,watchCount);
    if (!added) { Serial.printf("WATCH REPO: all %u rules already present\n",BUILTIN_RULE_COUNT); }
    else if (!saveWatchlist()) {
      watchCount=before;
      Serial.println("WATCH REPO: NVS save failed; original list retained");
    } else {
      resetWatchTracks();
      Serial.printf("WATCH REPO: added %u rules; total %u\n",added,(unsigned)watchCount);
    }
  } else if (command=="WATCH REPO REPLACE") {
    if (importingRules) { Serial.println("WATCH: finish/cancel import first"); return; }
    uint16_t staged=0;
    const unsigned added=mergeAllRepositoryRules(importRules,staged);
    if (added != BUILTIN_RULE_COUNT || !saveRules(importRules,staged)) {
      Serial.println("WATCH REPO: replacement failed; original list retained");
    } else {
      for(unsigned i=0;i<staged;i++)watchRules[i]=importRules[i];
      watchCount=staged;
      resetWatchTracks();
      Serial.printf("WATCH REPO: replaced list with %u repository rules\n",(unsigned)watchCount);
    }
  } else if(command=="ALIAS LIST") {
    Serial.printf("ALIASES: %u\n",aliasCount);
    for(unsigned i=0;i<aliasCount;i++)Serial.printf("ALIAS %s | %s\n",
      deviceAliases[i].mac.c_str(),deviceAliases[i].label.c_str());
  } else if(command.startsWith("ALIAS SET ")) {
    String args=raw.substring(10);int sep=args.indexOf('|');
    if(sep<1){Serial.println("ALIAS ERROR: ALIAS SET MAC | Nickname");return;}
    String mac=hexOnly(args.substring(0,sep)),label=safeRuleText(args.substring(sep+1));
    if(mac.length()!=12||label.length()<1||label.length()>60){Serial.println("ALIAS ERROR: bad address/label");return;}
    unsigned i=0;for(;i<aliasCount;i++)if(deviceAliases[i].mac==mac)break;
    if(i==aliasCount && aliasCount==MAX_ALIASES){Serial.println("ALIAS ERROR: capacity");return;}
    DeviceAlias old=(i<aliasCount)?deviceAliases[i]:DeviceAlias{};
    deviceAliases[i]={mac,label};if(i==aliasCount)aliasCount++;
    if(saveAliases())Serial.println("ALIAS SAVED");
    else {if(i==aliasCount-1 && old.mac.length()==0)aliasCount--;else deviceAliases[i]=old;
      Serial.println("ALIAS SAVE FAILED");}
  } else if(command.startsWith("ALIAS REMOVE ")) {
    String mac=hexOnly(command.substring(13));unsigned i=0;
    for(;i<aliasCount;i++)if(deviceAliases[i].mac==mac)break;
    if(i==aliasCount){Serial.println("ALIAS NOT FOUND");return;}
    DeviceAlias saved[MAX_ALIASES];for(unsigned j=0;j<aliasCount;j++)saved[j]=deviceAliases[j];
    for(unsigned j=i;j+1<aliasCount;j++)deviceAliases[j]=deviceAliases[j+1];
    --aliasCount;
    if(saveAliases())Serial.println("ALIAS REMOVED");
    else {aliasCount++;for(unsigned j=0;j<aliasCount;j++)deviceAliases[j]=saved[j];
      Serial.println("ALIAS REMOVE FAILED");}
  } else if (command.startsWith("WIFI")) {
    processWifiCommand(command, raw);
  } else if (command=="LED CHARGE OFF" || command=="LED CHARGE ON" || command=="LED CHARGE DISABLE") {
    const uint8_t mode = command.endsWith("ON") ? 0 : command.endsWith("DISABLE") ? 2 : 1;
    const bool ok = axp2101ChargeLed(mode);
    Serial.println(ok ? (mode == 0 ? "LED: red charge LED back under charger control"
                       : mode == 1 ? "LED: red charge LED set to manual hi-Z (off)"
                                   : "LED: CHGLED pin function disabled (off)")
                      : "LED ERROR: write not confirmed; see register line");
  } else if (command=="SOUND ON") {
    W10Audio::setEnabled(true);
    Serial.println("SOUND ON (watchlist matches only)");
  } else if (command=="SOUND OFF") {
    W10Audio::setEnabled(false);
    Serial.println("SOUND OFF");
  } else if (command.startsWith("SOUND VOLUME ")) {
    int requested=command.substring(13).toInt();
    Serial.println(W10Audio::setVolume(requested) ?
      "SOUND VOLUME UPDATED" : "SOUND VOLUME ERROR: use 0-85; check AUDIO READY");
    if (W10Audio::volume == requested && watchPrefs.begin("w10_watch", false)) {
      watchPrefs.putUChar("audio_vol", (uint8_t)requested); watchPrefs.end();
      Serial.println("SOUND VOLUME SAVED");
    }
  } else if (command.startsWith("SOUND TEST")) {
    String k=command.substring(10);k.trim();
    W10Audio::Kind sound=W10Audio::NEW_MATCH;
    if(k=="REPEAT")sound=W10Audio::REACQUIRED;
    else if(k=="PRIORITY")sound=W10Audio::PRIORITY;
    else if(k=="SUSTAINED")sound=W10Audio::SUSTAINED;
    else if(k=="READY")sound=W10Audio::READY;
    else if(k.length() && k!="NEW"){
      Serial.println("SOUND TEST: NEW, REPEAT, PRIORITY, SUSTAINED, READY");return;
    }
    Serial.println(W10Audio::schedule(sound) ?
      "SOUND TEST QUEUED" : "SOUND TEST unavailable/disabled/busy");
  } else if (command == "STATUS") {
    emitStatus();
  } else if (command == "LOG OFF") {
    stopFlashLogging();
    Serial.println("{\"event\":\"command\",\"message\":\"Flash log OFF; USB NDJSON continues\"}");
  } else if (command == "LOG ON") {
    if (flashLogging) { Serial.printf("FLASH LOG already armed: %s\n", logFilename); return; }
    if (!startFlashLogging(false))
      Serial.println("{\"event\":\"error\",\"message\":\"Flash log not started; see FLASH lines above\"}");
  } else if (command == "LOG LIST") {
    if (!mountFlash(false)) { Serial.println("Filesystem not mounted."); return; }
    Serial.printf("FLASH: %lu KB free\n", (unsigned long)(flashFreeBytes() / 1024));
    File dir = LittleFS.open("/logs");
    if (!dir || !dir.isDirectory()) { Serial.println("No log directory."); return; }
    File entry = dir.openNextFile();
    while (entry) {
      Serial.printf("FILE %s %lu bytes\n", entry.path(), (unsigned long)entry.size());
      entry = dir.openNextFile();
    }
    Serial.println("END FILE LIST");
  } else if (command.startsWith("LOG DUMP ")) {
    if (!mountFlash(false)) { Serial.println("Filesystem not mounted."); return; }
    String path = raw.substring(9);
    path.trim();
    if (!path.startsWith("/logs/") || path.indexOf("..") >= 0) {
      Serial.println("Invalid log path (use LOG LIST)."); return;
    }
    if (flashLogging && logFile) logFile.flush();
    File reader = LittleFS.open(path, FILE_READ);
    if (!reader || reader.isDirectory()) { Serial.println("Log not found."); return; }
    Serial.printf("BEGIN LOG DUMP %s\n", path.c_str());
    while (reader.available()) {
      String line = reader.readStringUntil('\n');
      line.trim();
      if (line.length()) Serial.println(line);
      delay(1);
    }
    reader.close();
    Serial.println("END LOG DUMP");
  } else if (command == "FORMATFS YES") {
    stopFlashLogging();
    if (flashMounted) { LittleFS.end(); flashMounted = false; }
    bool formatted = LittleFS.format();
    flashFull = false;
    Serial.println(formatted ?
       "{\"event\":\"command\",\"message\":\"Filesystem formatted\"}" :
       "{\"event\":\"error\",\"message\":\"Filesystem format failed\"}");
    if (formatted && FLASH_LOG_AT_BOOT) startFlashLogging(false); // re-arm the default
  } else if (command.length()) {
    Serial.println("{\"event\":\"error\",\"message\":\"Unknown command; send HELP\"}");
  }
}

// Large tables go to PSRAM so the internal DRAM heap stays free for the WiFi
// and Bluetooth drivers, which cannot use PSRAM. Falls back to internal RAM
// on a board without PSRAM.
static void* tableAlloc(size_t bytes, const char* what) {
  void* p = heap_caps_calloc(1, bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!p) p = calloc(1, bytes);
  if (!p) Serial.printf("MEMORY ERROR: %s (%u bytes) could not be allocated\n", what, (unsigned)bytes);
  return p;
}
static void allocateTables() {
  if (!tracks) tracks = (TrackRecord*)tableAlloc(sizeof(TrackRecord) * MAX_DEVICES, "track table");
  if (!known) known = (KnownDev*)tableAlloc(sizeof(KnownDev) * KNOWN_MAX, "identity memory");
}

void setup() {
  allocateTables();
  // Explicitly darken the onboard *programmable* RGB pixel on boot.
  // GPIO48 is dedicated to U35 on the official V1.2 schematic.
  setAlertPixel(0,0,0);
  Serial.begin(115200);
#if defined(ARDUINO_USB_CDC_ON_BOOT) && ARDUINO_USB_CDC_ON_BOOT && defined(ARDUINO_USB_MODE) && ARDUINO_USB_MODE
  // Hardware CDC: a host that holds the port open without reading would block
  // each print for 100 ms and stall BLE queue draining. Cap the wait.
  Serial.setTxTimeoutMs(20);
#endif
  delay(800);
  pinMode(LORA_CS, OUTPUT);
  digitalWrite(LORA_CS, HIGH); // Keep inactive; firmware never uses SX1262.
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);
  axp2101ConfigureInput();
  if (CHARGE_LED_OFF_AT_BOOT) axp2101ChargeLed(1);
  pinMode(BOOT_KEY_PIN, INPUT_PULLUP);   // SW2 "BOOT" doubles as the menu key after start-up
  pmuKeyOK = pmuKeySetup();              // SW3 power key: short/long press flags from the PMU
  Serial.println(pmuKeyOK ? "KEYS: BOOT + power key (AXP2101 IRQ flags) active" : "KEYS: BOOT only; AXP2101 key flags not reachable");
  expanderOK = expander.begin_I2C(0x20);
  if (expanderOK) {
    expander.pinMode(1, OUTPUT);
    expander.digitalWrite(1, HIGH);
  }
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, LOW);
  // Follow Meshnology comprehensive demo's external display reset pulse.
  if (expanderOK) {
    expander.digitalWrite(1, HIGH); delay(10);
    expander.digitalWrite(1, LOW); delay(10);
    expander.digitalWrite(1, HIGH); delay(50);
  }
  tftOK = tft->begin();
  if (tftOK) tft->fillScreen(0x0000);
  digitalWrite(TFT_BL, HIGH);
  if (tftOK) renderScreen();

  // Independent codec startup; the speaker remains quiet while idle.
  if (watchPrefs.begin("w10_watch", true)) {
    W10Audio::presetVolume(watchPrefs.getUChar("audio_vol", W10Audio::VOLUME_DEFAULT));
    watchPrefs.end();
  }
  if (expanderOK) W10Audio::begin(expander);
  else Serial.println("AUDIO UNAVAILABLE: MCP23017 not detected");
  loadWatchlist();
  loadAliases();
  loadSelection();
  Serial.print("SELECT:");
  for (unsigned i = 0; i < CAT_COUNT; ++i) Serial.printf(" %s=%s", CATS[i].key, catModeName(catMode((uint8_t)i)));
  Serial.printf(" flash_mask=0x%03X (saved selection; SELECT to change, menu open for %lu s)\n", (unsigned)catFlashMask, (unsigned long)(STARTUP_MENU_MS / 1000));
  W10SubG::loadConfig();
  if (W10SubG::begin())
    Serial.printf("SUBG: SX1262 ready (%s), %s; 7/800 MHz mobile-band sweep %u steps, %u LoRa profiles, threshold %d dBm, receive only\n",
                  W10SubG::tcxo ? "TCXO" : "crystal", W10SubG::enabled ? "enabled" : "disabled (SUBG ON)",
                  W10SubG::stepCount, W10SubG::profileCount, W10SubG::threshold);
  else Serial.println("SUBG: SX1262 not found (expander or SPI); sub-GHz scanning off, BLE unaffected");
  if (watchPrefs.begin("w10_watch", true)) { logWrapCount = watchPrefs.getUShort("log_wrap", 0); watchPrefs.end(); }
  if (FLASH_LOG_AT_BOOT) startFlashLogging(true);
  if (mountFlash(false)) {
    knownLoad();
    unsigned labelled = 0; for (unsigned i = 0; i < knownCount; ++i) if (known[i].label[0]) ++labelled;
    Serial.printf("DEVICES: %u identities remembered (%u labelled, %u max); log ring %s\n", knownCount, labelled, (unsigned)KNOWN_MAX,
                  logWrapCount ? (String("has replaced ") + String(logWrapCount) + " old session file(s) since the last DATA CLEAR").c_str() : "has not wrapped");
  }
  gpsSerial.setRxBufferSize(2048);
  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX, GPS_TX);
  // Do not reprogram the L76K. Use the factory 9600-baud NMEA output.
  bleQueue = xQueueCreate(BLE_QUEUE_DEPTH, sizeof(AdvRecord));
  if(!bleQueue) {
    Serial.println("SCAN: 192-entry queue unavailable; falling back to 128");
    bleQueue = xQueueCreate(128, sizeof(AdvRecord));
  }
  if(!bleQueue) Serial.println("SCAN ERROR: BLE queue allocation failed");
  actualQueueDepth = bleQueue ? (uxQueueSpacesAvailable(bleQueue) == 128 ? 128 : BLE_QUEUE_DEPTH) : 0;
  // WiFi first (0.4.24): the access point allocates its buffers from internal
  // RAM while the most is free; the Bluetooth host follows.
  loadWifiConfig();
  wifiStart();
  if (bleQueue) {
    NimBLEDevice::init(""); // no connect, pairing or advertising
    bleScanner = NimBLEDevice::getScan();
    bleScanner->setScanCallbacks(&advertisementCallbacks, true);
    bleScanner->setActiveScan(true); // XIAO parity: scan requests, no connections
    // NimBLE 2.5.1 default active-scan response wait can reach 10.24s.
    // Roadside advertisers may disappear before responding; report after 500 ms.
    // Matching runs on onDiscovered, so this only bounds how long non-responding
    // scannable advertisers stay in NimBLE's result vector.
    bleScanner->setScanResponseTimeout(250);
    bleScanner->setMaxResults(0);
    applyScanWindow(wifiEnabled);
    if (!bleScanner->start(BLE_SCAN_CYCLE_MS, false, true))
      Serial.println("SCAN ERROR: NimBLE scan did not start (check STATUS scan_discovered stays 0)");
    else W10Audio::schedule(W10Audio::READY); // audible "scanning" confirmation, no serial needed
  }
  scanLastAliveMs = millis();
  Serial.printf("MEMORY: internal heap %u KB free (largest block %u KB), PSRAM %u KB free; tables in %s\n",
                (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMaxAllocHeap() / 1024), (unsigned)(ESP.getFreePsram() / 1024),
                (tracks && esp_ptr_external_ram(tracks)) ? "PSRAM" : "internal RAM");
  if (CHARGE_LED_OFF_AT_BOOT) axp2101ChargeLed(1); // re-assert after all other I2C setup
  Serial.printf("{\"event\":\"boot\",\"version\":\"W10_OUISPY_0.4.25-cloud86\",\"builtin_rules\":%u,\"storage_default\":\"flash_and_usb\",\"wifi\":\"heatmap_page_only\",\"lora_tx\":false}\n", BUILTIN_RULE_COUNT);
  Serial.println("Send HELP for serial commands. USB stream is NDJSON at 115200.");
  emitStatus();
  // Power-up selection window: the saved selection is shown as the menu and
  // scanning runs underneath; without a key the scan screen takes over.
  openMenu(millis());
  menuCountdownUntil = millis() + STARTUP_MENU_MS;
}

void loop() {
  while (gpsSerial.available() > 0) gps.encode((char)gpsSerial.read());
  if(bleQueue) {
    const uint32_t pending=uxQueueMessagesWaiting(bleQueue);
    if(pending>qaQueueHigh) qaQueueHigh=pending;
  }
  AdvRecord packet;
  uint8_t count = 0;
  while (bleQueue && count++ < 96 && xQueueReceive(bleQueue, &packet, 0) == pdTRUE) {
    processBle(packet);
    while (gpsSerial.available() > 0) gps.encode((char)gpsSerial.read());
  }
  while (Serial.available() > 0) {
    int c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (serialBuffer.length()) processCommand(serialBuffer);
      serialBuffer = "";
    } else if (serialBuffer.length() < 400) serialBuffer += (char)c;
  }
  unsigned long now = millis();
  // Non-blocking RGB update. Changing a pixel only when needed avoids
  // unnecessary RMT writes on every pass through loop().
  if (now - lastRgbMs >= 50) {
    lastRgbMs = now;
    updateAlertPixel(now);
  }
  keysService(now);
  uiService(now);   // flash, menu, ticker and the one-second screen refresh
  W10SubG::service(now);   // one sub-GHz step per pass (energy sweep step or LoRa CAD/RX poll)
  knownService(now);       // identity memory save, at most every 15 s when changed
  wifiService(now);
  bleQuietService(now);
  scanWatchdog(now);
  if (now - lastStatusMs >= STATUS_PERIOD_MS) {
    lastStatusMs = now;
    emitStatus();
  }
  if (flashLogging && logFile && now - lastLogFlush >= 5000) {
    lastLogFlush = now;
    logFile.flush();
    if (flashFreeBytes() < FLASH_LOG_MIN_FREE) {
      stopFlashLogging(); flashFull = true;
      Serial.println("{\"event\":\"error\",\"message\":\"Flash log partition full; logging stopped, USB NDJSON continues\"}");
    }
  }
  delay(1);
}
