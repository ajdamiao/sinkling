#!/usr/bin/env python3
"""Builds the LittleFS image from the data/ folder (replaces mklittlefs, which does not run on ARM Macs).

Usage:  .venv/bin/python tools/make_fs_image.py [output.bin] [overlay dir]
"""
import os, sys
from littlefs import LittleFS

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, "data")
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, ".pio", "littlefs.bin")
OVERLAY = sys.argv[2] if len(sys.argv) > 2 else None  # files that replace the ones in data/ (kept from the device)
SIZE = 0x280000  # size of the 'spiffs' partition in partitions.csv

fs = LittleFS(block_size=4096, block_count=SIZE // 4096, read_size=128, prog_size=128,
              cache_size=512, lookahead_size=128, name_max=64, disk_version=0x00020000)
for root, dirs, files in os.walk(DATA):
    rel = os.path.relpath(root, DATA)
    if rel != ".":
        fs.makedirs("/" + rel, exist_ok=True)
    for f in files:
        dst = "/" + (f if rel == "." else rel + "/" + f)
        with open(os.path.join(root, f), "rb") as src, fs.open(dst, "wb") as out:
            out.write(src.read())
if OVERLAY and os.path.isdir(OVERLAY):
    for f in os.listdir(OVERLAY):
        with open(os.path.join(OVERLAY, f), "rb") as src, fs.open("/" + f, "wb") as out:
            out.write(src.read())
os.makedirs(os.path.dirname(OUT), exist_ok=True)
with open(OUT, "wb") as fh:
    fh.write(fs.context.buffer)
used = fs.used_block_count * 4096
print(f"Image: {OUT}  ({used/1048576:.2f} of {SIZE/1048576:.2f} MB used)")
