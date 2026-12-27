#!/usr/bin/env python3
"""Generate original portrait and card art for The Italian Wars.

Deterministic, procedural, no external images or network access. Requires Pillow.
Run from the repository root:
    python3 tools/build_cards.py
Outputs:
    assets/ui/portraits/male_00.png ... male_31.png
    assets/ui/portraits/female_00.png ... female_23.png
    assets/ui/cards/unit_{pikes,swords,crossbows,cavalry}.png
    assets/ui/cards/building_{market,walls,barracks}.png
    docs/screenshots/cards-contact-sheet.png
"""
from __future__ import annotations

import math
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parent.parent
PORTRAITS = ROOT / "assets" / "ui" / "portraits"
CARDS = ROOT / "assets" / "ui" / "cards"
CONTACT = ROOT / "docs" / "screenshots" / "cards-contact-sheet.png"
SCALE = 4
PW, PH = 128, 160
CW, CH = 160, 112


def C(rgb, alpha=255):
    return (int(rgb[0]), int(rgb[1]), int(rgb[2]), int(alpha))


def mix(a, b, t):
    return (int(a[0] + (b[0] - a[0]) * t), int(a[1] + (b[1] - a[1]) * t), int(a[2] + (b[2] - a[2]) * t))


INK = (39, 27, 20)
DARK = (28, 22, 18)
PARCH = (229, 211, 174)
GOLD = (183, 137, 66)
STEEL = (156, 160, 158)
SKINS = [
    (230, 194, 158), (214, 172, 132), (196, 151, 111), (172, 126, 91),
    (236, 205, 172), (182, 138, 102), (205, 160, 122), (162, 115, 82),
]
HAIRS = [(38, 27, 20), (62, 42, 27), (91, 58, 34), (120, 82, 48), (70, 48, 32), (43, 34, 29), (150, 120, 82)]
GARMENTS = [
    (117, 40, 38), (42, 62, 76), (59, 73, 45), (112, 75, 36), (82, 48, 67), (87, 79, 65),
    (135, 96, 50), (49, 72, 66), (102, 55, 36), (65, 57, 86), (94, 34, 33), (73, 67, 48),
]
BGS = [
    (29, 48, 50), (47, 38, 32), (36, 42, 30), (49, 37, 47), (59, 45, 31),
    (31, 38, 48), (56, 49, 38), (28, 43, 39), (48, 35, 31), (38, 47, 43),
]
TRIMS = [(206, 170, 92), (226, 210, 180), (142, 44, 38), (60, 83, 94), (181, 145, 81)]


def _s(x):
    return int(round(x * SCALE))


def E(draw, cx, cy, rx, ry, fill, outline=None, width=1.0):
    draw.ellipse((_s(cx - rx), _s(cy - ry), _s(cx + rx), _s(cy + ry)), fill=C(fill) if fill else None,
                 outline=C(outline) if outline else None, width=max(1, _s(width)))


def P(draw, pts, fill, outline=None, width=1.0):
    xy = [(_s(x), _s(y)) for x, y in pts]
    draw.polygon(xy, fill=C(fill) if fill else None, outline=C(outline) if outline else None, width=max(1, _s(width)))


def L(draw, pts, fill, width=1.0):
    draw.line([(_s(x), _s(y)) for x, y in pts], fill=C(fill), width=max(1, _s(width)), joint="curve")


def R(draw, x0, y0, x1, y1, fill, outline=None, width=1.0):
    draw.rectangle((_s(x0), _s(y0), _s(x1), _s(y1)), fill=C(fill) if fill else None,
                   outline=C(outline) if outline else None, width=max(1, _s(width)))


def gradient(w, h, top, bottom):
    img = Image.new("RGB", (w, h), top)
    d = ImageDraw.Draw(img)
    for y in range(h):
        t = y / max(1, h - 1)
        d.line((0, y, w, y), fill=mix(top, bottom, t))
    return img


def grain(img, rng, strength=16):
    w, h = img.size
    px = img.load()
    for _ in range(w * h // 76):
        x, y = rng.randrange(w), rng.randrange(h)
        r, g, b = px[x, y]
        n = rng.randint(-strength, strength)
        px[x, y] = (max(0, min(255, r + n)), max(0, min(255, g + n)), max(0, min(255, b + n)))


def vignette(img, strength=55):
    w, h = img.size
    px = img.load()
    cx, cy = w / 2, h / 2
    maxd = math.hypot(cx, cy)
    for y in range(h):
        for x in range(w):
            d = math.hypot(x - cx, y - cy) / maxd
            f = max(0.0, (d - 0.55) / 0.60) ** 1.5 * strength / 100.0
            r, g, b = px[x, y]
            px[x, y] = (int(r * (1 - f)), int(g * (1 - f)), int(b * (1 - f)))


def portrait_frame(seed: int, female: bool) -> Image.Image:
    rng = random.Random(seed)
    bg = rng.choice(BGS)
    halo = mix(bg, (196, 164, 108), 0.18)
    garment = rng.choice(GARMENTS)
    trim = rng.choice(TRIMS)
    skin = rng.choice(SKINS)
    hair = rng.choice(HAIRS)
    img = gradient(PW * SCALE, PH * SCALE, mix(bg, (255, 255, 255), 0.06), mix(bg, (0, 0, 0), 0.18))
    d = ImageDraw.Draw(img)
    # background stonework / glow
    E(d, 64, 72, 47, 56, halo)
    for i in range(rng.randint(2, 5)):
        x = rng.randint(4, 124)
        y = rng.randint(4, 150)
        L(d, [(x, y), (x + rng.randint(6, 24), y + rng.randint(-3, 3))], mix(bg, (255, 255, 255), 0.06), 1)
    # shoulders and torso
    shoulder_y = 156
    E(d, 64, shoulder_y + 8, 52, 42, garment, INK, 1.6)
    P(d, [(8, 160), (17, 137), (40, 122), (88, 122), (111, 137), (120, 160)], garment, INK, 1.4)
    # collar / neckline
    if female:
        P(d, [(44, 123), (64, 139), (84, 123), (78, 116), (64, 126), (50, 116)], trim, INK, 1.0)
        P(d, [(50, 127), (64, 140), (78, 127), (70, 137), (64, 132), (58, 137)], mix(skin, (255, 255, 255), 0.1), INK, 0.8)
    else:
        P(d, [(46, 123), (64, 132), (82, 123), (76, 136), (64, 141), (52, 136)], mix(trim, (245, 240, 225), 0.42), INK, 1.0)
        L(d, [(64, 132), (64, 149)], trim, 1.6)
    # neck
    P(d, [(53, 103), (75, 103), (79, 127), (49, 127)], skin, INK, 1.2)
    P(d, [(53, 103), (75, 103), (74, 112), (54, 112)], mix(skin, (0, 0, 0), 0.18))
    # ears
    E(d, 38, 74, 5, 8, skin, INK, 0.9)
    E(d, 90, 74, 5, 8, skin, INK, 0.9)
    # head
    head_cy = 68 + rng.uniform(-2, 2)
    face_w = rng.uniform(23, 27)
    face_h = rng.uniform(31, 35)
    E(d, 64, head_cy, face_w, face_h, skin, INK, 1.8)
    # side shading
    shade_side = Image.new("RGBA", img.size, (0, 0, 0, 0))
    sd = ImageDraw.Draw(shade_side)
    sd.ellipse((_s(64 + face_w * 0.30), _s(head_cy - face_h), _s(64 + face_w * 1.05), _s(head_cy + face_h * 0.95)),
               fill=(30, 18, 10, 82))
    img = Image.alpha_composite(img.convert("RGBA"), shade_side).convert("RGB")
    d = ImageDraw.Draw(img)
    # hair base and headwear
    hat = rng.randrange(7 if female else 8)
    if female:
        # long hair / veil / hood / coif / braids
        if hat in (0, 4):
            P(d, [(37, 58), (43, 38), (64, 28), (85, 38), (91, 58), (95, 109), (83, 117), (82, 84), (46, 84), (45, 117), (33, 109)],
              hair, INK, 1.3)
            E(d, 64, 47, 29, 24, hair, INK, 1.0)
            if hat == 4:
                for x in (40, 88):
                    for y in (92, 104):
                        E(d, x, y, 4, 5, hair, INK, 0.7)
            # face opening
            P(d, [(42, 64), (45, 50), (64, 45), (83, 50), (86, 64), (82, 95), (64, 113), (46, 95)], skin, INK, 1.0)
            E(d, 64, head_cy, face_w, face_h, skin, INK, 1.4)
        elif hat in (1, 2, 5):
            veil = rng.choice([(226, 218, 201), (186, 172, 146), (207, 196, 172), (151, 163, 156), (206, 183, 148)])
            P(d, [(36, 46), (64, 29), (92, 46), (98, 108), (84, 122), (78, 88), (50, 88), (44, 122), (30, 108)], veil,
              INK, 1.2)
            # wimple under chin
            P(d, [(43, 88), (64, 117), (85, 88), (89, 111), (64, 130), (39, 111)], veil, INK, 1.0)
            E(d, 64, head_cy, face_w, face_h, skin, INK, 1.4)
            P(d, [(64, 34), (82, 44), (88, 70), (64, 60), (40, 70), (46, 44)], mix(veil, hair, 0.18), INK, 0.8)
        else:
            # coif / hairnet with side curls
            coif = rng.choice([(168, 138, 88), (205, 190, 160), (120, 70, 52), (100, 82, 55)])
            E(d, 64, 45, 30, 24, coif, INK, 1.2)
            E(d, 64, head_cy + 1, face_w, face_h, skin, INK, 1.4)
            for x in (40, 88):
                for y in (74, 86, 98):
                    E(d, x, y, 4, 5, mix(coif, (240, 230, 205), 0.25), INK, 0.7)
    else:
        # male hair and hats
        if hat in (0, 5):
            E(d, 64, 51, 28, 21, hair, INK, 1.0)
            P(d, [(36, 66), (40, 46), (64, 29), (88, 46), (92, 66), (84, 53), (64, 41), (44, 53)], hair, INK, 1.0)
            if hat == 5:
                # tonsure / short crop
                E(d, 64, 46, 23, 15, mix(skin, hair, 0.35), INK, 0.8)
        elif hat == 1:
            beret = rng.choice([(90, 33, 38), (42, 54, 70), (73, 71, 48), (96, 67, 31), (62, 43, 59), (30, 34, 35)])
            E(d, 64, 46, 31, 17, beret, INK, 1.5)
            P(d, [(35, 48), (48, 34), (82, 33), (97, 47), (84, 51), (64, 42), (44, 51)], beret, INK, 1.0)
            L(d, [(72, 31), (80, 28)], trim, 1.6)
            E(d, 64, 53, 25, 17, hair, INK, 0.9)
        elif hat == 2:
            cap = rng.choice([(86, 31, 33), (45, 63, 48), (92, 73, 38), (37, 45, 62), (97, 90, 76), (118, 51, 36)])
            E(d, 64, 44, 29, 16, cap, INK, 1.4)
            E(d, 72, 54, 26, 6, cap, INK, 1.1)
            L(d, [(44, 57), (84, 57)], mix(cap, (255, 255, 255), 0.2), 1.2)
            E(d, 64, 56, 24, 15, hair, INK, 0.9)
        elif hat == 3:
            hood = rng.choice([(69, 54, 37), (51, 59, 52), (72, 43, 38), (46, 53, 67)])
            P(d, [(32, 60), (37, 35), (64, 24), (91, 35), (96, 60), (99, 119), (84, 134), (44, 134), (29, 119)], hood, INK, 1.5)
            E(d, 64, 48, 27, 21, hood, INK, 1.0)
            P(d, [(30, 102), (42, 110), (64, 118), (86, 110), (98, 102), (94, 128), (34, 128)], mix(hood, (0, 0, 0), 0.22), INK, 1.0)
            P(d, [(43, 67), (46, 52), (64, 44), (82, 52), (85, 67), (81, 97), (64, 113), (47, 97)], skin, INK, 1.0)
        elif hat == 4:
            # soft cap with feather
            cap = rng.choice([(54, 64, 46), (76, 51, 38), (42, 49, 67), (112, 83, 40)])
            E(d, 64, 42, 29, 17, cap, INK, 1.4)
            P(d, [(75, 39), (91, 22), (102, 23), (96, 35), (86, 43)], rng.choice([(230, 220, 198), (182, 70, 56), (214, 180, 93)]), INK, 1.0)
            E(d, 64, 55, 25, 16, hair, INK, 0.9)
        else:
            # coif / arming cap
            coif = rng.choice([(170, 158, 132), (113, 111, 103), (86, 62, 44), (154, 132, 96)])
            E(d, 64, 44, 29, 20, coif, INK, 1.2)
            L(d, [(37, 44), (64, 52), (91, 44)], mix(coif, (0, 0, 0), 0.2), 1.2)
            E(d, 64, 56, 24, 15, hair, INK, 0.8)
        # moustache/beard
        if rng.random() < 0.62:
            beard = rng.choice([(62, 42, 27), (38, 27, 20), (91, 58, 34), (74, 48, 32), (150, 120, 82), (49, 35, 26)])
            full = rng.random() < 0.62
            if full:
                P(d, [(43, 82), (47, 101), (56, 113), (64, 118), (72, 113), (81, 101), (85, 82), (80, 91), (72, 96),
                      (64, 98), (56, 96), (48, 91)], beard, INK, 0.9)
            L(d, [(49, 90), (56, 86), (64, 89), (72, 86), (79, 90)], beard, 1.8)
            if not full:
                L(d, [(48, 94), (54, 101), (64, 103), (74, 101), (80, 94)], beard, 1.2)
        else:
            # clean-shaven shadow
            P(d, [(48, 92), (64, 103), (80, 92), (75, 105), (64, 110), (53, 105)], mix(skin, (60, 40, 30), 0.18), None)
    # facial features
    eye_y = head_cy + rng.uniform(-3, 2)
    eye_dx = rng.uniform(8.5, 11.5)
    eye_col = rng.choice([(54, 41, 30), (43, 55, 65), (61, 75, 48), (36, 31, 28), (72, 59, 44)])
    for sign in (-1, 1):
        ex = 64 + sign * eye_dx
        E(d, ex, eye_y, 5.0, 3.2, (242, 235, 220), INK, 0.7)
        E(d, ex, eye_y + 0.2, 2.2, 2.6, eye_col, None)
        E(d, ex - 0.7, eye_y - 0.8, 0.65, 0.7, (250, 248, 240), None)
        brow_y = eye_y - rng.uniform(6.5, 9.5)
        P(d, [(ex - sign * 6, brow_y + 1.5), (ex - sign * 1, brow_y - 1.2), (ex + sign * 6, brow_y + 0.3),
              (ex + sign * 5, brow_y + 2.0), (ex - sign * 1, brow_y + 0.6), (ex - sign * 5, brow_y + 2.8)], hair, None)
    nose_top = eye_y + 4.0
    nose_bottom = head_cy + rng.uniform(13, 17)
    P(d, [(64, nose_top), (62.0, nose_bottom - 3), (64.6, nose_bottom), (67.5, nose_bottom - 2), (65.0, nose_bottom - 4)],
      mix(skin, (120, 70, 44), 0.22), None)
    L(d, [(64, nose_top), (62.4, nose_bottom - 2.5), (65.4, nose_bottom - 1.5)], mix(INK, skin, 0.35), 0.9)
    mouth_y = head_cy + rng.uniform(18, 22)
    mouth_w = rng.uniform(5, 8)
    lip = rng.choice([(156, 78, 68), (176, 94, 81), (134, 68, 62), (188, 113, 96)])
    P(d, [(64 - mouth_w, mouth_y), (64, mouth_y - rng.uniform(1, 2)), (64 + mouth_w, mouth_y),
          (64, mouth_y + rng.uniform(2.5, 4)), (64, mouth_y + 1.0)], mix(lip, skin, 0.25), None)
    L(d, [(64 - mouth_w * 0.7, mouth_y + 0.4), (64 + mouth_w * 0.7, mouth_y + 0.4)], mix(lip, INK, 0.5), 0.9)
    # cheeks and chin shading
    E(d, 46, head_cy + 10, 8, 5, mix(skin, (196, 91, 77), 0.25), None)
    E(d, 82, head_cy + 10, 8, 5, mix(skin, (196, 91, 77), 0.25), None)
    E(d, 64, head_cy + rng.uniform(25, 29), 7, 3.0, mix(skin, (90, 55, 38), 0.18), None)
    # earrings for some women / chains for some men
    if female and rng.random() < 0.7:
        for ex in (38, 90):
            E(d, ex, 85, 1.6, 2.6, GOLD, INK, 0.4)
    if not female and rng.random() < 0.35:
        L(d, [(47, 126), (54, 133), (64, 136), (74, 133), (81, 126)], trim, 1.5)
        E(d, 64, 137, 3.0, 3.8, trim, INK, 0.6)
    # fine hair strands / highlights
    if rng.random() < 0.5:
        E(d, 49, head_cy - 10, 10, 16, mix(skin, (255, 255, 255), 0.12), None)
    img = img.filter(ImageFilter.SMOOTH)
    img = img.resize((PW, PH), Image.LANCZOS)
    grain(img, rng, 9)
    vignette(img, 48)
    return img


def card_backdrop(top, bottom, ground, rng):
    img = gradient(CW * SCALE, CH * SCALE, top, bottom)
    d = ImageDraw.Draw(img)
    horizon = rng.uniform(57, 72)
    # distant hills
    hill = [(0, 160), (0, horizon)]
    for x in range(0, 161, 14):
        hill.append((x, horizon - rng.uniform(0, 10)))
    hill += [(160, 160)]
    P(d, hill, mix(bottom, ground, 0.35), None)
    P(d, [(0, 160), (0, horizon + 9), (30, horizon + 4), (62, horizon + 9), (98, horizon + 3), (130, horizon + 8),
          (160, horizon + 4), (160, 160)], ground, None)
    return img, d


def draw_soldier(d, x, base, body, scale=1.0, helmet=(126, 128, 126), shield=None, plume=None, facing=1, sword=False):
    s = scale
    # legs
    P(d, [(x - 8 * s, base), (x - 7 * s, base - 27 * s), (x - 1 * s, base - 27 * s), (x - 2 * s, base)], (62, 48, 35), INK, 0.8)
    P(d, [(x + 1 * s, base), (x + 2 * s, base - 27 * s), (x + 8 * s, base - 27 * s), (x + 7 * s, base)], (62, 48, 35), INK, 0.8)
    # torso
    P(d, [(x - 13 * s, base - 27 * s), (x - 11 * s, base - 57 * s), (x + 11 * s, base - 57 * s), (x + 13 * s, base - 27 * s)],
      body, INK, 1.0)
    # arms
    P(d, [(x - 11 * s, base - 55 * s), (x - 19 * s, base - 37 * s), (x - 14 * s, base - 32 * s), (x - 7 * s, base - 48 * s)], body, INK, 0.8)
    P(d, [(x + 11 * s, base - 55 * s), (x + 19 * s, base - 37 * s), (x + 14 * s, base - 32 * s), (x + 7 * s, base - 48 * s)], body, INK, 0.8)
    # head / helmet
    E(d, x, base - 68 * s, 10 * s, 12 * s, (214, 170, 130), INK, 0.8)
    E(d, x, base - 70 * s, 11 * s, 10 * s, helmet, INK, 1.0)
    P(d, [(x - 11 * s, base - 66 * s), (x, base - 62 * s), (x + 11 * s, base - 66 * s), (x + 9 * s, base - 60 * s), (x, base - 57 * s),
          (x - 9 * s, base - 60 * s)], mix(helmet, (0, 0, 0), 0.18), INK, 0.8)
    L(d, [(x + 10 * s, base - 66 * s), (x + 14 * s, base - 60 * s)], (214, 170, 130), 1.0)
    if plume:
        P(d, [(x, base - 79 * s), (x - 5 * s, base - 92 * s), (x + 9 * s, base - 84 * s), (x + 5 * s, base - 78 * s)], plume, INK, 0.7)
    if shield:
        E(d, x + facing * 17 * s, base - 40 * s, 12 * s, 16 * s, shield, INK, 1.0)
        E(d, x + facing * 17 * s, base - 40 * s, 7 * s, 10 * s, mix(shield, (235, 225, 200), 0.25), None)
        E(d, x + facing * 17 * s, base - 40 * s, 2.8 * s, 2.8 * s, trim_color(shield), INK, 0.4)
    if sword:
        L(d, [(x + facing * 20 * s, base - 38 * s), (x + facing * 36 * s, base - 80 * s)], STEEL, 2.0 * s)
        L(d, [(x + facing * 18 * s, base - 36 * s), (x + facing * 24 * s, base - 34 * s)], GOLD, 1.4 * s)


def trim_color(c):
    return mix(c, GOLD, 0.30)


def card_unit(kind: str, rng) -> Image.Image:
    palette = {
        "pikes": ((96, 106, 101), (169, 151, 116), (112, 98, 70), (42, 67, 74), (146, 46, 40)),
        "swords": ((75, 85, 88), (171, 148, 112), (104, 91, 64), (98, 43, 37), (55, 82, 96)),
        "crossbows": ((83, 98, 105), (176, 158, 124), (112, 96, 66), (67, 82, 45), (129, 79, 38)),
        "cavalry": ((87, 95, 108), (177, 151, 111), (102, 88, 63), (46, 64, 90), (134, 46, 40)),
    }[kind]
    top, bottom, ground, body, accent = palette
    img, d = card_backdrop(top, bottom, ground, rng)
    if kind == "pikes":
        # pike block with a banner
        for i, x in enumerate(range(14, 154, 13)):
            base = 104 + rng.uniform(-4, 4)
            L(d, [(x, base), (x + rng.uniform(-5, 5), 18 + rng.uniform(-7, 6))], (76, 58, 36), 1.5)
            P(d, [(x - 2.2, 22), (x, 9), (x + 2.2, 22)], STEEL, INK, 0.5)
        for i, x in enumerate(range(26, 145, 25)):
            draw_soldier(d, x, 103 + (i % 2) * 4, body if i % 2 else mix(body, (0, 0, 0), 0.12), 0.86,
                         helmet=(132, 134, 132), shield=accent if i % 3 == 0 else None, plume=accent if i == 1 else None)
        # banner
        L(d, [(132, 108), (132, 16)], (74, 56, 35), 2.2)
        P(d, [(132, 18), (159, 26), (132, 42)], accent, INK, 1.0)
        E(d, 143, 29, 5, 5, GOLD, INK, 0.5)
    elif kind == "swords":
        draw_soldier(d, 50, 108, body, 1.35, helmet=(124, 128, 130), shield=accent, plume=accent, facing=1, sword=True)
        draw_soldier(d, 105, 106, mix(body, (0, 0, 0), 0.16), 1.28, helmet=(126, 124, 112), shield=mix(accent, (230, 210, 160), 0.5),
                     facing=-1, sword=True)
        L(d, [(64, 60), (94, 24)], STEEL, 3.0)
        L(d, [(94, 24), (101, 31)], GOLD, 2.0)
        E(d, 78, 42, 10, 10, GOLD, INK, 1.0)
        E(d, 78, 42, 5, 5, accent, INK, 0.5)
    elif kind == "crossbows":
        # hill with archers and a pavise
        P(d, [(0, 160), (0, 96), (38, 83), (80, 92), (120, 82), (160, 94), (160, 160)], mix(ground, (70, 75, 51), 0.35), INK, 1.0)
        for i, x in enumerate((48, 87, 124)):
            draw_soldier(d, x, 94 + i * 2, mix(body, (0, 0, 0), 0.05 * i), 0.92, helmet=(115, 110, 95),
                         shield=None, facing=-1 if i % 2 else 1)
            # crossbow held across
            L(d, [(x - 18, 54 + i * 2), (x + 22, 50 + i * 2)], (74, 51, 31), 2.2)
            L(d, [(x - 18, 54 + i * 2), (x - 23, 36 + i * 2)], (74, 51, 31), 1.7)
            L(d, [(x - 23, 36 + i * 2), (x - 14, 48 + i * 2), (x - 20, 56 + i * 2), (x - 27, 46 + i * 2)], (74, 51, 31), 1.3)
        for x, y in ((126, 92), (135, 88)):
            L(d, [(x, y), (x + 14, y - 14)], (58, 43, 29), 1.1)
        # banner
        L(d, [(150, 100), (150, 16)], (74, 56, 35), 2.0)
        P(d, [(150, 20), (160, 28), (150, 40)], accent, INK, 0.8)
    else:
        # horse and rider
        hx, hy = 78, 81
        E(d, hx, 96, 37, 19, (88, 61, 40), INK, 1.4)  # barrel
        P(d, [(hx - 28, 92), (hx - 47, 72), (hx - 52, 58), (hx - 43, 52), (hx - 35, 64), (hx - 20, 84)], (88, 61, 40), INK, 1.2)
        P(d, [(hx - 52, 58), (hx - 60, 53), (hx - 58, 62), (hx - 51, 64)], (88, 61, 40), INK, 1.0)  # muzzle
        P(d, [(hx - 50, 53), (hx - 46, 41), (hx - 41, 52)], (88, 61, 40), INK, 0.8)  # ear
        for lx, off in ((hx - 27, 0), (hx - 20, 3), (hx + 21, 1), (hx + 28, 5)):
            P(d, [(lx, 104), (lx + 5, 104), (lx + 3 + off, 132 + off), (lx - 2 + off, 132 + off)], (66, 46, 31), INK, 0.7)
        P(d, [(hx + 29, 94), (hx + 49, 108), (hx + 43, 113), (hx + 24, 101)], (60, 42, 29), INK, 1.0)  # tail
        # saddle and rider
        E(d, hx + 3, 83, 18, 8, accent, INK, 1.0)
        P(d, [(hx - 8, 82), (hx - 7, 48), (hx + 8, 44), (hx + 13, 82)], (81, 76, 68), INK, 1.2)
        E(d, hx + 2, 38, 9, 11, (213, 170, 130), INK, 0.9)
        E(d, hx + 2, 36, 10, 9, (140, 140, 136), INK, 1.0)
        P(d, [(hx - 8, 38), (hx + 2, 32), (hx + 12, 38), (hx + 10, 42), (hx + 2, 39), (hx - 6, 42)], (102, 104, 102), INK, 0.7)
        L(d, [(hx + 20, 80), (hx + 44, 20)], (83, 61, 38), 2.6)  # lance
        P(d, [(hx + 44, 20), (hx + 42, 8), (hx + 48, 19)], STEEL, INK, 0.6)
        P(d, [(hx + 38, 30), (hx + 55, 37), (hx + 40, 45)], accent, INK, 0.8)
    img = img.filter(ImageFilter.SMOOTH)
    return img.resize((CW, CH), Image.LANCZOS)


def card_building(kind: str, rng) -> Image.Image:
    palettes = {
        "market": ((119, 123, 108), (197, 173, 130), (121, 102, 73), (140, 54, 43), (178, 135, 63)),
        "walls": ((104, 112, 117), (187, 169, 135), (114, 103, 80), (124, 118, 105), (166, 133, 75)),
        "barracks": ((103, 108, 95), (190, 167, 124), (112, 97, 70), (102, 59, 43), (168, 129, 63)),
    }[kind]
    top, bottom, ground, accent, gold = palettes
    img, d = card_backdrop(top, bottom, ground, rng)
    if kind == "market":
        # town wall / roofs behind
        P(d, [(0, 62), (40, 52), (80, 60), (120, 48), (160, 57), (160, 72), (0, 78)], mix(ground, (180, 156, 120), 0.25), None)
        for x, w, h in ((8, 33, 29), (100, 30, 34), (128, 28, 31)):
            P(d, [(x, 60), (x, 60 - h), (x + w, 60 - h - 5), (x + w, 60)], (129, 105, 78), INK, 0.9)
            P(d, [(x - 3, 60 - h), (x + w * 0.5, 60 - h - 12), (x + w + 3, 60 - h)], accent, INK, 0.8)
        # stalls: awning, posts, table, goods
        for sx, sw in ((22, 58), (88, 64)):
            P(d, [(sx, 68), (sx + sw, 68), (sx + sw - 4, 85), (sx + 4, 85)], accent if sx == 88 else (91, 79, 60), INK, 1.0)
            for i in range(6):
                x = sx + 5 + i * (sw - 10) / 5
                L(d, [(x, 69), (x, 84)], mix((236, 223, 193), (0, 0, 0), 0.1), 1.0)
            L(d, [(sx + 4, 85), (sx + 4, 111)], (77, 57, 37), 2.0)
            L(d, [(sx + sw - 4, 85), (sx + sw - 4, 111)], (77, 57, 37), 2.0)
            P(d, [(sx + 2, 91), (sx + sw - 2, 91), (sx + sw - 5, 103), (sx + 5, 103)], (161, 124, 74), INK, 0.9)
            # produce / pottery
            for i in range(5):
                E(d, sx + 10 + i * (sw - 20) / 4, 89, 3.3, 3.3, [(185, 114, 54), (139, 60, 42), (165, 143, 65), (102, 117, 59)][i % 4], INK, 0.5)
            for i in range(3):
                E(d, sx + 9 + i * 9, 108, 4.2, 4.2, (143, 104, 63), INK, 0.6)
        # foreground figures
        for x, g in ((33, (94, 61, 42)), (118, (59, 78, 83))):
            E(d, x, 104, 6, 7, (208, 164, 124), INK, 0.8)
            P(d, [(x - 8, 114), (x - 5, 99), (x + 5, 99), (x + 8, 114)], g, INK, 0.8)
        P(d, [(58, 112), (58, 96), (64, 96), (64, 112)], (86, 63, 39), INK, 0.7)
        E(d, 61, 94, 5, 3, (174, 141, 82), INK, 0.6)
    elif kind == "walls":
        # long crenellated wall with a tower and gate
        P(d, [(0, 82), (160, 78), (160, 160), (0, 160)], (132, 125, 108), INK, 1.2)
        for i in range(0, 160, 13):
            P(d, [(i, 76 + (i // 13 % 2)), (i + 8, 76 + (i // 13 % 2)), (i + 8, 64 + (i // 13 % 3)), (i, 64 + (i // 13 % 3))],
              (144, 136, 118), INK, 0.8)
        # stone courses
        for y in (94, 106, 118):
            for x in range(0, 160, 26):
                L(d, [(x + (y % 3) * 4, y), (x + 22, y)], (102, 96, 82), 0.8)
        # tower
        P(d, [(104, 60), (150, 60), (150, 160), (104, 160)], (139, 132, 114), INK, 1.3)
        for i in range(104, 150, 9):
            P(d, [(i, 60), (i + 6, 60), (i + 6, 46), (i, 46)], (149, 141, 123), INK, 0.8)
        P(d, [(100, 62), (104, 42), (127, 31), (150, 42), (154, 62)], accent, INK, 1.0)
        E(d, 127, 80, 5, 6, (52, 44, 34), INK, 0.6)
        L(d, [(127, 80), (127, 96)], (52, 44, 34), 1.3)
        # gate / arch
        P(d, [(24, 160), (24, 112), (32, 98), (44, 92), (56, 98), (64, 112), (64, 160)], (58, 48, 37), INK, 1.2)
        for x in (36, 50):
            L(d, [(x, 100), (x, 158)], (91, 75, 55), 1.5)
        for y in (112, 126, 140):
            L(d, [(27, y), (61, y)], (91, 75, 55), 1.3)
        # banner on tower
        L(d, [(142, 44), (142, 10)], (77, 60, 40), 1.6)
        P(d, [(142, 12), (157, 19), (142, 29)], gold, INK, 0.8)
        # path
        P(d, [(22, 160), (66, 160), (78, 122), (10, 122)], (154, 133, 96), None)
    else:
        # barracks: long roofed building, gate, banners, training yard
        P(d, [(18, 70), (140, 66), (146, 96), (12, 100)], (150, 116, 76), INK, 1.2)  # roof
        P(d, [(16, 96), (146, 92), (146, 126), (16, 126)], (165, 142, 110), INK, 1.2)  # front wall
        for x in (34, 60, 106, 130):
            P(d, [(x, 96), (x, 124), (x + 9, 124), (x + 9, 96)], (52, 44, 34), INK, 0.8)
        P(d, [(71, 126), (71, 100), (82, 92), (93, 100), (93, 126)], (58, 48, 37), INK, 1.0)
        L(d, [(82, 92), (82, 126)], (92, 76, 56), 1.0)
        # roof slates
        for x in range(26, 136, 14):
            L(d, [(x, 70), (x - 2, 96)], (119, 90, 57), 0.9)
        # banners
        for x in (22, 134):
            L(d, [(x, 82), (x, 22)], (74, 56, 35), 2.0)
            P(d, [(x, 24), (x + 14, 31), (x, 42)], accent, INK, 0.8)
            E(d, x + 7, 33, 2.8, 2.8, gold, INK, 0.4)
        # spears stacked in yard + shields
        for i, x in enumerate((42, 52, 62, 96, 106, 116)):
            L(d, [(x, 123), (x - 8 + i * 2.5, 80 + (i % 2) * 5)], (77, 58, 37), 1.3)
            P(d, [(x - 8 + i * 2.5, 82 + (i % 2) * 5), (x - 7 + i * 2.5, 72 + (i % 2) * 5), (x - 4 + i * 2.5, 81 + (i % 2) * 5)], STEEL, INK, 0.4)
        E(d, 88, 128, 11, 13, (126, 48, 39), INK, 1.0)
        E(d, 88, 128, 5, 7, gold, None)
        # drill figures
        for x, g in ((24, (46, 64, 87)), (138, (74, 82, 51))):
            E(d, x, 118, 5, 6, (210, 166, 126), INK, 0.7)
            P(d, [(x - 6, 142), (x - 4, 124), (x + 4, 124), (x + 6, 142)], g, INK, 0.8)
            L(d, [(x + 2, 132), (x + 12, 116)], (146, 150, 146), 1.4)
    img = img.filter(ImageFilter.SMOOTH)
    return img.resize((CW, CH), Image.LANCZOS)


def contact_sheet(portraits_m, portraits_f, cards):
    pw, ph = 96, 120
    cols = 8
    rows_m = math.ceil(len(portraits_m) / cols)
    rows_f = math.ceil(len(portraits_f) / cols)
    pad = 14
    label_h = 24
    width = pad * 2 + cols * (pw + pad)
    height = pad * 2 + rows_m * (ph + pad + label_h) + rows_f * (ph + pad + label_h) + 2 * (CH + pad + label_h) + 56
    sheet = Image.new("RGB", (width, height), (26, 23, 20))
    d = ImageDraw.Draw(sheet)
    try:
        font = ImageFont.truetype("assets/fonts/DejaVuSans.ttf", 14)
        title_font = ImageFont.truetype("assets/fonts/Cinzel.ttf", 24)
    except Exception:
        font = ImageFont.load_default()
        title_font = font
    d.text((pad, pad), "Original generated portraits and cards (tools/build_cards.py)", font=title_font, fill=(226, 211, 180))
    y = pad + 46
    def grid(items, names):
        nonlocal y
        for row in range(math.ceil(len(items) / cols)):
            for col in range(cols):
                i = row * cols + col
                if i >= len(items):
                    continue
                x = pad + col * (pw + pad)
                sheet.paste(items[i].convert("RGB").resize((pw, ph), Image.LANCZOS), (x, y))
                d.rectangle((x, y, x + pw - 1, y + ph - 1), outline=(132, 106, 64))
                d.text((x, y + ph + 3), names[i], font=font, fill=(204, 190, 162))
            y += ph + pad + label_h
    grid(portraits_m, [f"male_{i:02d}" for i in range(len(portraits_m))])
    grid(portraits_f, [f"female_{i:02d}" for i in range(len(portraits_f))])
    cw, ch = 160, 112
    d.text((pad, y + 6), "Unit and building cards", font=title_font, fill=(226, 211, 180))
    y += 48
    for row in range(2):
        for col in range(4):
            i = row * 4 + col
            if i >= len(cards):
                continue
            x = pad + col * (cw + pad)
            name, image = cards[i]
            sheet.paste(image.convert("RGB"), (x, y))
            d.rectangle((x, y, x + cw - 1, y + ch - 1), outline=(132, 106, 64))
            d.text((x, y + ch + 3), name, font=font, fill=(204, 190, 162))
        y += ch + pad + label_h
    sheet.save(CONTACT)


def main():
    PORTRAITS.mkdir(parents=True, exist_ok=True)
    CARDS.mkdir(parents=True, exist_ok=True)
    CONTACT.parent.mkdir(parents=True, exist_ok=True)
    males = [portrait_frame(1000 + i, False) for i in range(32)]
    females = [portrait_frame(2000 + i, True) for i in range(24)]
    for i, image in enumerate(males):
        image.save(PORTRAITS / f"male_{i:02d}.png")
    for i, image in enumerate(females):
        image.save(PORTRAITS / f"female_{i:02d}.png")
    cards = []
    for kind in ("pikes", "swords", "crossbows", "cavalry"):
        card = card_unit(kind, random.Random(3000 + len(kind)))
        card.save(CARDS / f"unit_{kind}.png")
        cards.append((f"unit_{kind}", card))
    for kind in ("market", "walls", "barracks"):
        card = card_building(kind, random.Random(4000 + len(kind)))
        card.save(CARDS / f"building_{kind}.png")
        cards.append((f"building_{kind}", card))
    contact_sheet(males, females, cards)
    print(f"Wrote {len(males)} male and {len(females)} female portraits, {len(cards)} cards, and {CONTACT}")


if __name__ == "__main__":
    main()
