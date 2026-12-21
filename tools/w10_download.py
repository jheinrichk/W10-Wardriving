#!/usr/bin/env python3
"""
w10_download.py  -  copy every wardriving log off a W10 OUI DETECTION unit.

Read-only: it only issues LOG LIST / LOG DUMP over serial, or GET requests to
/api/sessions, /api/tail, /api/status and /api/select over WiFi. It never sends
LOG OFF, HITS CLEAR, DATA CLEAR or FORMATFS, so nothing on the W10 changes.

Usage
  python w10_download.py --wifi http://192.168.4.1          (W10 access point)
  python w10_download.py --wifi http://192.168.43.123       (W10 on your hotspot; IP from the screen)
  python w10_download.py --serial COM5                       (USB; Windows)
  python w10_download.py --serial /dev/ttyACM0               (USB; Linux/macOS)
  options: --out FOLDER (default w10_data), --no-analyze, --baud 115200

Files are written under w10_data/<unit-date>/sessions/ as they are on the W10
(session_0001.jsonl ...). A file already downloaded is resumed from where it
stopped (WiFi) or skipped when the size matches (serial). status.json and
select.json hold the unit state at download time. After the copy the summary
(w10_analyze.py) is printed and saved as summary.md next to the sessions.

Requires: Python 3.8+; pyserial only for --serial (pip install pyserial).
"""
import argparse, json, os, sys, time, re, urllib.request, urllib.parse, urllib.error

def log(msg): print(msg, flush=True)

# ---------------------------------------------------------------- WiFi
def http_get(base, path, timeout=20):
    req = urllib.request.Request(base.rstrip('/') + path, headers={"Cache-Control": "no-store"})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.status, dict(r.headers), r.read()

def download_wifi(base, out):
    os.makedirs(os.path.join(out, "sessions"), exist_ok=True)
    try:
        _, _, body = http_get(base, "/api/status")
        status = json.loads(body)
        open(os.path.join(out, "status.json"), "w").write(json.dumps(status, indent=1))
        log(f"unit: {status.get('version','?')}  uptime {status.get('uptime_ms',0)//1000}s  hits {status.get('matched_reports','?')}  "
            f"log file {status.get('log_file','')}  gps {'fix' if status.get('gps_fix') else 'no fix'}")
    except Exception as e:
        log(f"warning: /api/status failed ({e}); continuing")
    try:
        _, _, body = http_get(base, "/api/select")
        open(os.path.join(out, "select.json"), "w").write(body.decode("utf-8", "replace"))
    except Exception:
        pass
    _, _, body = http_get(base, "/api/sessions")
    sessions = json.loads(body).get("sessions", [])
    log(f"{len(sessions)} session file(s) on the unit")
    total = 0
    for s in sessions:
        name, size = s["name"], int(s.get("size", 0))
        dest = os.path.join(out, "sessions", name)
        have = os.path.getsize(dest) if os.path.exists(dest) else 0
        if have > size:          # unit file is smaller than our copy: it was recreated, start over
            have = 0
        off = have
        mode = "ab" if have else "wb"
        with open(dest, mode) as f:
            while True:
                code, hdr, chunk = http_get(base, f"/api/tail?file={urllib.parse.quote(name)}&offset={off}")
                if code != 200:
                    log(f"  {name}: HTTP {code}, stopping this file"); break
                f.write(chunk); total += len(chunk)
                nxt = int(hdr.get("X-Offset", off + len(chunk)))
                end = hdr.get("X-End", "1") == "1"
                if nxt <= off and not end:
                    break
                off = nxt
                if end or not chunk:
                    break
        log(f"  {name}: {size} bytes on unit, {os.path.getsize(dest)} bytes local ({'resumed' if have else 'new'})")
    log(f"copied {total} bytes over WiFi")
    return out

# ---------------------------------------------------------------- serial
def download_serial(port, baud, out):
    try:
        import serial  # pyserial
    except ImportError:
        sys.exit("pyserial is required for --serial:  pip install pyserial")
    os.makedirs(os.path.join(out, "sessions"), exist_ok=True)
    ser = serial.Serial(port, baud, timeout=2)
    time.sleep(0.5)
    ser.reset_input_buffer()

    def readline():
        return ser.readline().decode("utf-8", "replace").rstrip("\r\n")

    def command(cmd, end_marker, limit_s=600):
        ser.write((cmd + "\n").encode()); ser.flush()
        lines, t0, started = [], time.time(), False
        while time.time() - t0 < limit_s:
            line = readline()
            if not line:
                continue
            lines.append(line)
            if line.startswith(end_marker):
                return lines
        raise TimeoutError(f"no '{end_marker}' after {cmd}")

    lines = command("LOG LIST", "END FILE LIST", 30)
    files = []
    for l in lines:
        m = re.match(r"FILE (\S+) (\d+) bytes", l)
        if m: files.append((m.group(1), int(m.group(2))))
        if l.startswith("FLASH:"): log(l)
    log(f"{len(files)} session file(s) on the unit")
    # STATUS for the record
    try:
        st = command("STATUS", "}", 10)
        for l in st:
            if l.startswith('{"event":"status"'):
                open(os.path.join(out, "status.json"), "w").write(l); break
    except Exception:
        pass
    for path, size in files:
        name = os.path.basename(path)
        dest = os.path.join(out, "sessions", name)
        if os.path.exists(dest) and os.path.getsize(dest) >= size and size > 0:
            log(f"  {name}: already have {size} bytes, skipped"); continue
        lines = command(f"LOG DUMP {path}", "END LOG DUMP", 900)
        body = []
        inside = False
        for l in lines:
            if l.startswith("BEGIN LOG DUMP"): inside = True; continue
            if l.startswith("END LOG DUMP"): break
            if inside and l.startswith("{"): body.append(l)
        with open(dest, "w", newline="\n") as f:
            f.write("\n".join(body) + ("\n" if body else ""))
        log(f"  {name}: {len(body)} lines ({size} bytes on unit)")
    ser.close()
    return out

# ---------------------------------------------------------------- main
def main():
    ap = argparse.ArgumentParser(description="Copy W10 OUI DETECTION logs (read-only).")
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument("--wifi", metavar="URL", help="http://<W10 address>")
    g.add_argument("--serial", metavar="PORT", help="COM5 or /dev/ttyACM0")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--out", default="w10_data")
    ap.add_argument("--no-analyze", action="store_true")
    a = ap.parse_args()
    stamp = time.strftime("%Y%m%d")
    out = os.path.join(a.out, f"w10_{stamp}")
    if a.wifi:
        download_wifi(a.wifi, out)
    else:
        download_serial(a.serial, a.baud, out)
    if not a.no_analyze:
        here = os.path.dirname(os.path.abspath(__file__))
        sys.path.insert(0, here)
        try:
            import w10_analyze
            text = w10_analyze.summarize(os.path.join(out, "sessions"))
            open(os.path.join(out, "summary.md"), "w", encoding="utf-8").write(text)
            print("\n" + text)
            log(f"summary saved to {os.path.join(out, 'summary.md')}")
        except ImportError:
            log("w10_analyze.py not found next to this script; copy it there for the summary")

if __name__ == "__main__":
    main()
