#!/bin/bash
# Updates Sinkling's blocklists (the device must be connected over USB: M5StickC Plus or any ESP32).
# Downloads every list, builds the image on this computer and writes it straight to the device's flash (~1 min).
# Note: this also overwrites the allowlist on the device with data/allow.txt.
set -e
cd "$(dirname "$0")"
PORT="${1:-$(ls /dev/cu.usbserial-* /dev/cu.SLAB_USBtoUART* /dev/cu.wchusbserial* /dev/ttyUSB* /dev/ttyACM* 2>/dev/null | head -1)}"
[ -z "$PORT" ] && { echo "Device not found on USB. Pass the port: ./update_lists.sh /dev/ttyUSB0"; exit 1; }
echo "Using port $PORT"
.venv/bin/python -I tools/build_lists.py
.venv/bin/python -I tools/make_fs_image.py .pio/littlefs.bin
.venv/bin/esptool.py --chip esp32 --port "$PORT" --baud 921600 write_flash 0x180000 .pio/littlefs.bin
echo "Done! The device restarts with the new lists."
