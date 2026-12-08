#!/usr/bin/env python3
"""Generates the README images (docs/images) with the same pixels and text as the firmware.

The mascot bodies are read from src/ui/m5/sprites.cpp; the drawing follows drawPet/pagePet/birth/bootIntro.
The M5 screen only has English and Portuguese (no Chinese font), so the Chinese README uses the English ones.

Requires Pillow and macOS (system fonts).   Usage:  python3 tools/readme_assets.py
The dashboard screenshots are taken with tools/demo_server.py + a headless browser.
"""
import math
import re
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs" / "images"
OUT.mkdir(parents=True, exist_ok=True)

BG, BEZEL, PAGE = (5, 6, 7), (26, 28, 32), (11, 12, 14)
TXT, MUT, DIM = (236, 237, 239), (139, 144, 153), (90, 95, 104)
LINE, LINE2 = (28, 31, 36), (44, 48, 56)
ACC, AMB = (61, 220, 132), (245, 165, 36)
PINK, BLUE, DEEP, SHELL = (242, 123, 160), (94, 168, 245), (31, 122, 74), (230, 226, 214)

BODIES = [re.findall(r'"([.#+*]{16})"', m) for m in
          re.findall(r"\{([^{}]*)\},\s*//", (ROOT / "src" / "ui" / "m5" / "sprites.cpp").read_text().split("PET_BODIES")[1].split("};")[0])]
assert len(BODIES) == 12 and all(len(b) == 14 for b in BODIES), "could not find the 12 bodies in src/ui/m5/sprites.cpp"

S = {
    "en": dict(blocking="BLOCKING", paused="PAUSED", nowifi="NO WI-FI", eaten="eaten", level="Guardian", lv="Lv ",
               count="38,117", egg1="an egg appeared...", egg2="someone is in there!", hatched="hatched! your Sinkling is called",
               boot=["loading 542,254 domains", "connecting to Wi-Fi", "DNS ready - 192.168.0.5"],
               lines=dict(feliz="all clean around here", comendo="nom! googleads.g.doubleclick.net",
                          rajada="ad storm! 37 in 1 min", tedio="nobody is asking... 20 min", dormindo="zzz  quiet network",
                          pausado="day off. press [A] to wake me", semwifi="where is the wi-fi? retrying",
                          recorde="level up! Lv 4: Guardian!")),
    "pt": dict(blocking="BLOQUEANDO", paused="PAUSADO", nowifi="SEM WI-FI", eaten="comidos", level="Guardiao", lv="Nv ",
               count="38.117", egg1="um ovo apareceu...", egg2="tem alguem ai dentro!", hatched="nasceu! seu Sinkling se chama",
               boot=["carregando 542.254 dominios", "conectando ao Wi-Fi", "DNS pronto - 192.168.0.5"],
               lines=dict(feliz="tudo limpo por aqui", comendo="nhac! googleads.g.doubleclick.net",
                          rajada="rajada de ads! 37 em 1 min", tedio="ninguem pergunta nada... 20 min", dormindo="zzz  rede quieta",
                          pausado="de folga. aperte [A] e eu volto", semwifi="cade o wi-fi? tentando de novo",
                          recorde="subi para o Nv 4: Guardiao!")),
}
BANNER = {
    "en": ("A pocket Pi-hole for the M5StickC Plus", "540k+ blocked domains  ·  live stats  ·  a pixel pet that eats ads"),
    "pt": ("Um Pi-hole de bolso para o M5StickC Plus", "540 mil+ domínios bloqueados  ·  estatísticas ao vivo  ·  um bichinho que come anúncios"),
    "zh": ("M5StickC Plus 口袋版 Pi-hole", "拦截 54 万+ 域名  ·  实时统计  ·  会吃广告的像素宠物"),
}


def font(size, bold=False, mono=False, cjk=False):
    if cjk:
        return ImageFont.truetype("/System/Library/Fonts/Hiragino Sans GB.ttc", size, index=1 if bold else 0)
    if mono:
        return ImageFont.truetype("/System/Library/Fonts/Menlo.ttc", size, index=1 if bold else 0)
    return ImageFont.truetype("/System/Library/Fonts/Helvetica.ttc", size, index=1 if bold else 0)


def mix(a, b, t):
    t = max(0.0, min(1.0, t))
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


class Screen:
    def __init__(self, s=3, bg=BG, w=240, h=135):
        self.s = s
        self.img = Image.new("RGB", (w * s, h * s), bg)
        self.d = ImageDraw.Draw(self.img)

    def rect(self, x, y, w, h, c):
        s = self.s
        self.d.rectangle([round(x * s), round(y * s), round((x + w) * s) - 1, round((y + h) * s) - 1], fill=c)

    def text(self, x, y, t, c, size, bold=False, mono=False, anchor="la"):
        self.d.text((x * self.s, y * self.s), t, fill=c, font=font(size * self.s, bold, mono), anchor=anchor)

    def tw(self, t, size, bold=False, mono=False):
        return self.d.textlength(t, font=font(size * self.s, bold, mono)) / self.s


def draw_pet(sc, ox, oy, px, mood, blink=False, frame=0, model=0, reveal=1.0):
    body = AMB if mood == "pausado" else (MUT if mood == "semwifi" else ACC)
    shade = mix(body, BG, 0.45)
    A = lambda x, y, c: sc.rect(ox + x * px, oy + y * px, px, px, c)
    B = lambda x, y, c: A(x + 2, y + 1, c)
    R = lambda x0, y0, x1, y1, c: sc.rect(ox + (x0 + 2) * px, oy + (y0 + 1) * px, (x1 - x0 + 1) * px, (y1 - y0 + 1) * px, c)
    for y, row in enumerate(BODIES[model]):
        for x, ch in enumerate(row):
            if reveal < 1 and math.hypot(x - 7.5, y - 6.5) / 10.6 > reveal:
                continue
            if ch in "#+*":
                B(x, y, {"#": body, "+": shade, "*": AMB}[ch])
    if reveal < 1:
        return
    O = BG
    happy = lambda: [B(x, y, O) for x, y in [(5, 4), (4, 5), (6, 5), (10, 4), (9, 5), (11, 5)]]
    if mood == "comendo":
        happy()
        if frame % 2 == 0:
            R(6, 7, 9, 10, O); A(18, 7, AMB); A(19, 9, AMB); A(18, 10, AMB)
        else:
            R(6, 8, 9, 8, O); A(19, 6, AMB); A(18, 9, AMB)
    elif mood == "rajada":
        for x, y in [(4, 4), (5, 5), (4, 6), (11, 4), (10, 5), (11, 6)]:
            B(x, y, O)
        R(6, 8, 9, 8, O); R(1, 7, 2, 7, PINK); R(13, 7, 14, 7, PINK)
        for x, y in ([(0, 6), (19, 5), (18, 8)] if frame % 2 else [(1, 9), (19, 11), (0, 3)]):
            A(x, y, AMB)
    elif mood == "tedio":
        R(5, 5, 6, 5, O); R(11, 5, 12, 5, O); R(4, 4, 6, 4, DEEP); R(10, 4, 12, 4, DEEP); R(8, 9, 9, 9, O)
        for i in range(frame // 2 % 3 + 1):
            A(15 + i * 2, 0, MUT)
    elif mood == "dormindo":
        R(4, 5, 5, 5, O); R(10, 5, 11, 5, O); R(7, 9, 8, 9, O)
        for x, y in [(17, 0), (18, 0), (19, 0), (18, 1), (17, 2), (18, 2), (19, 2)]:
            A(x, y, MUT)
    elif mood == "pausado":
        R(3, 4, 12, 4, O); R(3, 5, 6, 6, O); R(9, 5, 12, 6, O); B(4, 5, TXT); B(10, 5, TXT)
        B(8, 9, O); B(9, 9, O); B(10, 8, O)
    elif mood == "semwifi":
        R(4, 5, 5, 6, O); R(10, 5, 11, 6, O); B(4, 7, BLUE); B(4, 8, BLUE)
        for x, y in [(7, 8), (8, 8), (6, 9), (9, 9)]:
            B(x, y, O)
        for x, y in [(17, 0), (18, 0), (19, 1), (18, 2), (18, 4)]:
            A(x, y, AMB)
    elif mood == "recorde":
        happy(); R(5, 8, 10, 8, O); R(6, 9, 9, 9, O)
        for x, y in [(1, 3), (0, 4), (1, 4), (2, 4), (1, 5), (18, 10)]:
            A(x, y, TXT)
    else:
        if blink:
            R(4, 5, 5, 5, O); R(10, 5, 11, 5, O)
        else:
            R(4, 4, 5, 5, O); R(10, 4, 11, 5, O); B(5, 4, TXT); B(11, 4, TXT)
        for x, y in [(6, 8), (9, 8), (7, 9), (8, 9)]:
            B(x, y, O)


def wrap2(sc, s, w):
    if sc.tw(s, 9) <= w:
        return [s]
    words, line = s.split(" "), ""
    for i, wd in enumerate(words):
        t = (line + " " + wd).strip()
        if sc.tw(t, 9) > w:
            if not line:
                cut = len(wd)
                while cut > 1 and sc.tw(wd[:cut], 9) > w:
                    cut -= 1
                return [wd[:cut], wd[cut:]]
            return [line, " ".join(words[i:])]
        line = t
    return [line]


def page_pet(lang, mood, name="Mochi", frame=0, s=3, model=0):
    L = S[lang]
    sc = Screen(s)
    en, wifi = mood != "pausado", mood != "semwifi"
    st, col = (L["nowifi"], MUT) if not wifi else ((L["blocking"], ACC) if en else (L["paused"], AMB))
    if en:
        sc.d.ellipse([10 * s, 9 * s, 14 * s, 13 * s], fill=col)
    else:
        sc.rect(10, 9, 5, 5, col)
    sc.text(18, 8, st, col, 7, bold=True)
    sc.text(230, 8, "100%", MUT, 7, mono=True, anchor="ra")
    sc.text(230 - sc.tw("100%", 7, mono=True) - 6, 8, "@ajdamiao", TXT, 7, mono=True, anchor="ra")
    draw_pet(sc, 8, 24, 4, mood, frame=frame, model=model)
    sc.text(48, 96, L["level"], MUT, 7, mono=True, anchor="ma")
    X, W = 98, 132
    sc.text(X, 21, name, TXT, 12, bold=True)
    lines = wrap2(sc, L["lines"][mood], W - 10)
    bw = max(sc.tw(l, 9) for l in lines) + 10
    bh = 6 + len(lines) * 11
    lc = ACC if mood in ("comendo", "rajada", "recorde") else (AMB if mood == "pausado" else MUT)
    sc.d.rounded_rectangle([X * s, 40 * s, (X + bw) * s, (40 + bh) * s], radius=4 * s, outline=LINE2, width=s)
    for i, l in enumerate(lines):
        sc.text(X + 5, 43 + i * 11, l, lc, 9)
    cy = 40 + bh + 6
    sc.text(X, cy, L["count"], TXT if en else DIM, 17, bold=True)
    sc.text(X + sc.tw(L["count"], 17, bold=True) + 5, cy + 8, L["eaten"], MUT, 7, mono=True)
    sc.text(10, 118, "192.168.0.5", MUT, 7, mono=True)
    sc.rect(190, 121, 40, 3, LINE)
    sc.rect(190, 121, 12, 3, ACC)
    sc.text(184, 118, L["lv"] + "4", MUT, 7, mono=True, anchor="ra")
    return sc.img


def bezel(img, pad=None, radius=None):
    w, h = img.size
    pad = pad or max(8, w // 60)
    radius = radius or pad * 2
    out = Image.new("RGB", (w + pad * 2, h + pad * 2), PAGE)
    ImageDraw.Draw(out).rounded_rectangle([0, 0, w + pad * 2 - 1, h + pad * 2 - 1], radius=radius, fill=BEZEL)
    out.paste(img, (pad, pad))
    return out


def save_gif(frames, step, path):
    pal = [f.convert("P", palette=Image.ADAPTIVE, colors=32) for f in frames]
    pal[0].save(path, save_all=True, append_images=pal[1:], duration=step, loop=0, optimize=True, disposal=1)


# ---------- egg and birth ----------
EGG = ["....####....", "...######...", "..########..", ".##########.", ".##########.", "############", "############",
       "############", "############", "############", ".##########.", ".##########.", "..########..", "....####...."]
CRACK = [(0, 7), (1, 6), (2, 7), (3, 8), (4, 7), (5, 6), (6, 7), (7, 8), (8, 7), (9, 6), (10, 7), (11, 8)]
SPOTS = {(3, 3), (3, 4), (4, 4), (8, 9), (9, 9), (8, 10)}


def draw_egg(sc, ox, oy, px, cracks, split):
    for y, row in enumerate(EGG):
        for x, ch in enumerate(row):
            if ch == "#":
                top = y < 7 or (y == 7 and x % 4 != 3)
                sc.rect(ox + x * px, oy + y * px + (-split if top else split // 3), px, px, DEEP if (x, y) in SPOTS else SHELL)
    for x, y in CRACK[:cracks]:
        sc.rect(ox + x * px, oy + y * px, px, px, BG)


def birth_frames(lang, name="Mochi", s=2, fps=20):
    L, frames, PX, step = S[lang], [], 4, 1000 // fps
    ex, ey = 120 - 6 * PX, 20
    for t in range(0, 2800, step):
        sc = Screen(s)
        amp = 1 if t < 1200 else (2 if t < 2200 else 3)
        draw_egg(sc, ex + int(amp * math.sin(t / (140.0 if t < 1600 else 70.0))), ey, PX, 0 if t < 1400 else (t - 1400) // 110, 0)
        sc.text(120, 96, L["egg1"] if t < 1400 else L["egg2"], MUT, 9, anchor="ma")
        frames.append(sc.img)
    for t in range(0, 500, step):
        k = t / 500
        sc = Screen(s, mix(ACC, BG, k))
        draw_egg(sc, ex, ey, PX, 12, int(k * 30))
        frames.append(sc.img)
    for t in range(0, 5200, step):
        sc = Screen(s)
        hop = int(6 * math.sin(t / 600 * math.pi)) if t < 600 else 0
        draw_pet(sc, ex - 4 * PX, 14 - hop, PX, "recorde" if t < 1800 else "feliz", blink=(t % 2600) < 140, frame=t // 250)
        sc.text(120, 84, L["hatched"], MUT, 9, anchor="ma")
        chars = 0 if t < 900 else min(len(name), (t - 900) // 70)
        sc.text(120, 100, name[:chars], ACC, 16, bold=True, anchor="ma")
        frames.append(sc.img)
    return frames, step


# ---------- boot animation (bootIntro + bootStatus) ----------
def shield_pts():
    pts = [(12, 3), (19, 6), (19, 12)]

    def bez(p0, p1, p2, p3, n):
        for i in range(1, n + 1):
            t = i / n; u = 1 - t
            pts.append((u**3 * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t**3 * p3[0],
                        u**3 * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t**3 * p3[1]))
    bez((19, 12), (19, 16.2), (16, 19.6), (12, 21), 12)
    bez((12, 21), (8, 19.6), (5, 16.2), (5, 12), 12)
    pts += [(5, 6), (12, 3)]
    return pts


def poly_partial(sc, pts, frac, col):
    LS, LX, LY = 1.6, 120 - 12 * 1.6, 22
    segs = [math.dist(pts[i - 1], pts[i]) for i in range(1, len(pts))]
    want, acc = sum(segs) * frac, 0
    for i in range(1, len(pts)):
        if acc >= want:
            break
        k = min(1, (want - acc) / segs[i - 1])
        a, b = pts[i - 1], pts[i]
        e = (a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k)
        sc.d.line([((LX + a[0] * LS) * sc.s, (LY + a[1] * LS) * sc.s), ((LX + e[0] * LS) * sc.s, (LY + e[1] * LS) * sc.s)],
                  fill=col, width=int(2.5 * sc.s / 2) + 1)
        acc += segs[i - 1]


def boot_frames(lang, s=2, fps=20):
    L, step, pts, frames = S[lang], 1000 // fps, shield_pts(), []

    def byline(sc, f):
        if f <= 0:
            return
        w1, w2 = sc.tw("by ", 7, mono=True), sc.tw("@ajdamiao", 7, mono=True)
        x = 120 - (w1 + w2) / 2
        sc.text(x, 122, "by ", mix(BG, MUT, f), 7, mono=True)
        sc.text(x + w1, 122, "@ajdamiao", mix(BG, ACC, f), 7, mono=True)

    for t in range(0, 2550, step):
        sc = Screen(s)
        sF = min(1, t / 700); sF = 1 - (1 - sF) ** 2
        gF = 0 if t < 650 else min(1, (t - 650) / 450)
        fade = 0 if t < 900 else min(1, (t - 900) / 400)
        rev = 0 if t < 900 else min(1, (t - 900) / 600)
        tF = 0 if t < 1800 else min(1, (t - 1800) / 400)
        bF = 0 if t < 2200 else min(1, (t - 2200) / 350)
        if 0 < gF < 1:
            r = (8 + gF * 22) * s
            sc.d.ellipse([120 * s - r, 41.2 * s - r, 120 * s + r, 41.2 * s + r], fill=mix(BG, ACC, 0.45 * (1 - gF)))
        if fade < 1:
            poly_partial(sc, pts, sF, mix(ACC, BG, fade))
        if rev > 0:
            hop = int(6 * math.sin((t - 1650) / 350 * math.pi)) if 1650 < t < 2000 else 0
            draw_pet(sc, 90, 10 - hop, 3, "feliz", blink=t < 1650, reveal=rev)
        if tF > 0:
            sc.text(120, 68 + (1 - tF) * 6, "Sinkling", mix(BG, TXT, tF), 12, bold=True, anchor="ma")
        byline(sc, bF)
        frames.append(sc.img)
    bar = 0.0
    for msg, target, done in [(L["boot"][0], 0.3, False), (L["boot"][1], 0.8, False), (L["boot"][2], 1.0, True)]:
        start = bar
        for i in range(1, 25 if not done else 18):
            k = min(1, i / 10); k = 1 - (1 - k) ** 2
            bar = start + (target - start) * k
            sc = Screen(s)
            draw_pet(sc, 90, 10, 3, "feliz", blink=(i % 30) == 12)
            sc.text(120, 68, "Sinkling", TXT, 12, bold=True, anchor="ma")
            sc.rect(60, 92, 120, 2, LINE)
            sc.rect(60, 92, 120 * bar, 2, ACC)
            sc.text(120, 101, msg, ACC if done else MUT, 9, anchor="ma")
            byline(sc, 1)
            frames.append(sc.img)
    for i in range(8):
        frames.append(Image.blend(frames[-1], Image.new("RGB", frames[-1].size, BG), (i + 1) / 8))
    return frames, step


def banner(lang):
    W, H = 1600, 640
    tag, sub = BANNER[lang]
    cjk = lang == "zh"
    ban = Image.new("RGB", (W, H), PAGE)
    d = ImageDraw.Draw(ban)
    for x in range(0, W, 32):
        d.line([(x, 0), (x, H)], fill=(16, 17, 20))
    for y in range(0, H, 32):
        d.line([(0, y), (W, y)], fill=(16, 17, 20))
    pet = Screen(1, PAGE, 160, 128)
    draw_pet(pet, 0, 0, 8, "feliz")
    ban.paste(pet.img, (72, 96))
    d.text((76, 236), "Sinkling", fill=TXT, font=font(104, bold=True))
    d.text((82, 372), tag, fill=MUT, font=font(36, cjk=cjk))
    d.text((84, 432), sub, fill=DIM, font=font(23, cjk=cjk))
    mono = font(26, mono=True)
    d.text((84, 508), "by ", fill=MUT, font=mono)
    d.text((84 + d.textlength("by ", font=mono), 508), "@ajdamiao", fill=ACC, font=mono)
    dev = bezel(page_pet("pt" if lang == "pt" else "en", "comendo", s=2), pad=10, radius=22)
    dev = dev.resize((int(dev.width * 1.1), int(dev.height * 1.1)), Image.NEAREST)
    ban.paste(dev, (W - dev.width - 72, (H - dev.height) // 2))
    return ban


def main():
    for old in ["banner.png", "birth.gif", "device-home.png", "moods.png"]:
        (OUT / old).unlink(missing_ok=True)
    for lang in ("en", "pt", "zh"):
        banner(lang).save(OUT / f"banner-{lang}.png")
    for lang in ("en", "pt"):
        bezel(page_pet(lang, "comendo")).save(OUT / f"device-home-{lang}.png")
        moods = ["feliz", "comendo", "rajada", "recorde", "tedio", "dormindo", "pausado", "semwifi"]
        tiles = [bezel(page_pet(lang, m, s=2)) for m in moods]
        tw_, th_ = tiles[0].size
        gap, cols = 28, 4
        sheet = Image.new("RGB", (cols * tw_ + (cols + 1) * gap, 2 * th_ + 3 * gap), PAGE)
        for i, t in enumerate(tiles):
            sheet.paste(t, (gap + (i % cols) * (tw_ + gap), gap + (i // cols) * (th_ + gap)))
        sheet.save(OUT / f"moods-{lang}.png")
        frames, step = birth_frames(lang)
        save_gif([bezel(f) for f in frames], step, OUT / f"birth-{lang}.gif")
        frames, step = boot_frames(lang)
        save_gif([bezel(f) for f in frames], step, OUT / f"boot-{lang}.gif")
    # the 12 styles (no text: works for every language)
    cell, gap = 200, 20
    sheet = Image.new("RGB", (6 * cell + 7 * gap, 2 * 168 + 3 * gap), PAGE)
    for i in range(12):
        sc = Screen(1, (19, 21, 25), cell, 168)
        draw_pet(sc, (cell - 160) // 2, 20, 8, "feliz", model=i)
        tile = sc.img
        mask = Image.new("L", tile.size, 0)
        ImageDraw.Draw(mask).rounded_rectangle([0, 0, cell - 1, 167], radius=16, fill=255)
        sheet.paste(tile, (gap + (i % 6) * (cell + gap), gap + (i // 6) * (168 + gap)), mask)
    sheet.save(OUT / "styles.png")
    print("ok:", ", ".join(sorted(p.name for p in OUT.iterdir())))


if __name__ == "__main__":
    sys.exit(main())
