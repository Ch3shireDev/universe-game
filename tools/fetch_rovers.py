#!/usr/bin/env python3
"""Łaziki i lądowniki na Marsie z NASA 3D Resources (domena publiczna) -> assets/mars/obiekty.bin
Kolejno: Curiosity, Perseverance, InSight, Viking, Spirit/Opportunity, Ingenuity. Tekstury zamieniamy na barwę każdego trójkąta.
Uruchom: python3 -P tools/fetch_rovers.py [--draco KATALOG] [--modele KATALOG]   (wymaga: Blender, numpy, Pillow; dekoder Draco pobiera bez instalowania)
"""
import io, json, math, os, struct, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from PIL import Image
HERE = Path(__file__).resolve().parent; OUT = HERE.parent / "assets/mars/obiekty.bin"; B = "https://raw.githubusercontent.com/nasa/NASA-3D-Resources/master/3D%20Models/"
MODELS = [("curiosity.blend", "Curiosity%20Rover%20(MSL)/Curiosity%20Rover%20(MSL)%20(Clean).blend", 0, 2.2, 0), ("perseverance.glb", "Mars%202020%20Perseverance%20Rover/Mars%202020%20Perseverance%20Rover.glb", 0, 2.2, 0), ("insight.glb", "InSight%20Cruise%20Lander/InSight%20Cruise%20Lander%20(panels%20deployed).glb", 0, 0, 6.0),
          ("viking.glb", "Viking%20Lander/Viking%20Lander.glb", 0, 0, 3.0), ("mer.blend", "Mars%20Exploration%20Rover%20-%20Spirit%20and%20Opportunity/Mars%20Exploration%20Rover%20-%20Spirit%20and%20Opportunity.blend", 0, 1.54, 0), ("ingenuity.glb", "Ingenuity%20Mars%20Helicopter/Ingenuity%20Mars%20Helicopter.glb", 0, .49, 0)]   # plik, adres, obrót (stopnie), wysokość albo rozpiętość w metrach

def glb(path, tool, tmp):
    b = Path(path).read_bytes(); n = struct.unpack_from("<I", b, 12)[0]; j = json.loads(b[20:20+n]); blob = b[28+n:]; view = lambda k: blob[j["bufferViews"][k].get("byteOffset", 0):][:j["bufferViews"][k]["byteLength"]]; images, T, N, U, I, C = {}, [], [], [], [], []
    env = dict(os.environ, LD_LIBRARY_PATH=str(next(Path(tool).rglob("libdraco.so*")).parent)); exe = next(Path(tool).rglob("draco_decoder*"))
    def read(k):
        a = j["accessors"][k]; w = {"SCALAR": 1, "VEC2": 2, "VEC3": 3}[a["type"]]; d = {5126: "<f4", 5125: "<u4", 5123: "<u2", 5121: "u1"}[a["componentType"]]; v = j["bufferViews"][a["bufferView"]]; raw = view(a["bufferView"])[a.get("byteOffset", 0):]; st = v.get("byteStride", 0); s = np.dtype(d).itemsize * w
        return (np.frombuffer(raw, d, a["count"] * w).reshape(-1, w) if st in (0, s) else np.stack([np.frombuffer(raw, d, w, i * st) for i in range(a["count"])]))
    def prim(p, M):
        e = p.get("extensions", {}).get("KHR_draco_mesh_compression")
        if e:
            f = Path(tmp) / "a.drc"; f.write_bytes(view(e["bufferView"])); o = Path(tmp) / "a.obj"; subprocess.run([str(exe), "-i", str(f), "-o", str(o)], env=env, check=True, capture_output=True); P, X, Q, F = [], [], [], []
            for l in o.read_text().splitlines():
                w = l.split()
                if not w: continue
                if w[0] == "v": P.append(w[1:4])
                elif w[0] == "vt": X.append(w[1:3])
                elif w[0] == "vn": Q.append(w[1:4])
                elif w[0] == "f": F.append([[int(y) if y else 0 for y in (x + "//").split("/")[:3]] for x in w[1:4]])
            P, X, Q, F = np.array(P, float), np.array(X, float).reshape(-1, 2), np.array(Q, float).reshape(-1, 3), np.array(F) - 1; t = P[F[..., 0]]; u = X[F[..., 1]] if len(X) else np.zeros((len(F), 3, 2)); q = Q[F[..., 2]] if len(Q) else None
        else: ix = read(p["indices"]).reshape(-1, 3) if "indices" in p else np.arange(j["accessors"][p["attributes"]["POSITION"]]["count"]).reshape(-1, 3); a = p["attributes"]; t = read(a["POSITION"])[ix].astype(float); q = read(a["NORMAL"])[ix].astype(float) if "NORMAL" in a else None; u = read(a["TEXCOORD_0"])[ix].astype(float) if "TEXCOORD_0" in a else np.zeros((len(ix), 3, 2))
        if q is None: g = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); q = np.repeat(g[:, None], 3, 1)
        m = j["materials"][p["material"]] if "material" in p else {}; pb = m.get("pbrMetallicRoughness", {}); c = np.array(pb.get("baseColorFactor", [1, 1, 1, 1])[:3]); k = -1
        if m.get("alphaMode") == "BLEND" and pb.get("baseColorFactor", [1, 1, 1, 1])[3] < .3: return
        if "baseColorTexture" in pb:
            tx = j["textures"][pb["baseColorTexture"]["index"]]; k = tx.get("source", tx.get("extensions", {}).get("EXT_texture_webp", {}).get("source"))
            if k not in images: i = j["images"][k]; images[k] = np.asarray(Image.open(io.BytesIO(view(i["bufferView"]))).convert("RGB"))
        T.append(t @ M[:3, :3].T + M[:3, 3]); N.append(q @ np.linalg.pinv(M[:3, :3])); U.append(u); I.append(np.full(len(t), k)); C.append(np.repeat(np.clip(c, 0, 1)[None] ** (1 / 2.2), len(t), 0))
    def walk(k, M):
        x = j["nodes"][k]
        if "matrix" in x: L = np.array(x["matrix"], float).reshape(4, 4).T
        else:
            L = np.eye(4); a, b2, c, d = x.get("rotation", [0, 0, 0, 1]); s = x.get("scale", [1, 1, 1]); L[:3, :3] = np.array([[1-2*(b2*b2+c*c), 2*(a*b2-c*d), 2*(a*c+b2*d)], [2*(a*b2+c*d), 1-2*(a*a+c*c), 2*(b2*c-a*d)], [2*(a*c-b2*d), 2*(b2*c+a*d), 1-2*(a*a+b2*b2)]]) * np.array(s); L[:3, 3] = x.get("translation", [0, 0, 0])
        M = M @ L
        if "mesh" in x: [prim(p, M) for p in j["meshes"][x["mesh"]]["primitives"]]
        for c in x.get("children", []): walk(c, M)
    up = np.array([[1, 0, 0, 0], [0, 0, -1, 0], [0, 1, 0, 0], [0, 0, 0, 1.]]); [walk(k, up) for k in j["scenes"][j.get("scene", 0)]["nodes"]]; ids = {k: i for i, k in enumerate(images)}; return np.concatenate(T), np.concatenate(N), np.concatenate(U), np.array([ids.get(k, -1) for k in np.concatenate(I)]), np.concatenate(C), list(images.values())

def split(t, n, u, i, c, size):                                        # duże trójkąty z teksturą dzielimy, bo każdy dostanie tylko jedną barwę
    for _ in range(6):
        e = np.linalg.norm(t - np.roll(t, -1, 1), axis=-1); big = (e.max(1) > size) & (i >= 0)
        if not big.any() or len(t) > 260000: break
        k = e.argmax(1); r = np.arange(len(t)); rot = lambda a: np.stack([a[r, k], a[r, (k + 1) % 3], a[r, (k + 2) % 3]], 1)[big]; A = [rot(x) for x in (t, n, u)]; mid = [(x[:, 0] + x[:, 1]) / 2 for x in A]; one = [np.stack([x[:, 0], m, x[:, 2]], 1) for x, m in zip(A, mid)]; two = [np.stack([m, x[:, 1], x[:, 2]], 1) for x, m in zip(A, mid)]
        t, n, u = (np.concatenate([a[~big], p, q]) for a, p, q in zip((t, n, u), one, two)); i = np.concatenate([i[~big], i[big], i[big]]); c = np.concatenate([c[~big], c[big], c[big]])
    return t, n, u, i, c

if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        arg = lambda k: Path(sys.argv[sys.argv.index(k) + 1]) if k in sys.argv else None; tool, src = arg("--draco"), arg("--modele")
        if tool is None:
            tool = Path(tmp); subprocess.run(["apt-get", "download", "draco", "libdraco8"], cwd=tmp, check=True, capture_output=True)
            for d in Path(tmp).glob("*.deb"): subprocess.run(["dpkg-deb", "-x", str(d), tmp], check=True)
        rows, data, at = [], [], 0
        for name, url, yaw, high, span in MODELS:
            f = (src or Path(tmp)) / name
            if not f.exists(): subprocess.run(["curl", "-4", "-sSfL", "--retry", "3", "-m", "200", "-A", "Mozilla/5.0", "-o", str(f), B + url], check=True)
            if name.endswith(".blend"):
                z = Path(tmp) / "a.npz"; subprocess.run(["blender", "-b", "--python", str(HERE / "rovers_blender.py"), "--", str(f), str(z)], check=True, capture_output=True); q = np.load(z); t, n, u, i, c, img = q["t"], q["n"], q["u"].copy(), q["i"], q["c"], [q[f"img{k}"] for k in range(sum(x.startswith("img") for x in q.files))]; u[..., 1] = 1 - u[..., 1]
            else: t, n, u, i, c, img = glb(f, tool, tmp)
            lo, hi = np.percentile(t.reshape(-1, 3), .02, 0), np.percentile(t.reshape(-1, 3), 99.98, 0); k = high / (hi[2] - lo[2]) if high else span / max(hi[0] - lo[0], hi[1] - lo[1]); mid = (lo + hi) / 2; t = (t - np.array([mid[0], mid[1], lo[2]])) * k; a = math.radians(yaw); R = np.array([[math.cos(a), -math.sin(a), 0], [math.sin(a), math.cos(a), 0], [0, 0, 1]]); t, n = t @ R.T, n @ R.T
            t, n, u, i, c = split(t, n, u, i, c, .06); col = c.copy()
            for w in range(len(img)):
                s = i == w
                if s.any(): H, W = img[w].shape[:2]; acc = 0; [acc := acc + img[w][np.clip((p[:, 1] % 1 * H).astype(int), 0, H - 1), np.clip((p[:, 0] % 1 * W).astype(int), 0, W - 1)] / 255. for p in (u[s].mean(1), u[s][:, 0] * .6 + u[s].mean(1) * .4, u[s][:, 1] * .6 + u[s].mean(1) * .4, u[s][:, 2] * .6 + u[s].mean(1) * .4)]; col[s] = acc / 4
            n = n / (np.linalg.norm(n, axis=-1, keepdims=True) + 1e-12); q8 = np.round(n * 127).astype(np.int64) & 255; rgb = np.clip(np.round(col * 255), 0, 255).astype(np.int64); metal = np.where((np.ptp(rgb, axis=1) < 16) & (rgb.max(1) > 90) & (rgb.max(1) < 215), 90, 15)
            v = np.zeros((len(t), 3), [("p", "<f4", 3), ("n", "<u4"), ("uv", "<f4", 2)]); v["p"] = t; v["n"] = q8[..., 0] | q8[..., 1] << 8 | q8[..., 2] << 16 | 15 << 24; v["uv"][..., 0] = (rgb[:, 0] * 256 + rgb[:, 1])[:, None]; v["uv"][..., 1] = (rgb[:, 2] * 256 + metal)[:, None]; rows.append((at, len(t) * 3)); at += len(t) * 3; data.append(v.tobytes()); print(name, len(t), "trójkątów, wymiary", (t.max((0, 1)) - t.min((0, 1))).round(2), "obrazów", len(img), "średnia barwa", rgb.mean(0).round(), flush=True)
        OUT.parent.mkdir(parents=True, exist_ok=True); OUT.write_bytes(struct.pack("<4s2I", b"MAOB", len(rows), at) + b"".join(struct.pack("<2I", *r) for r in rows) + b"".join(data)); print("gotowe:", OUT.stat().st_size // 10**6, "MB")
