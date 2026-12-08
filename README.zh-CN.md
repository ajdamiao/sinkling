<div align="center">

<img src="docs/images/banner-zh.png" alt="Sinkling：M5StickC Plus 口袋版 Pi-hole" width="100%">

<br>

**用一个打火机大小的设备，为全家网络中的每台设备拦截广告、跟踪器和诈骗网站。**

[![Hardware](https://img.shields.io/badge/hardware-M5StickC%20Plus-3DDC84?style=flat-square)](https://docs.m5stack.com/en/core/m5stickc_plus)
[![Framework](https://img.shields.io/badge/PlatformIO-Arduino%20%2F%20ESP32-F5A524?style=flat-square)](https://platformio.org)
[![Blocked domains](https://img.shields.io/badge/%E6%8B%A6%E6%88%AA%E5%9F%9F%E5%90%8D-54%E4%B8%87%2B-3DDC84?style=flat-square)](#54-万个域名如何装进-4-mb)
[![website](https://img.shields.io/badge/website-sinkling.ajdamiao.com-3DDC84?style=flat-square)](https://sinkling.ajdamiao.com)
[![License](https://img.shields.io/badge/license-Apache%202.0-8B9099?style=flat-square)](LICENSE)

**[网站](https://sinkling.ajdamiao.com)** · **[在浏览器中安装](https://sinkling.ajdamiao.com/#flash)**

[English](README.md) · [Português](README.pt-BR.md) · **中文**

</div>

---

*Sinkling 是一只住在你的 DNS 黑洞（sinkhole，被拦截域名的去处）里、专吃广告的小生物。*

Sinkling 把 **M5StickC Plus** 变成一个全网 DNS 广告拦截器，就像 [Pi-hole](https://pi-hole.net)，但它带屏幕、带电池，还有一只会“吃掉”被拦截广告的像素小宠物。只要把路由器的 DNS 指向它，家里所有手机、电视、游戏机和电脑都不再加载广告和跟踪器，无需在这些设备上安装任何东西。

<div align="center">
<img src="docs/images/device-home-en.png" alt="Sinkling 主屏幕" width="560">
</div>

> M5 屏幕支持英文和葡萄牙文。设备闪存放不下中文字体，因此选择中文时屏幕显示英文；网页控制台完整支持中文。

## 目录

- [功能](#功能)
- [认识你的吉祥物](#认识你的吉祥物)
- [网页控制台](#网页控制台)
- [工作原理](#工作原理)
- [快速开始](#快速开始)
- [完整安装指南](#完整安装指南)
- [日常使用](#日常使用)
- [其他 ESP32 开发板](#其他-esp32-开发板)
- [常见问题](#常见问题)
- [技术细节](#技术细节)
- [致谢与许可](#致谢与许可)

## 功能

| | |
|---|---|
| **拦截 54 万+ 域名** | 来自 33 个知名列表（StevenBlack、HaGeZi、AdGuard、firebog、Phishing Army…），与 Pi-hole 用户使用的相同。 |
| **全家防护** | 在 DNS 层工作，Wi-Fi 下的所有设备都受保护，无需安装应用或插件。 |
| **会吃广告的宠物** | 每次安装都会孵化一只独一无二的吉祥物：专属名字、12 种造型、8 种心情、6 个等级。 |
| **实时网页控制台** | 24 小时和 30 天图表、拦截排行、带设备名称的查询日志、按设备统计，并有密码保护。 |
| **自定义规则** | 在日志中一键拦截或放行任意域名，支持通配符（`*tracker*`）、本地 DNS 名称和不过滤的设备。 |
| **DNS 缓存** | 重复查询直接从内存应答，网页打开更快。 |
| **媲美 Pi-hole 的 DNS** | CNAME 检查（识别隐藏在网站自有地址后的跟踪器）、DNS over TCP、按设备限速，以及关闭 Firefox 加密 DNS 和 iCloud 专用代理的信号，让这些设备继续使用 Sinkling。 |
| **分组与时间表** | 只对部分设备屏蔽网站，全天或在特定时间（睡觉、学习时间）。设备按 MAC 地址识别，IP 变化后依然有效。 |
| **English、Português、中文** | 在控制台中选择语言，同时作用于控制台和 M5 屏幕。 |
| **引导式设置** | 带二维码的配置门户，无需改代码或配置文件。 |
| **实体按键** | 一键暂停拦截、关闭屏幕或关机。 |
| **小巧安静** | 运行在一块便宜的 ESP32 板上，仅约 300 KB 内存，无风扇。 |

## 认识你的吉祥物

Sinkling 第一次启动时，屏幕上会出现一颗蛋：它摇晃、裂开，孵出你的吉祥物，并从近 500 个在各种语言中都好念的短名字里为它随机取名。

<div align="center">
<img src="docs/images/birth-en.gif" alt="首次启动时孵化吉祥物" width="420">
&nbsp;&nbsp;
<img src="docs/images/boot-en.gif" alt="开机动画" width="420">
<br>
<sub>左：首次启动，蛋孵化。右：之后每次开机。</sub>
</div>

### 心情

吉祥物会实时对网络中发生的事情做出反应。

<div align="center">
<img src="docs/images/moods-en.png" alt="八种心情" width="100%">
</div>

| 心情 | 触发条件 |
|---|---|
| **开心** | 一切正常 |
| **进食** | 刚拦截了一个域名（并显示是哪个） |
| **广告风暴** | 一分钟内拦截 15 次以上 |
| **升级** | 刚达到新等级 |
| **无聊** | 15 分钟没有 DNS 查询 |
| **睡觉** | 深夜且网络安静 |
| **休息** | 拦截已暂停 |
| **迷路** | Wi-Fi 断开 |

### 等级

| 等级 | 名称 | 吃掉的广告 |
|---|---|---|
| 1 | 幼崽 | 0 |
| 2 | 吃货 | 100 |
| 3 | 猎手 | 1,000 |
| 4 | 守护者 | 10,000 |
| 5 | 传奇 | 100,000 |
| 6 | 黑洞 | 1,000,000 |

### 造型

在控制台中从 12 种造型里挑选，M5 上会立即生效。

<div align="center">
<img src="docs/images/styles.png" alt="十二种吉祥物造型" width="100%">
<br>
<sub>盾牌 · 泡泡 · 机器人 · 猫咪 · 小熊 · 兔子 · 青蛙 · 章鱼 · 外星人 · 云朵 · 水滴 · 复古电视</sub>
</div>

## 网页控制台

在网络中的任意设备上打开 `http://sinkling.local`（或 M5 的 IP）。

<div align="center">
<img src="docs/images/dashboard-zh.png" alt="Sinkling 网页控制台" width="100%">
</div>

控制台需要密码，默认密码是 **`sinkling`**，请在 **设置 → 密码** 中修改。忘记了？在 M5StickC Plus 上按住 **B**（其他开发板按住 **BOOT**）5 秒：Wi-Fi 和密码会恢复到初始设置。

- **面板。** 最近 24 小时或 30 天的查询与拦截图表、查询类型、应答来源（拦截、缓存、本地、上游）、拦截排行、最近查询、设备状态和你的吉祥物。
- **暂停。** 暂停拦截 5 分钟、30 分钟、1 小时，或直到你恢复。
- **日志。** 最近 150 条查询。可按域名搜索、按设备筛选或只显示已拦截的。每行都有 **放行** 或 **拦截** 按钮。通过 CNAME 拦截的查询会单独标注。
- **设备。** 每台设备的查询数、拦截数、拦截率和 MAC 地址。关闭某台设备的过滤（例如工作电脑）后，它的查询永远不会被拦截。
- **屏蔽网站。** 输入网站或选择热门网站（YouTube、TikTok、Instagram、Roblox…），应用于所有人或一组设备，全天或仅在特定时间。
- **设备名称。** 通过 mDNS（Apple、Linux）和 NetBIOS（Windows）自动识别。对于隐藏名字的手机和电视，点击 **命名** 即可。
- **列表。** 拦截列表的网址，可在此添加你自己的列表。
- **域名。** 拦截和放行的域名，每行一个，可用 `*` 作为通配符（`ads.*`、`*tracker*`），以及本地 DNS 记录，例如 `192.168.0.50 nas.home`，或别名 `files.home nas.home`。
- **设置。** 吉祥物名字和造型、**重新孵化**、**重置吉祥物**、语言、密码、自动更新列表（每周或每月）、备份与恢复、上游 DNS、重启和清零。

<div align="center">
<img src="docs/images/settings-zh.png" alt="设置：吉祥物名字、造型和语言" width="100%">
</div>

<details>
<summary><b>配置门户（手机）</b></summary>
<br>
<div align="center"><img src="docs/images/portal-zh.png" alt="Wi-Fi 配置门户" width="320"></div>
</details>

## 工作原理

设备在加载任何内容之前，都会先向 **DNS 服务器** 询问某个名字（如 `ads.example.com`）的地址。当 M5 成为家里的 DNS 服务器时：

```
手机 ──“ads.doubleclick.net 在哪？”──▶ Sinkling ──▶ 在列表中？──▶ 回答 0.0.0.0（已拦截）
手机 ──“wikipedia.org 在哪？”────────▶ Sinkling ──▶ 不在 ───────▶ 询问 1.1.1.1 并转发结果
```

广告永远不会加载，因为设备得到的地址哪儿也去不了。

## 快速开始

**无需安装工具：**在电脑上用 Chrome 或 Edge 打开 [sinkling.ajdamiao.com](https://sinkling.ajdamiao.com/#flash)，用 USB 连接设备，点击 **安装 Sinkling**。支持 M5StickC Plus 和普通 ESP32 开发板。

或者自行编译：

```bash
git clone https://github.com/ajdamiao/sinkling.git && cd sinkling
python3 -m venv .venv && .venv/bin/pip install -r requirements.txt
.venv/bin/pio run -t upload        # 烧录固件
./update_lists.sh                  # 下载、生成并烧录拦截列表（约 1 分钟）
```

然后用手机连接 **`Sinkling`** Wi-Fi，选择你家的网络，再在路由器中把 M5 屏幕上显示的 IP 设为 **DNS 服务器**。完成。

## 完整安装指南

### 准备工作

| 项目 | 说明 |
|---|---|
| **M5StickC Plus**（已在 1.1 版测试） | ESP32-PICO-D4，4 MB 闪存 |
| **USB-C 数据线** | 有些线只能充电，请使用能传数据的线 |
| **电脑**（macOS、Linux 或 Windows） | 仅用于烧录 |
| **Python 3.9+** | 用 `python3 --version` 检查 |
| **路由器管理页面的访问权限** | 用于修改 DNS |
| **2.4 GHz Wi-Fi** | ESP32 无法连接仅 5 GHz 的网络 |

> 请让 M5 **始终开机**，最好通过 USB 接电源。如果路由器指向它时它关机了，网页将无法打开。

### 1. 安装工具（仅一次）

工具安装在项目文件夹内的独立 Python 环境中，不会改动电脑的其他部分。

**macOS / Linux**
```bash
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
```

**Windows（PowerShell）**
```powershell
py -m venv .venv
.venv\Scripts\pip install -r requirements.txt
```

### 2. 连接 M5

1. 用 USB-C 线把 M5 连到电脑。如果它是关机状态，按住左侧按键（**PWR**）2 秒。
2. 检查端口是否出现：
   - **macOS：** `ls /dev/cu.usbserial-*`
   - **Linux：** `ls /dev/ttyUSB*`（如果提示权限错误，运行 `sudo usermod -aG dialout $USER`，然后注销并重新登录）
   - **Windows：** 设备管理器 → *端口 (COM 和 LPT)*。如果没有出现，请安装 [FTDI VCP 驱动](https://ftdichip.com/drivers/vcp-drivers/)。

### 3. 烧录固件

```bash
.venv/bin/pio run -t upload          # Windows：.venv\Scripts\pio run -t upload
```

首次运行会下载 ESP32 工具链（约 500 MB），需要几分钟，最后显示 `[SUCCESS]`。如果找不到端口，加上 `--upload-port /dev/cu.usbserial-XXXX`（或 `--upload-port COM3`）。

### 4. 烧录拦截列表

电脑会下载 33 个列表，合并、去重，然后直接写入 M5 的闪存。

**macOS / Linux**
```bash
./update_lists.sh
```

**Windows**（把 `COM3` 换成你的端口）
```powershell
.venv\Scripts\python tools\build_lists.py
.venv\Scripts\python tools\make_fs_image.py .pio\littlefs.bin
.venv\Scripts\python -m esptool --chip esp32 --port COM3 --baud 1500000 write_flash 0x180000 .pio\littlefs.bin
```

M5 会重启，吉祥物孵化，然后进入设置模式。

### 5. 连接到你的 Wi-Fi

1. 用手机连接 **`Sinkling`** Wi-Fi。按 M5 上的 **[B]** 可显示自动连接的二维码。
2. 配置页面会自动打开。如果没有，访问 **`http://192.168.4.1`**。
3. 点击你的网络并输入密码。
4. **推荐：** 展开 **固定 IP**，选择路由器 DHCP 范围之外的地址，例如 `192.168.0.5`，网关 `192.168.0.1`，子网掩码 `255.255.255.0`。
5. 点击 **保存并连接**。

M5 会重启并以绿色显示它的 IP，请记下来。如果密码错误，`Sinkling` 网络会重新出现，你可以再试一次。

### 6. 把路由器的 DNS 指向 M5

这一步让家里所有设备都受到保护。

1. 打开路由器管理页面，通常是 `http://192.168.0.1` 或 `http://192.168.1.1`。
2. 找到 **DHCP**、**LAN** 或 **DNS** 设置。
3. **首选 DNS** 填 M5 的 IP。**备用 DNS 留空**：如果填了 `8.8.8.8`，部分设备会绕过 M5。
4. 保存，然后让设备重新连接 Wi-Fi。

<details>
<summary>我的路由器不能修改 DNS</summary>

在每台设备上手动把 M5 的 IP 设为 DNS：

- **Android：** 设置 → Wi-Fi → 你的网络 → 静态 IP → DNS 1。同时关闭 **私人 DNS**。
- **iPhone / iPad：** 设置 → Wi-Fi → (i) → 配置 DNS → 手动。
- **Windows：** 设置 → 网络 → Wi-Fi → 属性 → DNS 服务器分配 → 手动。
- **macOS：** 系统设置 → 网络 → Wi-Fi → 详细信息 → DNS。

</details>

### 7. 检查是否生效

```bash
nslookup doubleclick.net 192.168.0.5    # 应返回 0.0.0.0（已拦截）
nslookup wikipedia.org 192.168.0.5      # 应返回真实 IP（已放行）
```

也可以在手机上打开 [d3ward 广告拦截测试](https://d3ward.github.io/toolz/adblock)，看着 M5 上的计数增长。

## 日常使用

### 按键

| 按键 | 功能 |
|---|---|
| **[A]**（正面大按键） | 暂停 / 恢复拦截 |
| **[A]** 按住 5 秒 | 重启 |
| **[B]**（右侧） | 下一屏 |
| **[B]** 按住 5 秒 | 清除 Wi-Fi 并返回设置 |
| **[PWR]**（左侧）按一下 | 关闭 / 打开屏幕 |
| **[PWR]** 按住约 2 秒 | 关机。再按一次开机 |

### 屏幕

1. **吉祥物：** 名字、心情、吃掉的广告数和等级。
2. **面板：** 状态、拦截数、拦截率和最近拦截的域名。
3. **最近：** 最近拦截的 5 个域名。
4. **网络：** 用作 DNS 的 IP、Wi-Fi 信号、上游、内存和运行时间。
5. **按键：** 快速说明。
6. **致谢：** 项目二维码。

### 保持列表更新

拦截列表每周都在变化。建议每月一次，用 USB 连接 M5 后再次运行 `./update_lists.sh`。它会先从设备读取你的规则、本地记录、设备名称和列表网址并全部保留，你在控制台中添加的列表也会一并使用。闪存满时，排在前面的列表优先。

没有电脑时，可在 **列表** 页使用 **保存并在 M5 上下载**，或在 **设置 → 自动更新列表** 中开启。两者都直接在设备上下载，速度更慢，容纳的域名也更少。

## 其他 ESP32 开发板

Sinkling 为 M5StickC Plus 打造，它仍是主要目标。同时它也能在**任意 4 MB 闪存的 ESP32**（DevKit、WROOM、WROVER…）上无屏幕运行：

| | M5StickC Plus | 普通 ESP32 |
|---|---|---|
| 广告拦截，54 万+ 域名 | 支持 | 支持 |
| 网页控制台、配置门户 | 支持 | 支持 |
| 吉祥物 | 屏幕和控制台 | 控制台 |
| 按键 | A、B、PWR | BOOT：单击暂停，按住 5 秒清除 Wi-Fi |
| 状态 | 屏幕 | LED：慢闪 = 设置模式，常亮 = 拦截中（每次拦截闪一下），熄灭 = 已暂停 |

可在[网站](https://sinkling.ajdamiao.com)安装（选择**普通 ESP32**），或自行编译：

```bash
.venv/bin/pio run -e esp32-generic -t upload
./update_lists.sh
```

LED 默认使用 GPIO 2。可在 `src/core/config.h` 中修改，或使用 `-DSTATUS_LED_PIN=<引脚>`（`-1` 表示关闭）。自带屏幕的开发板需要为该硬件新增一组 `ui/` 和 `device/`。

## 常见问题

| 问题 | 解决方法 |
|---|---|
| **网页打不开了** | M5 关机或 IP 变了。先在路由器中取消自定义 DNS，再开启 M5 或更新 IP |
| **USB 端口没有出现** | 换一根数据线。Windows 请安装 FTDI 驱动 |
| **所有设备仍有广告** | 路由器同时在下发运营商的 IPv6 DNS。参见 [IPv6 与广告仍然出现](#ipv6-与广告仍然出现) |
| **某台设备仍有广告** | 关闭 Android 的 *私人 DNS* 和浏览器的 *安全 DNS* |
| **某个网站或应用出问题** | 在 **日志** 中找到对应域名，点击 **放行** |
| **M5 连不上 Wi-Fi** | 使用 2.4 GHz 网络并检查密码 |
| **YouTube / Instagram 广告仍在** | 这是所有 DNS 拦截器（包括 Pi-hole）的限制：这些广告与视频来自同一服务器 |
| **想查看设备日志** | `.venv/bin/pio device monitor` |

### IPv6 与广告仍然出现

Sinkling 通过 IPv4 提供 DNS。许多路由器（包括大多数运营商路由器）还会通过 IPv6 通告运营商的 DNS 服务器，而手机和电脑会优先使用它们。这样查询就绕过了 Sinkling，广告照常加载。

在 Mac 上可运行 `scutil --dns | grep nameserver` 检查。如果 IPv6 地址排在 Sinkling 的 IP 之前，原因就在这里。

在路由器的 IPv6 / LAN IPv6 设置中解决：

1. 关闭 IPv6 DNS 通告（常见名称为 *DHCPv6 DNS*、*RDNSS* 或 *IPv6 DNS 服务器*），或设为手动并留空。
2. 如果路由器没有该选项，关闭 LAN 的 IPv6。

然后让各设备重新连接 Wi-Fi。

无需为 Sinkling 设置 IPv6 地址：通过 IPv4 发给它的查询同样会返回 IPv6 地址，IPv6 网站照常可用。被拦截的域名返回 `0.0.0.0` 和 `::`。

## 技术细节

<details>
<summary id="54-万个域名如何装进-4-mb"><b>54 万个域名如何装进 4 MB</b></summary>

- 每个域名转换为 **64 位 FNV-1a 哈希**。其中 6 位选择 **64 个桶** 之一（LittleFS 上的 `/bl/00` … `/bl/3f`），32 位 **有序** 存入桶中，每个域名约 4 字节。
- 查找是 **直接在闪存上做二分查找**。列表从不载入内存，因为 ESP32 只有约 300 KB 内存且没有 PSRAM。
- 按 **后缀** 匹配：如果 `ads.com` 在列表中，`x.y.ads.com` 也会被拦截。`build_lists.py` 写入前会去掉冗余子域名，从而容纳更多列表。
- 最近的结果保存在 256 条的 **缓存** 中。
- DNS 服务器在核心 0 的 **独立任务** 中运行，并以随机 ID 把放行的查询转发到上游。

</details>

<details>
<summary><b>项目结构</b></summary>

```
src/
  main.cpp               启动流程与主循环
  core/                  应用状态与操作、设置（config.h）、统计、语言、工具函数
  dns/                   DNS 服务器（53 端口）、拦截列表查找与设备端下载、默认列表
  net/                   Wi-Fi 与配置门户、网页服务器与 JSON API、设备名称识别
  pet/                   吉祥物：名字、等级、心情
  device/                开发板：m5stick/（按键、AXP192 电源）和 generic/（BOOT 键、LED）
  ui/                    屏幕：m5/（绘图、像素图、动画、页面）和 headless/（无屏幕）
web/                     控制台、配置门户、样式与翻译（HTML/CSS/JS）
  partials/              共享片段，用 <!--#include partials/NAME.html--> 引入
tools/
  embed_web.py           把 web/ 嵌入固件（每次编译自动运行）
  build_lists.py         在电脑上生成拦截列表
  make_fs_image.py       生成 LittleFS 镜像
  demo_server.py         用演示数据在本地运行控制台
  readme_assets.py       生成本文档中的图片
update_lists.sh          下载 + 生成 + 烧录列表
.github/workflows/       每次推送时编译固件
```

</details>

<details>
<summary><b>没有设备也能开发控制台</b></summary>

```bash
python3 tools/demo_server.py 8053 zh     # http://localhost:8053（配置门户在 /setup）
```

页面以普通的 HTML、CSS 和 JS 文件存放在 `web/` 中，请直接在那里修改：每次 PlatformIO 编译前，`tools/embed_web.py` 会解析 `<!--#include partials/NAME.html-->` 指令并生成 `src/net/web_assets.h`（自动生成、不纳入版本控制，切勿手动修改）；也可以手动运行 `python3 tools/embed_web.py`。演示服务器用同样的代码读取 `web/`，所见即固件所发，刷新页面即可看到修改。运行 `.venv/bin/python tools/readme_assets.py` 可重新生成 `docs/images` 中的设备图片。

</details>

## 致谢与许可

**Sinkling** 由 **[@ajdamiao](https://github.com/ajdamiao)** 创建并维护。

基于 **[Apache License 2.0](LICENSE)** 发布。你可以使用、修改和分发（包括商业用途），但需保留 [`NOTICE`](NOTICE) 文件并注明作者。

拦截列表 **不** 包含在本仓库中。它们从原始来源下载，归各自作者所有：[StevenBlack](https://github.com/StevenBlack/hosts)、[HaGeZi](https://github.com/hagezi/dns-blocklists)、[firebog](https://firebog.net)、[AdAway](https://adaway.org)、[Phishing Army](https://phishing.army) 等。

<div align="center"><br><sub>用一块小小的 ESP32 和无数被拦截的广告打造。</sub></div>
