#!/usr/bin/env python3
"""Builds the single-file images used by the browser installer (ESP Web Tools) on the landing page.

For each board it merges bootloader + partition table + boot_app0 + app into one .bin flashed at 0x0,
and writes a manifest.json next to it.

Usage:  .venv/bin/python tools/export_web_firmware.py <output dir> [version]
        (run `pio run` first)
"""
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BOOT_APP0 = Path.home() / ".platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
BOARDS = {
    "m5stickc-plus": "Sinkling for M5StickC Plus",
    "esp32-generic": "Sinkling for ESP32",
}


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__)
        return 1
    out = Path(sys.argv[1]).resolve()
    version = sys.argv[2] if len(sys.argv) > 2 else "1.0.0"
    out.mkdir(parents=True, exist_ok=True)
    for env, title in BOARDS.items():
        build = ROOT / ".pio" / "build" / env
        image = out / f"sinkling-{env}.bin"
        subprocess.check_call([
            sys.executable, "-m", "esptool", "--chip", "esp32", "merge_bin", "-o", str(image),
            "--flash_mode", "dio", "--flash_freq", "40m", "--flash_size", "4MB",
            "0x1000", str(build / "bootloader.bin"), "0x8000", str(build / "partitions.bin"),
            "0xe000", str(BOOT_APP0), "0x10000", str(build / "firmware.bin"),
        ], stdout=subprocess.DEVNULL)
        manifest = {
            "name": title,
            "version": version,
            "new_install_prompt_erase": True,
            "new_install_improv_wait_time": 0,
            "builds": [{"chipFamily": "ESP32", "parts": [{"path": image.name, "offset": 0}]}],
        }
        (out / f"{env}.json").write_text(json.dumps(manifest, indent=2) + "\n")
        print(f"{env}: {image.name} ({image.stat().st_size / 1048576:.2f} MB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
