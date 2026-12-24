#!/usr/bin/env python3
"""Rzeki i główne drogi wokół miast z OpenStreetMap (ODbL) -> assets/earth/okolica-NAZWA.bin

Dokładna mapa miasta ma 12x12 km; bez tego pliku Wisła i arterie urywają się na jej brzegu. Tu jest kwadrat 39 km w małej
rozdzielczości, od razu w kratkach ściany sześcianu (poziom 20, 9,5 m), więc shader czyta go bez żadnego rzutowania.
Dwa bajty na kratkę: woda (128 + metry od brzegu / 2, w głąb dodatnio) i odległość od osi głównej drogi w metrach.
Uruchom: python3 -P tools/fetch_around.py
"""
import math, struct, sys, zlib
from concurrent.futures import ThreadPoolExecutor
import cv2, numpy as np
import fetch_city as fc

Z, N, LEVEL = 12, 4096, 20
fc.Z = Z

def onface(lat, lon):   # jak Terrain::spot: ściana i położenie w kratkach poziomu LEVEL
    a, o = np.radians(lat), np.radians(lon); d = np.stack([np.cos(a) * np.cos(o), np.cos(a) * np.sin(o), np.sin(a)], -1); return d
def cells(d, axis):
    k = np.stack([d[..., (axis + 1) % 3], d[..., (axis + 2) % 3]], -1) / np.abs(d[..., axis:axis+1]); return (np.arctan(k) * 4 / math.pi + 1) / 2 * 2**LEVEL

def around(name):
    lat0, lon0, _ = fc.CITIES[name]; A = fc.Archive(); c = onface(lat0, lon0); axis = int(np.argmax(np.abs(c))); face = axis * 2 + int(c[axis] > 0); org = np.floor(cells(c, axis)).astype(int) - N // 2
    n = 2**Z; reach = 21000 / 111195; dl = reach / math.cos(math.radians(lat0)); X = lambda lo: int((lo + 180) / 360 * n); Y = lambda la: int((1 - math.asinh(math.tan(math.radians(la))) / math.pi) / 2 * n)
    tiles = [(x, y) for x in range(X(lon0 - dl), X(lon0 + dl) + 1) for y in range(Y(lat0 + reach), Y(lat0 - reach) + 1)]; where = [(t, A.find(*t)) for t in tiles]
    with ThreadPoolExecutor(8) as net: raw = list(net.map(lambda w: A.get(*w[1]) if w[1] else None, where))
    # decode() podaje metry na płaszczyźnie stycznej; tu odwracamy ten rzut do kierunku od środka planety.
    a0, o0 = math.radians(lat0), math.radians(lon0); E = np.array([-math.sin(o0), math.cos(o0), 0]); K = np.array([-math.sin(a0) * math.cos(o0), -math.sin(a0) * math.sin(o0), math.cos(a0)]); U = np.cross(E, K)
    def grid(p): p = np.asarray(p) / fc.R; return cells(p[:, :1] * E + p[:, 1:2] * K + np.sqrt(1 - (p**2).sum(1, keepdims=True)) * U, axis) - org
    S = 2; water = np.zeros((N * S, N * S), np.uint8); road = np.full((N, N), 255., np.float32); segs = 0
    for (t, _), r in zip(where, raw):
        if not r: continue
        L = fc.decode((r, *t, lat0, lon0))
        for tags, s, h in L["water"]:
            if len(s) > 2 and tags.get("kind") not in ("stream", "ditch", "drain", "swimming_pool"): cv2.fillPoly(water, [np.round((grid(q) * S - .5) * 16).astype(np.int32) for q in [s, *h]], 1, shift=4)
        for tags, s, _ in L["roads"]:
            if tags.get("kind") not in ("highway", "major_road") or tags.get("kind_detail") in ("tertiary", "service"): continue
            g = grid(s) - .5   # środek kratki to liczba całkowita
            for p, q in zip(g[:-1], g[1:]):
                x0, y0 = np.maximum(np.floor(np.minimum(p, q)) - 5, 0).astype(int); x1, y1 = np.minimum(np.ceil(np.maximum(p, q)) + 6, N).astype(int)
                if x1 <= x0 or y1 <= y0: continue
                yy, xx = np.mgrid[y0:y1, x0:x1]; v = q - p; k = np.clip(((xx - p[0]) * v[0] + (yy - p[1]) * v[1]) / max((v**2).sum(), 1e-9), 0, 1)
                road[y0:y1, x0:x1] = np.minimum(road[y0:y1, x0:x1], np.hypot(xx - p[0] - v[0] * k, yy - p[1] - v[1] * k) * 9.54); segs += 1
    d = cv2.distanceTransform(water, cv2.DIST_L2, 5) - cv2.distanceTransform(1 - water, cv2.DIST_L2, 5); d = d.reshape(N, S, N, S).mean((1, 3)) * 9.54 / S
    out = np.stack([np.clip(np.round(128 + d / 2), 1, 255), np.clip(np.round(road), 0, 255)], -1).astype(np.uint8); z = zlib.compress(out.tobytes(), 6)
    f = fc.ROOT / f"okolica-{name}.bin"; f.write_bytes(struct.pack("<4sIIiiII", b"OKOL", 1, face, *org, N, len(z)) + z); print(name, "kafli", len(tiles), "odcinków", segs, "woda %.1f%%" % (water.mean() * 100), f.stat().st_size // 1000, "kB", flush=True)
    if "--podglad" in sys.argv: cv2.imwrite(str(fc.ROOT / f"podglad-okolica-{name}.png"), cv2.resize(np.stack([out[..., 0], out[..., 1], out[..., 1]], -1), (1024, 1024), interpolation=cv2.INTER_AREA))

if __name__ == "__main__":
    for n in [a for a in sys.argv[1:] if not a.startswith("-")] or list(fc.CITIES): around(n)
