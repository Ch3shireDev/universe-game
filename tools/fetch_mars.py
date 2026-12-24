#!/usr/bin/env python3
"""Mars z map NASA, USGS i ESA -> assets/mars/: wysokosc.bin, barwa.bin, tereny.bin, laziki.json

Wysokości całej planety: MOLA (sonda Mars Global Surveyor, co 463 m). Barwy: mozaika sond Viking. Dokładniejsze kwadraty: MOLA z HRSC co 200 m
(Olympus Mons, Valles Marineris, krater Gale) i HiRISE co 1 m (okolice łazików Curiosity i Perseverance). Położenie łazików podaje na bieżąco NASA.
Pobiera ok. 4,5 GB do katalogu tymczasowego, zostawia ok. 330 MB. Uruchom: python3 -P tools/fetch_mars.py [--zrodla KATALOG]   (wymaga: numpy, opencv-python, Pillow)
"""
import io, json, math, struct, subprocess, sys, tempfile, zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import cv2, numpy as np
from PIL import Image
OUT = Path(__file__).resolve().parent.parent / "assets/mars"; USGS = "https://planetarymaps.usgs.gov/mosaic/"; LOW, N, SIDE = 9000.0, 4096, 2048
MAPS = {"mola.tif": USGS + "Mars_MGS_MOLA_DEM_mosaic_global_463m.tif", "viking.tif": USGS + "Mars_Viking_ClrMosaic_global_925m.tif"}
BLEND = USGS + "Mars/HRSC_MOLA_Blend/Mars_HRSC_MOLA_BlendDEM_Global_200mp_v2.tif"; GALE = USGS + "Mars/MSL/MSL_Gale_DEM_Mosaic_1m_v3.tif"; JEZERO = USGS + "mars2020_trn/HiRISE/JEZ_hirise_soc_006_DTM_MOLAtopography_DeltaGeoid_1m_Eqc_latTs0_lon0_blend40.tif"
CTX = USGS + "mars2020_trn/CTX/JEZ_ctx_B_soc_008_DTM_MOLAtopography_DeltaGeoid_20m_Eqc_latTs0_lon0.tif"
CURL = ["curl", "-4", "-sSfL", "--retry", "5", "-m", "1500", "-A", "Mozilla/5.0"]; SIZE = {1: 1, 2: 1, 3: 2, 4: 4, 11: 4, 12: 8, 16: 8}; CODE = {3: "H", 4: "I", 12: "d", 16: "Q"}

def direction(f, u, v):
    c = [None] * 3; a = f >> 1; c[a] = np.full(np.broadcast(u, v).shape, 1. if f & 1 else -1.); c[(a+1) % 3] = np.tan(np.pi / 4 * (2 * u - 1)) + 0 * v; c[(a+2) % 3] = np.tan(np.pi / 4 * (2 * v - 1)) + 0 * u
    return np.degrees(np.arctan2(c[2], np.hypot(c[0], c[1]))), np.degrees(np.arctan2(c[1], c[0]))
def pick(m, lat, lon):                                                 # mapa prostokątna od -180°, z czterema kolumnami zapasu po bokach
    H, W = m.shape[0], m.shape[1] - 8; return cv2.remap(m, ((lon + 180) % 360 / 360 * W - .5 + 4).astype(np.float32), np.clip((90 - lat) / 180 * H - .5, 0, H - 1).astype(np.float32), cv2.INTER_LINEAR, borderMode=cv2.BORDER_REPLICATE)
def face(m, f):                                                        # oczka na ścianie mają 1,3 km, a mapa 463 m: średnia z dziewięciu próbek zamiast jednej
    out = np.zeros((N + 3, N + 3), np.float32)
    for j in (-.3, 0, .3):
        for i in (-.3, 0, .3):
            g, h = (np.arange(-1, N + 2) + i) / N, (np.arange(-1, N + 2) + j) / N
            for a in range(0, N + 3, 512): lat, lon = direction(f, g[None, :], h[a:a+512, None]); out[a:a+512] += pick(m, lat, lon) / 9
    return np.round(out + LOW).astype(np.int16)

class Tiff:                                                            # wiersze obrazu z serwera: po jednym na kawałek, bez kompresji albo LZW; także BigTIFF
    def __init__(s, url):
        s.url = url; h = s.get(0, 16); big = struct.unpack_from("<H", h, 2)[0] == 43; at = struct.unpack_from("<Q", h, 8)[0] if big else struct.unpack_from("<I", h, 4)[0]; d = s.get(at, 65536); s.t = {}; n = struct.unpack_from("<Q" if big else "<H", d, 0)[0]
        for i in range(n):
            p = 8 + 20 * i if big else 2 + 12 * i; k, ty, c = struct.unpack_from("<HHQ" if big else "<HHI", d, p); p += 12 if big else 8; z = SIZE.get(ty, 1) * c
            if ty in CODE: q = d[p:p+z] if z <= (8 if big else 4) else s.get(struct.unpack_from("<Q" if big else "<I", d, p)[0], z); s.t[k] = struct.unpack(f"<{c}{CODE[ty]}", q[:z])
        s.W, s.H, s.px, s.x0, s.y0 = s.t[256][0], s.t[257][0], s.t[33550][0], s.t[33922][3], s.t[33922][4]; deg = 3396190.0 * math.pi / 180 if s.px < .1 else 1.; s.px, s.x0, s.y0 = s.px * deg, s.x0 * deg, s.y0 * deg; assert s.t.get(278, (1,))[0] == 1
    def get(s, a, n):
        if isinstance(s.url, Path):
            with open(s.url, "rb") as f: f.seek(a); return f.read(n)
        return subprocess.run(CURL + ["-r", f"{a}-{a+n-1}", s.url], capture_output=True, check=True).stdout
    def rows(s, a, b, skip=1):
        o, l = np.array(s.t[273][a:b]), np.array(s.t[279][a:b]); lo = int(o.min()); raw = s.get(lo, int((o + l).max()) - lo); kind = {(32, 3): "<f4", (16, 2): "<i2"}[(s.t[258][0], s.t.get(339, (1,))[0])]; idx = range(0, b - a, skip)
        if s.t[259][0] == 1: return np.stack([np.frombuffer(raw, kind, s.W, int(o[i]) - lo) for i in idx]).astype(np.float32)
        parts = [raw[int(o[i]) - lo:int(o[i]) - lo + int(l[i])] for i in idx]; n = len(parts); body = b"".join(parts); base = 8 + 2 + 11 * 12 + 4   # LZW: te same kawałki w nowym nagłówku rozpakuje biblioteka
        off = np.cumsum([0] + [len(p) for p in parts[:-1]]) + base + 8 * n; tag = [(256, 4, 1, s.W), (257, 4, 1, n), (258, 3, 1, 32), (259, 3, 1, 5), (262, 3, 1, 1), (273, 4, n, base), (277, 3, 1, 1), (278, 4, 1, 1), (279, 4, n, base + 4 * n), (317, 3, 1, s.t.get(317, (1,))[0]), (339, 3, 1, 3)]
        head = b"II*\0" + struct.pack("<IH", 8, len(tag)) + b"".join(struct.pack("<HHII", *q) for q in tag) + struct.pack("<I", 0) + off.astype("<u4").tobytes() + np.array([len(p) for p in parts], "<u4").tobytes(); Image.MAX_IMAGE_PIXELS = None; return np.asarray(Image.open(io.BytesIO(head + body)), np.float32)

def plot(name, url, la, lo, level, base, R, step=1, coarse=None):      # kwadrat 2048x2048 kratek poziomu level wokół punktu; brzeg i dziury wypełnia mapa globalna
    a, o = math.radians(la), math.radians(lo); d = np.array([math.cos(a) * math.cos(o), math.cos(a) * math.sin(o), math.sin(a)]); ax = int(np.argmax(np.abs(d))); f = ax * 2 + int(d[ax] > 0); at = [(math.atan(d[(ax + k) % 3] / abs(d[ax])) * 4 / math.pi + 1) / 2 * 2**level for k in (1, 2)]; org = [int(v) - SIDE // 2 for v in at]; cell = 5324194 / 2**level
    lat, lon = direction(f, (org[0] + .5 + np.arange(SIDE))[None, :] / 2**level, (org[1] + .5 + np.arange(SIDE))[:, None] / 2**level); rough = pick(base, lat, lon) if coarse is None else coarse(lat, lon); t = Tiff(url); row = lambda q: (t.y0 - R * np.radians(q)) / t.px; r0, r1 = max(int(row(lat.max())) - 3, 1), min(int(row(lat.min())) + 4, t.H - 1); m = t.rows(r0, r1, step)
    x = ((R * np.radians((lon + 180) % 360 - 180) - t.x0) / t.px - .5).astype(np.float32); y = ((row(lat) - .5 - r0) / step).astype(np.float32); c0, c1 = max(int(x.min()) - 3, 0), min(int(x.max()) + 4, t.W); m = m[:, c0:c1]; hole = ~np.isfinite(m) | (m < -20000); k = max(int(cell / t.px / 2), 1); z = np.where(hole, 0, m)
    if k > 1: z = cv2.blur(z, (k, max(k // step, 1)))
    fine = cv2.remap(z, x - c0, y, cv2.INTER_LINEAR, borderValue=0); full = cv2.remap((~hole).astype(np.float32), x - c0, y, cv2.INTER_LINEAR, borderValue=0) > .999; w = np.clip(np.minimum(cv2.distanceTransform(full.astype(np.uint8), cv2.DIST_L2, 5), 1e4) / 90, 0, 1); w = w * w * (3 - 2 * w); shift = float(np.median((fine - rough)[full])) if coarse is not None else 0.
    h = rough * (1 - w) + (fine - shift) * w; low = int(np.floor(h.min())); unit = .05 if h.max() - low < 1600 else 1.; cm = np.round((h - low) / unit).astype(np.int64); assert cm.max() < 32768, (name, cm.max()); j = SIDE // 2; print(f"{name}: kratka {cell:.1f} m, pokrycie {full.mean():.0%}, przesunięcie {shift:.1f} m, środek {h[j, j]:.0f} m (mapa {rough[j, j]:.0f})", flush=True)
    return struct.pack("<IiiIif", f, *org, level, int(low + LOW), unit) + cm.astype("<i2").tobytes(), h, (f, org, level)

if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True); R = 3396190.0
    rovers = {}
    for n, u in (("curiosity", "MSL/Layers/json/MSL_waypoints_current.json"), ("perseverance", "M20/Layers/json/M20_waypoints_current.json")): p = json.loads(subprocess.run(CURL + ["https://mars.nasa.gov/mmgis-maps/" + u], capture_output=True, check=True).stdout)["features"][-1]["properties"]; rovers[n] = {k: p[k] for k in ("lat", "lon", "elev_geoid", "yaw", "sol")}
    print(rovers, flush=True); (OUT / "laziki.txt").write_text("".join(f"{n} {v['lat']} {v['lon']} {v['yaw']} {v['sol']} {v['elev_geoid']}\n" for n, v in rovers.items()))
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(sys.argv[sys.argv.index("--zrodla") + 1]) if "--zrodla" in sys.argv else Path(tmp)
        for n, u in MAPS.items():
            if not (src / n).exists(): subprocess.run(CURL + ["-o", str(src / n), u], check=True)
        Image.MAX_IMAGE_PIXELS = None; t = Tiff(src / "mola.tif"); assert (t.H, t.W) == (23040, 46080), (t.H, t.W); m = np.concatenate([t.rows(a, a + 2880) for a in range(0, 23040, 2880)]); m = m.reshape(11520, 2, 23040, 2).mean((1, 3));   # 926 m: remap nie czyta szerszych obrazów, a oczka gry mają 1,3 km
        assert -8300 < m.min() < -8000 and 21000 < m.max() < 21400, (m.min(), m.max()); m = np.concatenate([m[:, -4:], m, m[:, :4]], 1)
        with ThreadPoolExecutor(6) as p: faces = list(p.map(lambda f: face(m, f), range(6)))
        with open(OUT / "wysokosc.bin", "wb") as o: [o.write(f.tobytes()) for f in faces]
        print("wysokości od", m.min(), "do", m.max(), flush=True)
        c = Image.open(src / "viking.tif"); print("barwy", c.size, c.mode, flush=True); c = np.asarray(c.convert("RGB").resize((8192, 4096), Image.BOX)); hole = c.max(-1) < 6
        if hole.any(): c = np.where(hole[..., None], cv2.inpaint(cv2.resize(c, (2048, 1024), interpolation=cv2.INTER_AREA), cv2.resize(hole.astype(np.uint8), (2048, 1024), interpolation=cv2.INTER_AREA), 5, cv2.INPAINT_TELEA).repeat(4, 0).repeat(4, 1), c)
        (OUT / "barwa.bin").write_bytes(struct.pack("<4sII", b"MABA", 8192, 4096) + zlib.compress(np.ascontiguousarray(c, np.uint8).tobytes(), 6)); print("średnia barwa", c.mean((0, 1)), flush=True)
        parts = []; big = {}
        for n, la, lo in (("Olympus Mons", 18.35, -133.2), ("Valles Marineris", -11.4, -73.5), ("Gale", -5.1, 137.6)): b, h, k = plot(n, BLEND, la, lo, 16, m, R); parts.append(b); big[n] = (h, k)
        def onto(name): return lambda lat, lon: over(name, lat, lon)
        def over(name, lat, lon):                                            # mała mapa opiera się na większej, żeby na styku nie było progu
            h, (f, org, lv) = big[name]; a = f >> 1; la, lo = np.radians(lat), np.radians(lon); d = [np.cos(la) * np.cos(lo), np.cos(la) * np.sin(lo), np.sin(la)]; q = [((np.arctan(d[(a + k) % 3] / np.abs(d[a])) * 4 / np.pi + 1) / 2 * 2**lv - org[k - 1] - .5).astype(np.float32) for k in (1, 2)]; return cv2.remap(h.astype(np.float32), q[0], q[1], cv2.INTER_CUBIC)
        parts.append(plot("Curiosity", GALE, rovers["curiosity"]["lat"], rovers["curiosity"]["lon"], 21, m, R, 2, onto("Gale"))[0]); b, h, k = plot("Jezero", CTX, rovers["perseverance"]["lat"], rovers["perseverance"]["lon"], 18, m, R); parts.append(b); big["Jezero"] = (h, k); parts.append(plot("Perseverance", JEZERO, rovers["perseverance"]["lat"], rovers["perseverance"]["lon"], 21, m, R, 2, onto("Jezero"))[0])
        (OUT / "tereny.bin").write_bytes(struct.pack("<4sII", b"TERE", 1, len(parts)) + b"".join(parts))
    print("gotowe:", *(f"{x.name} {x.stat().st_size // 10**6} MB" for x in OUT.iterdir()))
