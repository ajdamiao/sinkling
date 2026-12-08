<div align="center">

<img src="docs/images/banner-en.png" alt="Sinkling: a pocket Pi-hole for the M5StickC Plus" width="100%">

<br>

**Block ads, trackers and scams for every device on your network, from a device the size of a lighter.**

[![Hardware](https://img.shields.io/badge/hardware-M5StickC%20Plus-3DDC84?style=flat-square)](https://docs.m5stack.com/en/core/m5stickc_plus)
[![Framework](https://img.shields.io/badge/PlatformIO-Arduino%20%2F%20ESP32-F5A524?style=flat-square)](https://platformio.org)
[![Blocked domains](https://img.shields.io/badge/blocked%20domains-540k%2B-3DDC84?style=flat-square)](#how-540k-domains-fit-in-4-mb)
[![Website](https://img.shields.io/badge/website-sinkling.ajdamiao.com-3DDC84?style=flat-square)](https://sinkling.ajdamiao.com)
[![License](https://img.shields.io/badge/license-Apache%202.0-8B9099?style=flat-square)](LICENSE)

**[Website](https://sinkling.ajdamiao.com)** · **[Install from your browser](https://sinkling.ajdamiao.com/#flash)**

**English** · [Português](README.pt-BR.md) · [中文](README.zh-CN.md)

</div>

---

*A sinkling is a tiny creature that lives in your DNS sinkhole and eats ads.*

Sinkling turns an **M5StickC Plus** into a network-wide DNS sinkhole, like [Pi-hole](https://pi-hole.net), with a screen, a battery and a small pixel pet that eats the ads it blocks. Point your router at it and every phone, TV, console and laptop in the house stops loading ads and trackers. Nothing needs to be installed on them.

<div align="center">
<img src="docs/images/device-home-en.png" alt="Sinkling home screen" width="560">
</div>

## Contents

- [Features](#features)
- [Meet your mascot](#meet-your-mascot)
- [Web dashboard](#web-dashboard)
- [How it works](#how-it-works)
- [Quick start](#quick-start)
- [Full setup guide](#full-setup-guide)
- [Everyday use](#everyday-use)
- [Other ESP32 boards](#other-esp32-boards)
- [Troubleshooting](#troubleshooting)
- [Under the hood](#under-the-hood)
- [Credits and license](#credits-and-license)

## Features

| | |
|---|---|
| **540,000+ blocked domains** | Built from 33 well-known lists (StevenBlack, HaGeZi, AdGuard, firebog, Phishing Army…), the same ones Pi-hole users rely on. |
| **Whole-home protection** | Works at the DNS level, so it covers every device on your Wi-Fi without apps or extensions. |
| **A pet that eats ads** | Every install hatches a unique mascot with its own name, 12 body styles, 8 moods and 6 levels. |
| **Live web dashboard** | Charts for 24 hours and 30 days, top blocked domains, query log with device names, per-device stats, password protected. |
| **Your own rules** | Block or allow any domain with one click from the log, wildcards (`*tracker*`), local DNS names and devices that skip filtering. |
| **DNS cache** | Repeated lookups are answered straight from memory, so pages load faster. |
| **Pi-hole-grade DNS** | CNAME inspection (catches trackers hidden behind a site's own address), DNS over TCP, a per-device rate limit, and the signals that turn off Firefox's encrypted DNS and iCloud Private Relay so those devices keep using Sinkling. |
| **Groups and schedules** | Block sites only for some devices, all day or at set times (bedtime, homework). Devices are recognized by MAC address, so it keeps working when their IP changes. |
| **English, Português, 中文** | Pick the language in the dashboard. It applies to both the dashboard and the M5 screen. |
| **Guided setup** | A captive portal with QR codes. No code editing, no config files. |
| **Physical controls** | Pause blocking with one press, turn the screen off, power down. |
| **Tiny and quiet** | Runs on an inexpensive ESP32 board with ~300 KB of RAM and no fan. |

## Meet your mascot

The first time Sinkling starts, an egg appears on screen, wobbles, cracks and hatches your mascot, and then gives it a random name, drawn from nearly 500 short names chosen to sound good in any language.

<div align="center">
<img src="docs/images/birth-en.gif" alt="The mascot hatching on first boot" width="420">
&nbsp;&nbsp;
<img src="docs/images/boot-en.gif" alt="Boot animation" width="420">
<br>
<sub>Left: the first boot, when the egg hatches. Right: every boot after that.</sub>
</div>

### Moods

The mascot reacts to what is happening on your network in real time.

<div align="center">
<img src="docs/images/moods-en.png" alt="The eight moods" width="100%">
</div>

| Mood | When |
|---|---|
| **Happy** | Everything is normal |
| **Eating** | Just blocked a domain (and tells you which one) |
| **Ad storm** | 15 or more blocks in one minute |
| **Level up** | Just reached a new level |
| **Bored** | No DNS queries for 15 minutes |
| **Sleeping** | Late at night with a quiet network |
| **Day off** | Blocking is paused |
| **Lost** | Wi-Fi is down |

### Levels

| Level | Name | Ads eaten |
|---|---|---|
| 1 | Hatchling | 0 |
| 2 | Muncher | 100 |
| 3 | Hunter | 1,000 |
| 4 | Guardian | 10,000 |
| 5 | Legend | 100,000 |
| 6 | Black hole | 1,000,000 |

### Styles

Choose from 12 bodies in the dashboard. The change shows up on the M5 right away.

<div align="center">
<img src="docs/images/styles.png" alt="The twelve mascot styles" width="100%">
<br>
<sub>Shield · Blob · Robot · Cat · Bear · Bunny · Frog · Octopus · Alien · Cloud · Drop · Retro TV</sub>
</div>

## Web dashboard

Open `http://sinkling.local` (or the M5's IP) from any device on your network.

<div align="center">
<img src="docs/images/dashboard-en.png" alt="Sinkling web dashboard" width="100%">
</div>

The dashboard asks for a password. The default is **`sinkling`**: change it in **Settings → Password**. Forgot it? Hold **B** on the M5StickC Plus (or **BOOT** on other boards) for 5 seconds: Wi-Fi and the password go back to setup.

- **Dashboard.** Queries and blocks with a chart for the last 24 hours or 30 days, query types, where answers came from (blocked, cache, local, upstream), the top blocked domains, recent queries, device health and your mascot.
- **Pause.** Pause blocking for 5 minutes, 30 minutes, 1 hour or until you resume it.
- **Log.** The last 150 queries. Search by domain, filter by device or show only blocked ones. Each line has an **Allow** or **Block** button. Queries blocked through a CNAME are marked as such.
- **Devices.** Queries, blocks, block rate and MAC address for each device. Turn filtering off for one device (a work laptop, for example) and its queries are never blocked.
- **Block sites.** Type a site or pick a popular one (YouTube, TikTok, Instagram, Roblox…). Apply it to everyone or to a group of devices, all day or only at certain times.
- **Device names.** Discovered automatically over mDNS (Apple, Linux) and NetBIOS (Windows). For phones and TVs that hide their name, click **name it**.
- **Lists.** The blocklist URLs. Add your own here.
- **Domains.** Blocked and allowed domains, one per line, with `*` as a wildcard (`ads.*`, `*tracker*`), and local DNS records such as `192.168.0.50 nas.home` or aliases such as `files.home nas.home`.
- **Settings.** Mascot name and style, **Hatch again**, **Reset mascot**, language, password, automatic list updates (weekly or monthly), backup and restore, upstream DNS, restart and reset.

<div align="center">
<img src="docs/images/settings-en.png" alt="Settings: mascot name, style and language" width="100%">
</div>

<details>
<summary><b>Setup portal (phone)</b></summary>
<br>
<div align="center"><img src="docs/images/portal-en.png" alt="Wi-Fi setup portal" width="320"></div>
</details>

## How it works

Before a phone loads anything, it asks a **DNS server** for the address of a name such as `ads.example.com`. When the M5 is your home's DNS server:

```
Phone ──"where is ads.doubleclick.net?"──▶ Sinkling ──▶ on the list? ──▶ answers 0.0.0.0 (blocked)
Phone ──"where is wikipedia.org?"────────▶ Sinkling ──▶ not listed ───▶ asks 1.1.1.1 and forwards the answer
```

The ad never loads, because the device gets an address that leads nowhere.

## Quick start

**No tools needed:** open [sinkling.ajdamiao.com](https://sinkling.ajdamiao.com/#flash) in Chrome or Edge on a computer, plug the device in over USB and click **Install Sinkling**. It works for the M5StickC Plus and for generic ESP32 boards.

Or build it yourself:

```bash
git clone https://github.com/ajdamiao/sinkling.git && cd sinkling
python3 -m venv .venv && .venv/bin/pip install -r requirements.txt
.venv/bin/pio run -t upload        # flash the firmware
./update_lists.sh                  # download, build and flash the blocklists (~1 min)
```

Then join the **`Sinkling`** Wi-Fi network from your phone, pick your home network, and set the IP shown on the M5 as the **DNS server** on your router. That's it.

## Full setup guide

### What you need

| Item | Notes |
|---|---|
| **M5StickC Plus** (tested on 1.1) | ESP32-PICO-D4, 4 MB flash |
| **USB-C data cable** | Some cables only charge. Use one that carries data |
| **A computer** (macOS, Linux or Windows) | Only needed to flash the device |
| **Python 3.9+** | Check with `python3 --version` |
| **Access to your router's admin page** | To change the DNS server |
| **2.4 GHz Wi-Fi** | The ESP32 can't join 5 GHz-only networks |

> Keep the M5 **always on**, ideally plugged into USB power. If it turns off while your router points to it, websites stop loading.

### 1. Install the tools (once)

The tools go into an isolated Python environment inside the project folder. Nothing else on your computer changes.

**macOS / Linux**
```bash
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
```

**Windows (PowerShell)**
```powershell
py -m venv .venv
.venv\Scripts\pip install -r requirements.txt
```

### 2. Connect the M5

1. Plug the M5 into your computer with the USB-C cable. If it's off, hold the left side button (**PWR**) for 2 seconds.
2. Check that the port shows up:
   - **macOS:** `ls /dev/cu.usbserial-*`
   - **Linux:** `ls /dev/ttyUSB*` (if you get a permission error, run `sudo usermod -aG dialout $USER`, then log out and back in)
   - **Windows:** Device Manager → *Ports (COM & LPT)*. If nothing shows up, install the [FTDI VCP driver](https://ftdichip.com/drivers/vcp-drivers/).

### 3. Flash the firmware

```bash
.venv/bin/pio run -t upload          # Windows: .venv\Scripts\pio run -t upload
```

The first run downloads the ESP32 toolchain (~500 MB), so it takes a few minutes. It ends with `[SUCCESS]`. If the port isn't found, add `--upload-port /dev/cu.usbserial-XXXX` (or `--upload-port COM3`).

### 4. Flash the blocklists

Your computer downloads the 33 lists, merges them, removes duplicates and writes the result straight to the M5's flash.

**macOS / Linux**
```bash
./update_lists.sh
```

**Windows** (replace `COM3` with your port)
```powershell
.venv\Scripts\python tools\build_lists.py
.venv\Scripts\python tools\make_fs_image.py .pio\littlefs.bin
.venv\Scripts\python -m esptool --chip esp32 --port COM3 --baud 1500000 write_flash 0x180000 .pio\littlefs.bin
```

The M5 restarts, your mascot hatches, and the device enters setup mode.

### 5. Connect it to your Wi-Fi

1. On your phone, join the **`Sinkling`** Wi-Fi network. Press **[B]** on the M5 to show a QR code that connects for you.
2. The setup page opens by itself. If it doesn't, go to **`http://192.168.4.1`**.
3. Tap your network and enter the password.
4. **Recommended:** open **Static IP** and choose an address outside your router's DHCP range, for example `192.168.0.5`, with gateway `192.168.0.1` and subnet mask `255.255.255.0`.
5. Tap **Save and connect**.

The M5 restarts and shows its IP address in green. Write it down. If the password was wrong, the `Sinkling` network comes back so you can try again.

### 6. Point your router's DNS to the M5

This step is what protects every device in the house.

1. Open your router's admin page, usually `http://192.168.0.1` or `http://192.168.1.1`.
2. Find the **DHCP**, **LAN** or **DNS** settings.
3. Set **Primary DNS** to the M5's IP. Leave **Secondary DNS empty**: if you put `8.8.8.8` there, some devices will skip the M5.
4. Save, then reconnect your devices to Wi-Fi.

<details>
<summary>My router doesn't let me change the DNS</summary>

Set the M5's IP as the DNS server on each device instead:

- **Android:** Settings → Wi-Fi → your network → Static IP → DNS 1. Also turn off **Private DNS**.
- **iPhone / iPad:** Settings → Wi-Fi → (i) → Configure DNS → Manual.
- **Windows:** Settings → Network → Wi-Fi → Properties → DNS server assignment → Manual.
- **macOS:** System Settings → Network → Wi-Fi → Details → DNS.

</details>

### 7. Check that it works

```bash
nslookup doubleclick.net 192.168.0.5    # should answer 0.0.0.0 (blocked)
nslookup wikipedia.org 192.168.0.5      # should answer a real IP (allowed)
```

You can also open [d3ward's ad block test](https://d3ward.github.io/toolz/adblock) on a phone and watch the counter on the M5 go up.

## Everyday use

### Buttons

| Button | Action |
|---|---|
| **[A]** (big front button) | Pause / resume blocking |
| **[A]** held for 5 s | Restart |
| **[B]** (right side) | Next screen |
| **[B]** held for 5 s | Forget Wi-Fi and go back to setup |
| **[PWR]** (left side), one press | Screen off / on |
| **[PWR]** held for ~2 s | Power off. Press again to turn it on |

### Screens

1. **Mascot:** name, mood, ads eaten and level.
2. **Dashboard:** status, blocked count, block rate and the last blocked domain.
3. **Recent:** the last five blocked domains.
4. **Network:** the IP to use as DNS, Wi-Fi signal, upstream, memory and uptime.
5. **Buttons:** a quick reference.
6. **Credits:** a QR code to the project.

### Keeping the lists fresh

Blocklists change every week. Once a month, with the M5 on USB, run `./update_lists.sh` again. It reads your rules, local records, device names and list URLs from the device first and keeps them. Lists you added in the dashboard are included. The first lists take priority if the flash fills up.

Without a computer, use **Save and download on the M5** in the **Lists** tab, or turn on **Settings → Automatic list updates**. Both download on the device itself, which is slower and fits fewer domains.

## Other ESP32 boards

Sinkling was built for the M5StickC Plus, and that is still the main target. It also runs on **any ESP32 with 4 MB of flash** (DevKit, WROOM, WROVER…), without a screen:

| | M5StickC Plus | Generic ESP32 |
|---|---|---|
| Ad blocking, 540k+ domains | yes | yes |
| Web dashboard, setup portal | yes | yes |
| Mascot | on the screen and in the dashboard | in the dashboard |
| Buttons | A, B, PWR | BOOT: click pauses, hold 5 s forgets Wi-Fi |
| Status | screen | LED: slow blink = setup, on = blocking (flickers on each block), off = paused |

Install it from the [website](https://sinkling.ajdamiao.com) (pick **Generic ESP32**) or build it yourself:

```bash
.venv/bin/pio run -e esp32-generic -t upload
./update_lists.sh
```

The LED pin defaults to GPIO 2. Change it in `src/core/config.h` or with `-DSTATUS_LED_PIN=<pin>` (`-1` turns it off). Boards with their own screen would need a new `ui/` and `device/` pair for that hardware.

## Troubleshooting

| Problem | Fix |
|---|---|
| **Websites stopped loading** | The M5 is off or its IP changed. Remove the custom DNS on your router, then bring the M5 back or update the IP |
| **The USB port doesn't show up** | Use a data cable. On Windows, install the FTDI driver |
| **Ads still show on every device** | Your router is also handing out your ISP's IPv6 DNS. See [IPv6 and ads still showing](#ipv6-and-ads-still-showing) |
| **One device still shows ads** | Turn off Android's *Private DNS* and your browser's *Secure DNS* |
| **A site or app broke** | Find the domain in the **Log** tab and click **Allow** |
| **The M5 won't join Wi-Fi** | Use a 2.4 GHz network and double-check the password |
| **YouTube / Instagram ads still play** | This is a limit of every DNS blocker, Pi-hole included: those ads come from the same servers as the videos |
| **I want to see the device log** | `.venv/bin/pio device monitor` |

### IPv6 and ads still showing

Sinkling answers DNS over IPv4. Many routers (most ISP routers included) also announce the ISP's DNS servers over IPv6, and phones and computers prefer those. Their queries then skip Sinkling and ads load as before.

To check on a Mac, run `scutil --dns | grep nameserver`. If IPv6 addresses show up before Sinkling's IP, this is the cause.

Fix it on the router, in the IPv6 / LAN IPv6 settings:

1. Turn off the IPv6 DNS announcement (often called *DHCPv6 DNS*, *RDNSS* or *IPv6 DNS server*), or set it to manual and leave it empty.
2. If the router has no such option, turn off IPv6 on the LAN.

Then reconnect each device to Wi-Fi.

You do not need an IPv6 address for Sinkling: queries sent to it over IPv4 still return IPv6 addresses, so IPv6 websites keep working. Blocked domains get `0.0.0.0` and `::`.

## Under the hood

<details>
<summary id="how-540k-domains-fit-in-4-mb"><b>How 540k domains fit in 4 MB</b></summary>

- Each domain becomes a **64-bit FNV-1a hash**. 6 bits pick one of **64 buckets** (`/bl/00` … `/bl/3f` on LittleFS), and 32 bits are stored **sorted** in that bucket, about 4 bytes per domain.
- Lookups are **binary searches straight on flash**. The list is never loaded into RAM, because the ESP32 has only ~300 KB and no PSRAM.
- Matching is **by suffix**: if `ads.com` is listed, `x.y.ads.com` is blocked too. `build_lists.py` drops redundant subdomains before writing, so more lists fit.
- Recent results are kept in a 256-entry **cache**.
- The DNS server runs in its **own task** on core 0 and forwards allowed queries upstream with randomized IDs.

</details>

<details>
<summary><b>Project layout</b></summary>

```
src/
  main.cpp               boot sequence and main loop
  core/                  app state and actions, settings (config.h), stats, language, helpers
  dns/                   DNS server (port 53), blocklist lookup and on-device download, default lists
  net/                   Wi-Fi and setup portal, web server and JSON API, device-name discovery
  pet/                   the mascot: names, levels, moods
  device/                the board: m5stick/ (buttons, AXP192 power) and generic/ (BOOT button, LED)
  ui/                    the screen: m5/ (drawing, sprites, animations, pages) and headless/ (no screen)
web/                     dashboard, setup portal, styles and translations (HTML/CSS/JS)
  partials/              shared snippets, pulled in with <!--#include partials/NAME.html-->
tools/
  embed_web.py           embeds web/ into the firmware (runs on every build)
  build_lists.py         builds the blocklist on your computer
  make_fs_image.py       builds the LittleFS image
  demo_server.py         runs the dashboard locally with demo data
  readme_assets.py       renders the images in this README
update_lists.sh          download + build + flash the lists
.github/workflows/       builds the firmware on every push
```

</details>

<details>
<summary><b>Working on the dashboard without a device</b></summary>

```bash
python3 tools/demo_server.py 8053 en     # http://localhost:8053  (setup portal at /setup)
```

The pages live in `web/` as plain HTML, CSS and JS files. Edit them there: before every PlatformIO build, `tools/embed_web.py` resolves the `<!--#include partials/NAME.html-->` directives and generates `src/net/web_assets.h` (generated, not committed, never edit it by hand); you can also run `python3 tools/embed_web.py` yourself. The demo server reads `web/` with the same code, so what you see is exactly what the firmware serves, and a reload picks up your edits. Use `.venv/bin/python tools/readme_assets.py` to regenerate the device images in `docs/images`.

</details>

<details>
<summary><b>Language notes</b></summary>

The dashboard is available in English, Portuguese and Chinese. The M5 screen supports English and Portuguese. Its flash has no room for a CJK font, so it shows English when 中文 is selected.

</details>

## Credits and license

**Sinkling** is created and maintained by **[@ajdamiao](https://github.com/ajdamiao)**.

Released under the **[Apache License 2.0](LICENSE)**. You may use, modify and distribute it, commercially too, as long as you keep the [`NOTICE`](NOTICE) file and credit the author.

The blocklists are **not** included in this repository. They are downloaded from their original sources and belong to their authors: [StevenBlack](https://github.com/StevenBlack/hosts), [HaGeZi](https://github.com/hagezi/dns-blocklists), [firebog](https://firebog.net), [AdAway](https://adaway.org), [Phishing Army](https://phishing.army) and others.

<div align="center"><br><sub>Made with a tiny ESP32 and a lot of blocked ads.</sub></div>
