#!/bin/bash
# Updates Sinkling's blocklists (the M5 must be connected over USB).
# Downloads every list, builds the image on this computer and writes it straight to the M5's flash (~1 min).
# Note: this also overwrites the allowlist on the M5 with data/allow.txt.
set -e
cd "$(dirname "$0")"
PORT="${1:-$(ls /dev/cu.usbserial-* /dev/ttyUSB* /dev/ttyACM* 2>/dev/null | head -1)}"
[ -z "$PORT" ] && { echo "M5 not found on USB. Pass the port: ./update_lists.sh /dev/ttyUSB0"; exit 1; }
echo "Using port $PORT"
.venv/bin/python -I tools/build_lists.py
.venv/bin/python -I tools/make_fs_image.py .pio/littlefs.bin
.venv/bin/esptool.py --chip esp32 --port "$PORT" --baud 1500000 write_flash 0x180000 .pio/littlefs.bin
echo "Done! The M5 restarts with the new lists."
