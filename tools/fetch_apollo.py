#!/usr/bin/env python3
"""Rzeczy, które zostały na lądowiskach Apollo -> assets/moon/obiekty.bin

Lądownik: model NASA (NASA-3D-Resources, domena publiczna). Na Księżycu został tylko dolny człon, bo górnym astronauci odlecieli, więc górny odcinamy.
Łazik, flaga, stacja ALSEP, lustro laserowe i plecaki są złożone z prostych brył według wymiarów z dokumentacji.
Uruchom: python3 -P tools/fetch_apollo.py [--draco KATALOG]   (wymaga numpy; dekoder Draco pobiera przez apt-get download, bez instalowania)
"""
import json, math, os, struct, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
OUT = Path(__file__).resolve().parent.parent / "assets/moon/obiekty.bin"; URL = "https://raw.githubusercontent.com/nasa/NASA-3D-Resources/master/3D%20Models/Apollo%20Lunar%20Module/Apollo%20Lunar%20Module.glb"
FOIL, GREY, BLACK, WHITE, RED, BLUE, AMBER, MESH, GLASS = range(9)      # materiały: numery jak w car.frag

def lander(glb, tool, tmp):
    b = Path(glb).read_bytes(); n = struct.unpack_from("<I", b, 12)[0]; j = json.loads(b[20:20+n]); blob = b[28+n:]; tris = []
    kind = {}
    for i, m in enumerate(j["materials"]):
        c = m.get("pbrMetallicRoughness", {}).get("baseColorFactor"); kind[i] = GREY if c is None else FOIL if c[0] > c[2] * 3 else BLACK if max(c[:3]) < .3 else AMBER if c[0] > c[2] * 1.4 else GREY
    env = dict(os.environ, LD_LIBRARY_PATH=str(next(Path(tool).rglob("libdraco.so*")).parent)); exe = next(Path(tool).rglob("draco_decoder*"))
    for k, p in enumerate(p for m in j["meshes"] for p in m["primitives"]):
        a = j["accessors"][p["attributes"]["POSITION"]]
        wide = max(abs(a[q][i]) for q in ("min", "max") for i in (0, 2))
        if a["max"][1] > 3.45 and wide < 3.0 or a["min"][1] > 2.95: continue        # górny człon; nogi sięgają dalej na boki
        v = j["bufferViews"][p["extensions"]["KHR_draco_mesh_compression"]["bufferView"]]; f = Path(tmp) / f"{k}.drc"; f.write_bytes(blob[v.get("byteOffset", 0):v.get("byteOffset", 0) + v["byteLength"]]); o = f.with_suffix(".obj")
        subprocess.run([str(exe), "-i", str(f), "-o", str(o)], env=env, check=True, capture_output=True); P, N, T = [], [], []
        for l in o.read_text().splitlines():
            w = l.split()
            if not w: continue
            if w[0] == "v": P.append([float(x) for x in w[1:4]])
            elif w[0] == "vn": N.append([float(x) for x in w[1:4]])
            elif w[0] == "f": q = [x.split("/") for x in w[1:]]; T.append([(int(x[0]) - 1, int(x[2]) - 1 if len(x) > 2 and x[2] else -1) for x in q[:3]])
        P = np.array(P); N = np.array(N) if N else None; T = np.array(T); t = P[T[..., 0]]; face = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); face /= np.linalg.norm(face, axis=1, keepdims=True) + 1e-12; m = N[T[..., 1]] if N is not None and T[..., 1].min() >= 0 else np.repeat(face[:, None], 3, 1)
        turn = lambda q: np.stack([q[..., 0], -q[..., 2], q[..., 1]], -1); tris.append((turn(t), turn(m), np.full(len(t), kind[p.get("material", 0)])))
    t, m, k = (np.concatenate(x) for x in zip(*tris)); print("lądownik, części:", len(tris), "od", t.min((0, 1)).round(2), "do", t.max((0, 1)).round(2)); top = t[k == FOIL][..., 2]; print("folia do", np.percentile(top, 99.5).round(2), "całość do", t[..., 2].max().round(2)); t[..., 2] -= t[..., 2].min(); return t, m, k

class Kit:                                                             # proste bryły z normalnymi
    def __init__(s): s.t, s.n, s.k = [], [], []
    def quad(s, a, b, c, d, k, n=None):
        q = np.array([a, b, c, d], float); f = np.cross(q[1] - q[0], q[2] - q[0]); f /= np.linalg.norm(f) + 1e-12; n = np.repeat(f[None], 4, 0) if n is None else np.array(n, float)
        for i in ((0, 1, 2), (0, 2, 3)): s.t.append(q[list(i)]); s.n.append(n[list(i)]); s.k.append(k)
    def box(s, c, h, k, yaw=0., tilt=0.):
        R = np.array([[math.cos(yaw), -math.sin(yaw), 0], [math.sin(yaw), math.cos(yaw), 0], [0, 0, 1]]) @ np.array([[math.cos(tilt), 0, math.sin(tilt)], [0, 1, 0], [-math.sin(tilt), 0, math.cos(tilt)]]); c = np.array(c, float)
        for ax in range(3):
            for sg in (-1, 1):
                u, v = [(1, 2), (2, 0), (0, 1)][ax]; P = []
                for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))[::sg]: p = np.zeros(3); p[ax] = sg * h[ax]; p[u] = a * h[u]; p[v] = b * h[v]; P.append(c + R @ p)
                s.quad(*P, k)
    def rod(s, a, b, r, k, n=8, r2=None):
        a, b = np.array(a, float), np.array(b, float); d = b - a; d /= np.linalg.norm(d); e = np.cross(d, [0, 0, 1] if abs(d[2]) < .9 else [1, 0, 0]); e /= np.linalg.norm(e); f = np.cross(d, e); r2 = r if r2 is None else r2; C = [math.cos(2 * math.pi * i / n) * e + math.sin(2 * math.pi * i / n) * f for i in range(n + 1)]
        for i in range(n): s.quad(a + C[i] * r, a + C[i+1] * r, b + C[i+1] * r2, b + C[i] * r2, k, [C[i], C[i+1], C[i+1], C[i]]); s.quad(a, a + C[i+1] * r, a + C[i] * r, a, k); s.quad(b, b + C[i] * r2, b + C[i+1] * r2, b, k)
    def done(s): return np.array(s.t), np.array(s.n), np.array(s.k)

def rover():                                                           # LRV: 3,1 x 1,83 m, koła z drucianej siatki, antena parasolowa
    m = Kit(); m.box((0, 0, .50), (1.48, .52, .035), GREY); m.box((1.05, 0, .62), (.38, .50, .10), FOIL); m.box((-1.2, 0, .74), (.30, .46, .16), GREY)
    for x in (-1.15, 1.15):
        m.rod((x, -.78, .41), (x, .78, .41), .03, GREY)
        for y in (-.91, .91):
            for i in range(20):
                a, b = 2 * math.pi * i / 20, 2 * math.pi * (i + 1) / 20; p = lambda q, w, r=.41: (x + r * math.cos(q), y + w, .41 + r * math.sin(q)); na, nb = (math.cos(a), 0, math.sin(a)), (math.cos(b), 0, math.sin(b)); m.quad(p(a, -.115), p(b, -.115), p(b, .115), p(a, .115), MESH, [na, nb, nb, na]); m.quad(p(a, 0, .02), p(b, 0, .02), p(b, 0, .24), p(a, 0, .24), GREY)
                if 2 < i < 9: m.quad(p(a, -.17, .50), p(b, -.17, .50), p(b, .17, .50), p(a, .17, .50), AMBER, [na, nb, nb, na])
    for y in (-.42, .42): m.box((-.25, y, .80), (.25, .22, .02), WHITE); m.box((-.55, y, 1.10), (.02, .22, .30), WHITE, 0, -.18); [m.rod((-.25 + dx, y + dy, .53), (-.25 + dx, y + dy, .80), .012, GREY) for dx in (-.2, .2) for dy in (-.18, .18)]
    m.box((.45, 0, .98), (.03, .20, .14), BLACK, 0, -.4); m.rod((.45, 0, .53), (.45, 0, .9), .02, GREY); m.rod((1.35, .25, .6), (1.35, .25, 2.05), .016, GREY)
    c = np.array((1.35, .25, 2.05)); d = np.array((.5, 0, .866)); e = np.array((.866, 0, -.5)); f = np.array((0, 1., 0)); R = [(0, 0), (.25, .05), (.48, .18)]
    for i in range(16):
        a, b = 2 * math.pi * i / 16, 2 * math.pi * (i + 1) / 16
        for (r0, z0), (r1, z1) in zip(R, R[1:]): g = lambda q, r, z: c + d * z + (e * math.cos(q) + f * math.sin(q)) * r; m.quad(g(a, r0, z0), g(b, r0, z0), g(b, r1, z1), g(a, r1, z1), AMBER)
    m.box((1.42, -.30, .95), (.12, .08, .08), WHITE); m.rod((1.42, -.30, .6), (1.42, -.30, .9), .02, GREY); return m.done()
def flag(fallen=False):
    m = Kit(); m.rod((0, 0, 0), (0, 0, 2.1), .013, GREY); m.rod((0, 0, 2.08), (1.25, 0, 2.08), .009, GREY); w, h, nx, ny = 1.25, .80, 26, 13
    z = lambda x, y: .035 * math.sin(x * 9 + y * 2) + .02 * math.sin(x * 21 - y * 5)
    for i in range(nx):
        for k in range(ny):
            x0, x1, y0, y1 = i / nx, (i + 1) / nx, k / ny, (k + 1) / ny; col = BLUE if x0 < .4 and y0 > 6 / 13 - .01 else RED if k % 2 == 0 else WHITE
            if col == BLUE and (i * 7 + k * 5) % 6 == 0: col = WHITE
            P = [(x * w, z(x * w, y * h), 2.07 - h + y * h) for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1))]; m.quad(*P, col)
    t, n, k = m.done()
    if fallen: r = lambda q: np.stack([q[..., 0], -q[..., 2], q[..., 1]], -1); t, n = r(t), r(n); t[..., 2] = np.abs(t[..., 2]) * .8 + .02   # tę z Apollo 11 przewrócił podmuch przy starcie
    return t, n, k
def station():                                                         # ALSEP: centrala z anteną, generator RTG, sejsmometr pod folią, kable
    m = Kit(); m.box((0, 0, .32), (.33, .33, .05), WHITE); m.box((0, 0, .15), (.30, .30, .13), FOIL); m.rod((0, 0, .37), (0, 0, 1.05), .012, GREY); m.rod((-.05, 0, 1.0), (.22, 0, 1.32), .03, WHITE)
    m.rod((3.2, 1.0, 0), (3.2, 1.0, .46), .20, BLACK, 12); [m.box((3.2 + .27 * math.cos(a), 1. + .27 * math.sin(a), .25), (.10, .006, .19), BLACK, a) for a in np.arange(8) * math.pi / 4]; m.rod((-2.4, 1.6, 0), (-2.4, 1.6, .22), .13, AMBER, 12); m.rod((-2.4, 1.6, 0), (-2.4, 1.6, .02), .75, AMBER, 16)
    m.box((1.2, -2.6, .25), (.14, .14, .14), WHITE); [m.rod((1.2, -2.6, .2), (1.2 + .25 * math.cos(a), -2.6 + .25 * math.sin(a), 0), .008, GREY) for a in (0, 2.1, 4.2)]
    for q in ((3.2, 1.), (-2.4, 1.6), (1.2, -2.6)):
        for i in range(12): a, b = i / 12, (i + 1) / 12; f = lambda s: (q[0] * s + .25 * math.sin(s * 9), q[1] * s + .2 * math.sin(s * 7), .012); m.rod(f(a), f(b), .012, AMBER, 4)
    return m.done()
def mirror():                                                          # lustro do pomiaru odległości laserem: 100 narożników w panelu 46 cm
    m = Kit(); m.box((0, 0, .20), (.24, .24, .03), GREY, 0, .35)
    for i in range(10):
        for k in range(10): u, v = -.2 + .044 * i, -.2 + .044 * k; m.rod((u * .94 + .08, v, .235 - u * .34), (u * .94 + .083, v, .242 - u * .34), .017, GLASS, 6)
    m.box((-.12, 0, .09), (.02, .2, .09), GREY); return m.done()
def litter():                                                          # plecaki i torby, które wyrzucono przed odlotem, żeby zabrać więcej skał
    m = Kit(); m.box((0, 0, .15), (.33, .22, .14), WHITE, .4); m.box((.9, .5, .13), (.33, .22, .13), WHITE, 1.7); m.box((-.7, .8, .10), (.2, .14, .10), WHITE, .9); m.box((.3, -.8, .05), (.22, .16, .05), GREY, 2.2); m.rod((1.6, -.2, .02), (2.3, -.5, .03), .012, GREY); return m.done()

if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        tool = Path(sys.argv[sys.argv.index("--draco") + 1]) if "--draco" in sys.argv else Path(tmp)
        if tool == Path(tmp):
            subprocess.run(["apt-get", "download", "draco", "libdraco8"], cwd=tmp, check=True, capture_output=True)
            for d in Path(tmp).glob("*.deb"): subprocess.run(["dpkg-deb", "-x", str(d), tmp], check=True)
        glb = Path(tmp) / "lm.glb"; subprocess.run(["curl", "-4", "-sSfL", "--retry", "3", "-m", "120", "-A", "Mozilla/5.0", "-o", str(glb), URL], check=True); models = [lander(glb, tool, tmp), rover(), flag(), flag(True), station(), mirror(), litter()]
    rows, data = [], []; at = 0
    for t, n, k in models:
        n = n / (np.linalg.norm(n, axis=-1, keepdims=True) + 1e-12); v = np.zeros((len(t), 3), [("p", "<f4", 3), ("n", "<u4"), ("uv", "<f4", 2)]); q = np.round(n * 127).astype(np.int64) & 255; v["p"] = t; v["n"] = q[..., 0] | q[..., 1] << 8 | q[..., 2] << 16 | k[:, None] << 24; v["uv"] = t[..., :2] + t[..., 2:]; rows.append((at, len(t) * 3)); at += len(t) * 3; data.append(v.tobytes())
    OUT.parent.mkdir(parents=True, exist_ok=True); OUT.write_bytes(struct.pack("<4s2I", b"KSOB", len(rows), at) + b"".join(struct.pack("<2I", *r) for r in rows) + b"".join(data)); print("gotowe:", [r[1] // 3 for r in rows], "trójkątów,", OUT.stat().st_size // 1000, "kB")
