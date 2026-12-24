#!/usr/bin/env python3
"""Księżyce Galileusza z map USGS (Voyager i Galileo, domena publiczna) -> assets/io, europa, ganymede, callisto: wysokosc.bin, barwa.bin

Barwa i jasność są z prawdziwych mozaik, położenia i rozmiary kalder, gór i kraterów ze spisu nazw IAU. Globalnych pomiarów wysokości w tych źródłach nie ma,
więc wysokości są ODTWORZONE: głębokości kalder i kształty gór to przybliżenie, dla kilku gór wpisana jest znana wysokość szczytu.
Zero wysokości: równiny. Kula odniesienia leży niżej (LOW), żeby dna kalder były dodatnie. Pobiera ok. 0,7 GB, zostawia ok. 1,1 GB.
--tylko io_moon|europa|ganymede|callisto liczy jeden księżyc.
Uruchom: python3 -P tools/fetch_galilean.py [--zrodla KATALOG]   (wymaga: numpy, opencv-python)
"""
import io, os, struct, subprocess, sys, tempfile, zipfile, zlib
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path
os.environ.setdefault("OPENCV_LOG_LEVEL", "ERROR")
import cv2, numpy as np
from scipy.ndimage import map_coordinates
from scipy.spatial import cKDTree

OUT = Path(__file__).resolve().parent.parent / "assets"; N = 4096; CURL = ["curl", "-4", "-sSfL", "--retry", "3", "-m", "600", "-A", "Mozilla/5.0"]
MAPS = "https://planetarymaps.usgs.gov/mosaic/"; NAMES = "https://asc-planetarynames-data.s3.us-west-2.amazonaws.com/"
SRC = {"io.tif": MAPS + "Io_GalileoSSI-Voyager_Global_Mosaic_ClrMerge_1km.tif", "europa.tif": MAPS + "Europa_Voyager_GalileoSSI_global_mosaic_500m.tif", "io.zip": NAMES + "IO_nomenclature_center_pts.zip", "europa.zip": NAMES + "EUROPA_nomenclature_center_pts.zip",
       "ganymede.tif": MAPS + "Ganymede_Voyager_GalileoSSI_Global_ClrMosaic_1435m.tif", "callisto.tif": MAPS + "Callisto_Voyager_GalileoSSI_global_mosaic_1km.tif", "ganymede.zip": NAMES + "GANYMEDE_nomenclature_center_pts.zip", "callisto.zip": NAMES + "CALLISTO_nomenclature_center_pts.zip"}
R_IO, LOW_IO, R_EU, LOW_EU, R_GA, R_KA, LOW_GK = 1821.6, 4000, 1560.8, 2000, 2634.1, 2410.3, 3000              # km, m; te same liczby co w src/world.hpp
PEAKS = {"Boösaule Montes": 17500, "Ionian Mons": 12700, "Euboea Montes": 10500, "Haemus Montes": 9500, "Tohil Mons": 5400}   # znane wysokości szczytów, m
HOT = {"Loki Patera": 1, "Pele": 1, "Prometheus": .9, "Tupan Patera": .9, "Tvashtar Paterae": 1, "Pillan Patera": 1, "Amirani": .9, "Surt": .8, "Zamama": .8, "Culann Patera": .7, "Marduk Fluctus": .8, "Marduk": .8, "Maui": .6, "Emakong Patera": .5, "Gish Bar Patera": .7, "Babbar Patera": .6, "Daedalus Patera": .7, "Hi'iaka Patera": .7, "Volund": .7, "Thor": .8, "Masubi": .7}

def names(z):                                                          # tabela dBase ze spisu nazw IAU
    with zipfile.ZipFile(z) as a: b = a.read(next(n for n in a.namelist() if n.endswith(".dbf") and "/" not in n))
    n, head, size = struct.unpack_from("<IHH", b, 4); cols, o = [], 32
    while b[o] != 13: cols.append((b[o:o+11].split(b"\0")[0].decode(), b[o+16])); o += 32
    out = []
    for i in range(n):
        q = head + i * size + 1; d = {}
        for k, w in cols: d[k] = b[q:q+w].decode("utf8", "replace").strip(); q += w
        out.append((d["name"], d["type"].split(",")[0], float(d["center_lat"]), float(d["center_lon"]), float(d["diameter"] or 0)))
    return out
def smooth(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def cloud(rng, shape, cells):                                          # gładki szum -1..1 liczony na kuli: na prostokątnej mapie ściskał się na biegunie w gwiazdę
    H, W = shape; T = 64; k = max(1, W // (cells * 8)); h, w = H // k, W // k; rng = np.random.default_rng(int(abs(rng.uniform(-1, 1, (max(cells // 2, 2), cells))[0, 0]) * 1e9)); g = rng.uniform(-1, 1, (T, T, T)).astype(np.float32); turn = np.linalg.qr(rng.normal(size=(3, 3)))[0] * cells / 6.2832; off = rng.uniform(0, T, 3) + 4096 * T
    lo = (np.arange(w) + .5) / w * 2 * np.pi - np.pi; la = np.pi / 2 - (np.arange(h) + .5) / h * np.pi; out = np.empty((h, w), np.float32)
    def rows(a):
        c = np.cos(la[a:a+64])[:, None]; v = (c * np.cos(lo), c * np.sin(lo), np.sin(la[a:a+64])[:, None] + 0 * lo); I, F = [], []
        for q in range(3): p = v[0] * turn[q, 0] + v[1] * turn[q, 1] + v[2] * turn[q, 2] + off[q]; i = p.astype(np.int64); f = (p - i).astype(np.float32); I.append(i % T); F.append(f * f * (3 - 2 * f))
        flat, sm = g.ravel(), 0.
        for n in range(8):
            at = 0; m = 1.
            for q in range(3): b = n >> q & 1; at = at * T + (I[q] + b) % T; m = m * (F[q] if b else 1 - F[q])
            sm = sm + flat.take(at) * m
        out[a:a+64] = sm * 1.35
    with ThreadPoolExecutor(8) as p: list(p.map(rows, range(0, h, 64)))
    return out if k == 1 else cv2.resize(np.concatenate([out[:, -2:], out, out[:, :2]], 1), (W + 4 * k, H), interpolation=cv2.INTER_CUBIC)[:, 2*k:2*k+W]
class Spot:                                                            # okolica jednego miejsca: wycinek mapy i odległości w km na wschód i północ
    def __init__(s, shape, R, lat, lon, reach):
        H, W = shape; s.k = np.pi * R / H; y = (90 - lat) / 180 * H; dy = reach / s.k; s.rows = np.arange(max(int(y - dy), 0), min(int(y + dy) + 1, H)); la = np.radians(90 - (s.rows + .5) / H * 180); co = np.maximum(np.cos(la), .06)
        dx = min(reach / s.k / co.min(), W / 2 - 1); x = (lon + 180) % 360 / 360 * W; s.cols = np.arange(int(x - dx), int(x + dx) + 1); s.at = np.ix_(s.rows, s.cols % W)
        s.e = ((s.cols + .5 - x)[None, :] * s.k * co[:, None]).astype(np.float32); s.n = np.repeat((y - s.rows - .5)[:, None] * s.k, len(s.cols), 1).astype(np.float32); s.r = np.hypot(s.e, s.n); s.a = np.arctan2(s.n, s.e)
def wobble(rng, a, deep):                                              # nieregularny obrys: kilka fal po kącie
    v = np.ones_like(a)
    for k in range(2, 8): v += deep * rng.normal() / k ** .8 * np.cos(k * a + rng.uniform(0, 6.283))
    return np.clip(v, .45, 1.7)

def direction(f, u, v):                                                # u, v: 0..1 na ścianie sześcianu, jak Terrain::direction
    c = [None] * 3; a = f >> 1; c[a] = np.full(np.broadcast(u, v).shape, 1. if f & 1 else -1.); c[(a+1) % 3] = np.tan(np.pi / 4 * (2 * u - 1)) + 0 * v; c[(a+2) % 3] = np.tan(np.pi / 4 * (2 * v - 1)) + 0 * u
    return np.degrees(np.arctan2(c[2], np.hypot(c[0], c[1]))), np.degrees(np.arctan2(c[1], c[0]))
def face(m, f, low, exact=False):                                     # exact: OpenCV zaokrągla położenie do 1/32 piksela, co na bardzo stromych stokach widać jako prążki
    g = np.arange(-1, N + 2) / N; out = np.empty((N + 3, N + 3), np.int16); H, W = m.shape[0], m.shape[1] - 8
    for a in range(0, N + 3, 512):
        lat, lon = direction(f, g[None, :], g[a:a+512, None])
        if exact: out[a:a+512] = np.round(np.clip(map_coordinates(m, [np.clip((90 - lat) / 180 * H - .5, 0, H - 1), (lon + 180) / 360 * W - .5 + 4], order=3, prefilter=False, mode="nearest") + low, 5, 32000)); continue
        out[a:a+512] = np.round(np.clip(cv2.remap(m, ((lon + 180) / 360 * W - .5 + 4).astype(np.float32), np.clip((90 - lat) / 180 * H - .5, 0, H - 1).astype(np.float32), cv2.INTER_CUBIC, borderMode=cv2.BORDER_REPLICATE) + low, 5, 32000))
    return out
def save(name, magic, h, low, skin, exact=False):
    d = OUT / name; d.mkdir(parents=True, exist_ok=True); m = np.concatenate([h[:, -4:], h, h[:, :4]], 1)
    with ThreadPoolExecutor(6) as p: faces = list(p.map(lambda f: face(m, f, low, exact), range(6)))
    with open(d / "wysokosc.bin", "wb") as o: [o.write(f.tobytes()) for f in faces]
    (d / "barwa.bin").write_bytes(struct.pack("<4sII", magic, skin.shape[1], skin.shape[0]) + zlib.compress(np.ascontiguousarray(skin).tobytes(), 3)); print(f"{name}: wysokości {h.min():.0f} do {h.max():.0f} m, barwa {skin.shape}, {sum(x.stat().st_size for x in d.iterdir()) // 10**6} MB", flush=True)
def poles(a, rows):                                                    # bieguny, których sondy nie widziały ostro: mapa rozciąga tam piksel w promień, więc rozmywamy wzdłuż równoleżnika o tyle samo kilometrów, co w dół
    H, W = a.shape[:2]; f = np.arange(W // 2 + 1); tall = cv2.GaussianBlur(a, (1, 61), 1, sigmaY=9); a = a.copy()
    for k in range(rows * 3):
        t = 1 - k / (rows * 3); s = 9 * t * t / np.sin((k + .5) / H * np.pi); low = np.exp(-.5 * (2 * np.pi * f / W * s) ** 2); low = low if a.ndim == 2 else low[:, None]
        for y in (k, H - 1 - k): a[y] = a[y] * (1 - t) + tall[y] * t
        for y in (k, H - 1 - k): a[y] = np.fft.irfft(np.fft.rfft(a[y], axis=0) * low, W, axis=0)
    return a

def fill(hi, cells, amp, rng):                                         # przy samym biegunie rozmyte zdjęcie daje kręgi, więc drobne plamy są tam wymyślone
    H = hi.shape[0]; keep = smooth(84, 72, np.abs(90 - (np.arange(H, dtype=np.float32) + .5) / H * 180))[:, None]; return hi * keep + (1 - keep) * (cloud(rng, hi.shape, cells) + .6 * cloud(rng, hi.shape, cells * 3)) * amp

def io_moon(src):
    rng = np.random.default_rng(4); a = cv2.imread(str(src / "io.tif"), cv2.IMREAD_COLOR); assert a.shape == (5723, 11445, 3), a.shape; a = cv2.resize(a, (8192, 4096), interpolation=cv2.INTER_AREA)[..., ::-1].astype(np.float32); a = poles(a, 150)
    lum = a @ np.float32([.30, .59, .11]); calm = cv2.GaussianBlur(lum, (0, 0), 22); h = np.zeros_like(lum); heat = np.zeros_like(lum)
    for cells, amp in ((24, 260), (90, 130), (340, 55)): h += cloud(rng, h.shape, cells) * amp
    rock = cloud(rng, h.shape, 420) * .5 + cloud(rng, h.shape, 1100) * .3; dark = np.clip((calm - lum) / np.maximum(calm, 1) * 2.4, 0, 1)
    for name, kind, la, lo, D in names(src / "io.zip"):
        if kind == "Mons":
            top = PEAKS.get(name, 3500 + 5000 * rng.random()); size = np.clip(D / 2, 22, 95 if top > 9000 else 70); s = Spot(h.shape, R_IO, la, lo, size * 1.9); d = s.r / (size * wobble(rng, s.a, .17)); t = rng.uniform(0, 6.283); lean = (s.e * np.cos(t) + s.n * np.sin(t)) / size
            block = np.clip((1.05 - d) / .30, 0, 1); body = smooth(0, 1, block) * np.clip(.62 + .38 * lean, .22, 1.) * (1 + .55 * rock[s.at] * block); crest = smooth(.42, .0, np.abs(lean - .55 + .25 * rock[s.at])) * smooth(1.05, .5, d); q = np.maximum(body * .62 + crest * .42, 0); h[s.at] += top * q / max(q.max(), 1e-3)   # przechylony blok skorupy: stroma krawędź po jednej stronie, długi stok po drugiej
        elif kind in ("Mensa", "Tholus"): s = Spot(h.shape, R_IO, la, lo, max(D, 20) * .9); h[s.at] += 1400 * smooth(1.05, .8 if kind == "Mensa" else .1, s.r / (max(D, 20) / 2 * wobble(rng, s.a, .16)))
    base = cv2.GaussianBlur(h, (0, 0), 6)
    for name, kind, la, lo, D in names(src / "io.zip"):
        act = HOT.get(name, 0.)
        if kind == "Patera":
            D = np.clip(D, 9, 240); s = Spot(h.shape, R_IO, la, lo, D * .95); d = s.r / (D / 2 * wobble(rng, s.a, .13)); ink = cv2.GaussianBlur(dark, (0, 0), 1.2)[s.at]; edge = 3.2 / (D / 2); inside = smooth(1 + edge, 1 - edge, d - .25 * (ink - .4) * (d > .75)); deep = 900 if name == "Loki Patera" else np.clip(400 + 14 * D, 500, 2000) * (.7 + .6 * rng.random())
            floor = base[s.at][s.r.shape[0] // 2, s.r.shape[1] // 2] - deep; h[s.at] = h[s.at] * (1 - inside) + floor * inside; act = act or .10 + .45 * rng.random() ** 2; heat[s.at] = np.maximum(heat[s.at], act * inside * np.clip(ink * 1.5 + (.12 if D < 60 else 0), 0, 1))
        elif act: s = Spot(h.shape, R_IO, la, lo, 160); heat[s.at] = np.maximum(heat[s.at], act * dark[s.at] * smooth(150, 40, s.r))   # czarne, świeże potoki wokół czynnych wylotów
    grey = a.mean(2, keepdims=True); a = np.clip(grey + (a - grey) * .82, 0, 255) * np.float32([1.10, 1.08, 1.02]) * 1.12; save("io", b"IOBA", h, LOW_IO, np.concatenate([np.clip(a, 0, 255), np.clip(heat, 0, 1)[..., None] * 255], 2).round().astype(np.uint8))

def europa(src):
    rng = np.random.default_rng(5); a = cv2.imread(str(src / "europa.tif"), cv2.IMREAD_GRAYSCALE); assert a.shape == (9816, 19631), a.shape; a = cv2.resize(a, (12288, 6144), interpolation=cv2.INTER_AREA).astype(np.float32); a = np.roll(a, 6144, 1)   # u źródła środkiem jest 180. południk
    ok = cv2.erode((a > 6).astype(np.uint8), np.ones((9, 9))).astype(np.float32); ok[:110] = 0; ok[:, 6136:6152] = 0; soft = lambda q, s: cv2.resize(cv2.GaussianBlur(cv2.resize(q, (1536, 768), interpolation=cv2.INTER_AREA), (0, 0), s), (12288, 6144), interpolation=cv2.INTER_LINEAR)
    full = np.maximum(soft(ok, 5), 1e-3); low = soft(a * ok, 5) / full; hi = (a - low) * ok; dev = np.sqrt(np.maximum(soft(hi * hi, 5) / full, 1)); hi = hi / (dev + 5) * np.minimum(dev + 3, 14)   # kawałki mozaiki mają różny kontrast; tu wyrównany
    wide = soft(ok * a, 24) / np.maximum(soft(ok, 24), 1e-3); low = low * np.clip(full * 1.2, 0, 1) + wide * (1 - np.clip(full * 1.2, 0, 1)); lat = np.abs(90 - (np.arange(6144, dtype=np.float32) + .5) / 6144 * 180)[:, None]; seen = smooth(.55, .97, full) * ok; rich = seen * smooth(3, 8, dev / (dev + 5) * np.minimum(dev + 3, 14)) * smooth(85, 74, lat)   # rich: gdzie zdjęcia są dość ostre, żeby pokazać grzbiety; gdzie indziej je wymyślamy
    made = (.30 - np.abs(cloud(rng, a.shape, 500))) * 20 + (.30 - np.abs(cloud(rng, a.shape, 1300))) * 16; hi = hi * seen; hi = poles(hi, 170) + made * (1 - rich); a = poles(low, 170) + hi
    line = np.clip(-cv2.GaussianBlur(hi, (0, 0), 1.1) / 14, -.6, 1); h = cloud(rng, a.shape, 60) * 120 + cloud(rng, a.shape, 300) * 60 + line * 130; stain = np.clip((150 - low) / 60, 0, 1) * .7 + np.clip(line, 0, 1) * .45
    for name, kind, la, lo, D in names(src / "europa.zip"):
        if kind == "Crater" or kind == "Large ringed feature":
            s = Spot(h.shape, R_EU, la, lo, D * 1.3); d = s.r / (D / 2); big = kind != "Crater"; h[s.at] += (-250 if big else -min(90 * D ** .5, 600)) * smooth(1.05, .75, d) + (120 if big else 250) * np.exp(-((d - 1.05) / .12) ** 2) + (0 if big else 350) * np.exp(-(d / .16) ** 2)
            if big: h[s.at] += 90 * np.cos(d * 22) * smooth(1.9, .5, d) * smooth(.3, .6, d)
        elif kind in ("Chaos", "Macula"):                              # potrzaskany lód: kry po kilka km, każda na innej wysokości i przechylona
            s = Spot(h.shape, R_EU, la, lo, D * .8); inside = smooth(1.1, .85, s.r / (D / 2 * wobble(rng, s.a, .15))); n = min(int((D / 5.5) ** 2 * 1.6) + 12, 1500); px, py = rng.uniform(-D * .8, D * .8, (2, n)); best = np.full(s.r.shape, 1e9, np.float32); next2 = best.copy(); who = np.zeros(s.r.shape, np.int32)
            for i in range(n):
                q = np.hypot(s.e - px[i], s.n - py[i]); near = q < best; next2 = np.where(near, best, np.minimum(next2, q)); who[near] = i; best = np.minimum(best, q)
            lift = rng.uniform(-60, 190, n); tx, ty = rng.normal(0, 22, (2, n)); crack = smooth(.3, 2.6, next2 - best); raft = (lift[who] + tx[who] * (s.e - px[who]) + ty[who] * (s.n - py[who])) * crack - 170 * (1 - crack); h[s.at] = h[s.at] * (1 - inside) + (raft - 60) * inside; stain[s.at] = np.maximum(stain[s.at], inside * (.35 + .5 * (1 - crack)))
    save("europa", b"EUBA", h, LOW_EU, np.stack([np.clip(a, 0, 255), np.clip(cv2.GaussianBlur(stain, (0, 0), .8), 0, 1) * 255], -1).round().astype(np.uint8))

def level(a, W=8192):                                                  # mozaika z 180. południkiem pośrodku -> 0. pośrodku; kawałki o różnej jasności i kontraście wyrównane, dziury wypełnione
    a = np.roll(cv2.resize(a, (W, W // 2), interpolation=cv2.INTER_AREA).astype(np.float32), W // 2, 1); ok = cv2.erode((a > 5).astype(np.uint8), np.ones((9, 9))).astype(np.float32); ok[:, W//2-6:W//2+6] = 0
    soft = lambda q, s: cv2.resize(cv2.GaussianBlur(cv2.resize(q, (W // 8, W // 16), interpolation=cv2.INTER_AREA), (0, 0), s), (W, W // 2), interpolation=cv2.INTER_LINEAR); full = np.maximum(soft(ok, 4), 1e-3); wide = soft(a * ok, 40) / np.maximum(soft(ok, 40), 1e-3)
    k = np.clip(full * 1.3 - .15, 0, 1); low = soft(a * ok, 4) / full * k + wide * (1 - k); hi = (a - low) * ok; return low, hi, ok
def crater(h, R, la, lo, D, fresh, rng):                               # w lodzie kratery są płytkie; większe mają pośrodku wzgórze, a bardzo duże spłaszczyły się z wiekiem
    s = Spot(h.shape, R, la, lo, D * .85 + 4); d = s.r / (D / 2 * wobble(rng, s.a, .045)); deep = 900 * min((D / 20) ** .45, 1.35) * (.35 + .65 * fresh) * (1 if D < 120 else .45)
    q = -deep * smooth(1.02, .62, d) + deep * .30 * np.exp(-((d - 1.04) / .13) ** 2) + (deep * .55 * np.exp(-(d / .17) ** 2) if D > 24 else 0); w = smooth(1.75, 1.2, d); h[s.at] = h[s.at] * (1 - .8 * smooth(1.05, .8, d)) + q * w
def spots(hi, n, least):                                               # jasne punkty mapy: tam naprawdę są świeże kratery
    g = cv2.GaussianBlur(hi, (0, 0), 2.) - cv2.GaussianBlur(hi, (0, 0), 6.); H, W = g.shape; g *= np.sqrt(np.maximum(np.cos(np.radians(90 - (np.arange(H) + .5) / H * 180)), 0))[:, None]; g[:H//24] = g[-H//24:] = 0
    y, x = np.nonzero((g == cv2.dilate(g, np.ones((9, 9)))) & (g > least)); o = np.argsort(-g[y, x])[:n]; return [(90 - (y[i] + .5) / H * 180, (x[i] + .5) / W * 360 - 180, g[y[i], x[i]]) for i in o]
def scatter(rng, n): return np.degrees(np.arcsin(rng.uniform(-1, 1, n))), rng.uniform(-180, 180, n)

def ganymede(src):
    rng = np.random.default_rng(6); c = cv2.imread(str(src / "ganymede.tif"), cv2.IMREAD_COLOR); assert c.shape == (5760, 11520, 3), c.shape; low, hi, ok = level(cv2.cvtColor(c, cv2.COLOR_BGR2GRAY)); H, W = low.shape; hi = fill(poles(hi, 110), 400, 9, rng)
    lum = poles(low, 110) + hi; mean = cv2.GaussianBlur(lum, (0, 0), 5); ice = smooth(98, 128, mean + 10 * cloud(rng, lum.shape, 500)); h = cloud(rng, lum.shape, 40) * 260 + cloud(rng, lum.shape, 200) * 120 - 250 * (1 - ice)
    # Bruzdy: jasny lód pocięty na setki pól, w każdym równoległe grzbiety w innym kierunku.
    la, lo = scatter(rng, 1500); ball = lambda la, lo: np.stack([np.cos(np.radians(la)) * np.cos(np.radians(lo)), np.cos(np.radians(la)) * np.sin(np.radians(lo)), np.sin(np.radians(la)) + 0 * np.radians(lo)], -1).astype(np.float32); mid = ball(la, lo)
    P = ball(90 - (np.arange(H)[:, None] + .5) / H * 180, (np.arange(W)[None] + .5) / W * 360 - 180); bend = np.stack([cloud(rng, lum.shape, 130) for _ in range(3)], -1) * .028   # podział i kierunki liczone na kuli, więc biegun niczym się nie wyróżnia
    f = cKDTree(mid).query(P + bend, workers=-1)[1]; t, gap, amp = rng.uniform(0, np.pi, len(la)).astype(np.float32), rng.uniform(8, 15, len(la)).astype(np.float32), rng.uniform(300, 700, len(la)).astype(np.float32)
    east = np.cross([0, 0, 1], mid); east /= np.linalg.norm(east, axis=1)[:, None]; way = (east * np.cos(t)[:, None] + np.cross(mid, east) * np.sin(t)[:, None]).astype(np.float32); u = (np.einsum("ijk,ijk->ij", P, way[f]) * R_GA + 3.2 * cloud(rng, lum.shape, 420) + 9 * cloud(rng, lum.shape, 110)) / gap[f]; saw = 1 - 2 * np.abs(u - np.round(u)); groove = ice * amp[f] * (.12 + .88 * smooth(-.55, .55, cloud(rng, lum.shape, 90) + .6 * cloud(rng, lum.shape, 300))) * (saw ** 1.4 * .75 + .25 * np.cos(u * 14.1 + 1)); h += cv2.GaussianBlur(groove.astype(np.float32), (0, 0), .7) - 90 * ice; del P, bend, u, saw
    for a in range(11):                                                # stare, ciemne pustkowia mają łukowate bruzdy po dawnym olbrzymim uderzeniu
        s = Spot(h.shape, R_GA, -18, 170 + 0 * a, 5200); k = np.abs(s.r + 60 * np.sin(s.a * 5) - (1500 + 260 * a)); h[s.at] -= 330 * (1 - ice[s.at]) * smooth(26, 6, k) * smooth(-.2, .4, np.sin(s.a * 9 + a * 2.1))
    for la1, lo1, g in spots(hi, 1500, 6): crater(h, R_GA, la1, lo1, 9 + 26 * rng.random() ** 2.5 + min(g, 30) * .3, 1, rng)
    for la1, lo1 in zip(*scatter(rng, 1700)): crater(h, R_GA, la1, lo1, 9 + 40 * rng.random() ** 4, .45 * rng.random(), rng)
    for name, kind, la1, lo1, D in names(src / "ganymede.zip"):
        if kind == "Crater": crater(h, R_GA, la1, lo1, np.clip(D, 8, 190), .85, rng)
    k = lum / 255; small = cv2.resize(c, (W // 8, H // 8), interpolation=cv2.INTER_AREA)[..., ::-1].astype(np.float32) + 1; own = small / small.mean(2, keepdims=True); own = np.roll(own, W // 16, 1); own = cv2.resize(cv2.GaussianBlur(own, (0, 0), 6), (W, H), interpolation=cv2.INTER_LINEAR)
    tint = np.float32([1.14, .99, .84]) * (1 - ice[..., None]) + np.float32([1.02, 1.0, .985]) * ice[..., None]; rgb = np.clip(k[..., None] ** 1.12 * 1.22 * tint * (own ** .22), 0, 1); save("ganymede", b"GABA", h, LOW_GK, np.concatenate([rgb, ice[..., None]], 2).__mul__(255).round().astype(np.uint8))

def callisto(src):
    rng = np.random.default_rng(7); a = cv2.imread(str(src / "callisto.tif"), cv2.IMREAD_GRAYSCALE); assert a.shape == (7569, 15138), a.shape; low, hi, ok = level(a); hi = fill(poles(hi + (1 - ok) * cloud(rng, low.shape, 1500) * 9, 110), 500, 7, rng); low = low * .55 + low.mean() * .45; lum = poles(low, 110) + hi
    h = cloud(rng, lum.shape, 40) * 420 + cloud(rng, lum.shape, 220) * 200
    for la1, lo1 in zip(*scatter(rng, 7500)): crater(h, R_KA, la1, lo1, 8 + 60 * rng.random() ** 4.5, .35 + .5 * rng.random(), rng)
    for la1, lo1, first, last, gap in ((14.7, 304., 340, 1900, 62), (32.2, 220.1, 190, 850, 48)):   # Valhalla i Asgard: dziesiątki pierścieni po uderzeniach, które przebiły lodową skorupę
        s = Spot(h.shape, R_KA, la1, lo1, last * 1.1); r = s.r + 26 * np.sin(s.a * 7 + 1) + 15 * np.sin(s.a * 17) + 30 * cloud(rng, h.shape, 160)[s.at]; u = r / gap; f = u - np.floor(u); on = smooth(first * .8, first * 1.2, r) * smooth(last, last * .6, r) * smooth(-.75, .1, np.sin(s.a * 4 + np.floor(u) * 1.9) + .4 * np.sin(s.a * 11 + np.floor(u) * 4.1))
        h[s.at] = h[s.at] * (1 - .75 * smooth(first * 1.1, first * .7, r)) + on * (620 * smooth(0, .16, f) * smooth(.62, .16, f) - 260 * smooth(.7, .85, f) * smooth(1, .9, f)); lum[s.at] += 16 * smooth(first * 1.25, first * .7, r) + 9 * on * smooth(.05, .16, f) * smooth(.4, .2, f)
    for la1, lo1, g in spots(hi, 3200, 7): crater(h, R_KA, la1, lo1, 8 + 24 * rng.random() ** 2.5 + min(g, 40) * .25, 1, rng)
    for name, kind, la1, lo1, D in names(src / "callisto.zip"):
        if kind == "Crater": crater(h, R_KA, la1, lo1, np.clip(D, 8, 210), .8, rng)
    k = lum / lum.mean() * .40; fresh = smooth(.50, .95, k); save("callisto", b"KABA", h, LOW_GK, (np.stack([np.clip(k, 0, 1), fresh], -1) * 255).round().astype(np.uint8))

if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(sys.argv[sys.argv.index("--zrodla") + 1]) if "--zrodla" in sys.argv else Path(tmp); need = [n for n in SRC if not (src / n).exists()]
        with ThreadPoolExecutor(4) as p: list(p.map(lambda n: subprocess.run(CURL + ["-o", str(src / n), SRC[n]], check=True), need))
        with ProcessPoolExecutor(2) as p: [j.result() for j in [p.submit(f, src) for f in (io_moon, europa, ganymede, callisto) if "--tylko" not in sys.argv or sys.argv[sys.argv.index("--tylko") + 1] in f.__name__]]
