#!/usr/bin/env python3
"""Księżyc z map NASA (domena publiczna) -> assets/moon/: wysokosc.bin, barwa.bin, apollo.bin

Wysokości: CGI Moon Kit (laserowy wysokościomierz LOLA na sondzie LRO, co 474 m). Barwy: mozaika kamery LROC. Lądowiska Apollo:
modele terenu LROC NAC co 2 m (Apollo 17: 5 m), czytane fragmentami. Pobiera ok. 1,1 GB do katalogu tymczasowego, zostawia ok. 270 MB.
Wysokości są liczone od kuli o promieniu 1727,9 km (9,5 km poniżej umownego zera), żeby zawsze były dodatnie: reszta gry zna „poziom morza".
Uruchom: python3 -P tools/fetch_moon.py [--zrodla KATALOG]   (wymaga: numpy, opencv-python)
"""
import math, os, struct, subprocess, sys, tempfile, zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import cv2, numpy as np

OUT = Path(__file__).resolve().parent.parent / "assets/moon"; KIT = "https://assets.science.nasa.gov/content/dam/science/cds/svs/a000000/a004700/a004720/"
DTM = "https://pds.lroc.im-ldi.com/data/LRO-L-LROC-5-RDR-V1.0/LROLRC_2001/DATA/SDP/NAC_DTM/"
R, LOW = 1737400.0, 9500.0; N = 4096                                  # LOW: o ile niżej leży kula odniesienia gry
SITES = {"11": (.67416, 23.47314), "12": (-3.0128, 336.5781), "14": (-3.64589, 342.52806), "15": (26.13239, 3.63330), "16": (-8.9734, 15.5011), "17": (20.1911, 30.7723)}   # lądowniki według zdjęć LRO (LROC, 2016)
LEVEL, SIDE = 20, 2048                                                 # kratki lądowisk: 2,6 m, kwadrat 5,3 km
CURL = ["curl", "-4", "-sSfL", "--retry", "3", "-m", "600", "-A", "Mozilla/5.0"]

def direction(f, u, v):                                                # u, v: 0..1 na ścianie sześcianu, jak Terrain::direction
    c = [None] * 3; a = f >> 1; c[a] = np.full(np.broadcast(u, v).shape, 1. if f & 1 else -1.); c[(a+1) % 3] = np.tan(np.pi / 4 * (2 * u - 1)) + 0 * v; c[(a+2) % 3] = np.tan(np.pi / 4 * (2 * v - 1)) + 0 * u
    return np.degrees(np.arctan2(c[2], np.hypot(c[0], c[1]))), np.degrees(np.arctan2(c[1], c[0]))
def pick(m, lat, lon):                                                 # mapa prostokątna, -180° na lewym brzegu; m ma po cztery kolumny zapasu z obu stron
    H, W = m.shape[0], m.shape[1] - 8; return cv2.remap(m, ((lon + 180) / 360 * W - .5 + 4).astype(np.float32), np.clip((90 - lat) / 180 * H - .5, 0, H - 1).astype(np.float32), cv2.INTER_CUBIC, borderMode=cv2.BORDER_REPLICATE)
def face(m, f):
    g = np.arange(-1, N + 2) / N; out = np.empty((N + 3, N + 3), np.int16)
    for a in range(0, N + 3, 512): lat, lon = direction(f, g[None, :], g[a:a+512, None]); out[a:a+512] = np.round(pick(m, lat, lon) + LOW)
    return out

def dtm(name, la0, la1, lo0, lo1):                                     # okno z GeoTIFF: jeden wiersz obrazu to jeden kawałek pliku, bez kompresji
    url = f"{DTM}APOLLO{name}/NAC_DTM_APOLLO{name}.TIF"; get = lambda a, n: subprocess.run(CURL + ["-r", f"{a}-{a+n-1}", url], capture_output=True, check=True).stdout
    head = get(0, 400000); size = {1: 1, 2: 1, 3: 2, 4: 4, 11: 4, 12: 8}; code = {3: "H", 4: "I", 12: "d"}; at = struct.unpack_from("<I", head, 4)[0]; t = {}
    for i in range(struct.unpack_from("<H", head, at)[0]):
        k, ty, c = struct.unpack_from("<HHI", head, at + 2 + 12 * i); p = at + 10 + 12 * i
        if ty in code: t[k] = struct.unpack_from(f"<{c}{code[ty]}", head, p if size[ty] * c <= 4 else struct.unpack_from("<I", head, p)[0])
    W, H, px, x0, y0, ts, rows = t[256][0], t[257][0], t[33550][0], t[33922][3], t[33922][4], t[34736][2], t[273]; assert t[259][0] == 1 and t[278][0] == 1 and t[258][0] == 32
    col = lambda lo: (R * math.cos(math.radians(ts)) * math.radians((lo - t[34736][1] + 180) % 360 - 180) - x0) / px; row = lambda la: (y0 - R * np.radians(la)) / px
    a, b = max(int(row(la1)) - 2, 1), min(int(row(la0)) + 3, H - 1); q = np.array(rows[a:b]); raw = get(int(q.min()), int(q.max() - q.min()) + W * 4); m = np.stack([np.frombuffer(raw, "<f4", W, int(v - q.min())) for v in q]); m[m < -1e30] = np.nan
    return m, a, lambda la, lo: ((R * math.cos(math.radians(ts)) * np.radians((lo - t[34736][1] + 180) % 360 - 180) - x0) / px - .5, row(la) - .5 - a)

def site(name, base):
    la, lo = SITES[name]; a, o = math.radians(la), math.radians(lo); d = np.array([math.cos(a) * math.cos(o), math.cos(a) * math.sin(o), math.sin(a)]); ax = int(np.argmax(np.abs(d))); f = ax * 2 + int(d[ax] > 0)
    at = [(math.atan(d[(ax + k) % 3] / abs(d[ax])) * 4 / math.pi + 1) / 2 * 2**LEVEL for k in (1, 2)]; org = [int(v) - SIDE // 2 for v in at]
    lat, lon = direction(f, (org[0] + .5 + np.arange(SIDE))[None, :] / 2**LEVEL, (org[1] + .5 + np.arange(SIDE))[:, None] / 2**LEVEL); rough = pick(base, lat, lon).astype(np.float32)
    m, _, where = dtm(name, lat.min(), lat.max(), lon.min(), lon.max()); x, y = where(lat, lon); x, y = x.astype(np.float32), y.astype(np.float32)
    hole = np.isnan(m); fine = cv2.remap(np.where(hole, 0, m), x, y, cv2.INTER_LINEAR, borderValue=0); full = cv2.remap((~hole).astype(np.float32), x, y, cv2.INTER_LINEAR, borderValue=0)
    inside = cv2.distanceTransform((full > .999).astype(np.uint8), cv2.DIST_L2, 5); inside = np.minimum(inside, 1e4) * 2.6; w = np.clip(inside / 260, 0, 1); w = w * w * (3 - 2 * w)   # brzeg modelu przechodzi w mapę globalną na 260 m
    h = rough * (1 - w) + np.where(full > .999, fine, 0) * w; low = int(np.floor(h.min())); cm = np.round((h - low) * 20).astype(np.int64); assert cm.max() < 32768, name   # co 5 cm
    j, i = SIDE // 2, SIDE // 2; print(f"Apollo {name}: pokrycie {(full > .999).mean():.0%}, lądownik {h[j, i]:.0f} m, mapa globalna {rough[j, i]:.0f} m", flush=True)
    return struct.pack("<IiiIif", f, *org, SIDE, int(low + LOW), 0) + cm.astype("<i2").tobytes()

if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(sys.argv[sys.argv.index("--zrodla") + 1]) if "--zrodla" in sys.argv else Path(tmp); names = ["ldem_64_uint.tif", "lroc_color_16bit_srgb_8k.tif"]
        for n in names:
            if not (src / n).exists(): subprocess.run(CURL + ["-o", str(src / n), KIT + n], check=True)
        m = cv2.imread(str(src / names[0]), cv2.IMREAD_UNCHANGED); assert m.shape == (11520, 23040) and m.dtype == np.uint16, m.shape
        m = m.astype(np.float32) * .5 - 10000; assert -9300 < m.min() < -8500 and 10000 < m.max() < 11000, (m.min(), m.max()); m = np.concatenate([m[:, -4:], m, m[:, :4]], 1)
        with ThreadPoolExecutor(6) as p: faces = list(p.map(lambda f: face(m, f), range(6)))
        with open(OUT / "wysokosc.bin", "wb") as o: [o.write(f.tobytes()) for f in faces]
        print("wysokości od", m.min(), "do", m.max(), "m", flush=True)
        c = cv2.imread(str(src / names[1]), cv2.IMREAD_UNCHANGED); assert c.shape == (4096, 8192, 3), c.shape; c = np.clip(c.astype(np.float32) / 65535, 1e-4, 1); lum = c @ np.float32([.0722, .7152, .2126]); warm = np.clip(c[..., 2] / c[..., 0] / 2, 0, 1)
        rg = (np.stack([lum, warm], -1) * 255 + .5).astype(np.uint8); (OUT / "barwa.bin").write_bytes(struct.pack("<4sII", b"KSBA", 8192, 4096) + zlib.compress(rg.tobytes(), 6)); lin = np.where(lum < .04045, lum / 12.92, ((lum + .055) / 1.055) ** 2.4); w = np.cos(np.linspace(np.pi / 2, -np.pi / 2, 4096))[:, None]
        print("średnia barwa (liniowo) %.3f, ciepło %.3f" % ((lin * w).mean() / w.mean(), warm.mean() * 2), flush=True)
        with ThreadPoolExecutor(3) as p: parts = list(p.map(lambda n: site(n, m), SITES))
        (OUT / "apollo.bin").write_bytes(struct.pack("<4sII", b"APOL", 1, len(parts)) + b"".join(parts))
    print("gotowe:", *(f"{x.name} {x.stat().st_size // 10**6} MB" for x in OUT.iterdir()))
