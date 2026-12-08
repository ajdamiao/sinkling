#!/bin/bash
# Updates Sinkling's blocklists (the device must be connected over USB: M5StickC Plus or any ESP32).
# Downloads every list, builds the image on this computer and writes it to the device's flash (~2 min).
# Your rules, local DNS records, device names and list URLs are saved from the device first and kept.
# Dashboard password: set SINKLING_PASSWORD if you changed it (otherwise it asks).
set -e
cd "$(dirname "$0")"
PORT="${1:-$(ls /dev/cu.usbserial-* /dev/cu.SLAB_USBtoUART* /dev/cu.wchusbserial* /dev/ttyUSB* /dev/ttyACM* 2>/dev/null | head -1)}"
[ -z "$PORT" ] && { echo "Device not found on USB. Pass the port: ./update_lists.sh /dev/ttyUSB0"; exit 1; }
echo "Using port $PORT"
KEEP=.pio/device_files
rm -rf "$KEEP" && mkdir -p .pio
HOST="${SINKLING_HOST:-sinkling.local}"   # or the device's IP
echo "Saving your rules and settings from the dashboard at $HOST..."
if .venv/bin/python -I tools/device_files.py --http "$HOST" "$KEEP"; then :
else
  echo "Reading them over USB instead (~4 min)..."
  if .venv/bin/esptool.py --chip esp32 --port "$PORT" --baud 115200 read_flash 0x180000 0x280000 .pio/device_fs.bin >/dev/null \
     && .venv/bin/python -I tools/device_files.py .pio/device_fs.bin "$KEEP"; then :; else
    echo "Could not read them (new device?). Using the defaults."
  fi
fi
.venv/bin/python -I tools/build_lists.py "$KEEP/lists.txt"
.venv/bin/python -I tools/make_fs_image.py .pio/littlefs.bin "$KEEP"
.venv/bin/esptool.py --chip esp32 --port "$PORT" --baud 921600 write_flash 0x180000 .pio/littlefs.bin
echo "Done! The device restarts with the new lists."
