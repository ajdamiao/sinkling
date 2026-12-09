#!/usr/bin/env python3
"""Serves the Sinkling web dashboard with demo data, no M5 needed.

Reads the pages from web/ and resolves includes with the same code as tools/embed_web.py,
so it shows exactly what the firmware serves.
Usage:  python3 tools/demo_server.py [port] [en|pt|zh]   ->  http://localhost:8053  (sign-in page: /login)
"""
import json
import math
import sys
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from embed_web import render

ROOT = Path(__file__).resolve().parent.parent
WEB = ROOT / "web"

# Rendered on every request, so edits in web/ show up on reload.
PAGES = {"/": "dashboard.html", "/login": "login.html", "/setup": "portal.html", "/style.css": "style.css", "/i18n.js": "i18n.js"}
PET = {"m": 0, "a": 0}
TEXT = {"groups": "[Kids]\nmembers=192.168.0.23,aa:bb:cc:dd:ee:01\ntime=22:00-07:00\nroblox.com\nrbxcdn.com\n", "allow": "", "block": "# examples\nads.example.com\n*tracker*\ntiktok.com\ntiktokv.com\ntiktokcdn.com\ntiktokcdn-us.com\nbyteoversea.com\nibytedtos.com\nmusical.ly\n", "local": "192.168.0.50 nas.home\n"}
DEVICES = [["192.168.0.23", "iPhone", 4210, 1032, 0, "aa:bb:cc:dd:ee:01"], ["192.168.0.31", "Laptop", 3120, 588, 0, "aa:bb:cc:dd:ee:02"],
           ["192.168.0.40", "Living-room-TV", 1890, 211, 0, ""], ["192.168.0.57", "", 640, 46, 1, "aa:bb:cc:dd:ee:04"]]
LANG = {"l": "en"}

T0 = time.time()
TOP = [("googleads.g.doubleclick.net", 1843), ("app-measurement.com", 1310), ("graph.facebook.com", 977),
       ("analytics.tiktok.com", 812), ("ads.youtube.com", 640), ("pagead2.googlesyndication.com", 511),
       ("events.redditmedia.com", 302), ("bat.bing.com", 214)]
LOG = [("googleads.g.doubleclick.net", 1, "192.168.0.23", 1, "iPhone"),
       ("www.wikipedia.org", 0, "192.168.0.31", 65, "Laptop"),
       ("app-measurement.com", 1, "192.168.0.23", 1, "iPhone"),
       ("i.ytimg.com", 0, "192.168.0.40", 28, "Living-room-TV"),
       ("graph.facebook.com", 1, "192.168.0.57", 1, ""),
       ("api.github.com", 0, "192.168.0.31", 1, "Laptop"),
       ("analytics.tiktok.com", 1, "192.168.0.23", 65, "iPhone"),
       ("time.apple.com", 0, "192.168.0.23", 1, "iPhone"),
       ("pagead2.googlesyndication.com", 1, "192.168.0.31", 1, "Laptop"),
       ("open.spotify.com", 0, "192.168.0.40", 1, "Living-room-TV")]


def stats() -> dict:
    hours = []
    for i in range(24):
        q = int(380 + 320 * math.sin((i - 6) / 24 * 2 * math.pi) ** 2 + (i * 37 % 90))
        hours.append([q, int(q * (0.19 + (i * 13 % 7) / 100))])
    return {
        "en": 1, "ip": "192.168.0.5", "q": 186_402, "b": 38_117, "sq": 9_120, "sb": 1_877,
        "dom": 542_254, "lu": int(T0) - 3 * 86400, "last": "googleads.g.doubleclick.net",
        "upd": 0, "ul": 0, "nl": 33, "un": "", "ub": 0, "ua": 0, "full": 0, "us": "1.1.1.1",
        "up": int(time.time() - T0) + 3 * 86400 + 4 * 3600, "rssi": -54, "heap": 112_400, "bat": 100,
        "fu": 2_380_000, "ft": 2_621_440, "lc": 33, "chg": 1,
        "pn": "Mochi", "plv": 4, "pln": "Guardian", "pf": 0.31, "pm": "feliz", "pc": 494,
        "pmod": PET["m"], "pac": PET["a"], "plk": 0 if PET["a"] == 7 else (4 if PET["a"] == 0 else min(PET["a"], 4)), "lang": LANG["l"], "board": "M5StickC Plus",
        "pu": 0, "ch": 3_412, "ce": 96, "fw": 5_831, "pd": 1,
        "qt": [5_210, 2_480, 1_390, 210, 120], "src": [1_877, 3_412, 64, 5_520, 311, 0], "u0": "1.1.1.1", "u1": "8.8.8.8",
        "h": hours, "top": TOP,
        "log": [[d, b, ip, t, (i * 7) % 300, n] for i, (d, b, ip, t, n) in enumerate(LOG)],
    }


class H(BaseHTTPRequestHandler):
    def _send(self, code: int, body: str, ctype: str) -> None:
        data = body.encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", ctype + "; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        path = self.path.split("?")[0]
        if path == "/api/stats":
            return self._send(200, json.dumps(stats()), "application/json")
        if path == "/api/lang":
            return self._send(200, LANG["l"], "text/plain")
        if path == "/api/lists":
            return self._send(200, json.dumps({"text": "", "st": []}), "application/json")
        if path == "/api/dns":
            return self._send(200, json.dumps({"d1": "1.1.1.1", "d2": "8.8.8.8", "aud": 7}), "application/json")
        if path == "/api/log":
            rows = [[d, b, ip, t, (i * 7) % 300, n] for i, (d, b, ip, t, n) in enumerate(LOG)]
            rows.insert(1, ["metrics.example-news.com", 2, "192.168.0.31", 1, 12, "Laptop"])
            rows.insert(3, ["nas.home", 4, "192.168.0.31", 1, 20, "Laptop"])
            return self._send(200, json.dumps(rows), "application/json")
        if path in ("/api/allow", "/api/block", "/api/local", "/api/groups"):
            return self._send(200, TEXT[path[5:]], "text/plain")
        if path == "/api/devices":
            return self._send(200, json.dumps(DEVICES), "application/json")
        if path == "/api/auth":
            return self._send(200, json.dumps({"def": 1, "lock": 0}), "application/json")
        if path == "/api/history":
            d = [[int(9000 + 2500 * math.sin(i / 3)), int(1900 + 500 * math.sin(i / 3 + 1))] for i in range(30)]
            return self._send(200, json.dumps({"ok": 1, "d": d}), "application/json")
        if path in PAGES:
            ctype = "text/css" if path.endswith(".css") else ("application/javascript" if path.endswith(".js") else "text/html")
            return self._send(200, render(PAGES[path], WEB), ctype)
        self._send(404, "not found", "text/plain")

    def do_POST(self):
        n = int(self.headers.get("Content-Length") or 0)
        body = self.rfile.read(n).decode() if n else ""
        if self.path.startswith("/api/lang") and body.startswith("l="):
            LANG["l"] = body[2:4]
        if self.path.startswith("/api/pet"):
            from urllib.parse import parse_qs
            f = parse_qs(body)
            for k in ("m", "a"):
                if k in f:
                    PET[k] = int(f[k][0])
        name = self.path[5:].split("?")[0]
        if name in TEXT:
            from urllib.parse import parse_qs
            TEXT[name] = parse_qs(body, keep_blank_values=True).get("t", [""])[0]
        self._send(200, "ok", "text/plain")

    def log_message(self, *a):
        pass


if __name__ == "__main__":
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8053
    if len(sys.argv) > 2:
        LANG["l"] = sys.argv[2]
    print(f"Demo dashboard at http://localhost:{port}  (portal: /setup)")
    ThreadingHTTPServer(("127.0.0.1", port), H).serve_forever()
