#!/usr/bin/env python3
"""Saturn, jego pierścienie i Japet -> assets/saturn: barwa.bin, pierscienie.bin; assets/iapetus: wysokosc.bin, barwa.bin

Saturn: mapy Hubble'a z programu OPAL (NASA/ESA, STScI, doi:10.17909/T9G593): pasy z 2025 r., burze na północy z 2018 r. Filtry są wąskie, więc rysunek i jasność są z mapy, a ogólny odcień dobrany do zdjęć Cassini.
Pierścienie: przezroczystość co 10 km z zakrycia gwiazdy beta Centauri, sonda Cassini, UVIS, 2008 (PDS, COUVIS_8001). Barwy umowne.
Japet: mozaika USGS (Cassini i Voyager, domena publiczna) i spis nazw IAU. Mozaika ma wyrównaną jasność, więc podział na ciemną i jasną półkulę jest odtworzony, tak samo wysokości. Grań równikowa: do 13 km (NASA).
Uruchom: python3 -P tools/fetch_saturn.py [--zrodla KATALOG] [--tylko saturn|iapetus]   (wymaga: numpy, scipy, opencv-python)
"""
import struct, subprocess, sys, tempfile, zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from fetch_galilean import CURL, MAPS, NAMES, OUT, Spot, cloud, crater, cv2, fill, names, np, poles, save, scatter, smooth, spots, wobble

OPAL = "https://archive.stsci.edu/hlsps/opal/cycle%d/saturn/hlsp_opal_hst_wfc3-uvis_saturn-%s_f395n-f502n-f631n_v1_globalmap.tif"
SRC = {"sat2018.tif": OPAL % (25, "2018a"), "sat2025.tif": OPAL % (32, "2025a"), "pierscienie.tab": "https://pds-rings.seti.org/holdings/volumes/COUVIS_8xxx/COUVIS_8001/data/UVIS_HSP_2008_231_BETCEN_I_TAU10KM.TAB",
       "iapetus.tif": MAPS + "Iapetus_Cassini_Voyager_mosaic_global_783m.tif", "iapetus.zip": NAMES + "IAPETUS_nomenclature_center_pts.zip"}
RING_IN, RING_OUT, RINGS = 74000., 141000., 8192                       # km; te same liczby co w shaders/rings.glsl
R_JA, LOW_JA = 734.5, 12000                                            # km, m; te same liczby co w src/world.hpp

def saturn(src):
    a, b = (cv2.imread(str(src / n), cv2.IMREAD_COLOR)[..., ::-1].astype(np.float32) for n in ("sat2025.tif", "sat2018.tif")); assert a.shape == b.shape == (900, 1800, 3), (a.shape, b.shape)
    H, W = 900, 1800; lat = 90 - (np.arange(H) + .5) / H * 180; rng = np.random.default_rng(9)
    ok = (a.min(2) > 60) & (np.abs(lat[:, None] + .9) > 1.6) & (np.abs(lat[:, None]) < 80); good = cv2.erode((ok.mean(1) > .98).astype(np.uint8)[:, None], np.ones((15, 1)))[:, 0] > 0; join = cv2.GaussianBlur(cv2.erode(good.astype(np.uint8)[:, None], np.ones((13, 1))).astype(np.float32), (1, 0), .1, sigmaY=4)[:, :1, None]; line = np.stack([np.interp(np.arange(H), np.flatnonzero(good), a[good].mean(1)[:, c]) for c in range(3)], -1); a = np.where((ok & good[:, None])[..., None], a, line[:, None]) * join + line[:, None] * (1 - join)   # pasek pod pierścieniami i same bieguny
    a -= cv2.GaussianBlur(a, (0, 0), sigmaX=60, sigmaY=.1, borderType=cv2.BORDER_REPLICATE) - line[:, None]                                                                          # pionowe smugi po sklejeniu zdjęć
    dev = b - b.mean(1, keepdims=True); north = smooth(8, 30, lat)[:, None, None]; a = a * (1 + (dev / np.maximum(b.mean(1, keepdims=True), 1)) * 1.15 * north)   # burze i fale z 2018 r.
    lum = a @ np.float32([.3, .55, .15]); ring = lum.mean(1); wide = np.convolve(np.pad(ring, 90, "edge"), np.hanning(181) / np.hanning(181).sum(), "valid")
    k = (lum / wide[:, None]) ** 1.45                                                                                                                                              # Saturn jest zamglony, ale pasy mają być czytelne
    own = a / np.maximum(lum[..., None], 1); own = 1 + (own / np.maximum(own.mean((0, 1)), 1e-3) - 1) * .45
    knots = np.float32([-90, -78, -62, -45, -30, -14, 0, 14, 30, 45, 62, 74, 90]); tone = np.float32([[150, 146, 124], [172, 160, 126], [196, 176, 132], [208, 184, 138], [214, 188, 140], [230, 206, 156], [238, 218, 172], [230, 204, 152], [212, 184, 134], [200, 176, 130], [184, 168, 132], [160, 158, 136], [136, 146, 138]])
    base = np.stack([np.interp(lat, knots, tone[:, c]) for c in range(3)], -1)[:, None]; rgb = np.clip(base * k[..., None] * own, 0, 255); rgb = cv2.resize(rgb.astype(np.float32), (3600, 1800), interpolation=cv2.INTER_CUBIC)
    d = OUT / "saturn"; d.mkdir(parents=True, exist_ok=True); rgb = np.ascontiguousarray(np.clip(rgb, 0, 255).round().astype(np.uint8)); (d / "barwa.bin").write_bytes(struct.pack("<4sII", b"SABA", 3600, 1800) + zlib.compress(rgb.tobytes(), 6)); cv2.imwrite(str(src / "saturn.png"), rgb[..., ::-1])
    t = np.loadtxt(src / "pierscienie.tab", delimiter=","); r, tau = t[:, 0], np.clip(t[:, 4], 0, 7); tau[(r > 136780) & (r < 139950)] = 0; tau[r > 140500] = 0; tau[tau < .006] = 0; edge = np.linspace(RING_IN, RING_OUT, RINGS + 1); fine = np.interp((edge[:-1] + edge[1:]) / 2, r, tau); cover = 1 - np.exp(-fine); cover[:4] = cover[-4:] = 0
    x = (edge[:-1] + edge[1:]) / 2; dense = np.clip(np.convolve(np.pad(cover, 60, "edge"), np.ones(121) / 121, "valid"), 0, 1); warm = smooth(88000, 95000, x) * (1 - .35 * smooth(121500, 123000, x)); c = (np.float32([118, 108, 98]) * (1 - dense)[:, None] + np.float32([232, 212, 180]) * dense[:, None]); c = c * (.80 + .20 * warm)[:, None]; c *= (1 + .10 * np.sin(x / 510) * np.sin(x / 173 + 1))[:, None]
    c[(x > 117500) & (x < 122100)] = np.float32([140, 132, 124]); o = np.concatenate([np.clip(c, 0, 255), cover[:, None] * 255], 1).round().astype(np.uint8); (d / "pierscienie.bin").write_bytes(struct.pack("<4sII", b"SARI", RINGS, 1) + zlib.compress(np.ascontiguousarray(o[:, :]).tobytes(), 9))
    print("saturn: mapa", rgb.shape, "pierścienie: grubość optyczna do", round(float(tau.max()), 2), flush=True)

def iapetus(src):
    rng = np.random.default_rng(10); a = cv2.imread(str(src / "iapetus.tif"), cv2.IMREAD_GRAYSCALE); assert a.shape == (2880, 5760), a.shape; W, H = 8192, 4096; a = cv2.resize(a, (W, H), interpolation=cv2.INTER_CUBIC).astype(np.float32)   # środkiem jest południk 0
    soft = lambda q, s: cv2.resize(cv2.GaussianBlur(cv2.resize(q, (W // 8, H // 8), interpolation=cv2.INTER_AREA), (0, 0), s), (W, H), interpolation=cv2.INTER_LINEAR); low = soft(a, 5); hi = a - low; dev = np.sqrt(np.maximum(soft(hi * hi, 8), 1)); hi = np.clip(hi / (dev + 5) * np.minimum(dev + 3, 17), -60, 60); hi = fill(poles(hi, 130), 300, 9, rng)
    la = np.radians(90 - (np.arange(H, dtype=np.float32)[:, None] + .5) / H * 180); lo = np.radians((np.arange(W, dtype=np.float32)[None] + .5) / W * 360 - 180); east = np.cos(la) * np.sin(lo); n = cloud(rng, a.shape, 14) * .5 + cloud(rng, a.shape, 50) * .32 + cloud(rng, a.shape, 180) * .20 + cloud(rng, a.shape, 700) * .16 + cloud(rng, a.shape, 1900) * .10
    # Ciemna jest półkula przednia (środek 90° W), bieguny jasne. Na granicy lód zachowuje się zero-jedynkowo: albo czysty, albo pokryty ciemnym pyłem, stąd plamy zamiast szarości.
    grade = -east * 1.25 - .95 * np.sin(la) ** 2 / (np.cos(la) ** 2 + .25) * .62 - .02 + .30 * n - hi / 60 * .22; dark = smooth(-.055, .055, grade)
    h = cloud(rng, a.shape, 9) * 1300 + cloud(rng, a.shape, 36) * 620 + cloud(rng, a.shape, 150) * 240 + hi * 9
    for la1, lo1 in zip(*scatter(rng, 2600)): crater(h, R_JA, la1, lo1, 5 + 48 * rng.random() ** 4, .35 + .5 * rng.random(), rng)
    for la1, lo1, g in spots(-hi, 900, 6): crater(h, R_JA, la1, lo1, 5 + 12 * rng.random() ** 2, .9, rng)
    for name, kind, la1, lo1, D in sorted(names(src / "iapetus.zip"), key=lambda q: -q[4]):
        if kind != "Crater": continue
        if D < 90: crater(h, R_JA, la1, lo1, max(D, 6), .95, rng); continue
        s = Spot(h.shape, R_JA, la1, lo1, D * .80); d = s.r / (D / 2 * wobble(rng, s.a, .035)); deep = 5200 * min((D / 250) ** .3, 1.25) * (.55 if D > 600 else 1); h[s.at] = h[s.at] * (1 - .8 * smooth(1.0, .7, d)) - deep * smooth(1.02, .80, d) + deep * .42 * np.exp(-((d - 1.05) / .075) ** 2) + deep * .30 * np.exp(-(d / .14) ** 2)   # olbrzymie kratery ze stromą ścianą i tarasami
        h[s.at] += 300 * n[s.at] * np.cos(np.clip((d - .78) / .22, 0, 1) * 9) * smooth(.76, .82, d) * smooth(1.02, .96, d)
    # Grań równikowa: ok. 20 km szerokości, na ciemnej półkuli ciągła i wysoka na kilkanaście km, na jasnej rozpada się na osobne góry.
    y = np.degrees(la) * np.pi * R_JA / 180; deg = np.degrees(lo); wob = 2.2 * np.sin(np.radians(deg * 5)) + 1.3 * np.sin(np.radians(deg * 17 + 40)); amp = np.zeros_like(deg); amp = np.maximum(amp, smooth(-215, -200, deg - 0) * smooth(-55, -75, deg)); amp = np.maximum(amp, smooth(118, 134, deg)); solo = np.zeros_like(deg)
    for at, wide, top in ((-28, 9, .55), (28, 5, .35), (100, 5, .5), (112, 4, .6)): solo = np.maximum(solo, top * smooth(wide, wide * .35, np.abs(deg - at)))
    amp = np.maximum(amp, solo); rough = 1 + .20 * np.sin(np.radians(deg * 23)) + .14 * np.sin(np.radians(deg * 61 + 9)) + .10 * np.sin(np.radians(deg * 143)); band = np.abs(np.degrees(la)) < 6; k = np.flatnonzero(band[:, 0]); u = np.abs(y[k] - wob) / 11.; body = np.clip(1 - u, 0, 1); body = body * (.65 + .35 * body); noise = 1 + .28 * n[k] + hi[k] / 60 * .22
    h[k] = np.maximum(h[k] * (1 - .6 * smooth(0, .3, body)), h[k]) + 9200 * amp * rough * body * noise * .92
    h = cv2.GaussianBlur(h, (0, 0), .6)
    k2 = np.clip(1 + hi / 95, .45, 1.7); lum = (.62 * (1 - dark) + .062 * dark) * k2; spare = np.clip(1 - dark, 0, 1); save("iapetus", b"JABA", h, LOW_JA, (np.stack([np.clip(np.sqrt(lum), 0, 1), spare], -1) * 255).round().astype(np.uint8), True); cv2.imwrite(str(src / "iapetus.png"), cv2.resize(np.sqrt(np.clip(lum, 0, 1)) * 255, (2048, 1024), interpolation=cv2.INTER_AREA)); cv2.imwrite(str(src / "iapetus_h.png"), cv2.resize(np.clip((h + 9000) / 24000, 0, 1) * 255, (2048, 1024), interpolation=cv2.INTER_AREA))

if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(sys.argv[sys.argv.index("--zrodla") + 1]) if "--zrodla" in sys.argv else Path(tmp); only = sys.argv[sys.argv.index("--tylko") + 1] if "--tylko" in sys.argv else ""
        with ThreadPoolExecutor(5) as p: list(p.map(lambda n: subprocess.run(CURL + ["-C", "-", "-o", str(src / n), SRC[n]], check=True), [n for n in SRC if not (src / n).exists()]))
        for f in (saturn, iapetus):
            if only in f.__name__: f(src)
