#!/usr/bin/env python3
"""Build the single-soldier unit portraits from public-domain sources.

Sources (all public domain; no Total War or other game art is used):
- Pikes: Cesare Vecellio, *Habiti antichi, et moderni di tutto il mondo*,
  "Huomo di Alsatia" (1860 woodcut edition of the 1590s costume book).
  https://commons.wikimedia.org/wiki/File:Huomo_di_Alsatia_-_Vecellio_Cesare_-_1860.jpg
- Swords: same book, "Habito d'un armato dipinto del naturale".
  https://commons.wikimedia.org/wiki/File:Habito_d%27un_armato_dipinto_del_naturale_-_Vecellio_Cesare_-_1860.jpg
- Cavalry: same book, "Cavallo leggiero armato".
  https://commons.wikimedia.org/wiki/File:Cavallo_leggiero_armato_-_Vecellio_Cesare_-_1860.jpg
- Crossbows: Lorenzo Lotto, *Portrait of a Crossbowman* (1551-52), public domain.
  https://commons.wikimedia.org/wiki/File:Lorenzo_Lotto_-_Portrait_of_a_Crossbowman.JPG

The script crops the single figure out of each plate and tones the engravings
to aged paper/ink. Re-run with: python3 tools/build_unit_art.py (needs Pillow
and network access). The generated portraits are committed under
assets/ui/units/, so the game runs without network or Python.
"""
from __future__ import annotations

import pathlib
import urllib.request

from PIL import Image, ImageOps

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "ui" / "units"
OUT.mkdir(parents=True, exist_ok=True)
TARGET_HEIGHT = 720

SOURCES = {
    "pikes": (
        "https://thumb.wikimedia.org/wikipedia/commons/thumb/d/da/Huomo_di_Alsatia_-_Vecellio_Cesare_-_1860.jpg/960px-Huomo_di_Alsatia_-_Vecellio_Cesare_-_1860.jpg",
        (92, 106, 380, 634),
        True,
    ),
    "swords": (
        "https://thumb.wikimedia.org/wikipedia/commons/thumb/3/33/Habito_d%27un_armato_dipinto_del_naturale_-_Vecellio_Cesare_-_1860.jpg/960px-Habito_d%27un_armato_dipinto_del_naturale_-_Vecellio_Cesare_-_1860.jpg",
        (92, 118, 380, 636),
        True,
    ),
    "cavalry": (
        "https://thumb.wikimedia.org/wikipedia/commons/thumb/3/33/Cavallo_leggiero_armato_-_Vecellio_Cesare_-_1860.jpg/960px-Cavallo_leggiero_armato_-_Vecellio_Cesare_-_1860.jpg",
        (78, 106, 390, 634),
        True,
    ),
    "crossbows": (
        "https://thumb.wikimedia.org/wikipedia/commons/thumb/2/20/Lorenzo_Lotto_-_Portrait_of_a_Crossbowman.JPG/960px-Lorenzo_Lotto_-_Portrait_of_a_Crossbowman.JPG",
        (0, 0, 960, 1242),
        False,
    ),
}


def main() -> None:
    cache = ROOT / "assets" / "ui" / ".unit_source"
    cache.mkdir(parents=True, exist_ok=True)
    for name, (url, box, engraving) in SOURCES.items():
        source = cache / f"{name}.jpg"
        if not source.exists():
            request = urllib.request.Request(url, headers={"User-Agent": "The-Italian-Wars-art-build/1.0"})
            with urllib.request.urlopen(request, timeout=120) as response:
                source.write_bytes(response.read())
        image = Image.open(source).convert("RGB").crop(box)
        if engraving:
            grey = ImageOps.autocontrast(ImageOps.grayscale(image), cutoff=1)
            image = ImageOps.colorize(grey, black=(36, 27, 19), white=(238, 226, 204))
        height = TARGET_HEIGHT
        width = max(1, round(image.width * height / image.height))
        image = image.resize((width, height), Image.Resampling.LANCZOS)
        image.save(OUT / f"{name}.png", optimize=True)
        print(f"wrote {name}.png ({width}x{height})")


if __name__ == "__main__":
    main()
