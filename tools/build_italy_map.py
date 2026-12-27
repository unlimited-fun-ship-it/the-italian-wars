#!/usr/bin/env python3
"""Regenerate the data-driven Italy map files for The Italian Wars.

Writes assets/data/maps/italy_1508/map.json plus the elevation and province
PNG grids. The engine reads these files; there is no generated C++ map header.

Sources
-------
Coastline: Natural Earth 1:50m Admin 0 - Countries (public domain), Italy's
largest polygon only (the mainland). See docs/DATA_SOURCES.md.

Relief, province seeds and province assignment are original, stylised game
data generated here. This is not surveyed elevation data and not a geodetic
projection; the map is a square framing of the Italian mainland for play.

Requirements (development only): Python 3.10+, numpy, scipy, shapely, Pillow.
Usage: python3 tools/build_italy_map.py
"""
from __future__ import annotations

import json
import math
import pathlib
import urllib.request

import numpy as np
from scipy.ndimage import distance_transform_edt
from shapely import contains_xy
from shapely.geometry import shape

ROOT = pathlib.Path(__file__).resolve().parent.parent
CACHE = ROOT / "tools" / ".cache"
GEOJSON_URL = "https://raw.githubusercontent.com/nvkelso/natural-earth-vector/master/geojson/ne_50m_admin_0_countries.geojson"

W = H = 160
LON_MIN, LON_MAX = 6.3, 18.8
LAT_MIN, LAT_MAX = 37.5, 47.4
SEA = 0.40

# (province, settlement, latitude, longitude). The order is province order in
# src/italy_map.hpp and must match the names in src/world.cpp.
CITIES = [
    ("Piedmont", "Turin", 45.0703, 7.6869),
    ("Lombardy", "Milan", 45.4642, 9.1900),
    ("Liguria", "Genoa", 44.4056, 8.9463),
    ("Venetia", "Venice", 45.4408, 12.3155),
    ("Verona", "Verona", 45.4384, 10.9916),
    ("Friuli", "Aquileia", 45.7696, 13.3711),
    ("Romagna", "Bologna", 44.4949, 11.3426),
    ("Tuscany", "Florence", 43.7696, 11.2558),
    ("Latium", "Rome", 41.9028, 12.4964),
    ("Naples", "Naples", 40.8518, 14.2681),
    ("Apulia", "Bari", 41.1171, 16.8719),
    ("Calabria", "Cosenza", 39.2983, 16.2537),
]

APENNINES = [(8.0, 44.5), (9.7, 44.25), (11.1, 43.8), (12.0, 43.2), (12.9, 42.65),
             (13.7, 41.85), (14.5, 41.2), (15.2, 40.5), (15.9, 39.85), (16.2, 39.2), (16.2, 38.4)]


def hash01(x: int, y: int, seed: int) -> float:
    h = (x * 374761393 + y * 668265263 + seed) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    h ^= h >> 16
    return (h & 0x00FFFFFF) / 0x01000000


def smooth(t: float) -> float:
    return t * t * (3.0 - 2.0 * t)


def value_noise(x: float, y: float, seed: int) -> float:
    x0 = math.floor(x)
    y0 = math.floor(y)
    fx = smooth(x - x0)
    fy = smooth(y - y0)
    a = hash01(x0, y0, seed)
    b = hash01(x0 + 1, y0, seed)
    c = hash01(x0, y0 + 1, seed)
    d = hash01(x0 + 1, y0 + 1, seed)
    return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy


def fbm(x: float, y: float) -> float:
    total = 0.0
    amp = 0.5
    freq = 1.0
    for octave in range(4):
        total += amp * value_noise(x * freq + 31.7 * octave, y * freq - 17.3 * octave, 0xC0FFEE + octave * 977)
        freq *= 2.0
        amp *= 0.5
    return total / 0.9375


def to_grid(lon: float, lat: float) -> tuple[float, float]:
    return ((lon - LON_MIN) / (LON_MAX - LON_MIN) * W,
            (LAT_MAX - lat) / (LAT_MAX - LAT_MIN) * H)


def dist_to_polyline(lon: float, lat: float, points: list[tuple[float, float]]) -> float:
    scale = math.cos(math.radians(lat))
    best = 1e9
    for (x1, y1), (x2, y2) in zip(points[:-1], points[1:]):
        ax = (lon - x1) * scale
        ay = lat - y1
        bx = (x2 - x1) * scale
        by = y2 - y1
        denom = bx * bx + by * by
        t = 0.0 if denom == 0 else max(0.0, min(1.0, (ax * bx + ay * by) / denom))
        best = min(best, math.hypot(ax - bx * t, ay - by * t))
    return best


def load_mainland():
    CACHE.mkdir(parents=True, exist_ok=True)
    data_path = CACHE / "ne_50m_admin_0_countries.geojson"
    if not data_path.exists():
        print(f"downloading {GEOJSON_URL}")
        urllib.request.urlretrieve(GEOJSON_URL, data_path)
        print(f"cached at {data_path} (not committed)")
    features = json.loads(data_path.read_text())["features"]
    for feature in features:
        if feature["properties"].get("ADMIN") == "Italy":
            italy = shape(feature["geometry"])
            return max(italy.geoms, key=lambda g: g.area), data_path
    raise SystemExit("Italy not found in the Natural Earth dataset")


def main() -> None:
    mainland, _data_path = load_mainland()

    xs = np.linspace(LON_MIN, LON_MAX, W + 1)
    ys = np.linspace(LAT_MAX, LAT_MIN, H + 1)
    lons, lats = np.meshgrid(xs, ys)
    land_mask = contains_xy(mainland, lons, lats)
    distance_to_sea = distance_transform_edt(land_mask)

    elev = np.zeros((H + 1, W + 1), dtype=np.float64)
    for iz in range(H + 1):
        lat = ys[iz]
        for ix in range(W + 1):
            lon = xs[ix]
            if not land_mask[iz, ix]:
                elev[iz, ix] = 0.15 + 0.02 * fbm(lon * 1.3, lat * 1.3)
                continue
            # Keep the coast low so the 3D mesh meets the water without cliff
            # walls all round the peninsula; mountains rise inland.
            coast = min(1.0, distance_to_sea[iz, ix] / 8.0)
            n = fbm((lon - 6.0) * 0.8, (lat - 37.0) * 0.8)
            alps = math.exp(-((lat - 46.2) / 0.48) ** 2) * (0.35 + 0.65 * math.exp(-((lon - 10.3) / 3.2) ** 2))
            apen = math.exp(-(dist_to_polyline(lon, lat, APENNINES) / 0.28) ** 2)
            base = 0.405 + 0.085 * coast + 0.030 * n * coast
            height = base + 0.27 * alps * coast + 0.19 * apen * coast
            elev[iz, ix] = min(0.95, height)

    # Cell-centre land mask: a cell belongs to Italy only if its centre is in
    # the mainland polygon. Resolution of land borders is 160 x 160.
    cell_land = np.zeros((H, W), dtype=bool)
    for cz in range(H):
        for cx in range(W):
            lon = (cx + 0.5) / W * (LON_MAX - LON_MIN) + LON_MIN
            lat = LAT_MAX - (cz + 0.5) / H * (LAT_MAX - LAT_MIN)
            cell_land[cz, cx] = bool(contains_xy(mainland, lon, lat))

    # Seeds snap to the nearest dry cell, because real port cities sit on the
    # coast and a cell centre can fall just outside the polygon.
    seeds: list[tuple[int, int, str, str]] = []
    for name, city, lat, lon in CITIES:
        fx, fz = to_grid(lon, lat)
        cx = min(W - 1, max(0, int(fx)))
        cz = min(H - 1, max(0, int(fz)))
        if not cell_land[cz, cx]:
            found = None
            for radius in range(1, 24):
                for dz in range(-radius, radius + 1):
                    for dx in range(-radius, radius + 1):
                        if abs(dx) != radius and abs(dz) != radius:
                            continue
                        xx, zz = cx + dx, cz + dz
                        if 0 <= xx < W and 0 <= zz < H and cell_land[zz, xx]:
                            found = (xx, zz)
                            break
                    if found:
                        break
                if found:
                    break
            if found:
                cx, cz = found
        seeds.append((cx, cz, name, city))

    province = np.full((H, W), -1, dtype=np.int32)
    counts = [0] * len(seeds)
    for cz in range(H):
        for cx in range(W):
            if not cell_land[cz, cx]:
                continue
            lon = (cx + 0.5) / W * (LON_MAX - LON_MIN) + LON_MIN
            lat = LAT_MAX - (cz + 0.5) / H * (LAT_MAX - LAT_MIN)
            best = 0
            best_distance = 1e18
            for index, (sx, sz, _name, _city) in enumerate(seeds):
                dlon = (cx - sx) * (LON_MAX - LON_MIN) / W * math.cos(math.radians(lat))
                dlat = (cz - sz) * (LAT_MAX - LAT_MIN) / H
                distance = dlon * dlon + dlat * dlat
                if distance < best_distance:
                    best_distance = distance
                    best = index
            province[cz, cx] = best
            counts[best] += 1

    # v1.40: write map data files instead of a C++ header. The palette colours
    # are purely a province-map legend; terrain colouring still uses ownership
    # and height in the client.
    from PIL import Image

    out_dir = ROOT / "assets" / "data" / "maps" / "italy_1508"
    out_dir.mkdir(parents=True, exist_ok=True)
    elevation_bytes = np.clip(np.rint(elev * 255), 0, 255).astype(np.uint8)
    Image.fromarray(elevation_bytes, mode="L").save(out_dir / "elevation.png")
    palette_hex = ["#c9b27c", "#8fb3c9", "#d9a066", "#9fbf8f", "#c98b8b", "#b9a0c9",
                   "#e0c56e", "#7fb0a8", "#d48f6a", "#a8c4d9", "#c7a6a0", "#9ebf6f"]
    sea_hex = "#0b1c22"
    colors = [tuple(int(h[i:i + 2], 16) for i in (1, 3, 5)) for h in palette_hex]
    sea_rgb = tuple(int(sea_hex[i:i + 2], 16) for i in (1, 3, 5))
    rgb = np.zeros((H, W, 3), dtype=np.uint8)
    for cz in range(H):
        for cx in range(W):
            rgb[cz, cx] = sea_rgb if province[cz, cx] < 0 else colors[int(province[cz, cx])]
    Image.fromarray(rgb, mode="RGB").save(out_dir / "provinces.png")
    province_ids = [name.lower().replace(" ", "_") for _name, _city, _lat, _lon in CITIES]
    province_ids = ["friuli" if pid == "friuli" else pid for pid in province_ids]
    rivers = [
        {"name": "Po", "points": [[18, 40], [34, 38], [46, 39], [58, 42], [70, 44], [78, 40]]},
        {"name": "Adige", "points": [[49, 16], [56, 22], [64, 27], [71, 31], [77, 36]]},
        {"name": "Reno", "points": [[56, 40], [62, 43], [69, 46], [74, 48]]},
        {"name": "Tagliamento", "points": [[82, 13], [88, 18], [90, 20], [92, 23], [92, 25], [94, 26]]},
        {"name": "Arno", "points": [[49, 53], [56, 56], [63, 59], [69, 63], [74, 68]]},
        {"name": "Tiber", "points": [[72, 68], [75, 77], [78, 86], [82, 94], [88, 98]]},
        {"name": "Volturno", "points": [[105, 93], [103, 100], [101, 104], [100, 105]]},
        {"name": "Ofanto", "points": [[121, 89], [124, 91], [126, 92]]},
        {"name": "Crati", "points": [[124, 124], [126, 131], [129, 136]]},
    ]
    map_json = {
        "id": "italy_1508", "width": W, "height": H,
        "province_ids": province_ids,
        "palette": palette_hex, "sea": sea_hex,
        "elevation": "elevation.png", "province_map": "provinces.png",
        "rivers": rivers,
    }
    (out_dir / "map.json").write_text(json.dumps(map_json, indent=2) + "\n")
    output = out_dir / "map.json"
    print(f"wrote {output} and map PNG grids")
    print(f"land cells: {int((province >= 0).sum())}; per province: {counts}")
    for sx, sz, name, city in seeds:
        print(f"  seed {sx:3d},{sz:3d}  {city:9s} ({name})")


if __name__ == "__main__":
    main()
