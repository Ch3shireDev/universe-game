#!/usr/bin/env python3
"""Merkury, Wenus, Ceres, Enceladus, Tytan, Tryton, Uran i Neptun -> assets/<nazwa>: wysokosc.bin (światy z gruntem), barwa.bin, pierscienie.bin

Zmierzone: wysokości Merkurego (MESSENGER, 665 m), Wenus (radar Magellan, 4,6 km, z dziurami) i Ceres (Dawn, 140 m); mozaiki USGS, domena publiczna. Uran 2025 i Neptun 2026: mapy Hubble'a z programu OPAL (doi:10.17909/T9G593).
Odtworzone: wysokości Enceladusa, Tytana i Trytona (jest tylko obraz), brzegi jezior Tytana (z ciemnych plam mapy i spisu nazw IAU), dziury w mapach, północ Trytona, której Voyager nie widział. Pierścienie Urana i Neptuna: promienie i szerokości z tablic NASA.
Pobiera ok. 2,5 GB, zostawia ok. 1,5 GB. Uruchom: python3 -P tools/fetch_planets.py [--zrodla KATALOG] [--tylko nazwa]   (wymaga: numpy, scipy, opencv-python)
"""
import os, struct, subprocess, sys, tempfile, zlib
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from fetch_pluto import extend, far, grid, seam, shrink, tone
from fetch_galilean import CURL, MAPS, NAMES, OUT, Spot, cloud, crater, cv2, fill, names, np, poles, save, scatter, smooth, spots, wobble

OPAL = "https://archive.stsci.edu/hlsps/opal/cycle33/%s/hlsp_opal_hst_wfc3-uvis_%s_v1_globalmap.tif"
SRC = {"mercury_dem.tif": MAPS + "Mercury_Messenger_USGS_DEM_Global_665m_v2.tif", "mercury.tif": MAPS + "Mercury_MESSENGER_MDIS_Basemap_MD3Color_Mosaic_Global_665m.tif", "venus_dem.tif": MAPS + "Venus_Magellan_Topography_Global_4641m_v02.tif", "venus.tif": MAPS + "Venus_Magellan_C3-MDIR_Global_Mosaic_2025m.tif",
       "titan.tif": MAPS + "Titan_ISS_P19658_Mosaic_Global_4km.tif", "enceladus.tif": MAPS + "Enceladus_Cassini_mosaic_global_110m.tif", "triton.tif": MAPS + "Triton_Voyager2_ClrMosaic_GlobalFill_600m.tif", "ceres_dem.tif": MAPS + "Ceres_Dawn_FC_HAMO_DTM_DLR_Global_60ppd_Oct2016.tif", "ceres.tif": MAPS + "Ceres_Dawn_FC_DLR_global_20ppd_Oct2015.tif",
       "enceladus.zip": NAMES + "ENCELADUS_nomenclature_center_pts.zip", "titan.zip": NAMES + "TITAN_nomenclature_center_pts.zip", "uran.tif": OPAL % ("uranus", "uranus-2025a_f657n-f547m-f467m"), "neptun.tif": OPAL % ("neptune", "neptune-2026a_f467m-f547m-f657n")}
# Promień w km i ile metrów pod umownym zerem leży kula odniesienia; te same liczby co w src/world.hpp
R = {"mercury": 2439.4, "venus": 6051., "ceres": 470., "enceladus": 252.1, "titan": 2574.7, "triton": 1353.4}; LOW = {"mercury": 6000, "venus": 4000, "ceres": 9000, "enceladus": 3000, "titan": 2500, "triton": 2500}

def read(src, name, flag=cv2.IMREAD_UNCHANGED): a = cv2.imread(str(src / name), flag); assert a is not None, name; return a
def look(src, name, rgb): cv2.imwrite(str(src / f"p_{name}.png"), cv2.resize(np.clip(rgb, 0, 255).astype(np.uint8)[..., :3][..., ::-1] if rgb.ndim == 3 else np.clip(rgb, 0, 255).astype(np.uint8), (1440, 720), interpolation=cv2.INTER_AREA))
def pack(*c): return np.stack([np.clip(q, 0, 255) for q in c], -1).round().astype(np.uint8)
def bumps(rng, shape, amps): return sum(cloud(rng, shape, c) * a for c, a in amps)

def mercury(src):
    rng = np.random.default_rng(13); W, H = 8192, 4096; d = read(src, "mercury_dem.tif").astype(np.float32);  # półmetry, pośrodku 180. południk
    h = np.roll(cv2.resize(d, (W, H), interpolation=cv2.INTER_AREA), W // 2, 1) * .5; a = read(src, "mercury.tif")[..., ::-1]; ok = a.sum(2) > 6; a = np.stack([shrink(a[..., c], ok, W)[0] for c in range(3)], -1); ok = cv2.resize(ok.astype(np.float32), (W, H), interpolation=cv2.INTER_AREA) > .9
    lat, lon = grid(H, W); k = seam(ok, 40)[..., None]; soft = np.stack([extend(a[..., c], ok) for c in range(3)], -1); a = a * k + (soft * .5 + 55) * (1 - k); a = np.stack([poles(a[..., c], 60) for c in range(3)], -1); lum = a @ np.float32([.4, .4, .2]); own = a / np.maximum(lum[..., None], 4)
    g = 78 + 98 * np.tanh((lum - 82) / 85); rgb = g[..., None] * (1 + (np.clip(own, .4, 1.8) - 1) * .16) * np.float32([1.06, .99, .93]); fresh = smooth(150, 235, lum); blue = np.clip((own[..., 2] - own[..., 0]) * 1.2, 0, 1) * smooth(120, 200, lum)   # blue: jasne, niebieskawe zagłębienia (hollows), z których coś się ulatnia
    save("mercury", b"MEBA", h, LOW["mercury"], pack(rgb[..., 0], rgb[..., 1], rgb[..., 2], np.maximum(fresh * .6, blue) * 255), True); look(src, "mercury", rgb)

def ceres(src):
    rng = np.random.default_rng(20); W, H = 8192, 4096; d = read(src, "ceres_dem.tif").astype(np.float32); d[d < -32000] = -26500; d = np.roll(cv2.resize(d, (W, H), interpolation=cv2.INTER_AREA), W // 2, 1); lat, lon = grid(H, W); la = np.radians(lat); r = 482.0 * 446.0 / np.hypot(446.0 * np.cos(la), 482.0 * np.sin(la)); h = d - (r - 470.) * 1000   # wysokości podano od kuli 470 km, a Ceres jest spłaszczona
    h = h - np.median(h); a = np.roll(cv2.resize(read(src, "ceres.tif", cv2.IMREAD_GRAYSCALE), (W, H), interpolation=cv2.INTER_CUBIC), W // 2, 1).astype(np.float32); ok = cv2.erode((a > 4).astype(np.uint8), np.ones((9, 9))) > 0; k2 = seam(ok, 40); a = np.where(ok, a, 0) * k2 + (extend(a, ok) + 6 * cloud(rng, (H, W), 700)) * (1 - k2); a = poles(a, 90); wide = cv2.GaussianBlur(a, (0, 0), 90); k = np.clip(a / np.maximum(wide, 20), .5, 2.2); salt = np.zeros_like(h)
    for la1, lo1, D, s in ((19.62, 239.57, 13, 1.), (20.3, 242.1, 7, .8), (20.0, 241.6, 5, .7), (19.4, 242.6, 5, .6), (42.2, 359.6, 9, .35), (5.8, 10.8, 30, .22)):   # Cerealia i Vinalia Faculae: sole z podziemnej solanki, Oxo i Haulani: świeży lód i rumosz
        q = Spot(h.shape, R["ceres"], la1, lo1, D * 1.6); v = smooth(1., .35, q.r / (D / 2 * wobble(rng, q.a, .20))) * np.clip(.8 + .5 * cloud(rng, h.shape, 1400)[q.at], .2, 1.2); salt[q.at] = np.maximum(salt[q.at], v * s)
    g = 92 * k ** .8; rgb = g[..., None] * np.float32([1.03, 1., .97]); save("ceres", b"CEBA", h, LOW["ceres"], pack(rgb[..., 0], rgb[..., 1], rgb[..., 2], salt * 255), True); look(src, "ceres", rgb + salt[..., None] * 160)

def enceladus(src):
    rng = np.random.default_rng(18); W, H = 8192, 4096; a = cv2.resize(read(src, "enceladus.tif", cv2.IMREAD_GRAYSCALE), (W, H), interpolation=cv2.INTER_AREA).astype(np.float32); low = cv2.GaussianBlur(a, (0, 0), 24); hi = poles(a - low, 40); lat, lon = grid(H, W); calm = smooth(88, 82.5, np.abs(lat)); hi = hi * calm + (1 - calm) * np.clip((.22 - np.abs(cloud(rng, (H, W), 420) + .35 * cloud(rng, (H, W), 1100))) * 150, -45, 45)   # na samym biegunie mapa daje kręgi
    h = bumps(rng, (H, W), ((10, 420), (40, 190), (160, 70))) + np.clip(hi, -70, 70) * 5.5; wet = np.zeros((H, W), np.float32)
    # Tygrysie pasy: cztery równoległe szczeliny przy biegunie południowym, ok. 130 km długości, 2 km szerokości i 500 m głębokości. Rzut na płaszczyznę bieguna, w km.
    P = np.radians(lon); q = (90 + lat) * np.pi / 180 * R["enceladus"]; x, y = (q * np.cos(P)).astype(np.float32), (q * np.sin(P)).astype(np.float32); near = (lat < -58) * np.ones_like(x); S = [(-80.59, 74.13), (-86.91, 129.46), (-81.62, 205.52), (-75.63, 222.44)]; c = np.array([((90 + la) * np.pi / 180 * R["enceladus"] * np.cos(np.radians(lo)), (90 + la) * np.pi / 180 * R["enceladus"] * np.sin(np.radians(lo))) for la, lo in S]); m = c - c.mean(0); across = np.linalg.svd(m)[2][0]; along = np.array([-across[1], across[0]]); print("enceladus: kierunek pasów", np.degrees(np.arctan2(along[1], along[0])).round(1), "stopni")
    for i, (cx, cy) in enumerate(c):
        u = (x - cx) * along[0] + (y - cy) * along[1]; v = (x - cx) * across[0] + (y - cy) * across[1]; v = v + 3.2 * np.sin(u / 17 + i * 2) + 1.3 * np.sin(u / 6.1 + i); end = smooth(74, 56, np.abs(u)); w = end * near; h += w * (-520 * np.exp(-(v / 1.15) ** 2) + 170 * np.exp(-((np.abs(v) - 2.5) / 1.2) ** 2)); wet = np.maximum(wet, w * np.exp(-(v / 2.2) ** 2))
    for la1, lo1 in zip(*scatter(rng, 700)):
        if la1 > -20 and rng.random() < .3 + .7 * (la1 > 20): crater(h, R["enceladus"], la1, lo1, 2.5 + 14 * rng.random() ** 4, .4 + .5 * rng.random(), rng)
    g = 238 + np.clip(hi, -60, 60) * .22 + 5 * cloud(rng, (H, W), 60); save("enceladus", b"ENBA", h, LOW["enceladus"], pack(g, wet * 255), True); look(src, "enceladus", 128 + (h - cv2.GaussianBlur(h, (0, 0), 20)) * .2); (src / "pasy.txt").write_text("\n".join(f"{la} {lo}" for la, lo in S))

def triton(src):
    rng = np.random.default_rng(19); W, H = 8192, 4096; a = read(src, "triton.tif")[..., ::-1]; ok = a.sum(2) > 6; a = np.stack([shrink(a[..., c], ok, W)[0] for c in range(3)], -1); ok = cv2.erode((cv2.resize(ok.astype(np.float32), (W, H), interpolation=cv2.INTER_AREA) > .97).astype(np.uint8), np.ones((9, 9))) > 0; k = seam(ok, 120)[..., None]; lat, lon = grid(H, W)
    soft = np.stack([extend(a[..., c], ok) for c in range(3)], -1); lum = a @ np.float32([.35, .45, .2]); low = cv2.GaussianBlur(np.where(ok, lum, soft @ np.float32([.35, .45, .2])), (0, 0), 20); hi = np.where(ok, lum - low, 0) * k[..., 0]; n = bumps(rng, (H, W), ((60, .5), (240, .3), (900, .2)))
    own = a / np.maximum(lum[..., None], 8); own = cv2.GaussianBlur(np.where(ok[..., None], own, 1.), (0, 0), 14); guess = 150 + 26 * n; g = low * k[..., 0] + guess * (1 - k[..., 0]) + np.clip(hi, -60, 60); g = 150 + (g - 135) * .62; rgb = g[..., None] * (1 + (own - 1) * .17 * k) * np.float32([1.06, .985, .955]); south = smooth(8, -20, lat + 9 * n)[..., None]; rgb = rgb * (1 - south) + (rgb * .5 + np.float32([232, 214, 206]) * .5) * south   # różowawa czapa z azotu i metanu
    # „Skóra kantalupy”: ciasno upakowane niecki po 30-40 km, na zachodniej półkuli. Drobne jest z obrazu, reszta odtworzona; Tryton jest prawie gładki, różnice rzadko przekraczają kilometr.
    rough = smooth(-12, 12, lat + 8 * n) * smooth(70, 40, np.abs((lon + 38 + 180) % 360 - 180)); pit = np.abs(cloud(rng, (H, W), 120)); h = bumps(rng, (H, W), ((12, 230), (50, 110), (260, 40))) + np.clip(hi, -60, 60) * 5.2 + rough * (260 * smooth(.02, .30, pit) - 190)
    for la1, lo1, D in ((26., 24.5, 95), (17., 28.5, 85), (28., 24., 170), (34., 14.5, 160)): q = Spot(h.shape, R["triton"], la1, lo1, D * .8); v = q.r / (D / 2 * wobble(rng, q.a, .10)); s = smooth(1.05, .86, v); h[q.at] = h[q.at] * (1 - s) - 230 * s + 190 * np.exp(-((v - 1.06) / .07) ** 2)   # Ruach i Tuonela: zamarznięte jeziora lodowych wulkanów
    save("triton", b"TRBA", h, LOW["triton"], pack(rgb[..., 0], rgb[..., 1], rgb[..., 2], south[..., 0] * 255), True); look(src, "triton", rgb)

def venus(src):
    rng = np.random.default_rng(14); W, H = 8192, 4096; d = read(src, "venus_dem.tif").astype(np.float32); ok = d > -30000; ok = cv2.erode(ok.astype(np.uint8), np.ones((5, 5))) > 0; lat, lon = grid(H, W); base = extend(np.where(ok, d, 0), ok); k = smooth(0, 1, seam(ok, 14)); h = np.where(ok, d, base) * k + (cv2.GaussianBlur(base, (0, 0), 6) + bumps(rng, (H, W), ((60, 160), (260, 70)))) * (1 - k); h = poles(h, 60)
    a = read(src, "venus.tif", cv2.IMREAD_GRAYSCALE); a, oa = shrink(a, a > 0, W); oa = cv2.erode(oa.astype(np.uint8), np.ones((5, 5))) > 0; ka = seam(oa, 12); soft = extend(a, oa); a = np.where(oa, a, soft) * ka + (soft + 12 * cloud(rng, (H, W), 500)) * (1 - ka); a = poles(a, 80); low = cv2.GaussianBlur(a, (0, 0), 60); rough = np.clip((a - low) / 70 + .5 + (low - 126) / 160, 0, 1)   # radar: jasne znaczy szorstkie (świeża lawa, tessery), ciemne gładkie
    frost = smooth(3300, 4300, h + 500 * cloud(rng, (H, W), 200)); save("venus", b"VEBA", h, LOW["venus"], pack(rough * 255, frost * 255), True); look(src, "venus", rough * 200 + frost * 55)   # frost: metaliczny szron na szczytach

def titan(src):
    rng = np.random.default_rng(17); W, H = 8192, 4096; a = np.roll(read(src, "titan.tif", cv2.IMREAD_GRAYSCALE), 2020, 1); a = cv2.resize(a, (W, H), interpolation=cv2.INTER_CUBIC).astype(np.float32); a = poles(a, 60); lat, lon = grid(H, W); a = cv2.GaussianBlur(a, (0, 0), 2.5); n = bumps(rng, (H, W), ((40, .45), (150, .30), (600, .18), (1900, .10)))   # u źródła środkiem jest 180. południk
    lake = np.zeros((H, W), np.float32)
    for name, kind, la1, lo1, D in names(src / "titan.zip"):
        if kind not in ("Mare", "Lacus"): continue
        q = Spot((H, W), R["titan"], la1, lo1, max(D, 14) * .75); wide = max(D, 14) / 2 * wobble(rng, q.a, .20 if D < 200 else .26) * (.80 if D > 300 else .9); v = q.r / wide + .34 * n[q.at] * (1 if D > 60 else .5); lake[q.at] = np.maximum(lake[q.at], smooth(1.03, .97, v))
    dunes = smooth(118, 80, a) * smooth(33, 24, np.abs(lat)) * (1 - lake); h = bumps(rng, (H, W), ((12, 170), (60, 110), (250, 60))) + (a - 120) * 1.6
    for name, kind, la1, lo1, D in names(src / "titan.zip"):
        if kind == "Mons": q = Spot((H, W), R["titan"], la1, lo1, max(D, 40) * .8); h[q.at] += (1450 if "Doom" in name or "Mithrim" in name else 800) * smooth(1., .1, np.hypot(q.e / 2.2, q.n) / (max(D, 40) * .18)) * np.clip(.7 + n[q.at], .2, 1.3)
        if kind == "Crater" and D > 20: crater(h, R["titan"], la1, lo1, D, .7, rng)
    shore = smooth(0, 1, cv2.GaussianBlur(lake, (0, 0), 9)); h = h * (1 - shore * .92) - 420 * shore; h = np.where(lake > .5, -520., np.maximum(h, -500 + 60 * (1 - lake)))   # tafla leży na -500 m, dno płytko pod nią
    g = np.clip(a, 30, 220); save("titan", b"TIBA", h, LOW["titan"], pack(g, lake * 255, dunes * 255, np.zeros_like(g)), True); look(src, "titan", np.stack([g * .9, g * .6, g * .3 + lake * 200], -1))

def ice(src, name, magic, out, tint, gaps):                             # lodowe olbrzymy: pasy i obłoki z mapy Hubble'a, odcień według pomiarów (Irwin i in. 2024: oba są blade, zielonkawoniebieskie)
    a = read(src, name)[..., ::-1].astype(np.float32); H, W = a.shape[:2]; lat = 90 - (np.arange(H) + .5) / H * 180; edge = np.abs(np.diff(a, axis=1, append=a[:, :1])).max(2); good = (lat > gaps[0]) & (lat < gaps[1]); lum = a @ np.float32([.35, .45, .2]); ring = np.median(lum, 1); ring = np.interp(np.arange(H), np.flatnonzero(good), ring[good]); ring = np.convolve(np.pad(ring, 6, "edge"), np.hanning(13) / np.hanning(13).sum(), "valid")
    dev = np.where(good[:, None], lum - ring[:, None], 0); dev = np.where(np.abs(dev) < 2.5, dev * .4, dev); fade = np.interp(lat, [gaps[0], gaps[0] + 12, gaps[1] - 12, gaps[1]], [0, 1, 1, 0])[:, None]; k = (ring / ring.mean())[:, None] ** .7 * (1 + dev / ring.mean() * 1.1 * fade); white = np.clip(dev / 60, 0, 1) * fade; cap = tint(lat)
    rgb = cap[:, None] * k[..., None]; rgb = rgb * (1 - white[..., None]) + np.float32([238, 244, 246]) * white[..., None]; rgb = cv2.resize(rgb.astype(np.float32), (2048, 1024), interpolation=cv2.INTER_CUBIC); rgb = np.ascontiguousarray(np.clip(rgb, 0, 255).round().astype(np.uint8)); d = OUT / out; d.mkdir(parents=True, exist_ok=True); (d / "barwa.bin").write_bytes(struct.pack("<4sII", magic, 2048, 1024) + zlib.compress(rgb.tobytes(), 6)); look(src, out, rgb)
def circles(out, magic, r0, r1, rows, dust):                            # rows: promień km, szerokość km, grubość optyczna
    N = 8192; x = r0 + (np.arange(N) + .5) / N * (r1 - r0); step = (r1 - r0) / N; tau = np.zeros(N)
    for r, w, t in rows: tau += t * np.clip((w / 2 - np.abs(x - r)) / step + .5, 0, 1) if w > step else t * w / step * (np.abs(x - r) < step / 2)
    for r, w, t in dust: tau += t * np.exp(-((x - r) / w) ** 2)
    c = 1 - np.exp(-tau); c[:4] = c[-4:] = 0; o = np.stack([np.full(N, 92.), np.full(N, 88.), np.full(N, 86.), c * 255], -1).round().astype(np.uint8); (OUT / out / "pierscienie.bin").write_bytes(struct.pack("<4sII", magic, N, 1) + zlib.compress(np.ascontiguousarray(o).tobytes(), 9))
def uranus(src):
    ice(src, "uran.tif", b"URBA", "uranus", lambda la: np.float32([152, 205, 212]) * (1 - smooth(40, 62, la))[:, None] + np.float32([190, 222, 222]) * smooth(40, 62, la)[:, None], (0, 90))   # na północy czapa z jasnej mgły: trwa tam lato
    circles("uranus", b"URRI", 37000., 52000., ((41837, 1.6, .35), (42234, 2.2, .5), (42571, 2.4, .35), (44718, 7.5, .4), (45661, 8, .35), (47176, 2.0, .4), (47627, 3, 1.3), (48300, 5.5, .5), (50024, 1.8, .1), (51149, 58, 1.6)), ((39600, 1200, .004), (45000, 3000, .001)))
def neptune(src):
    ice(src, "neptun.tif", b"NEBA", "neptune", lambda la: np.repeat(np.float32([[132, 188, 214]]), len(la), 0), (-90, 42)); circles("neptune", b"NERI", 41000., 64000., ((53200, 113, .006), (57200, 100, .003), (62932, 40, .015)), ((41900, 900, .0008), (55200, 1900, .0004)))

if __name__ == "__main__":
    ALL = (mercury, ceres, enceladus, triton, venus, titan, uranus, neptune); only = sys.argv[sys.argv.index("--tylko") + 1].split(",") if "--tylko" in sys.argv else [f.__name__ for f in ALL]
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(sys.argv[sys.argv.index("--zrodla") + 1]) if "--zrodla" in sys.argv else Path(tmp)
        with ThreadPoolExecutor(5) as p: list(p.map(lambda n: subprocess.run(CURL + ["-C", "-", "-o", str(src / n), SRC[n]], check=True), [n for n in SRC if not (src / n).exists()]))
        with ProcessPoolExecutor(3) as p: [j.result() for j in [p.submit(f, src) for f in ALL if f.__name__ in only]]
