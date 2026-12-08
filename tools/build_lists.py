#!/usr/bin/env python3
"""Builds the blocklist on the computer and generates the data/ folder to flash to the M5.

Usage:  .venv/bin/python tools/build_lists.py [lists.txt]
        With a file, uses its URLs (e.g. the device's own list, kept by update_lists.sh);
        otherwise the default lists in src/dns/default_lists.h.

Same format as the firmware: FNV-1a 64 hash -> 6 bits = bucket (/bl/00../bl/3f),
32 bits stored sorted (uint32 little-endian). Removes redundant subdomains
(the M5 blocks by suffix), so more lists fit.
"""
import os, re, ssl, struct, sys, time, urllib.request
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HDR = os.path.join(ROOT, "src", "dns", "default_lists.h")
DATA = os.path.join(ROOT, "data")
NB = 64
MAX_ENTRIES = int(os.environ.get("MAX_ENTRIES", "560000"))  # flash limit (~2.5MB)
SKIP = {"localhost.localdomain", "local.host"}
VALID = re.compile(r"^[a-z0-9._-]+$")

def section(name):
    s = open(HDR, encoding="utf-8").read()
    m = re.search(name + r'\[\] = R"(\w+)\((.*?)\)\1"', s, re.S)
    return m.group(2)

def builtin():
    s = open(HDR, encoding="utf-8").read()
    m = re.search(r"BUILTIN_BLOCK\[\] = \{(.*?)\};", s, re.S)
    return re.findall(r'"([^"]+)"', m.group(1))

def fnv(d):
    h = 1469598103934665603
    for c in d.encode():
        h ^= c
        h = (h * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return h

def valid(d):
    d = d.lower()
    if d.startswith("*."): d = d[2:]
    d = d.lstrip(".").rstrip(".")
    if not (3 <= len(d) <= 253) or "." not in d or not VALID.match(d): return None
    if not re.search(r"[a-z_-]", d) or d in SKIP: return None
    return d

def ip_like(t):
    return bool(t) and all(c in "0123456789.:abcdefABCDEF%" for c in t)

def parse(text):
    out = []
    for line in text.splitlines():
        s = line.strip(" \t\r")
        if not s or s[0] in "#![@/": continue
        s = s.split("#", 1)[0]
        if s.startswith("||"):
            body, sep, rest = s[2:].partition("^")
            if not sep or rest.strip(" \r"): continue
            d = valid(body)
            if d: out.append(d)
            continue
        toks = s.split()
        if not toks: continue
        if len(toks) == 1: cand = toks
        elif ip_like(toks[0]): cand = toks[1:]
        else: continue
        for t in cand:
            d = valid(t)
            if d: out.append(d)
    return out

def fetch(url):
    ctx = ssl.create_default_context()
    ctx.check_hostname = False; ctx.verify_mode = ssl.CERT_NONE
    for _ in range(2):
        try:
            req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 (Sinkling builder)"})
            return urllib.request.urlopen(req, timeout=90, context=ctx).read().decode("utf-8", "replace")
        except Exception as e:
            err = e
    raise err

def main():
    lists_txt = section("DEFAULT_LISTS")
    if len(sys.argv) > 1 and os.path.exists(sys.argv[1]):
        lists_txt = open(sys.argv[1], encoding="utf-8").read()
    urls = [l.strip() for l in lists_txt.splitlines() if l.strip().startswith(("http://", "https://"))]
    print(f"Downloading {len(urls)} lists...")
    with ThreadPoolExecutor(8) as ex:
        res = list(ex.map(lambda u: (u, *_try(u)), urls))

    chosen, report = set(), []
    for d in builtin():
        d = valid(d)
        if d: chosen.add(d)
    for url, text, err in res:  # order = priority
        if err:
            report.append((url, "ERROR " + err, 0, 0)); continue
        doms = set(parse(text))
        trial = chosen | doms
        n = len(compress(trial))
        if n > MAX_ENTRIES:
            # add only what fits (in list order)
            before = len(compress(chosen)); room = MAX_ENTRIES - before
            add = [d for d in parse(text) if d not in chosen][: max(0, room)]
            chosen |= set(add)
            report.append((url, "PARTIAL (flash full)", len(doms), len(add)))
            continue
        report.append((url, "OK", len(doms), n - len(compress(chosen))))
        chosen = trial

    final = sorted(compress(chosen))
    buckets = [[] for _ in range(NB)]
    for d in final:
        h = fnv(d)
        buckets[h >> 58].append((h ^ (h >> 29)) & 0xFFFFFFFF)

    bl = os.path.join(DATA, "bl")
    os.makedirs(bl, exist_ok=True)
    for f in os.listdir(bl): os.remove(os.path.join(bl, f))
    total = 0
    for b, vals in enumerate(buckets):
        vals = sorted(set(vals)); total += len(vals)
        with open(os.path.join(bl, f"{b:02x}"), "wb") as f:
            f.write(struct.pack(f"<{len(vals)}I", *vals))
    open(os.path.join(DATA, "lists.txt"), "w").write(lists_txt)
    if not os.path.exists(os.path.join(DATA, "allow.txt")):
        open(os.path.join(DATA, "allow.txt"), "w").write(section("DEFAULT_ALLOW"))
    open(os.path.join(DATA, "blmeta.txt"), "w").write(f"{int(time.time())} {total}\n")

    w = max(len(u) for u, *_ in report)
    for u, st, n, added in report:
        print(f"  {st:22} +{added:>7} new  ({n:>7} in list)  {u[-70:]}")
    print(f"\nTotal: {total:,} domains ({total*4/1048576:.2f} MB) in {DATA}/bl")

def _try(u):
    try: return fetch(u), None
    except Exception as e: return "", str(e)[:40]

_cache = {}
def compress(s):
    """Removes domains whose 'parent' is already in the set (the M5 matches by suffix)."""
    key = id(s), len(s)
    if key in _cache: return _cache[key]
    out = set()
    for d in s:
        p = d.split(".")
        if not any(".".join(p[i:]) in s for i in range(1, len(p) - 1)):
            out.add(d)
    _cache.clear(); _cache[key] = out
    return out

if __name__ == "__main__":
    main()
