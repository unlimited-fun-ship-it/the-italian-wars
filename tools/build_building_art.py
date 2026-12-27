#!/usr/bin/env python3
"""Replace the base building card illustrations with realistic public-domain art.

Sources (all public domain; no game art is copied):
- Market: Canaletto (Giovanni Antonio Canal), *The Piazza San Marco in Venice*
  (c. 1723-24), public domain.
  https://commons.wikimedia.org/wiki/File:Canaletto_-_The_Piazza_San_Marco_in_Venice_-_Google_Art_Project.jpg
- Walls: *Figures Beneath the Walls of a City* (Italian, Walters Art Museum 37.749),
  public domain.
  https://commons.wikimedia.org/wiki/File:Italian_-_Figures_Beneath_the_Walls_of_a_City_-_Walters_37749.jpg
- Barracks: *A Military Camp in Slovenia*, from the frieze "Ces Moeurs et fachons
  de faire de Turcz" (1553), public domain.
  https://commons.wikimedia.org/wiki/File:A_Military_Camp_in_Slovenia_from_the_frieze_Ces_Moeurs_et_fachons_de_faire_de_Turcz_(Customs_and_Fashions_of_the_Turks).jpg

The crops are committed under assets/ui/cards/; the game needs neither network
nor Python at runtime. Run with: python3 tools/build_building_art.py
"""
from __future__ import annotations

import pathlib
import urllib.request

from PIL import Image, ImageEnhance

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "ui" / "cards"
TARGET = (480, 336)

SOURCES = {
    "building_market": (
        "https://thumb.wikimedia.org/wikipedia/commons/thumb/6/66/Canaletto_-_The_Piazza_San_Marco_in_Venice_-_Google_Art_Project.jpg/960px-Canaletto_-_The_Piazza_San_Marco_in_Venice_-_Google_Art_Project.jpg",
        (110, 210, 860, 671),
        1.0,
    ),
    "building_walls": (
        "https://thumb.wikimedia.org/wikipedia/commons/thumb/3/32/Italian_-_Figures_Beneath_the_Walls_of_a_City_-_Walters_37749.jpg/960px-Italian_-_Figures_Beneath_the_Walls_of_a_City_-_Walters_37749.jpg",
        (0, 0, 960, 660),
        1.35,
    ),
    "building_barracks": (
        "https://thumb.wikimedia.org/wikipedia/commons/thumb/4/45/A_Military_Camp_in_Slovenia_from_the_frieze_Ces_Moeurs_et_fachons_de_faire_de_Turcz_%28Customs_and_Fashions_of_the_Turks%29.jpg/960px-A_Military_Camp_in_Slovenia_from_the_frieze_Ces_Moeurs_et_fachons_de_faire_de_Turcz_%28Customs_and_Fashions_of_the_Turks%29.jpg",
        (40, 0, 920, 561),
        1.0,
    ),
}


def main() -> None:
    cache = ROOT / "assets" / "ui" / ".building_source"
    cache.mkdir(parents=True, exist_ok=True)
    for name, (url, box, brightness) in SOURCES.items():
        source = cache / f"{name}.jpg"
        if not source.exists():
            request = urllib.request.Request(url, headers={"User-Agent": "The-Italian-Wars-art-build/1.0"})
            with urllib.request.urlopen(request, timeout=120) as response:
                source.write_bytes(response.read())
        image = Image.open(source).convert("RGB").crop(box)
        if brightness != 1.0:
            image = ImageEnhance.Brightness(image).enhance(brightness)
        image = image.resize(TARGET, Image.Resampling.LANCZOS)
        image.save(OUT / f"{name}.png", optimize=True)
        print(f"wrote {name}.png ({TARGET[0]}x{TARGET[1]})")


if __name__ == "__main__":
    main()
