#!/usr/bin/env python3
"""Serve o painel web do Sinkling com dados de demonstracao, sem precisar do M5.

Le as paginas direto de src/webpages.h, entao mostra exatamente o que o firmware serve.
Uso:  python3 tools/demo_server.py [porta] [en|pt|zh]   ->  http://localhost:8053
"""
import json
import math
import re
import sys
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = (ROOT / "src" / "webpages.h").read_text(encoding="utf-8")

TOKEN = re.compile(r'R"(\w*)\((.*?)\)\1"|"((?:[^"\\]|\\.)*)"|([A-Za-z_]\w*)', re.S)


def c_unescape(s: str) -> str:
    return bytes(s, "utf-8").decode("unicode_escape").encode("latin-1").decode("utf-8")


macros: dict[str, str] = {}


def concat(expr: str) -> str:
    out = []
    for m in TOKEN.finditer(expr):
        if m.group(2) is not None:
            out.append(m.group(2))
        elif m.group(3) is not None:
            out.append(c_unescape(m.group(3)))
        elif m.group(4) in macros:
            out.append(macros[m.group(4)])
    return "".join(out)


for m in re.finditer(r"^#define (\w+) (.*)$", SRC, re.M):
    macros[m.group(1)] = concat(m.group(2))


def const(name: str) -> str:
    m = re.search(r"static const char " + name + r"\[\] PROGMEM = (.*?\)(?:HTML|CSS)\");", SRC, re.S)
    return concat(m.group(1))


def js(name: str) -> str:
    m = re.search(r"static const char " + name + r"\[\] PROGMEM = R\"JS\((.*?)\)JS\";", SRC, re.S)
    return m.group(1)


PAGES = {"/": const("DASH_HTML"), "/setup": const("PORTAL_HTML"), "/style.css": const("CSS"), "/i18n.js": js("I18N_JS")}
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
        "pmod": 0, "lang": LANG["l"],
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
            return self._send(200, json.dumps({"d1": "1.1.1.1", "d2": "8.8.8.8"}), "application/json")
        if path == "/api/allow":
            return self._send(200, "", "text/plain")
        if path in PAGES:
            ctype = "text/css" if path.endswith(".css") else ("application/javascript" if path.endswith(".js") else "text/html")
            return self._send(200, PAGES[path], ctype)
        self._send(404, "nao encontrado", "text/plain")

    def do_POST(self):
        n = int(self.headers.get("Content-Length") or 0)
        body = self.rfile.read(n).decode() if n else ""
        if self.path.startswith("/api/lang") and body.startswith("l="):
            LANG["l"] = body[2:4]
        self._send(200, "ok", "text/plain")

    def log_message(self, *a):
        pass


if __name__ == "__main__":
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8053
    if len(sys.argv) > 2:
        LANG["l"] = sys.argv[2]
    print(f"Painel de demonstracao em http://localhost:{port}  (portal: /setup)")
    ThreadingHTTPServer(("127.0.0.1", port), H).serve_forever()
