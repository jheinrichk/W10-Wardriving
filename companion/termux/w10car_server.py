#!/usr/bin/env python3
"""
w10car_server.py  -  local companion server for the W10 OUI DETECTION page
(Termux on the car unit or phone; plain Python 3, standard library only).

Listens on http://127.0.0.1:8080 and
  * passes every request through to the W10 (page, /api/..., /lib/...), one at a
    time, so the browser talks only to this address;
  * serves the offline map file (/local/<name>.pmtiles with byte ranges) and
    the map libraries (/local/lib/..., /lib/...) from the unit's own storage;
  * mirrors every session log of the W10 into <data>/sessions (resumed, never
    trimmed) plus status/select/devices snapshots, read-only toward the W10;
  * when the W10 is off, serves the last cached page and the mirrored sessions,
    so the map still shows everything recorded so far.

usage: python w10car_server.py [--w10 http://192.168.4.1] [--port 8080]
         [--data /sdcard/W10] [--maps /sdcard/W10/maps] [--libs ./lib]
         [--mirror-interval 60] [--no-mirror] [--log FILE]
"""
import argparse, http.client, http.server, json, os, re, shutil, socket, sys, threading, time, urllib.parse

VERSION = "1.0"
CHUNK = 12288
HOP = {"connection", "keep-alive", "proxy-authenticate", "proxy-authorization", "te", "trailers",
       "transfer-encoding", "upgrade", "host", "accept-encoding"}
LIB_TYPES = {".js": "application/javascript", ".css": "text/css", ".json": "application/json",
             ".png": "image/png", ".html": "text/html"}

def now_s(): return time.strftime("%Y-%m-%d %H:%M:%S")

class State:
    def __init__(self, a):
        self.w10 = a.w10.rstrip("/")
        u = urllib.parse.urlparse(self.w10)
        self.host, self.port = u.hostname, u.port or 80
        self.data, self.maps, self.libs = a.data, a.maps, a.libs
        self.sessions = os.path.join(self.data, "sessions")
        self.unit = os.path.join(self.data, "unit")
        self.cache = os.path.join(self.data, "cache")
        for d in (self.sessions, self.unit, self.cache, self.maps):
            os.makedirs(d, exist_ok=True)
        self.lock = threading.Lock()          # one request at a time toward the W10
        self.down_until = 0.0                 # back off after a failed contact
        self.down_logged = False
        self.last_ok = 0.0
        self.mirror_interval = a.mirror_interval
        self.logf = open(a.log, "a", buffering=1) if a.log else None
        self.stats = {"proxied": 0, "local": 0, "offline": 0, "mirrored_bytes": 0, "errors": 0}

    def log(self, msg):
        line = f"{now_s()} {msg}"
        print(line, flush=True)
        if self.logf:
            self.logf.write(line + "\n")

    def w10_up(self):
        return time.time() >= self.down_until

    def mark_down(self, why):
        if not self.down_logged:
            self.log(f"W10 not reachable ({why}); serving the mirror until it answers again")
            self.down_logged = True
        self.down_until = time.time() + 5.0

    def request(self, method, path, headers=None, body=None, timeout=20):
        """One HTTP request to the W10. Returns (status, headers, bytes) or raises."""
        with self.lock:
            conn = http.client.HTTPConnection(self.host, self.port, timeout=timeout)
            try:
                hdrs = {k: v for k, v in (headers or {}).items() if k.lower() not in HOP}
                hdrs["Host"] = f"{self.host}:{self.port}" if self.port != 80 else self.host
                hdrs["Connection"] = "close"
                conn.request(method, path, body=body, headers=hdrs)
                resp = conn.getresponse()
                data = resp.read()
                out = [(k, v) for k, v in resp.getheaders() if k.lower() not in HOP and k.lower() != "content-length"]
                if self.down_logged:
                    self.log("W10 reachable again")
                    self.down_logged = False
                self.last_ok = time.time()
                return resp.status, out, data
            finally:
                conn.close()

    # ------------------------------------------------------------ map file
    def map_info(self):
        files = sorted(f for f in os.listdir(self.maps) if f.lower().endswith(".pmtiles"))
        if not files:
            return None
        # Prefer the largest file (the widest area) unless a sidecar marks one as default.
        chosen = None
        for f in files:
            side = os.path.join(self.maps, os.path.splitext(f)[0] + ".json")
            if os.path.exists(side):
                try:
                    j = json.load(open(side))
                    if j.get("default"):
                        chosen = (f, j); break
                except Exception:
                    pass
        if not chosen:
            f = max(files, key=lambda n: os.path.getsize(os.path.join(self.maps, n)))
            j = {}
            side = os.path.join(self.maps, os.path.splitext(f)[0] + ".json")
            if os.path.exists(side):
                try: j = json.load(open(side))
                except Exception: j = {}
            chosen = (f, j)
        f, j = chosen
        p = os.path.join(self.maps, f)
        info = {"file": f, "name": j.get("name") or os.path.splitext(f)[0], "size": os.path.getsize(p),
                "bbox": j.get("bbox", ""), "build": j.get("build", ""), "mtime": int(os.path.getmtime(p))}
        return info

    # ------------------------------------------------------------ mirror
    def mirror_once(self):
        stamp = time.strftime("%Y%m%d_%H%M%S")
        st, hd, body = self.request("GET", "/api/status", timeout=8)
        if st == 200:
            open(os.path.join(self.unit, f"status_{stamp}.json"), "wb").write(body)
        for p in ("select", "devices"):
            try:
                st, hd, body = self.request("GET", f"/api/{p}", timeout=8)
                if st == 200:
                    open(os.path.join(self.unit, f"{p}_{stamp}.json"), "wb").write(body)
                    open(os.path.join(self.cache, f"{p}.json"), "wb").write(body)
                    if p == "devices":
                        open(os.path.join(self.data, "devices.json"), "wb").write(body)
            except Exception as e:
                self.log(f"mirror: /api/{p} failed: {e}")
        st, hd, body = self.request("GET", "/api/sessions", timeout=8)
        if st != 200:
            raise RuntimeError(f"/api/sessions HTTP {st}")
        sessions = json.loads(body.decode("utf-8", "replace")).get("sessions", [])
        copied = 0
        for s in sessions:
            name, size = s.get("name"), int(s.get("size", 0))
            if not name or "/" in name or ".." in name:
                continue
            dest = os.path.join(self.sessions, name)
            have = os.path.getsize(dest) if os.path.exists(dest) else 0
            if have > size:
                arc = os.path.join(self.data, "archive", stamp)
                os.makedirs(arc, exist_ok=True)
                shutil.move(dest, os.path.join(arc, name))
                self.log(f"mirror: {name} restarted on the W10; previous copy kept in archive/{stamp}")
                have = 0
            if have == size:
                continue
            off = have
            with open(dest, "ab" if have else "wb") as fh:
                for _ in range(100000):
                    st, hd, chunk = self.request("GET", f"/api/tail?file={urllib.parse.quote(name)}&offset={off}", timeout=20)
                    if st != 200:
                        break
                    fh.write(chunk); copied += len(chunk)
                    h = dict((k.lower(), v) for k, v in hd)
                    nxt = int(h.get("x-offset", off + len(chunk)))
                    end = h.get("x-end", "1") == "1"
                    if nxt <= off and not end:
                        break
                    off = nxt
                    if end or not chunk:
                        break
        self.stats["mirrored_bytes"] += copied
        if copied:
            self.log(f"mirror: {copied} new bytes across {len(sessions)} session file(s)")
        # keep only the newest 200 snapshots per kind
        for kind in ("status", "select", "devices"):
            files = sorted(f for f in os.listdir(self.unit) if f.startswith(kind + "_"))
            for f in files[:-200]:
                try: os.remove(os.path.join(self.unit, f))
                except Exception: pass

    def mirror_loop(self):
        time.sleep(3)
        while True:
            try:
                if self.w10_up():
                    self.mirror_once()
            except Exception as e:
                self.mark_down(f"mirror: {e}")
            time.sleep(self.mirror_interval)

    # ------------------------------------------------------------ offline answers
    def offline_sessions(self):
        files = sorted(f for f in os.listdir(self.sessions) if f.endswith(".jsonl"))
        return {"sessions": [{"name": f, "size": os.path.getsize(os.path.join(self.sessions, f))} for f in files], "current": ""}

    def offline_tail(self, name, offset):
        if "/" in name or ".." in name or not name.endswith(".jsonl"):
            return 400, {}, b"bad file"
        p = os.path.join(self.sessions, name)
        if not os.path.exists(p):
            return 404, {}, b"no such log"
        size = os.path.getsize(p)
        offset = min(max(0, offset), size)
        with open(p, "rb") as fh:
            fh.seek(offset)
            chunk = fh.read(min(CHUNK, size - offset))
        nxt = offset + len(chunk)
        if nxt < size:
            cut = chunk.rfind(b"\n")
            if cut >= 0:
                chunk = chunk[:cut + 1]; nxt = offset + cut + 1
        return 200, {"X-Offset": str(nxt), "X-End": "1" if nxt >= size else "0", "Cache-Control": "no-store"}, chunk

    def offline_status(self):
        devices = 0
        try:
            devices = len(json.load(open(os.path.join(self.data, "devices.json"))).get("devices", []))
        except Exception:
            pass
        return {"offline": True, "uptime_ms": 0, "watch_rules": 0, "matched_reports": 0, "packets_scanned": 0, "last_label": "",
                "last_rssi": 0, "log_file": "", "wifi_mode": "none", "epoch": 0, "storage_total_kb": 0, "storage_free_kb": 0,
                "log_wrapped": 0, "known_devices": devices, "gps_fix": False, "mirror": True}

STATE = None

class Handler(http.server.BaseHTTPRequestHandler):
    server_version = "W10Car/" + VERSION
    protocol_version = "HTTP/1.1"

    def log_message(self, fmt, *args):
        pass

    def send(self, code, body=b"", ctype="text/plain", extra=None):
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Access-Control-Allow-Origin", "*")
        for k, v in (extra or {}).items():
            self.send_header(k, v)
        self.end_headers()
        if self.command != "HEAD":
            self.wfile.write(body)

    def send_json(self, obj, code=200, extra=None):
        h = {"Cache-Control": "no-store"}
        if extra: h.update(extra)
        self.send(code, json.dumps(obj).encode(), "application/json", h)

    def do_GET(self): self.handle_any()
    def do_HEAD(self): self.handle_any()
    def do_POST(self): self.handle_any()

    def handle_any(self):
        try:
            self.route()
        except (BrokenPipeError, ConnectionResetError):
            pass
        except Exception as e:
            STATE.stats["errors"] += 1
            STATE.log(f"error on {self.path}: {e}")
            try: self.send(500, str(e).encode())
            except Exception: pass

    # ---------------------------------------------------------- local files
    def send_file(self, path, ctype, cache="public, max-age=86400", allow_range=False):
        if not os.path.isfile(path):
            self.send(404, b"not found"); return
        size = os.path.getsize(path)
        etag = f'"{size:x}-{int(os.path.getmtime(path)):x}"'
        if allow_range:
            im = self.headers.get("If-Match")
            if im and im.strip() != etag:
                self.send(412, b"changed"); return
        start, end = 0, size - 1
        rng = self.headers.get("Range") if allow_range else None
        partial = False
        if rng:
            m = re.match(r"bytes=(\d*)-(\d*)$", rng.strip())
            if not m:
                self.send(416, b"bad range", extra={"Content-Range": f"bytes */{size}"}); return
            a, b = m.group(1), m.group(2)
            if a == "" and b == "":
                self.send(416, b"bad range", extra={"Content-Range": f"bytes */{size}"}); return
            if a == "":                       # suffix: last N bytes
                n = int(b); start = max(0, size - n); end = size - 1
            else:
                start = int(a); end = int(b) if b else size - 1
            if start >= size or start > end:
                self.send(416, b"bad range", extra={"Content-Range": f"bytes */{size}"}); return
            end = min(end, size - 1)
            partial = True
        length = end - start + 1
        self.send_response(206 if partial else 200)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(length))
        self.send_header("Accept-Ranges", "bytes")
        self.send_header("ETag", etag)
        self.send_header("Cache-Control", cache)
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Expose-Headers", "ETag, Content-Range, Accept-Ranges")
        if partial:
            self.send_header("Content-Range", f"bytes {start}-{end}/{size}")
        self.end_headers()
        if self.command == "HEAD":
            return
        with open(path, "rb") as fh:
            fh.seek(start)
            left = length
            while left > 0:
                buf = fh.read(min(1 << 16, left))
                if not buf:
                    break
                self.wfile.write(buf); left -= len(buf)

    def route(self):
        u = urllib.parse.urlparse(self.path)
        q = urllib.parse.parse_qs(u.query)
        path = u.path
        # ---- local map and libraries -------------------------------------
        if path == "/local/map.json":
            STATE.stats["local"] += 1
            info = STATE.map_info()
            if not info:
                self.send_json({"error": "no map file", "maps_dir": STATE.maps}, 404); return
            self.send_json(info); return
        if path == "/local/status":
            self.send_json({"version": VERSION, "w10": STATE.w10, "w10_up": STATE.w10_up(), "last_ok": STATE.last_ok,
                            "map": STATE.map_info(), "stats": STATE.stats, "sessions": len(STATE.offline_sessions()["sessions"])}); return
        if path.startswith("/local/lib/") or path.startswith("/lib/"):
            name = os.path.basename(path)
            lp = os.path.join(STATE.libs, name)
            if os.path.isfile(lp):
                STATE.stats["local"] += 1
                self.send_file(lp, LIB_TYPES.get(os.path.splitext(name)[1], "application/octet-stream")); return
            if path.startswith("/local/"):
                self.send(404, b"library not found"); return
            # /lib/ not held locally: fall through to the W10
        elif path.startswith("/local/"):
            name = os.path.basename(path)
            if not name.lower().endswith(".pmtiles") or "/" in name[:-8]:
                self.send(404, b"not found"); return
            STATE.stats["local"] += 1
            self.send_file(os.path.join(STATE.maps, name), "application/octet-stream", cache="public, max-age=3600", allow_range=True); return
        # ---- pass through to the W10 ------------------------------------
        if STATE.w10_up():
            body = None
            if self.command == "POST":
                n = int(self.headers.get("Content-Length") or 0)
                body = self.rfile.read(n) if n else b""
            try:
                st, hd, data = STATE.request(self.command, self.path, dict(self.headers.items()), body,
                                             timeout=60 if path.startswith("/api/upload") else 20)
                STATE.stats["proxied"] += 1
                if path == "/" and st == 200 and data:
                    try: open(os.path.join(STATE.cache, "index.html"), "wb").write(data)
                    except Exception: pass
                self.send_response(st)
                has_type = False
                for k, v in hd:
                    if k.lower() == "content-type": has_type = True
                    self.send_header(k, v)
                if not has_type: self.send_header("Content-Type", "application/octet-stream")
                self.send_header("Content-Length", str(len(data)))
                self.end_headers()
                if self.command != "HEAD":
                    self.wfile.write(data)
                return
            except (OSError, http.client.HTTPException, socket.timeout) as e:
                STATE.mark_down(str(e))
        # ---- W10 off: answer from the mirror ----------------------------
        STATE.stats["offline"] += 1
        if path == "/":
            p = os.path.join(STATE.cache, "index.html")
            if os.path.exists(p):
                self.send_file(p, "text/html", cache="no-store"); return
            self.send(503, b"<html><body style='background:#111;color:#ddd;font:16px sans-serif;padding:20px'>W10 not reachable and no cached page yet. Join the W10-OUI WiFi and reload.</body></html>", "text/html"); return
        if path == "/api/sessions":
            self.send_json(STATE.offline_sessions()); return
        if path == "/api/tail":
            code, extra, data = STATE.offline_tail(q.get("file", [""])[0], int(q.get("offset", ["0"])[0] or 0))
            self.send(code, data, "text/plain", extra); return
        if path == "/api/status":
            self.send_json(STATE.offline_status()); return
        if path == "/api/devices":
            p = os.path.join(STATE.data, "devices.json")
            if os.path.exists(p):
                self.send_file(p, "application/json", cache="no-store"); return
            self.send_json({"max": 384, "devices": []}); return
        if path == "/api/select":
            p = os.path.join(STATE.cache, "select.json")
            if os.path.exists(p) and not q:
                self.send_file(p, "application/json", cache="no-store"); return
            self.send_json({"error": "W10 not reachable"}, 503); return
        if path == "/api/libs":
            libs = [{"name": n, "installed": os.path.isfile(os.path.join(STATE.libs, n)), "size": 0} for n in ("leaflet.js", "leaflet.css", "leaflet-heat.js")]
            self.send_json({"libs": libs, "free_kb": 0, "local": True}); return
        self.send_json({"error": "W10 not reachable; this action needs the unit"}, 503)

def main():
    ap = argparse.ArgumentParser(description="W10 car companion: local proxy, offline map, log mirror")
    home = os.path.expanduser("~")
    sd = "/sdcard/W10" if os.path.isdir("/sdcard") else os.path.join(home, "W10")
    ap.add_argument("--w10", default=os.environ.get("W10_URL", "http://192.168.4.1"))
    ap.add_argument("--port", type=int, default=int(os.environ.get("W10CAR_PORT", "8080")))
    ap.add_argument("--bind", default="127.0.0.1")
    ap.add_argument("--data", default=os.environ.get("W10CAR_DATA", sd))
    ap.add_argument("--maps", default=os.environ.get("W10CAR_MAPS", os.path.join(sd, "maps")))
    ap.add_argument("--libs", default=os.environ.get("W10CAR_LIBS", os.path.join(os.path.dirname(os.path.abspath(__file__)), "lib")))
    ap.add_argument("--mirror-interval", type=int, default=60)
    ap.add_argument("--no-mirror", action="store_true")
    ap.add_argument("--log", default=None)
    a = ap.parse_args()
    global STATE
    STATE = State(a)
    STATE.log(f"w10car server {VERSION}: http://{a.bind}:{a.port} -> {STATE.w10}; data {STATE.data}; maps {STATE.maps}; libs {STATE.libs}")
    info = STATE.map_info()
    STATE.log(f"map file: {info['file']} ({info['size'] // 1048576} MB, {info['name']})" if info else f"no .pmtiles map file in {STATE.maps} yet (online tiles will be used)")
    if not a.no_mirror:
        threading.Thread(target=STATE.mirror_loop, daemon=True).start()
    srv = http.server.ThreadingHTTPServer((a.bind, a.port), Handler)
    srv.daemon_threads = True
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass

if __name__ == "__main__":
    main()
