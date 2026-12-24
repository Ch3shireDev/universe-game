#!/usr/bin/env python3
"""Pluton i Charon z sondy New Horizons -> assets/pluto, assets/charon: wysokosc.bin, barwa.bin

Mozaiki i mapy wysokości co 300 m: USGS Astrogeology (Schenk i in. 2018, domena publiczna). Wysokości znane są dla połowy globu widzianej z bliska, reszta jest wymyślona,
a południa poniżej ok. 35 stopni nie widział nikt: podczas przelotu w 2015 r. trwała tam noc polarna. Mozaiki są czarno-białe, więc barwy dobrano według zdjęć z kamery MVIC:
ciemny pas z tolin, żółtawy biegun, kremowy lód azotowy, czerwony biegun Charona. Pobiera ok. 1,2 GB, zostawia ok. 0,6 GB.
Uruchom: python3 -P tools/fetch_pluto.py [--zrodla KATALOG] [--tylko pluto|charon]   (wymaga: numpy, scipy, opencv-python)
"""
import os, subprocess, sys, tempfile
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path
os.environ["OPENCV_IO_MAX_IMAGE_PIXELS"] = str(2 ** 33); sys.path.insert(0, str(Path(__file__).resolve().parent))
from fetch_galilean import CURL, MAPS, NAMES, Spot, cloud, crater, cv2, names, np, save, scatter, smooth

F = "_NewHorizons_Global_%s_300m_Jul2017_%s.tif"
SRC = {"pluto.tif": MAPS + "Pluto" + F % ("Mosaic", "8bit"), "pluto_dem.tif": MAPS + "Pluto" + F % ("DEM", "16bit"), "charon.tif": MAPS + "Charon" + F % ("Mosaic", "8bit"), "charon_dem.tif": MAPS + "Charon" + F % ("DEM", "16bit"),
       "pluto.zip": NAMES + "PLUTO_nomenclature_center_pts.zip", "charon.zip": NAMES + "CHARON_nomenclature_center_pts.zip"}
R_PL, LOW_PL, R_CH, LOW_CH = 1188.3, 6000, 606., 15000                  # km, m; te same liczby co w src/world.hpp

def shrink(a, ok, W):                                                  # średnia tylko z pikseli, które mają dane
    H = W // 2; w = cv2.resize(ok.astype(np.float32), (W, H), interpolation=cv2.INTER_AREA); v = cv2.resize(np.where(ok, a, 0).astype(np.float32), (W, H), interpolation=cv2.INTER_AREA); return v / np.maximum(w, 1e-3), w > .97
def extend(a, ok):                                                     # gładkie przedłużenie danych w puste miejsca: od najmniejszej mapy do największej, zawijane wokół globu
    if a.shape[1] <= 8: return np.where(ok, a, (a * ok).sum() / max(ok.sum(), 1)).astype(np.float32)
    H, W = a.shape; w = cv2.resize(ok.astype(np.float32), (W // 2, H // 2), interpolation=cv2.INTER_AREA); v = cv2.resize(a * ok.astype(np.float32), (W // 2, H // 2), interpolation=cv2.INTER_AREA) / np.maximum(w, 1e-6); low = extend(v.astype(np.float32), w > 0)
    up = cv2.resize(np.concatenate([low[:, -2:], low, low[:, :2]], 1), (W + 8, H), interpolation=cv2.INTER_LINEAR)[:, 4:-4]; return np.where(ok, a, up).astype(np.float32)
def seam(ok, px):                                                      # 1 w głębi danych, 0 na ich brzegu
    b = np.concatenate([ok[:, -px:], ok, ok[:, :px]], 1).astype(np.uint8); return np.clip(cv2.distanceTransform(b, cv2.DIST_L2, 3)[:, px:-px] / px, 0, 1)
def tone(v, stops):                                                    # barwa według jasności
    x = [q[0] for q in stops]; return np.stack([np.interp(v, x, [q[1][c] for q in stops]).astype(np.float32) for c in range(3)], -1)
def grid(H, W): return (90 - (np.arange(H, dtype=np.float32)[:, None] + .5) / H * 180), ((np.arange(W, dtype=np.float32)[None] + .5) / W * 360 - 180)
def far(lat, lon, la, lo): return np.degrees(np.arccos(np.clip(np.sin(np.radians(lat)) * np.sin(np.radians(la)) + np.cos(np.radians(lat)) * np.cos(np.radians(la)) * np.cos(np.radians(lon - lo)), -1, 1)))

def pluto(src):
    rng = np.random.default_rng(11); W, H = 12288, 6144; a = cv2.imread(str(src / "pluto.tif"), cv2.IMREAD_GRAYSCALE); d = cv2.imread(str(src / "pluto_dem.tif"), cv2.IMREAD_UNCHANGED); assert a.shape == d.shape == (12444, 24888), (a.shape, d.shape); half = a.shape[1] // 2
    a, oa = shrink(np.roll(a, half, 1), np.roll(a > 0, half, 1), W); d, od = shrink(np.roll(d, half, 1), np.roll(d > -30000, half, 1), W); lat, lon = grid(H, W)   # u źródła środkiem jest 180. południk
    oa = cv2.erode(oa.astype(np.uint8), np.ones((9, 9))) > 0; od = cv2.erode(od.astype(np.uint8), np.ones((9, 9))) > 0; ka, kd = seam(oa, 200), seam(od, 90)
    n1, n2, n3 = cloud(rng, (H, W), 30), cloud(rng, (H, W), 110), cloud(rng, (H, W), 480)
    made = np.zeros((H, W), np.float32) + n1 * 520 + n2 * 330 + n3 * 130
    for la1, lo1 in zip(*scatter(rng, 1500)):
        crater(made, R_PL, la1, lo1, 8 + 70 * rng.random() ** 4, .5 + .5 * rng.random(), rng)
    base = extend(d, od); base = np.where(od, base, base * .35 + 250); base = base * kd + cv2.GaussianBlur(base, (0, 0), 25) * (1 - kd); h = np.where(kd >= 1, d, base + made * (1 - smooth(0, 1, kd)))
    # Barwa. Południe bez zdjęć: ciemny pas przy równiku ciągnie się dalej, niżej średnio jasny lód; to domysł.
    belt = np.exp(-((lat + 8 + 9 * n1) / 13) ** 2); guess = 150 - 105 * smooth(.35, .75, belt + .25 * n2) + 26 * n2 + 14 * n3; low = extend(a, oa); v = np.where(oa, a, low * .35 + guess * .65); v = v * ka + guess * (1 - ka)
    ice = smooth(17., 14.5, np.minimum(far(lat, lon, 30, 171), np.minimum(far(lat, lon, 18, 178), np.minimum(far(lat, lon, 4, 180) + 3, far(lat, lon, -8, 181) + 8)))) * smooth(-600, -800, cv2.GaussianBlur(h.astype(np.float32), (0, 0), 3))   # Sputnik Planitia: niecka z lodem azotowym
    rgb = tone(v, ((0, (52, 26, 16)), (45, (92, 50, 32)), (85, (142, 92, 64)), (125, (186, 146, 112)), (165, (220, 194, 164)), (205, (240, 226, 206)), (255, (252, 246, 236))))
    pole = np.repeat(smooth(58, 78, lat), W, 1)[..., None]; rgb = rgb * (1 - .55 * pole) + tone(v, ((0, (70, 52, 26)), (125, (190, 166, 112)), (205, (238, 220, 170)), (255, (250, 238, 200)))) * .55 * pole
    blade = smooth(26, 14, far(lat, lon, 9, 232))[..., None]; rgb = rgb * (1 - .30 * blade) + rgb * np.float32([1.07, .93, .86]) * .30 * blade; w = ice[..., None]; rgb = rgb * (1 - w) + tone(v, ((60, (150, 132, 118)), (130, (196, 182, 166)), (190, (240, 232, 218)), (255, (255, 251, 242)))) * w
    save("pluto", b"PLBA", h, LOW_PL, np.concatenate([np.clip(rgb, 0, 255), w * 255], 2).round().astype(np.uint8), True); cv2.imwrite(str(src / "pluto.png"), cv2.resize(np.clip(rgb, 0, 255)[..., ::-1], (2048, 1024), interpolation=cv2.INTER_AREA)); cv2.imwrite(str(src / "pluto_h.png"), cv2.resize(np.clip((h + 5000) / 11000, 0, 1) * 255, (2048, 1024), interpolation=cv2.INTER_AREA))

def charon(src):
    rng = np.random.default_rng(12); W, H = 8192, 4096; a = cv2.imread(str(src / "charon.tif"), cv2.IMREAD_GRAYSCALE); d = cv2.imread(str(src / "charon_dem.tif"), cv2.IMREAD_UNCHANGED); assert a.shape == d.shape == (6347, 12693), (a.shape, d.shape)
    a, oa = shrink(a, a > 0, W); d, od = shrink(d, d > -30000, W); lat, lon = grid(H, W); oa = cv2.erode(oa.astype(np.uint8), np.ones((9, 9))) > 0; od = cv2.erode(od.astype(np.uint8), np.ones((9, 9))) > 0; ka, kd = seam(oa, 140), seam(od, 70)   # tu środkiem jest południk 0, zwrócony do Plutona
    n1, n2, n3 = cloud(rng, (H, W), 16), cloud(rng, (H, W), 60), cloud(rng, (H, W), 260); made = np.zeros((H, W), np.float32) + n1 * 1400 + n2 * 650 + n3 * 200
    for la1, lo1 in zip(*scatter(rng, 1300)): crater(made, R_CH, la1, lo1, 5 + 45 * rng.random() ** 4, .5 + .5 * rng.random(), rng)
    base = extend(d, od); base = np.where(od, base, base * .25); base = base * kd + cv2.GaussianBlur(base, (0, 0), 20) * (1 - kd); h = np.where(kd >= 1, d, base + made * (1 - smooth(0, 1, kd)))
    guess = 150 + 22 * n2 + 16 * n3 + 10 * n1; low = extend(a, oa); wide = cv2.GaussianBlur(np.where(oa, a, low), (0, 0), 60); v = np.where(oa, a, low * .3 + guess * .7); v = v * ka + guess * (1 - ka)
    k = .40 * np.clip(v / 150, .25, 1.9) ** .85; red = np.repeat(smooth(57, 76, lat), W, 1) * np.clip(1 - .25 * n2, 0, 1); south = np.repeat(smooth(-60, -78, lat), W, 1) * .7; red = np.maximum(red, south)[..., None]   # metan z Plutona zamarza na biegunach i czerwienieje od promieniowania; południowego nikt nie widział, ale powinien być taki sam
    k = np.maximum(k, .20 * red[..., 0]); rgb = np.sqrt(np.clip(k[..., None] * (np.float32([1.02, 1., .97]) * (1 - red) + np.float32([1.30, .86, .62]) * red), 0, 1)) * 255; fresh = smooth(.52, .75, k)
    save("charon", b"CHBA", h, LOW_CH, np.concatenate([rgb, fresh[..., None] * 255], 2).round().astype(np.uint8), True); cv2.imwrite(str(src / "charon.png"), cv2.resize(rgb[..., ::-1], (2048, 1024), interpolation=cv2.INTER_AREA)); cv2.imwrite(str(src / "charon_h.png"), cv2.resize(np.clip((h + 13000) / 19000, 0, 1) * 255, (2048, 1024), interpolation=cv2.INTER_AREA))

if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(sys.argv[sys.argv.index("--zrodla") + 1]) if "--zrodla" in sys.argv else Path(tmp); only = sys.argv[sys.argv.index("--tylko") + 1] if "--tylko" in sys.argv else ""
        with ThreadPoolExecutor(4) as p: list(p.map(lambda n: subprocess.run(CURL + ["-o", str(src / n), SRC[n]], check=True), [n for n in SRC if not (src / n).exists()]))
        with ProcessPoolExecutor(2) as p: [j.result() for j in [p.submit(f, src) for f in (pluto, charon) if only in f.__name__]]
