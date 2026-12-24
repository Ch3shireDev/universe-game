#!/usr/bin/env python3
"""Dokładne wysokości gruntu i wody w miastach -> assets/earth/wysokosc-NAZWA.bin

Warszawa: numeryczny model terenu GUGiK (Geoportal, lotniczy skaning laserowy, co 4 m), więc skarpa i wykop Trasy W-Z są prawdziwe.
Reszta: Terrain Tiles (AWS, otwarte dane, co 8 m).

Mapa świata ma oczka 2,4 km, a szum dodaje jej kilka metrów w górę i w dół. W mieście to za mało: rzeka miała pagórki i zalewała
domy. Tu grunt ma oczka 8 m, woda jest płaska, a brzeg zawsze wystaje ponad nią. Najpierw uruchom tools/fetch_city.py.
Uruchom: python3 -P tools/fetch_heights.py [warszawa] [nowy-jork]   (wymaga: numpy scipy opencv-python)
"""
import math, struct, subprocess, sys, zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import cv2, numpy as np
from scipy import ndimage

GUGIK = {"warszawa"}
NMT = "https://mapy.geoportal.gov.pl/wss/service/PZGIK/NMT/GRID1/WCS/DigitalTerrainModelFormatTIFF?SERVICE=WCS&VERSION=2.0.1&REQUEST=GetCoverage&COVERAGEID=DTM_PL-KRON86-NH_TIFF&FORMAT=image/tiff"
ROOT = Path(__file__).resolve().parent.parent / "assets/earth"
Z, R = 14, 6371008.8
URL = "https://s3.amazonaws.com/elevation-tiles-prod/terrarium/{}/{}/{}.png"

def tile(x, y):
    raw = subprocess.run(["curl", "-4", "-sSf", "--retry", "4", "-m", "60", "-A", "Mozilla/5.0", URL.format(Z, x, y)], capture_output=True, check=True).stdout
    a = cv2.imdecode(np.frombuffer(raw, np.uint8), cv2.IMREAD_COLOR).astype(np.float32)
    return a[..., 2] * 256 + a[..., 1] + a[..., 0] / 256 - 32768

def pl1992(lat, lon):   # układ PL-1992 (EPSG:2180): wschód, północ
    a, e = 6378137., .00669438002290; f, l = lat, lon - math.radians(19); N = a / np.sqrt(1 - e * np.sin(f)**2); t = np.tan(f)**2; c = e / (1 - e) * np.cos(f)**2; A = l * np.cos(f)
    M = a * ((1 - e/4 - 3*e**2/64 - 5*e**3/256) * f - (3*e/8 + 3*e**2/32 + 45*e**3/1024) * np.sin(2*f) + (15*e**2/256 + 45*e**3/1024) * np.sin(4*f) - 35*e**3/3072 * np.sin(6*f))
    return .9993 * N * (A + (1 - t + c) * A**3 / 6) + 500000, .9993 * (M + N * np.tan(f) * (A * A / 2 + (5 - t + 9*c + 4*c*c) * A**4 / 24)) - 5300000

def lidar(lat, lon):   # teren bez domów i mostów; serwer sam pomniejsza metrowe oczka do 4 m
    e, n = pl1992(lat, lon); step = 2600; xs = range(int(e.min()) // step * step, int(e.max()) + 1, step); ys = range(int(n.min()) // step * step, int(n.max()) + 1, step)
    def get(t):
        raw = subprocess.run(["curl", "-4", "-sSf", "--retry", "5", "--retry-all-errors", "--retry-delay", "2", "-m", "60", "-A", "Mozilla/5.0", f"{NMT}&SUBSET=x({t[0]},{t[0] + step})&SUBSET=y({t[1]},{t[1] + step})&SCALEFACTOR=0.25"], capture_output=True, check=True).stdout
        return cv2.imdecode(np.frombuffer(raw, np.uint8), cv2.IMREAD_UNCHANGED).astype(np.float32)
    with ThreadPoolExecutor(4) as net: part = dict(zip([(x, y) for y in ys for x in xs], net.map(get, [(x, y) for y in ys for x in xs])))
    big = np.concatenate([np.concatenate([part[x, y] for x in xs], 1) for y in reversed(ys)], 0); k = step / part[xs[0], ys[0]].shape[0]
    if (big < 1).any(): i = ndimage.distance_transform_edt(big < 1, return_distances=False, return_indices=True); big = big[i[0], i[1]]   # dziury w pomiarze
    return ndimage.map_coordinates(big, [(ys[-1] + step - n) / k - .5, (e - xs[0]) / k - .5], order=1, mode="nearest")

def rough(u, v):
    x0, x1, y0, y1 = int(u.min()), int(u.max()), int(v.min()), int(v.max()); at = [(i, j) for j in range(y0, y1 + 1) for i in range(x0, x1 + 1)]
    with ThreadPoolExecutor(8) as net: parts = list(net.map(lambda t: tile(*t), at))
    big = np.concatenate([np.concatenate(parts[k:k + x1 - x0 + 1], 1) for k in range(0, len(parts), x1 - x0 + 1)], 0)
    med = ndimage.median_filter(big, 7); big = np.where(np.abs(big - med) > 25, med, big)                             # błędne piksele
    h = ndimage.map_coordinates(big, [(v - y0) * 256 - .5, (u - x0) * 256 - .5], order=1, mode="nearest")
    # Pomiar z kosmosu widzi też dachy. Otwarcie morfologiczne zdejmuje wypukłości węższe od kwartału, a skarpy zostawia.
    low = ndimage.grey_opening(h, 13); h = ndimage.gaussian_filter(np.minimum(h, low + 1.5), 2.0)
    return h, at

def city(name):
    CELL, BANK, reach = (4., 1.2, 90) if name in GUGIK else (8., 2.6, 400); q8 = 8 / CELL
    b = (ROOT / f"miasto-{name}.bin").read_bytes(); head = struct.unpack_from("<4sIddddIIIIQ", b, 0); lat0, lon0, half, _, side = head[2:7]
    ground = np.frombuffer(zlib.decompress(b[-head[10]:]), np.uint8).reshape(side, side, 4)
    n = int(2 * half / CELL); g = (np.arange(n) + .5) * CELL - half; x, y = np.meshgrid(g, g)
    # Odwrotność rzutu z fetch_city.py: punkt na płaszczyźnie stycznej -> szerokość i długość.
    a0, o0 = math.radians(lat0), math.radians(lon0); z = np.sqrt(R * R - x * x - y * y)
    X = -math.sin(o0) * x - math.sin(a0) * math.cos(o0) * y + math.cos(a0) * math.cos(o0) * z
    Y = math.cos(o0) * x - math.sin(a0) * math.sin(o0) * y + math.cos(a0) * math.sin(o0) * z; W = math.cos(a0) * y + math.sin(a0) * z
    lat, lon = np.arcsin(W / R), np.arctan2(Y, X); u = (lon / (2 * np.pi) + .5) * 2**Z; v = (1 - np.arcsinh(np.tan(lat)) / np.pi) / 2 * 2**Z
    if name in GUGIK: at, h = [], ndimage.gaussian_filter(lidar(lat, lon), .4)
    else: h, at = rough(u, v)
    wet = cv2.resize(ground[..., 1], (n, n), interpolation=cv2.INTER_AREA) > 128
    if wet.any():
        # Poziom wody zmienia się tylko z biegiem rzeki: dolna ćwiartka wysokości nad wodą w promieniu kilkuset metrów.
        lab, k = ndimage.label(ndimage.binary_dilation(wet, iterations=int(2 * q8))); level = np.zeros_like(h); size = ndimage.sum(wet, lab, range(1, k + 1))
        for i, s in enumerate(size, 1):
            m = (lab == i) & wet; base = np.percentile(h[m], 25) if m.any() else 0
            if s < 4000 * q8 * q8: level[lab == i] = base; continue
            q = np.where(m, np.clip(h, base - 4, base + 4), 0); w = ndimage.gaussian_filter(m.astype(np.float32), 60 * q8) + 1e-6; level[lab == i] = np.where(w > 1e-4, ndimage.gaussian_filter(q, 60 * q8) / w, base)[lab == i]
        if np.percentile(level[wet], 50) < 3: level[wet & (level < 3)] = 0.                                               # port morski: poziom morza
        d, (iy, ix) = ndimage.distance_transform_edt(~wet, return_indices=True); level = level[iy, ix]; lift = level + BANK * np.clip(1 - (d * CELL - 8) / reach, 0, 1)
        dry = np.where(wet, np.nan, h); d2, (jy, jx) = ndimage.distance_transform_edt(wet, return_indices=True); land = np.where(wet, dry[jy, jx], h); land = np.maximum(land, lift)
        land = np.maximum(land if name in GUGIK else ndimage.gaussian_filter(land, 1.2), np.where(d < 50 * q8, level + BANK * np.clip(1 - (d * CELL - 8) / reach, 0, 1), -1e9))
    else: land, level = h, h - 50
    pack = lambda a: np.clip(np.round((a + 100) * 50), 0, 65535).astype("<u2")                                          # co 2 cm, od -100 do 1210 m
    body = zlib.compress(np.stack([pack(land), pack(level)], -1).tobytes(), 6)
    (ROOT / f"wysokosc-{name}.bin").write_bytes(struct.pack("<4sIIfQ", b"WYSO", 1, n, CELL, len(body)) + body)
    print(f"{name}: kafli {len(at)}, grunt {land.min():.1f}..{land.max():.1f} m, woda {level[wet].min():.1f}..{level[wet].max():.1f} m, {len(body) // 1000} kB")
    if "--podglad" in sys.argv: cv2.imwrite(str(ROOT / f"podglad-wysokosc-{name}.png"), cv2.resize(((np.where(wet, level, land) - land.min()) / (land.max() - land.min()) * 255)[::-1], (1024, 1024)))

for c in [a for a in sys.argv[1:] if not a.startswith("-")] or [p.stem[7:] for p in ROOT.glob("miasto-*.bin")]: city(c)
