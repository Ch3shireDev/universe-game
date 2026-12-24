#!/usr/bin/env python3
"""Wysokości Ziemi: ETOPO 2022 (NOAA, co 1 minutę kątową, z powierzchnią lądolodów) -> assets/earth/relief.bin.

Wynik to sześć ścian sześcianu po 4097x4097 próbek (ostatnia leży na krawędzi) z ramką o szerokości 1; int16, metry.
Uruchom: python3 -P tools/fetch_relief.py [--force]
"""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
from PIL import Image

N = 4096
ROOT = Path(__file__).resolve().parent.parent
OUT, SRC = ROOT / "assets/earth/relief.bin", ROOT / "assets/earth/etopo2022.tif"
URL = "https://www.ngdc.noaa.gov/mgg/global/relief/ETOPO2022/data/60s/60s_surface_elev_gtif/ETOPO_2022_v1_60s_N90W180_surface.tif"

def face(m, f):
    H, W = m.shape
    g = np.tan(np.pi / 4 * (2 * np.arange(-1, N + 2) / N - 1))
    out = np.empty((N + 3, N + 3), np.int16)
    axis, side = f >> 1, 1.0 if f & 1 else -1.0
    for a in range(0, N + 3, 256):                     # wiersze: v, kolumny: u
        v, u = np.meshgrid(g[a:a+256], g, indexing="ij")
        c = [None] * 3
        c[axis], c[(axis + 1) % 3], c[(axis + 2) % 3] = np.full_like(u, side), u, v
        X = (np.arctan2(c[1], c[0]) / (2 * np.pi) + .5) * W - .5
        Y = np.clip((.5 - np.arctan2(c[2], np.hypot(c[0], c[1])) / np.pi) * H - .5, 0, H - 1.001)
        x0, y0 = np.floor(X).astype(int), np.floor(Y).astype(int)
        fx, fy = X - x0, Y - y0
        xa, xb = x0 % W, (x0 + 1) % W
        h = (m[y0, xa] * (1 - fx) + m[y0, xb] * fx) * (1 - fy) + (m[y0+1, xa] * (1 - fx) + m[y0+1, xb] * fx) * fy
        out[a:a+256] = np.round(h)
    return out

if __name__ == "__main__":
    if OUT.exists() and "--force" not in sys.argv: sys.exit(f"{OUT} już jest (--force tworzy od nowa)")
    OUT.parent.mkdir(parents=True, exist_ok=True)
    if not SRC.exists():                               # -4: IPv6 na tej maszynie nie działa
        subprocess.run(["curl", "-4", "-fL", "-sS", "--retry", "3", "-A", "Mozilla/5.0", URL, "-o", f"{SRC}.part"], check=True)
        os.replace(f"{SRC}.part", SRC)
    Image.MAX_IMAGE_PIXELS = None
    m = np.asarray(Image.open(SRC), np.float32)
    assert m.shape == (10800, 21600) and -11500 < m.min() < -10000 and 8000 < m.max() < 9000, (m.shape, m.min(), m.max())
    with ThreadPoolExecutor(3) as p: faces = list(p.map(lambda f: face(m, f), range(6)))
    tmp = OUT.with_suffix(".part")
    with open(tmp, "wb") as o:
        for f in faces: o.write(f.tobytes())
    os.replace(tmp, OUT); SRC.unlink()
    print("gotowe:", OUT, OUT.stat().st_size // 10**6, "MB, od", min(f.min() for f in faces), "do", max(f.max() for f in faces), "m")
