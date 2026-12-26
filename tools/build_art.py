#!/usr/bin/env python3
"""Generate the original 2D art for The Italian Wars.

The faction medallions and unit icons are drawn from scratch here with
Pillow: no downloaded art, heraldry clip-art, stock images or third-party
assets are used. The symbols are stylised, original, low-detail designs for
the game's four powers and four company types.

Usage: python3 tools/build_art.py
Requires: Python 3.10+ and Pillow.
"""
from __future__ import annotations

import math
import pathlib

import numpy as np
from PIL import Image, ImageDraw

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "ui"
S = 4  # supersampling

GOLD = (224, 181, 98)
LIGHT_GOLD = (247, 214, 142)
DARK_GOLD = (148, 108, 52)
IVORY = (226, 214, 176)
SILVER = (196, 198, 190)
DARK = (21, 27, 25)
RED = (150, 44, 44)


def rgba(color, alpha=255):
    return (color[0], color[1], color[2], alpha)


def shield_medallion(size, color):
    """A dark-rimmed, gold-ringed roundel with a shaded faction field."""
    n = size * S
    img = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    c = n / 2
    r = n * 0.46
    # dark outer rim + gold ring
    d.ellipse((c - r, c - r, c + r, c + r), fill=rgba(DARK))
    d.ellipse((c - r * 0.97, c - r * 0.97, c + r * 0.97, c + r * 0.97), outline=rgba(DARK_GOLD), width=int(4 * S))
    d.ellipse((c - r * 0.91, c - r * 0.91, c + r * 0.91, c + r * 0.91), outline=rgba(GOLD), width=int(7 * S))
    # shaded field: darker edge, lighter upper-left
    d.ellipse((c - r * 0.86, c - r * 0.86, c + r * 0.86, c + r * 0.86), fill=rgba(tuple(int(v * 0.72) for v in color)))
    d.ellipse((c - r * 0.72, c - r * 0.76, c + r * 0.70, c + r * 0.58), fill=rgba(tuple(min(255, int(v * 1.08)) for v in color)))
    d.ellipse((c - r * 0.86, c - r * 0.86, c + r * 0.86, c + r * 0.86), outline=rgba(LIGHT_GOLD), width=int(2 * S))
    # small rivets around the rim
    for i in range(12):
        a = math.tau * i / 12.0
        px = c + math.cos(a) * r * 0.935
        py = c + math.sin(a) * r * 0.935
        d.ellipse((px - 3.0 * S, py - 3.0 * S, px + 3.0 * S, py + 3.0 * S), fill=rgba(LIGHT_GOLD))
    return img, d, c, r


def fleur_de_lis(d, c, x, y, scale):
    """A simplified fleur-de-lis built from polygons and a band."""
    def pts(seq):
        return [(int(x + px * scale), int(y + py * scale)) for px, py in seq]

    # central spear
    d.polygon(pts([(0, -112), (-15, -56), (-20, -18), (0, 2), (20, -18), (15, -56)]), fill=rgba(GOLD))
    d.polygon(pts([(0, -96), (-6, -56), (0, -42), (6, -56)]), fill=rgba(LIGHT_GOLD))
    # left and right curving petals
    d.polygon(pts([(-17, -30), (-58, -78), (-91, -65), (-79, -22), (-51, -15), (-24, -8)]), fill=rgba(GOLD))
    d.polygon(pts([(17, -30), (58, -78), (91, -65), (79, -22), (51, -15), (24, -8)]), fill=rgba(GOLD))
    d.polygon(pts([(-80, -52), (-58, -63), (-37, -45), (-28, -24), (-55, -21)]), fill=rgba(LIGHT_GOLD))
    d.polygon(pts([(80, -52), (58, -63), (37, -45), (28, -24), (55, -21)]), fill=rgba(LIGHT_GOLD))
    # band
    d.rounded_rectangle((int(x - 48 * scale), int(y - 14 * scale), int(x + 48 * scale), int(y + 8 * scale)),
                        radius=int(6 * scale), fill=rgba(GOLD))
    # lower tails
    d.polygon(pts([(-17, 6), (-35, 42), (-50, 74), (-26, 62), (-19, 35), (-6, 14)]), fill=rgba(GOLD))
    d.polygon(pts([(17, 6), (35, 42), (50, 74), (26, 62), (19, 35), (6, 14)]), fill=rgba(GOLD))
    d.polygon(pts([(0, 8), (-10, 48), (0, 82), (10, 48)]), fill=rgba(GOLD))


def lion_of_venice(d, c, x, y, scale):
    """A stylised winged lion of St Mark with a halo and a book."""
    def pts(seq):
        return [(int(x + px * scale), int(y + py * scale)) for px, py in seq]

    # halo
    d.ellipse((int(x + 26 * scale), int(y - 112 * scale), int(x + 86 * scale), int(y - 52 * scale)), outline=rgba(LIGHT_GOLD), width=int(4 * scale))
    # wings (behind the body), swept up and back
    d.polygon(pts([(-26, -20), (-92, -104), (-70, -86), (-104, -66), (-76, -58), (-98, -38), (-71, -34), (-82, -12), (-42, -4)]), fill=rgba(GOLD))
    d.polygon(pts([(-8, -24), (-50, -116), (-34, -88), (-58, -86), (-38, -64), (-58, -53), (-37, -40), (-41, -18), (-18, -8)]), fill=rgba(LIGHT_GOLD))
    # tail
    d.line(pts([(-54, 18), (-86, 28), (-86, -8), (-74, -26)]), fill=rgba(GOLD), width=int(8 * scale), joint="curve")
    # body
    d.ellipse((int(x - 64 * scale), int(y - 18 * scale), int(x + 48 * scale), int(y + 60 * scale)), fill=rgba(GOLD))
    # legs: four chunky limbs with paws
    for lx in (-44, -20, 14, 34):
        d.rounded_rectangle((int(x + (lx - 8) * scale), int(y + 32 * scale), int(x + (lx + 8) * scale), int(y + 86 * scale)),
                            radius=int(7 * scale), fill=rgba(GOLD))
        d.rounded_rectangle((int(x + (lx - 12) * scale), int(y + 80 * scale), int(x + (lx + 14) * scale), int(y + 94 * scale)),
                            radius=int(5 * scale), fill=rgba(LIGHT_GOLD))
    # head, mane and ears
    d.ellipse((int(x + 28 * scale), int(y - 58 * scale), int(x + 92 * scale), int(y + 8 * scale)), fill=rgba(GOLD))
    d.ellipse((int(x + 18 * scale), int(y - 42 * scale), int(x + 96 * scale), int(y + 34 * scale)), fill=rgba(LIGHT_GOLD))
    d.ellipse((int(x + 36 * scale), int(y - 40 * scale), int(x + 88 * scale), int(y + 14 * scale)), fill=rgba(GOLD))
    d.polygon(pts([(37, -44), (39, -72), (54, -57)]), fill=rgba(GOLD))
    d.polygon(pts([(64, -54), (73, -77), (81, -50)]), fill=rgba(GOLD))
    # muzzle / eye / nose
    d.ellipse((int(x + 62 * scale), int(y - 14 * scale), int(x + 96 * scale), int(y + 8 * scale)), fill=rgba(LIGHT_GOLD))
    d.ellipse((int(x + 78 * scale), int(y - 13 * scale), int(x + 90 * scale), int(y - 3 * scale)), fill=rgba(DARK))
    d.ellipse((int(x + 84 * scale), int(y + 1 * scale), int(x + 94 * scale), int(y + 7 * scale)), fill=rgba(DARK_GOLD))
    # book of the Gospel held at the chest
    d.rounded_rectangle((int(x - 26 * scale), int(y + 28 * scale), int(x + 30 * scale), int(y + 68 * scale)),
                        radius=int(4 * scale), fill=rgba(IVORY), outline=rgba(RED), width=int(4 * scale))
    d.line(pts([(2, 32), (2, 64)]), fill=rgba(RED), width=int(3 * scale))
    d.line(pts([(-20, 42), (24, 42)]), fill=rgba(RED), width=int(2 * scale))


def crossed_keys_and_tiara(d, c, x, y, scale):
    """Papal crossed keys beneath a three-tiered tiara."""
    def pts(seq):
        return [(int(x + px * scale), int(y + py * scale)) for px, py in seq]

    # shafts
    for sign, color in ((-1, LIGHT_GOLD), (1, SILVER)):
        d.line(pts([(sign * -16, 60), (sign * 64, -48)]), fill=rgba(color), width=int(9 * scale))
        # bows at the upper ends
        bx = x + sign * 64 * scale
        by = y - 48 * scale
        d.ellipse((bx - 22 * scale, by - 22 * scale, bx + 22 * scale, by + 22 * scale), outline=rgba(color), width=int(7 * scale))
        d.ellipse((bx - 9 * scale, by - 9 * scale, bx + 9 * scale, by + 9 * scale), fill=rgba(DARK))
        # teeth near the lower ends
        d.rectangle((x + sign * -16 * scale - 11 * scale, y + 60 * scale, x + sign * -16 * scale + 11 * scale, y + 78 * scale), fill=rgba(color))
        d.rectangle((x + sign * -2 * scale - 9 * scale, y + 45 * scale, x + sign * -2 * scale + 9 * scale, y + 64 * scale), fill=rgba(color))
    # tiara: three tiers, light with gold bands
    tiers = [(-112, -90, 62), (-90, -68, 70), (-68, -46, 78)]
    for top, bottom, half in tiers:
        d.rounded_rectangle((int(x - half * scale), int(y + top * scale), int(x + half * scale), int(y + bottom * scale)),
                            radius=int(12 * scale), fill=rgba(IVORY), outline=rgba(GOLD), width=int(4 * scale))
        for i in range(-4, 5):
            d.ellipse((int(x + (i * 17 - 4) * scale), int(y + ((top + bottom) / 2 - 4) * scale),
                       int(x + (i * 17 + 4) * scale), int(y + ((top + bottom) / 2 + 4) * scale)), fill=rgba(DARK_GOLD))
    # cross on top
    d.rectangle((int(x - 5 * scale), int(y - 142 * scale), int(x + 5 * scale), int(y - 112 * scale)), fill=rgba(GOLD))
    d.rectangle((int(x - 16 * scale), int(y - 132 * scale), int(x + 16 * scale), int(y - 124 * scale)), fill=rgba(GOLD))


def spanish_castle(d, c, x, y, scale):
    """A gold three-towered castle for Castile."""
    def pts(seq):
        return [(int(x + px * scale), int(y + py * scale)) for px, py in seq]

    # main keep
    d.rectangle(pts([(-28, -22), (28, 64)]), fill=rgba(GOLD))
    d.polygon(pts([(-36, -22), (-24, -42), (-12, -22)]), fill=rgba(GOLD))
    d.polygon(pts([(-12, -22), (0, -46), (12, -22)]), fill=rgba(LIGHT_GOLD))
    d.polygon(pts([(12, -22), (24, -42), (36, -22)]), fill=rgba(GOLD))
    # crenellations
    for px in (-30, -18, -6, 6, 18, 30):
        d.rectangle(pts([(px - 5, -34), (px + 5, -18)]), fill=rgba(GOLD))
    # side towers
    for side in (-1, 1):
        tx = side * 58
        d.rectangle(pts([(tx - 18, 2), (tx + 18, 70)]), fill=rgba(GOLD))
        d.polygon(pts([(tx - 24, 2), (tx - 12, -20), (tx, 2)]), fill=rgba(LIGHT_GOLD))
        d.polygon(pts([(tx, 2), (tx + 12, -20), (tx + 24, 2)]), fill=rgba(GOLD))
        for px in (-18, -4, 10):
            d.rectangle(pts([(tx + px - 4, -12), (tx + px + 4, 2)]), fill=rgba(GOLD))
    # gate and windows
    d.rounded_rectangle(pts([(-15, 26), (15, 70)]), radius=int(12 * scale), fill=rgba(DARK))
    for wx, wy in ((-20, -4), (20, -4), (-44, 26), (44, 26)):
        d.rectangle(pts([(wx - 5, wy - 8), (wx + 5, wy + 10)]), fill=rgba(DARK))
    # base
    d.rectangle(pts([(-82, 68), (82, 78)]), fill=rgba(DARK_GOLD))


def crest(name, color, symbol, scale=1.65):
    img, d, c, r = shield_medallion(256, color)
    center = 256 * S / 2
    symbol(d, c, center, center + 4 * S, scale)
    # subtle gloss overlay in the upper-left
    gloss = Image.new("RGBA", img.size, (0, 0, 0, 0))
    gd = ImageDraw.Draw(gloss)
    gd.ellipse((c - r * 0.78, c - r * 0.82, c + r * 0.18, c - r * 0.18), fill=(255, 255, 255, 16))
    img = Image.alpha_composite(img, gloss)
    img = img.resize((256, 256), Image.Resampling.LANCZOS)
    img.save(OUT / f"crest_{name}.png")
    print(f"wrote crest_{name}.png")


# --- company icons ---------------------------------------------------------

def icon_base(size=128):
    n = size * S
    img = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    c = n / 2
    r = n * 0.45
    d.ellipse((c - r, c - r, c + r, c + r), fill=rgba(DARK))
    d.ellipse((c - r * 0.95, c - r * 0.95, c + r * 0.95, c + r * 0.95), outline=rgba(DARK_GOLD), width=int(4 * S))
    d.ellipse((c - r * 0.87, c - r * 0.87, c + r * 0.87, c + r * 0.87), fill=rgba((31, 43, 38)))
    d.ellipse((c - r * 0.87, c - r * 0.87, c + r * 0.87, c + r * 0.87), outline=rgba(GOLD), width=int(4 * S))
    return img, d, c


def icon_pikes():
    img, d, c = icon_base()
    for offset in (-30, 0, 30):
        x0 = c + offset * S
        d.line((x0 - 34 * S, c + 46 * S, x0 + 22 * S, c - 52 * S), fill=rgba((128, 94, 56)), width=int(6 * S))
        d.polygon([(x0 + 22 * S, c - 74 * S), (x0 + 34 * S, c - 44 * S), (x0 + 14 * S, c - 45 * S)], fill=rgba(SILVER))
    img.resize((128, 128), Image.Resampling.LANCZOS).save(OUT / "icon_pikes.png")
    print("wrote icon_pikes.png")


def icon_swords():
    img, d, c = icon_base()
    # shield behind
    d.polygon([(c - 40 * S, c - 46 * S), (c + 40 * S, c - 46 * S), (c + 36 * S, c + 10 * S), (c, c + 62 * S), (c - 36 * S, c + 10 * S)],
              fill=rgba((151, 49, 45)), outline=rgba(GOLD), width=int(6 * S))
    # sword
    d.line((c, c + 42 * S, c, c - 56 * S), fill=rgba(SILVER), width=int(9 * S))
    d.line((c, c - 56 * S, c, c - 74 * S), fill=rgba(LIGHT_GOLD), width=int(5 * S))
    d.rectangle((c - 24 * S, c + 36 * S, c + 24 * S, c + 46 * S), fill=rgba(GOLD))
    d.rectangle((c - 7 * S, c + 46 * S, c + 7 * S, c + 70 * S), fill=rgba((111, 75, 44)))
    img.resize((128, 128), Image.Resampling.LANCZOS).save(OUT / "icon_swords.png")
    print("wrote icon_swords.png")


def icon_crossbows():
    img, d, c = icon_base()
    # bow arc
    d.arc((c - 74 * S, c - 70 * S, c + 30 * S, c + 34 * S), start=300, end=60, fill=rgba(GOLD), width=int(9 * S))
    # bowstring and stock
    d.line((c + 30 * S, c - 46 * S, c + 30 * S, c + 16 * S), fill=rgba(IVORY), width=int(3 * S))
    d.line((c - 34 * S, c - 18 * S, c + 58 * S, c + 20 * S), fill=rgba((128, 94, 56)), width=int(12 * S))
    d.line((c - 16 * S, c - 8 * S, c + 58 * S, c + 20 * S), fill=rgba(SILVER), width=int(4 * S))
    d.polygon([(c - 34 * S, c - 28 * S), (c - 42 * S, c - 4 * S), (c - 18 * S, c - 14 * S)], fill=rgba(GOLD))
    img.resize((128, 128), Image.Resampling.LANCZOS).save(OUT / "icon_crossbows.png")
    print("wrote icon_crossbows.png")


def icon_cavalry():
    img, d, c = icon_base()
    # horse head / neck silhouette, facing right
    d.polygon([(c - 46 * S, c + 56 * S), (c - 26 * S, c + 6 * S), (c - 26 * S, c - 16 * S), (c - 8 * S, c - 46 * S),
               (c + 2 * S, c - 70 * S), (c + 16 * S, c - 72 * S), (c + 24 * S, c - 46 * S), (c + 42 * S, c - 34 * S),
               (c + 58 * S, c - 18 * S), (c + 50 * S, c - 2 * S), (c + 34 * S, c - 2 * S), (c + 26 * S, c + 22 * S),
               (c + 40 * S, c + 56 * S)], fill=rgba(GOLD))
    # eye, nostril, mane and bridle
    d.ellipse((c + 16 * S, c - 42 * S, c + 26 * S, c - 32 * S), fill=rgba(DARK))
    d.ellipse((c + 46 * S, c - 16 * S, c + 54 * S, c - 8 * S), fill=rgba(DARK_GOLD))
    d.line((c - 20 * S, c - 6 * S, c - 6 * S, c - 0 * S, c + 20 * S, c - 2 * S), fill=rgba(RED), width=int(4 * S))
    d.line((c - 16 * S, c - 42 * S, c + 4 * S, c - 64 * S), fill=rgba(DARK_GOLD), width=int(5 * S))
    img.resize((128, 128), Image.Resampling.LANCZOS).save(OUT / "icon_cavalry.png")
    print("wrote icon_cavalry.png")


def game_icon():
    """A four-colour roundel used for the window, desktop shortcut and .exe."""
    size = 512
    n = size * S
    img = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    c = n / 2
    r = n * 0.46
    d.ellipse((c - r, c - r, c + r, c + r), fill=rgba(DARK))
    d.ellipse((c - r * 0.97, c - r * 0.97, c + r * 0.97, c + r * 0.97), outline=rgba(DARK_GOLD), width=int(4 * S))
    d.ellipse((c - r * 0.91, c - r * 0.91, c + r * 0.91, c + r * 0.91), outline=rgba(GOLD), width=int(8 * S))
    inner = r * 0.83
    box = (c - inner, c - inner, c + inner, c + inner)
    # top-left France, top-right Venice, bottom-right Spain, bottom-left Papal.
    d.pieslice(box, 180, 270, fill=(54, 96, 178, 255))
    d.pieslice(box, 270, 360, fill=(46, 120, 112, 255))
    d.pieslice(box, 0, 90, fill=(160, 50, 48, 255))
    d.pieslice(box, 90, 180, fill=(148, 124, 70, 255))
    d.ellipse((c - inner, c - inner, c + inner, c + inner), outline=rgba(LIGHT_GOLD), width=int(4 * S))
    # gold dividing arms, slimmed toward the centre
    bar = inner * 0.055
    d.rectangle((c - bar, c - inner, c + bar, c + inner), fill=rgba(GOLD))
    d.rectangle((c - inner, c - bar, c + inner, c + bar), fill=rgba(GOLD))
    # central four-pointed star
    for radius, color in ((inner * 0.31, DARK_GOLD), (inner * 0.25, LIGHT_GOLD), (inner * 0.17, GOLD)):
        pts = []
        for i in range(8):
            a = math.tau * i / 8.0 - math.pi / 2.0
            rr = radius if i % 2 == 0 else radius * 0.36
            pts.append((c + math.cos(a) * rr, c + math.sin(a) * rr))
        d.polygon(pts, fill=rgba(color))
    # shield rim and gloss
    gloss = Image.new("RGBA", img.size, (0, 0, 0, 0))
    gd = ImageDraw.Draw(gloss)
    gd.ellipse((c - r * 0.78, c - r * 0.82, c + r * 0.18, c - r * 0.18), fill=(255, 255, 255, 18))
    img = Image.alpha_composite(img, gloss)
    img = img.resize((size, size), Image.Resampling.LANCZOS)
    img.save(OUT / "game_icon.png")
    img.save(OUT / "game_icon.ico", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
    print("wrote game_icon.png and game_icon.ico")


def wood_texture():
    """Dark walnut grain for bars, cards and dialog frames (512x512 JPEG)."""
    n = 512
    yy, xx = np.mgrid[0:n, 0:n].astype(np.float32)
    rng = np.random.default_rng(1508)
    # Long horizontal grain with slow waves and fine fibre noise.
    grain = (
        0.55 * np.sin(yy * 0.19 + 1.4 * np.sin(xx * 0.013) + 0.5 * np.sin(xx * 0.043))
        + 0.25 * np.sin(yy * 0.47 + 0.8 * np.sin(xx * 0.021))
        + 0.20 * np.random.default_rng(1509).normal(0.0, 1.0, (n, n))
    )
    grain = (grain - grain.min()) / (grain.max() - grain.min())
    base = np.array([52, 37, 25], dtype=np.float32)
    highlight = np.array([22, 14, 8], dtype=np.float32)
    colour = base[None, None, :] + (grain[..., None] - 0.5) * highlight[None, None, :]
    # Gentle vignette and knots.
    vignette = 0.82 + 0.18 * (1.0 - np.sqrt(((xx - n / 2) / (n / 2)) ** 2 + ((yy - n / 2) / (n / 2)) ** 2) / 1.5)
    colour *= np.clip(vignette, 0.6, 1.0)[..., None]
    img = Image.fromarray(np.clip(colour, 0, 255).astype(np.uint8), "RGB")
    img.save(OUT / "wood.jpg", quality=92)
    print("wrote wood.jpg")


def parchment_texture():
    """Aged vellum with mottling and fibres (512x512 JPEG)."""
    n = 512
    yy, xx = np.mgrid[0:n, 0:n].astype(np.float32)
    rng = np.random.default_rng(1510)
    # Barely visible low-frequency stains and fine grain.
    low = rng.normal(0.0, 1.0, (32, 32))
    low_img = Image.fromarray(((low - low.min()) / (low.max() - low.min()) * 255).astype(np.uint8), "L").resize((n, n), Image.Resampling.BICUBIC)
    stain = (np.asarray(low_img).astype(np.float32) / 255.0 - 0.5) * 0.10
    grain = rng.normal(0.0, 1.0, (n, n)) * 0.025
    fibres = 0.025 * np.sin(xx * 0.9 + 2.0 * np.sin(yy * 0.03)) * np.sin(yy * 0.2)
    base = np.array([226, 210, 173], dtype=np.float32)
    colour = base[None, None, :] * (1.0 + stain + grain + fibres)[..., None]
    # Brown edge burn.
    edge = np.minimum(np.minimum(xx, n - 1 - xx), np.minimum(yy, n - 1 - yy)) / (n * 0.5)
    burn = np.clip((0.10 - edge) * 5.0, 0.0, 1.0) * 0.22
    colour *= (1.0 - burn)[..., None]
    img = Image.fromarray(np.clip(colour, 0, 255).astype(np.uint8), "RGB")
    img.save(OUT / "parchment.jpg", quality=93)
    print("wrote parchment.jpg")


def corner_ornaments():
    """Gold corner flourishes for panels; one image per corner."""
    n = 128
    S2 = 4
    m = n * S2
    img = Image.new("RGBA", (m, m), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    u = S2

    def L(x0, y0, x1, y1, width, col):
        d.line((x0 * u, y0 * u, x1 * u, y0 * u), fill=rgba(col), width=width * u)
        d.line((x0 * u, y0 * u, x0 * u, y1 * u), fill=rgba(col), width=width * u)

    def diamond(cx, cy, r, col):
        d.polygon([((cx - r) * u, cy * u), (cx * u, (cy - r) * u), ((cx + r) * u, cy * u), (cx * u, (cy + r) * u)], fill=rgba(col))

    # Main L bracket and a thinner inner echo.
    L(6, 8, 118, 118, 4, GOLD)
    L(17, 18, 106, 106, 2, DARK_GOLD)
    # Corner boss.
    d.ellipse((4 * u, 4 * u, 30 * u, 30 * u), fill=rgba(GOLD))
    d.ellipse((9 * u, 9 * u, 25 * u, 25 * u), fill=rgba(DARK))
    diamond(17, 17, 6, LIGHT_GOLD)
    # Scroll ends: a leaf at the end of each arm and a small spiral.
    d.polygon([(92 * u, 4 * u), (112 * u, 4 * u), (121 * u, 11 * u), (111 * u, 20 * u), (98 * u, 14 * u), (101 * u, 9 * u)], fill=rgba(GOLD))
    d.polygon([(4 * u, 92 * u), (4 * u, 112 * u), (11 * u, 121 * u), (20 * u, 111 * u), (14 * u, 98 * u), (9 * u, 101 * u)], fill=rgba(GOLD))
    d.polygon([(98 * u, 8 * u), (111 * u, 11 * u), (104 * u, 16 * u)], fill=rgba(LIGHT_GOLD))
    d.polygon([(8 * u, 98 * u), (11 * u, 111 * u), (16 * u, 104 * u)], fill=rgba(LIGHT_GOLD))
    d.arc((30 * u, 6 * u, 62 * u, 38 * u), 180, 300, fill=rgba(LIGHT_GOLD), width=2 * u)
    d.arc((6 * u, 30 * u, 38 * u, 62 * u), 270, 390, fill=rgba(LIGHT_GOLD), width=2 * u)
    img = img.resize((n, n), Image.Resampling.LANCZOS)
    img.save(OUT / "corner_tl.png")
    img.transpose(Image.Transpose.FLIP_LEFT_RIGHT).save(OUT / "corner_tr.png")
    img.transpose(Image.Transpose.FLIP_TOP_BOTTOM).save(OUT / "corner_bl.png")
    img.transpose(Image.Transpose.ROTATE_180).save(OUT / "corner_br.png")
    print("wrote corner ornaments")


def divider():
    """A small gold rule with a central diamond, for panel headers."""
    w, h = 512, 32
    S2 = 4
    img = Image.new("RGBA", (w * S2, h * S2), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    u = S2
    cy = h / 2.0
    for x0, x1 in ((10, 232), (280, 502)):
        d.line((x0 * u, cy * u, x1 * u, cy * u), fill=rgba(GOLD), width=1 * u)
        d.line((x0 * u, (cy + 3) * u, x1 * u, (cy + 3) * u), fill=rgba(DARK_GOLD), width=1 * u)
    for cx, r, col in ((256, 9, GOLD), (256, 4, DARK), (244, 3, LIGHT_GOLD), (268, 3, LIGHT_GOLD)):
        if r == 4 and col == DARK:
            d.ellipse(((cx - r) * u, (cy - r) * u, (cx + r) * u, (cy + r) * u), fill=rgba(col))
        elif r < 5:
            d.ellipse(((cx - r) * u, (cy - r) * u, (cx + r) * u, (cy + r) * u), fill=rgba(col))
        else:
            d.polygon([((cx - r) * u, cy * u), (cx * u, (cy - r) * u), ((cx + r) * u, cy * u), (cx * u, (cy + r) * u)], fill=rgba(col))
    img.resize((w, h), Image.Resampling.LANCZOS).save(OUT / "divider.png")
    print("wrote divider.png")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    crest("france", (54, 96, 178), fleur_de_lis, 1.65)
    crest("venice", (46, 120, 112), lion_of_venice, 1.70)
    crest("papal", (126, 36, 37), crossed_keys_and_tiara, 1.65)
    crest("spain", (160, 50, 48), spanish_castle, 1.95)
    icon_pikes()
    icon_swords()
    icon_crossbows()
    icon_cavalry()
    game_icon()
    wood_texture()
    parchment_texture()
    corner_ornaments()
    divider()


if __name__ == "__main__":
    main()
