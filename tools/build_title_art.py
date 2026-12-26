#!/usr/bin/env python3
"""Prepare the title-screen background from a public-domain painting.

Source: Paolo Uccello, *Niccolò Mauruzi da Tolentino at the Battle of San Romano*
(c. 1438-1440), National Gallery, London. Public domain.
Wikimedia Commons file: File:San Romano Battle (Paolo Uccello, London) 01.jpg
https://commons.wikimedia.org/wiki/File:San_Romano_Battle_(Paolo_Uccello,_London)_01.jpg

The script downloads the original, crops it to 16:9 and resizes it to
1920x1080. The derivative is committed at assets/ui/title_background.jpg so
the game runs without network access or Python.

Usage: python3 tools/build_title_art.py
Requires: Python 3.10+, Pillow (and network access).
"""
from __future__ import annotations

import pathlib
import urllib.request

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "ui" / "title_background.jpg"
SOURCE_URL = "https://upload.wikimedia.org/wikipedia/commons/9/98/San_Romano_Battle_%28Paolo_Uccello%2C_London%29_01.jpg"
TARGET = (1920, 1080)


def main() -> None:
    request = urllib.request.Request(SOURCE_URL, headers={"User-Agent": "The-Italian-Wars-art-build/1.0"})
    with urllib.request.urlopen(request, timeout=120) as response:
        source = ROOT / "assets" / "ui" / ".title_source.jpg"
        source.write_bytes(response.read())
    image = Image.open(source).convert("RGB")
    target_ratio = TARGET[0] / TARGET[1]
    source_ratio = image.width / image.height
    if source_ratio > target_ratio:
        width = int(image.height * target_ratio)
        left = (image.width - width) // 2
        image = image.crop((left, 0, left + width, image.height))
    else:
        height = int(image.width / target_ratio)
        top = (image.height - height) // 2
        image = image.crop((0, top, image.width, top + height))
    image = image.resize(TARGET, Image.Resampling.LANCZOS)
    image.save(OUT, quality=90)
    source.unlink()
    print(f"wrote {OUT} ({TARGET[0]}x{TARGET[1]})")


if __name__ == "__main__":
    main()
