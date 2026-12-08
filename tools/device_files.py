#!/usr/bin/env python3
"""Saves the files the user set up in the dashboard (rules, local records, device names, list URLs).

update_lists.sh rewrites the device's whole LittleFS partition, so it keeps these first, either:
  - over the network, from the dashboard's backup (fast):
        .venv/bin/python tools/device_files.py --http <host> <output dir>
    Password: $SINKLING_PASSWORD, else the default, else it asks.
  - from a dump of the partition read over USB (esptool read_flash, slow):
        .venv/bin/python tools/device_files.py <partition dump> <output dir>
"""
import getpass
import http.cookiejar
import os
import sys
import urllib.parse
import urllib.request

SIZE = 0x280000  # 'spiffs' partition in partitions.csv
KEEP = ["allow.txt", "deny.txt", "local.txt", "names.txt", "lists.txt"]
SECTIONS = {"allow": "allow.txt", "block": "deny.txt", "local": "local.txt", "names": "names.txt", "lists": "lists.txt"}


def from_http(host: str, out: str) -> int:
    jar = http.cookiejar.CookieJar()
    web = urllib.request.build_opener(urllib.request.HTTPCookieProcessor(jar))
    tries = [os.environ.get("SINKLING_PASSWORD"), "sinkling"]
    for pw in [p for p in tries if p] + [None]:
        if pw is None:
            if not sys.stdin.isatty():
                break
            pw = getpass.getpass(f"Dashboard password for {host}: ")
        try:
            web.open(f"http://{host}/api/login", urllib.parse.urlencode({"p": pw}).encode(), timeout=8)
            text = web.open(f"http://{host}/api/backup", timeout=15).read().decode("utf-8")
            break
        except urllib.error.HTTPError as e:
            if e.code != 403:
                print(f"Dashboard error: {e}")
                return 1
        except OSError as e:
            print(f"Dashboard not reachable at {host}: {e}")
            return 1
    else:
        return 1
    if not text.startswith("# Sinkling backup"):
        print("Wrong password, or not a Sinkling dashboard.")
        return 1
    files, cur = {}, None
    for line in text.splitlines():
        if line.startswith("[") and line.endswith("]"):
            cur = SECTIONS.get(line[1:-1])
            if cur:
                files[cur] = ""
        elif cur:
            files[cur] += line + "\n"
    os.makedirs(out, exist_ok=True)
    for name, body in files.items():
        if body.strip():
            with open(os.path.join(out, name), "w", encoding="utf-8") as f:
                f.write(body)
    print("Kept from the device: " + (", ".join(n for n, b in files.items() if b.strip()) or "nothing"))
    return 0


def main() -> int:
    if len(sys.argv) == 4 and sys.argv[1] == "--http":
        return from_http(sys.argv[2], sys.argv[3])
    if len(sys.argv) != 3:
        print(__doc__)
        return 1
    from littlefs import LittleFS, UserContext

    data = open(sys.argv[1], "rb").read()
    if len(data) != SIZE:
        print(f"Unexpected dump size: {len(data)}")
        return 1
    ctx = UserContext(SIZE)
    ctx.buffer[:] = data
    fs = LittleFS(context=ctx, block_size=4096, block_count=SIZE // 4096, read_size=128, prog_size=128,
                  cache_size=512, lookahead_size=128, name_max=64, mount=True)
    os.makedirs(sys.argv[2], exist_ok=True)
    kept = []
    for name in KEEP:
        try:
            with fs.open("/" + name, "rb") as f:
                body = f.read()
        except Exception:
            continue
        with open(os.path.join(sys.argv[2], name), "wb") as out:
            out.write(body)
        kept.append(name)
    print("Kept from the device: " + (", ".join(kept) if kept else "nothing"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
