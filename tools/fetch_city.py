#!/usr/bin/env python3
"""Miasta z OpenStreetMap (ODbL): wycinek 12x12 km z mapy wektorowej Protomaps -> assets/earth/miasto-NAZWA.bin

Z całego pliku świata (140 GB) czytane są tylko potrzebne kafelki. Wynik: bryły budynków z dachami i mapa gruntu
(odległości od brzegu jezdni, wody, zieleni i budynków, 2 m na piksel), z której korzystają grunt i drzewa.
Z --grunt odświeża tylko mapę gruntu, a budynki (i ich numery, od których zależy oldtown.hpp) zostają z dotychczasowego pliku.
Uruchom: python3 -P tools/fetch_city.py [warszawa] [nowy-jork] [--podglad] [--grunt]   (podgląd: mapa gruntu jako PNG; wymaga: numpy scipy shapely mapbox_earcut opencv-python)
"""
import bisect, datetime, gzip, math, struct, subprocess, sys, zlib
from concurrent.futures import ThreadPoolExecutor, ProcessPoolExecutor
from pathlib import Path
import cv2, mapbox_earcut, numpy as np, shapely
from shapely.geometry import Polygon, LineString, MultiPolygon, box
from shapely.strtree import STRtree

ROOT = Path(__file__).resolve().parent.parent / "assets/earth"
CITIES = {"warszawa": (52.235, 21.015, 12.0), "nowy-jork": (40.745, -73.985, 16.0)}   # środek, typowa wysokość bez danych
HALF, CELL, Z, R = 6144.0, 2.0, 15, 6371008.8
CURL = ["curl", "-4", "-sSf", "--retry", "3", "-m", "60", "-A", "Mozilla/5.0"]        # -4: IPv6 na tej maszynie nie działa

class Archive:   # PMTiles v3
    def __init__(self):
        for back in range(1, 8):   # codzienne wydania trzymane są tydzień
            self.url = f"https://build.protomaps.com/{datetime.date.today() - datetime.timedelta(back):%Y%m%d}.pmtiles"
            try: self.head = self.get(0, 16384); break
            except subprocess.CalledProcessError: continue
        q = lambda o: struct.unpack_from("<Q", self.head, o)[0]
        self.leaf, self.data, self.root, self.leaves = q(40), q(56), self.directory(self.head[q(8):q(8) + q(16)]), {}
    def get(self, at, n):
        return subprocess.run(CURL + ["-r", f"{at}-{at+n-1}", self.url], capture_output=True, check=True).stdout
    @staticmethod
    def directory(b):
        b = gzip.decompress(b); n, i = varint(b, 0); cols = []
        for _ in range(4):
            c = []
            for _ in range(n): v, i = varint(b, i); c.append(v)
            cols.append(c)
        ids, t, offs = [], 0, []
        for v in cols[0]: t += v; ids.append(t)
        for j, v in enumerate(cols[3]): offs.append(offs[-1] + cols[2][j-1] if v == 0 and j else v - 1)
        return ids, cols[1], cols[2], offs
    def find(self, x, y):
        t, d = tile_id(Z, x, y), self.root
        for _ in range(4):
            j = bisect.bisect_right(d[0], t) - 1
            if d[1][j]: return (self.data + d[3][j], d[2][j]) if t < d[0][j] + d[1][j] else None
            k = (d[3][j], d[2][j])
            if k not in self.leaves: self.leaves[k] = self.directory(self.get(self.leaf + k[0], k[1]))
            d = self.leaves[k]

def varint(b, i):
    s = v = 0
    while True:
        c = b[i]; i += 1; v |= (c & 127) << s; s += 7
        if c < 128: return v, i
def tile_id(z, x, y):
    a, d, s = (4**z - 1) // 3, 0, 1 << z >> 1
    while s:
        rx, ry = int(x & s > 0), int(y & s > 0); d += s * s * ((3 * rx) ^ ry)
        if not ry:
            if rx: x, y = s - 1 - x, s - 1 - y
            x, y = y, x
        s >>= 1
    return a + d
def fields(b):
    i = 0
    while i < len(b):
        k, i = varint(b, i); w = k & 7
        if w == 0: v, i = varint(b, i)
        elif w == 2: n, i = varint(b, i); v = b[i:i+n]; i += n
        else: n = 8 if w == 1 else 4; v = b[i:i+n]; i += n
        yield k >> 3, v
def value(b):
    for f, v in fields(b): return v.decode() if f == 1 else struct.unpack("<f", v)[0] if f == 2 else struct.unpack("<d", v)[0] if f == 3 else (v >> 1) ^ -(v & 1) if f == 6 else v
def ints(b):
    out, i = [], 0
    while i < len(b): v, i = varint(b, i); out.append(v)
    return out

def local(lat0, lon0, lat, lon):   # rzut na płaszczyznę styczną kuli w środku miasta, jak w src/city.hpp
    a, o, a0, o0 = np.radians(lat), np.radians(lon), math.radians(lat0), math.radians(lon0)
    x, y, z = np.cos(a) * np.cos(o), np.cos(a) * np.sin(o), np.sin(a)
    return np.stack([-math.sin(o0) * x + math.cos(o0) * y, -math.sin(a0) * math.cos(o0) * x - math.sin(a0) * math.sin(o0) * y + math.cos(a0) * z], -1) * R

def decode(job):
    raw, tx, ty, lat0, lon0 = job
    size, out = 2**Z, {"buildings": [], "roads": [], "water": [], "landuse": []}
    def place(p, ext):
        p = np.asarray(p, float) / ext; u, v = (tx + p[:, 0]) / size, (ty + p[:, 1]) / size
        return local(lat0, lon0, np.degrees(np.arctan(np.sinh(np.pi * (1 - 2 * v)))), u * 360 - 180)
    for f, L in fields(gzip.decompress(raw)):
        if f != 3: continue
        name, keys, vals, feats, ext = "", [], [], [], 4096
        for g, v in fields(L):
            if g == 1: name = v.decode()
            elif g == 2: feats.append(v)
            elif g == 3: keys.append(v.decode())
            elif g == 4: vals.append(value(v))
            elif g == 5: ext = v
        if name not in out: continue
        clip = box(0, 0, ext, ext)
        for e in feats:
            tags, geo, kind = {}, [], 0
            for g, v in fields(e):
                if g == 2: t = ints(v); tags = {keys[t[k]]: vals[t[k+1]] for k in range(0, len(t), 2)}
                elif g == 3: kind = v
                elif g == 4: geo = ints(v)
            if kind == 1: continue
            i = x = y = 0; parts = []
            while i < len(geo):
                cmd, n = geo[i] & 7, geo[i] >> 3; i += 1
                if cmd == 7: continue
                for _ in range(n):
                    x += (geo[i] >> 1) ^ -(geo[i] & 1); y += (geo[i+1] >> 1) ^ -(geo[i+1] & 1); i += 2
                    if cmd == 1: parts.append([])
                    parts[-1].append((x, y))
            if kind == 2:
                for p in parts:
                    if len(p) > 1: out[name].append((tags, place(p, ext), []))
                continue
            polys = []
            for p in parts:
                if len(p) < 3: continue
                a = sum(p[k-1][0] * p[k][1] - p[k][0] * p[k-1][1] for k in range(len(p)))
                if a > 0: polys.append([p, []])
                elif polys: polys[-1][1].append(p)
            for shell, holes in polys:   # przycięte dokładnie do kafelka, żeby sąsiednie części nie nachodziły na siebie
                g = shapely.make_valid(Polygon(shell, holes)).intersection(clip)
                for q in getattr(g, "geoms", [g]):
                    if q.geom_type == "Polygon" and q.area > 4: out[name].append((tags, place(q.exterior.coords[:-1], ext), [place(r.coords[:-1], ext) for r in q.interiors]))
    return out

def mesh(job):
    """Ściany i dach jednego budynku: wierzchołki (x, y, z, u, rodzaj) i trójkąty. Rodzaj: 0 ściana, 1 dach płaski, 2 dach spadzisty."""
    shell, holes, low, high, seed = job
    P = Polygon(shell, holes)
    if not P.is_valid: P = P.buffer(0)
    P = P.simplify(.35)
    if P.geom_type != "Polygon" or P.area < 10: return None
    P = shapely.geometry.polygon.orient(P); V, T, area, tall = [], [], P.area, high - low
    def flat(poly, z, kind):   # z: funkcja punktu albo liczba
        rings = [np.array(r.coords[:-1]) for r in [poly.exterior, *poly.interiors]]; pts = np.concatenate(rings); base = len(V)
        for p in pts: V.append((p[0], p[1], z(p) if callable(z) else z, 0, kind))
        T.extend((mapbox_earcut.triangulate_float64(pts, np.cumsum([len(r) for r in rings]).astype(np.uint32)) + base).tolist())
    def walls(z0, z1):
        for r in [P.exterior, *P.interiors]:
            c, u = np.array(r.coords), 0.
            for a, b in zip(c[:-1], c[1:]):
                l = float(np.hypot(*(b - a)))
                if l < .05: continue
                n = max(1, round(l / 3.2)); k = len(V)   # całe okna na ścianie: u rośnie o liczbę osi, nie o metry
                V.extend([(a[0], a[1], z0, u, 0), (b[0], b[1], z0, u + n, 0), (b[0], b[1], z1, u + n, 0), (a[0], a[1], z1, u, 0)]); T.extend([k, k+1, k+2, k, k+2, k+3]); u += n + 16
    c = np.array(P.exterior.coords[:-1])
    if len(c) == 4 and not P.interiors and high < 17 and low < 1 and 25 < area < 420:   # prostokąt: dach dwuspadowy
        e = [np.hypot(*(c[(k+1) % 4] - c[k])) for k in range(4)]
        if e[0] + e[2] < e[1] + e[3]: c = np.roll(c, -1, 0)
        rise = min(.5 * min(e[0] + e[2], e[1] + e[3]) / 2 * .85, tall * .45, 5.); eave = high - rise; walls(low, eave)
        m1, m2 = (c[1] + c[2]) / 2, (c[3] + c[0]) / 2; k = len(V)
        V.extend([(*c[0], eave, 0, 2), (*c[1], eave, 0, 2), (*m1, high, 1, 2), (*m2, high, 1, 2), (*c[2], eave, 0, 2), (*c[3], eave, 0, 2), (*m2, high, 1, 2), (*m1, high, 1, 2)])
        T.extend([k, k+1, k+2, k, k+2, k+3, k+4, k+5, k+6, k+4, k+6, k+7]); g = len(V)
        for a, b, m in ((c[1], c[2], m1), (c[3], c[0], m2)): q = len(V); V.extend([(*a, eave, 0, 3), (*b, eave, 1, 3), (*m, high, .5, 3)]); T.extend([q, q+1, q+2])
    else:
        inner = P.buffer(-min(3.6, math.sqrt(area) * .22), join_style="mitre") if high < 26 and low < 1 and 60 < area < 3500 and seed % 100 < (75 if high < 20 else 30) else None
        if inner is not None and inner.geom_type == "Polygon" and inner.area > area * .12 and len(inner.exterior.coords) >= 4:
            rise = min(3.4, tall * .3); eave = high - rise; walls(low, eave); out = {(round(p[0], 4), round(p[1], 4)) for r in [P.exterior, *P.interiors] for p in r.coords}
            ring = P.difference(inner)
            for q in getattr(ring, "geoms", [ring]):
                if q.geom_type == "Polygon" and q.area > .5: flat(q, lambda p: eave if (round(p[0], 4), round(p[1], 4)) in out else high, 2)
            flat(inner, high, 1)
        else: walls(low, high); flat(P, high, 1)
    x, y = P.representative_point().coords[0]
    return np.array(V, np.float32), np.array(T, np.uint32), (x, y, high, low, area)

def city(name, pool):
    lat0, lon0, usual = CITIES[name]; A = Archive(); print(name, "z", A.url, flush=True)
    reach = HALF * 1.02 / 111195; n = 2**Z; X = lambda lo: int((lo + 180) / 360 * n); Y = lambda la: int((1 - math.asinh(math.tan(math.radians(la))) / math.pi) / 2 * n)
    dl = reach / math.cos(math.radians(lat0)); tiles = [(x, y) for x in range(X(lon0 - dl), X(lon0 + dl) + 1) for y in range(Y(lat0 + reach), Y(lat0 - reach) + 1)]
    where = [(t, A.find(*t)) for t in tiles]
    with ThreadPoolExecutor(12) as net: raw = list(net.map(lambda w: A.get(*w[1]) if w[1] else None, where))
    layers = {"buildings": [], "roads": [], "water": [], "landuse": []}
    for part in pool.map(decode, [(r, *t, lat0, lon0) for (t, _), r in zip(where, raw) if r], chunksize=4):
        for k in layers: layers[k] += part[k]
    print("kafli:", len(tiles), {k: len(v) for k, v in layers.items()}, flush=True)

    if "--grunt" in sys.argv: return ground_only(name, layers)
    # Budynki. Gdy obrys ma opisane części, liczą się części, inaczej pałac byłby jednym klocem wysokości iglicy.
    B = [(t, s, h) for t, s, h in layers["buildings"] if t.get("kind") in ("building", "building_part") and np.abs(s).max() < HALF]
    polys = [shapely.make_valid(Polygon(s, h)) for _, s, h in B]; part = np.array([t["kind"] == "building_part" for t, *_ in B])
    pid = np.flatnonzero(part); tree = STRtree([polys[i].representative_point() for i in pid]) if len(pid) else None
    known = [(p.centroid.x, p.centroid.y, float(t["height"])) for (t, *_), p in zip(B, polys) if t.get("height")]
    from scipy.spatial import cKDTree
    near = cKDTree([k[:2] for k in known]) if known else None; jobs = []; rng = np.random.default_rng(1)
    for i, ((t, s, h), p) in enumerate(zip(B, polys)):
        high, low = float(t.get("height") or 0), float(t.get("min_height") or 0)
        if not part[i] and tree is not None:
            inside = [pid[k] for k in tree.query(p, predicate="contains")]
            if inside and sum(polys[k].area for k in inside) > .5 * p.area: continue
            if inside: high = min(high or 1e9, min(float(B[k][0].get("height") or 1e9) for k in inside)); high = 0 if high > 1e8 else high
        if high <= 0:
            d, k = near.query((p.centroid.x, p.centroid.y), 5) if near else ([1e9], [0])
            high = low + (float(np.median([known[j][2] for j in k])) if d[-1] < 160 else usual) * rng.uniform(.75, 1.15); high = min(high, 5 + math.sqrt(p.area) * .9)
        if high - low < 2: high = low + 2.5
        jobs.append((s, h, low, high, int(rng.integers(1 << 30))))
    M = [(m, j[4]) for m, j in zip(pool.map(mesh, jobs, chunksize=200), jobs) if m]
    chunk = lambda c: int((c[1] + HALF) // 768) * 16 + int((c[0] + HALF) // 768); M.sort(key=lambda m: chunk(m[0][2]))
    nv, ni = sum(len(m[0][0]) for m in M), sum(len(m[0][1]) for m in M); verts = np.zeros(nv, [("p", "<f4", 4), ("id", "<u4")]); idx = np.zeros(ni, "<u4"); info = np.zeros((len(M), 6), "<f4"); seeds = np.zeros(len(M), "<u4")
    first = np.zeros(257, "<u4"); tops = np.zeros(256, "<f4"); a = b = 0
    for k, ((v, t, c), seed) in enumerate(M):
        verts["p"][a:a+len(v)] = v[:, :4]; verts["id"][a:a+len(v)] = k | v[:, 4].astype(np.uint32) << 28; idx[b:b+len(t)] = t + a; info[k] = (*c, 0); seeds[k] = seed; q = chunk(c); a += len(v); b += len(t); first[q + 1] = b; tops[q] = max(tops[q], c[2])
    first = np.maximum.accumulate(first)
    print(f"budynków: {len(M)}, wierzchołków: {nv}, trójkątów: {ni // 3}, najwyższy {info[:, 2].max():.0f} m", flush=True)

    ground = ground_map(layers, [(s, h) for s, h, low, *_ in jobs if low < 3]); N = len(ground) * 2
    out = ROOT / f"miasto-{name}.bin"; packed = zlib.compress(ground.tobytes(), 3)
    with open(out, "wb") as f:
        f.write(struct.pack("<4sIddddIIIIQ", b"MIAS", 1, lat0, lon0, HALF, CELL, N // 2, len(M), nv, ni, len(packed)))
        for a in (first, tops, info, seeds, verts, idx): f.write(a.tobytes())
        f.write(packed)
    cv2.imwrite(str(ROOT / f"podglad-{name}.png"), cv2.resize(ground[::-1, :, [1, 2, 0]], (1024, 1024), interpolation=cv2.INTER_AREA)) if "--podglad" in sys.argv else None
    print("gotowe:", out, out.stat().st_size // 10**6, "MB", flush=True)

def ground_only(name, layers):   # obrysy domów z trójkątów dachów w gotowym pliku
    out = ROOT / f"miasto-{name}.bin"; b = out.read_bytes(); f = "<4sIddddIIIIQ"; nb, nv, ni, n = struct.unpack_from(f, b)[7:]; at = struct.calcsize(f) + 257 * 4 + 256 * 4
    low = np.frombuffer(b, "<f4", nb * 6, at).reshape(-1, 6)[:, 3]; at += nb * 28; v = np.frombuffer(b, [("p", "<f4", 4), ("id", "<u4")], nv, at); t = np.frombuffer(b, "<u4", ni, at + nv * 20).reshape(-1, 3); assert at + nv * 20 + ni * 4 + n == len(b)
    k = v["id"][t[:, 0]]; t = t[np.isin(k >> 28, (1, 2)) & (low[k & 0xFFFFFFF] < 3)]; packed = zlib.compress(ground_map(layers, [(q, []) for q in v["p"][t][:, :, :2]]).tobytes(), 3)
    part = out.with_suffix(".tmp"); part.write_bytes(b[:struct.calcsize(f) - 8] + struct.pack("<Q", len(packed)) + b[struct.calcsize(f):len(b) - n] + packed); part.replace(out); print("odświeżony grunt:", out, flush=True)

def ground_map(layers, houses):
    # Mapa gruntu, rysowana co 1 m, zapisana co 2 m jako odległość ze znakiem: w środku dodatnia, 0,1 m na jednostkę.
    N = int(2 * HALF); canvas = lambda: np.zeros((N, N), np.uint8); px = lambda c: np.round((np.asarray(c) + HALF) * 16 - 8).astype(np.int32)
    def fill(img, s, h, v=1): cv2.fillPoly(img, [px(s), *[px(r) for r in h]], v, shift=4)
    def line(img, c, w, v=1): cv2.polylines(img, [px(c)], False, v, max(1, round(w)), shift=4)
    WIDE = {"highway": 13, "major_road": 11, "medium_road": 9, "minor_road": 6.5, "other": 4}
    road, water, green, house, path = canvas(), canvas(), canvas(), canvas(), canvas()
    for t, c, h in layers["water"]:
        if len(c) > 2 and (h or np.hypot(*(c[0] - c[-1])) < 1e9) and t.get("kind") not in ("stream", "ditch", "drain") and Polygon(c).area > 200: fill(water, c, h)
    for t, s, h in layers["landuse"]:
        k = t.get("kind")
        if k in ("park", "grass", "garden", "forest", "wood", "cemetery", "golf_course", "nature_reserve", "meadow", "farmland", "allotments", "recreation_ground", "village_green", "scrub", "orchard", "grassland", "playground", "zoo", "national_park", "protected_area", "flowerbed", "dog_park"): fill(green, s, h)
    for t, c, h in layers["roads"]:
        if t.get("is_tunnel"): continue                      # Trasa W-Z idzie pod placem Zamkowym, a nie po nim
        k, d = t.get("kind"), str(t.get("kind_detail", ""))
        if k == "path": line(path, c, 3)
        elif k in WIDE and d not in ("service", "pier"): line(road, c, WIDE[k] * (1.25 if d in ("primary", "trunk") else .8 if d in ("tertiary", "residential") and k != "minor_road" else 1))
        elif k == "other" or d == "service": line(road, c, 3.6)
    for s, h in houses: fill(house, s, h)
    green[(road | path | house | water) > 0] = 0; road[house > 0] = 0
    def sdf(m):
        d = cv2.distanceTransform(m, cv2.DIST_L2, 5) - cv2.distanceTransform(1 - m, cv2.DIST_L2, 5); d = d.reshape(N // 2, 2, N // 2, 2).mean((1, 3)); return np.clip(np.round(128 + d * 10), 0, 255).astype(np.uint8)
    ground = np.stack([sdf(road), sdf(water), sdf(green), sdf(house)], -1); print("jezdnie %.0f%%, woda %.0f%%, zieleń %.0f%%, zabudowa %.0f%%" % tuple(100 * m.mean() for m in (road, water, green, house)))
    return ground

if __name__ == "__main__":
    names = [a for a in sys.argv[1:] if not a.startswith("-")] or list(CITIES)
    with ProcessPoolExecutor(14) as pool:
        for n in names: city(n, pool)
