#!/usr/bin/env python3
"""
w10_analyze.py  -  summarize W10 OUI DETECTION session logs (NDJSON).

Usage: python w10_analyze.py <folder with session_*.jsonl or a single file> [--html out.html]
Prints a Markdown summary: sessions, time span, hits by category and label,
unique identities versus rotating addresses, repeats (same identity later or
elsewhere), priority devices with where and when, GPS coverage and the places
with the most hits. Optional --html writes a dark-map HTML with every point.
"""
import sys, os, json, glob, math, datetime, collections

CAT_COLOR = {"axon": "#ff0000", "flock": "#ff8100", "raven": "#ffffff", "ring": "#00ff00", "drone": "#39beff",
             "tracker": "#00ffff", "glasses": "#ff00ff", "flipper": "#ffff00", "radio": "#8300ff", "lora": "#ff94ff", "other": "#ffa500"}

def category_of(label):
    l = (label or "").lower()
    for key, words in [("axon", ["axon", "taser", "bodyworn", "bwcdevice", "body camera"]),
                       ("flock", ["flock", "xuntong", "penguin", "fs ext", "fs-hex", "pigvision"]),
                       ("raven", ["raven", "gunshot"]),
                       ("drone", ["dji", "parrot", "skydio", "remote id", "drone"]),
                       ("tracker", ["tile", "chipolo", "smarttag", "find my", "find hub", "tracker", "dult"]),
                       ("glasses", ["meta", "ray-ban", "snap", "vuzix", "glasses"]),
                       ("flipper", ["flipper"]), ("lora", ["meshtastic", "lorawan", "lora "]), ("radio", ["radio keyed"]), ("ring", ["ring"])]:
        if any(w in l for w in words): return key
    return "other"

def is_unique(rec):
    """Public BLE address, random static address, or a sub-GHz identity: stable enough to recognise again."""
    mac = rec.get("mac", "")
    if rec.get("event") == "subg":
        return not mac.startswith("RF:")
    if rec.get("addr_type", 0) == 0:
        return True
    try:
        first = int(mac.split(":")[0], 16)
    except Exception:
        return False
    return (first & 0xC0) == 0xC0      # random static

def haversine_m(a, b):
    R = 6371000.0
    p1, p2 = math.radians(a[0]), math.radians(b[0])
    dp, dl = math.radians(b[0] - a[0]), math.radians(b[1] - a[1])
    h = math.sin(dp / 2) ** 2 + math.cos(p1) * math.cos(p2) * math.sin(dl / 2) ** 2
    return 2 * R * math.asin(math.sqrt(h))

def parse_utc(s):
    try:
        return datetime.datetime.strptime(s, "%Y-%m-%dT%H:%M:%SZ").replace(tzinfo=datetime.timezone.utc)
    except Exception:
        return None

def load(path):
    files = sorted(glob.glob(os.path.join(path, "*.jsonl"))) if os.path.isdir(path) else [path]
    recs, bad, per_file = [], 0, []
    for f in files:
        n = 0
        with open(f, encoding="utf-8", errors="replace") as fh:
            for line in fh:
                line = line.strip()
                if not line: continue
                try:
                    o = json.loads(line)
                except Exception:
                    bad += 1; continue
                o["_file"] = os.path.basename(f); recs.append(o); n += 1
        per_file.append((os.path.basename(f), n, os.path.getsize(f)))
    return recs, bad, per_file

def fmt_dt(d):
    return d.strftime("%Y-%m-%d %H:%M UTC") if d else "no GPS time"

def summarize(path):
    recs, bad, per_file = load(path)
    out = []
    P = out.append
    P(f"# W10 OUI DETECTION data summary\n")
    P(f"Source: `{path}`  \nFiles: {len(per_file)}  Records: {len(recs)}  Unparseable lines: {bad}\n")
    if not recs:
        P("No records found."); return "\n".join(out)
    P("## Sessions\n")
    P("| file | lines | bytes | first UTC | last UTC |")
    P("|---|---:|---:|---|---|")
    for name, n, size in per_file:
        rs = [r for r in recs if r["_file"] == name and r.get("utc")]
        ts = sorted(filter(None, (parse_utc(r["utc"]) for r in rs)))
        P(f"| {name} | {n} | {size} | {fmt_dt(ts[0]) if ts else '-'} | {fmt_dt(ts[-1]) if ts else '-'} |")
    kinds = collections.Counter(r.get("event", "?") for r in recs)
    P("\nEvents: " + ", ".join(f"{k} {v}" for k, v in kinds.most_common()) + "\n")

    hits = [r for r in recs if r.get("event") in ("ble", "subg") and r.get("watch_match", True)]
    for h in hits:
        h["_cat"] = h.get("category") or category_of(h.get("device_guess") or h.get("matched_signature"))
        h["_unique"] = is_unique(h)
        h["_t"] = parse_utc(h.get("utc", ""))
        h["_pos"] = (h["lat"], h["lon"]) if h.get("gps_fix") and isinstance(h.get("lat"), (int, float)) else None
    P("## Hits\n")
    P(f"Reports: {len(hits)}  (label upgrades: {sum(1 for h in hits if h.get('label_upgrade'))}, "
      f"repeats flagged by the unit: {sum(1 for h in hits if h.get('repeat'))})\n")
    by_cat = collections.Counter(h["_cat"] for h in hits)
    ids_by_cat = collections.defaultdict(set)
    for h in hits: ids_by_cat[h["_cat"]].add(h.get("mac"))
    P("| category | reports | identities | with GPS |")
    P("|---|---:|---:|---:|")
    for cat, n in by_cat.most_common():
        P(f"| {cat} | {n} | {len(ids_by_cat[cat])} | {sum(1 for h in hits if h['_cat']==cat and h['_pos'])} |")
    P("")
    by_label = collections.Counter((h.get("device_guess") or h.get("matched_signature") or "?") for h in hits)
    P("### Labels\n")
    for lab, n in by_label.most_common(25):
        P(f"- {n} x {lab}")
    P("")

    # identities
    devs = collections.defaultdict(list)
    for h in hits: devs[h.get("mac")].append(h)
    uniq = {m: hs for m, hs in devs.items() if hs[0]["_unique"]}
    rot = {m: hs for m, hs in devs.items() if not hs[0]["_unique"]}
    P("## Identities\n")
    P(f"Distinct identities: {len(devs)}  stable (public, random-static or sub-GHz id): {len(uniq)}  rotating/private addresses: {len(rot)}\n")
    P("Rotating addresses (Apple Find My, FMDN and most phones) cannot be recognised again; stable ones can.\n")
    repeats = []
    for m, hs in uniq.items():
        if len(hs) < 2: continue
        hs = sorted(hs, key=lambda r: (r["_t"] or datetime.datetime.min.replace(tzinfo=datetime.timezone.utc), r.get("uptime_ms", 0)))
        span = (hs[-1]["_t"] - hs[0]["_t"]).total_seconds() if hs[0]["_t"] and hs[-1]["_t"] else None
        poss = [h["_pos"] for h in hs if h["_pos"]]
        spread = max((haversine_m(poss[0], p) for p in poss), default=0) if poss else 0
        days = len({h["_t"].date() for h in hs if h["_t"]})
        repeats.append((m, hs, span, spread, days))
    repeats.sort(key=lambda t: (-len(t[1]), -(t[2] or 0)))
    P(f"### Stable identities seen more than once ({len(repeats)})\n")
    P("| identity | reports | label | days | span | spread | sessions |")
    P("|---|---:|---|---:|---|---:|---:|")
    for m, hs, span, spread, days in repeats[:40]:
        lab = hs[-1].get("device_guess") or hs[-1].get("matched_signature") or "?"
        span_s = "-" if span is None else (f"{span/3600:.1f} h" if span >= 3600 else f"{span/60:.0f} min")
        P(f"| {m} | {len(hs)} | {lab[:48]} | {days} | {span_s} | {spread:.0f} m | {len({h['_file'] for h in hs})} |")
    P("")
    elsewhere = [(m, hs, spread) for m, hs, span, spread, days in repeats if spread >= 250]
    later = [(m, hs, span) for m, hs, span, spread, days in repeats if span and span >= 600]
    P(f"Seen again elsewhere (>= 250 m apart): {len(elsewhere)}.  Seen again later (>= 10 min): {len(later)}.\n")

    # priority
    pri = [h for h in hits if h.get("priority_match")]
    P(f"## Priority hits ({len(pri)}: Axon, TASER, Raven, META/UUID rules, radio)\n")
    P("| UTC | label | identity | RSSI | location |")
    P("|---|---|---|---:|---|")
    for h in sorted(pri, key=lambda r: r.get("utc", ""))[-40:]:
        loc = f"{h['_pos'][0]:.5f}, {h['_pos'][1]:.5f}" if h["_pos"] else "no fix"
        P(f"| {h.get('utc','-')} | {(h.get('device_guess') or '?')[:44]} | {h.get('mac')} | {h.get('rssi')} | {loc} |")
    P("")

    # GPS and places
    withpos = [h for h in hits if h["_pos"]]
    P("## GPS\n")
    P(f"Hits with a fix: {len(withpos)} of {len(hits)} ({100.0*len(withpos)/max(1,len(hits)):.0f}%)\n")
    if withpos:
        lats = [h["_pos"][0] for h in withpos]; lons = [h["_pos"][1] for h in withpos]
        P(f"Bounding box: {min(lats):.4f}..{max(lats):.4f} N, {min(lons):.4f}..{max(lons):.4f} E\n")
        cells = collections.Counter((round(h["_pos"][0] / 0.005) * 0.005, round(h["_pos"][1] / 0.005) * 0.005) for h in withpos)
        P("### Places with the most hits (0.005 deg cells, about 500 m)\n")
        for (la, lo), n in cells.most_common(12):
            cats = collections.Counter(h["_cat"] for h in withpos if round(h["_pos"][0]/0.005)*0.005 == la and round(h["_pos"][1]/0.005)*0.005 == lo)
            P(f"- {n} hits at {la:.3f}, {lo:.3f}: " + ", ".join(f"{c} {k}" for c, k in cats.most_common(4)))
        P("")
    # per day
    days = collections.Counter(h["_t"].date().isoformat() for h in hits if h["_t"])
    if days:
        P("## Hits per day\n")
        for d, n in sorted(days.items()):
            P(f"- {d}: {n}")
        P("")
    # sub-GHz
    subg = [h for h in hits if h.get("event") == "subg"]
    if subg:
        P("## Sub-GHz\n")
        P(f"Radio bursts: {sum(1 for h in subg if h['_cat']=='radio')}  LoRa decodes: {sum(1 for h in subg if h['_cat']=='lora')}\n")
        freqs = collections.Counter(h.get("freq_mhz") for h in subg if h["_cat"] == "radio")
        if freqs:
            P("Radio burst frequencies: " + ", ".join(f"{f} MHz x{n}" for f, n in freqs.most_common(10)) + "\n")
    sustained = [r for r in recs if r.get("event") == "watch_sustained"]
    if sustained:
        P(f"Sustained-presence events (60 s continuous): {len(sustained)}\n")
    return "\n".join(out)

def write_html(path, out_html):
    recs, _, _ = load(path)
    pts = []
    for r in recs:
        if r.get("event") in ("ble", "subg") and r.get("gps_fix") and isinstance(r.get("lat"), (int, float)):
            cat = r.get("category") or category_of(r.get("device_guess"))
            pts.append({"lat": r["lat"], "lon": r["lon"], "cat": cat, "color": CAT_COLOR.get(cat, "#ffa500"),
                        "label": r.get("device_guess") or "", "mac": r.get("mac"), "utc": r.get("utc", ""), "rssi": r.get("rssi")})
    html = f"""<!doctype html><html><head><meta charset="utf-8"><title>W10 hits</title>
<link rel="stylesheet" href="https://unpkg.com/leaflet@1.9.4/dist/leaflet.css"><style>html,body,#m{{height:100%;margin:0;background:#111}}</style></head>
<body><div id="m"></div><script src="https://unpkg.com/leaflet@1.9.4/dist/leaflet.js"></script><script>
const P={json.dumps(pts)};const m=L.map('m');
L.tileLayer('https://server.arcgisonline.com/ArcGIS/rest/services/World_Street_Map/MapServer/tile/{{z}}/{{y}}/{{x}}',{{maxZoom:19,attribution:'Tiles &copy; Esri'}}).addTo(m);
const g=L.featureGroup();for(const p of P){{L.circleMarker([p.lat,p.lon],{{radius:7,color:'#000',weight:1,fillColor:p.color,fillOpacity:.9}}).bindPopup(`${{p.label}}<br>${{p.mac}} ${{p.rssi}} dBm<br>${{p.utc}}`).addTo(g);}}
g.addTo(m);if(P.length)m.fitBounds(g.getBounds().pad(.1));else m.setView([33.5,-117.7],9);
</script></body></html>"""
    open(out_html, "w", encoding="utf-8").write(html)
    return len(pts)

if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    src = sys.argv[1]
    text = summarize(src)
    print(text)
    if "--html" in sys.argv:
        out = sys.argv[sys.argv.index("--html") + 1]
        n = write_html(src, out)
        print(f"\nwrote {out} with {n} points")
