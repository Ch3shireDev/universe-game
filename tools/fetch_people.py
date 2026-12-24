#!/usr/bin/env python3
"""Ludzie: Microsoft Rocketbox (licencja MIT) -> assets/people/ludzie.bin

Pobiera wybrane postacie i ruchy, przerabia je Blenderem i pakuje w jeden plik: siatki w czterech stopniach dokładności, szkielet, ruchy
i tekstury skompresowane pod kartę (BC3, BC5). Pobiera ok. 2,5 GB do katalogu tymczasowego, zostawia ok. 0,2 GB.
Uruchom: python3 -P tools/fetch_people.py [katalog tymczasowy]   (wymaga: blender, numpy, opencv-python, Pillow)
"""
import math, struct, subprocess, sys, tempfile, urllib.parse
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path
import cv2, numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent; OUT = ROOT / "assets/people"; BASE = "https://raw.githubusercontent.com/microsoft/Microsoft-Rocketbox/master/Assets/"
WOMEN = {1: "f001", 2: "f002", 3: "f003", 4: "f004", 5: "f005", 6: "f202", 7: "f007", 8: "f008", 9: "f009", 11: "f011", 12: "f012", 13: "f019", 14: "f017", 15: "f018", 17: "f006"}
MEN = {1: "m002", 2: "m003", 3: "m004", 4: "m006", 5: "m009", 6: "m011", 7: "m013", 8: "m014", 9: "m017", 10: "m024", 11: "m001", 12: "m007", 13: "m010", 14: "m012", 16: "m019", 17: "m022", 18: "m023", 20: "m027"}
PEOPLE = [(f"Female_Adult_{k:02d}", v, 1, "Adults") for k, v in WOMEN.items()] + [(f"Male_Adult_{k:02d}", v, 0, "Adults") for k, v in MEN.items()] + [(f"Female_Child_{k:02d}", v, 3, "Children") for k, v in ((1, "cf001"), (2, "cf011"))] + [(f"Male_Child_{k:02d}", v, 2, "Children") for k, v in ((1, "cm001"), (2, "cm012"))]
# Grupy ruchów jak Crowd::Pose: 0 chód, 1 stanie, 2 siedzenie, 3 zdjęcie, 4 rozmowa (mówi), 5 rozmowa (słucha)
CLIPS = {0: ["walk_neutral_01", "walk_neutral_02", "walk_neutral_03", "walk_stroll_01", "walk_slow_01"], 1: ["idle_neutral_01", "idle_neutral_03", "idle_neutral_05", "idle_waiting_01", "idle_look_around_01", "cell_phone_textmessage", "idle_breathe_01"],
         2: ["sit_table_idle_neutral_01", "sit_table_idle_relaxed_01", "sit_table_idle_waiting_01", "sit_table_idle_look_around", "sit_table_gestic_thoughtful"], 3: ["take_picture"], 4: ["gestic_talk_neutral_01", "gestic_talk_neutral_02", "gestic_talk_relaxed_01", "gestic_talk_excited_01"], 5: ["gestic_listen_neutral_01", "gestic_listen_accept_01", "gestic_listen_relaxed_01", "gestic_laugh_low"]}
MOTIONS = [(f"{s}_{n}", 1 if s == "f" else 0, g) for g, l in CLIPS.items() for n in l for s in "fm"]
CS, NS, BODY, KEEP = 1024, 512, 22, 52                   # kości: 22 ciała, potem 30 palców; kolejność ustala people_blender.py

def get(job):
    url, path = job
    if path.exists() and path.stat().st_size: return True
    ok = subprocess.run(["curl", "-4", "-sSf", "--compressed", "--retry", "3", "-m", "180", "-A", "Mozilla/5.0", "-o", str(path) + ".part", (BASE + urllib.parse.quote(url)).replace("Assets/../", "")], capture_output=True).returncode == 0
    if ok: Path(str(path) + ".part").rename(path)
    return ok

def blocks(a):                                               # obraz -> bloki 4x4
    h, w, c = a.shape; return a.reshape(h // 4, 4, w // 4, 4, c).swapaxes(1, 2).reshape(-1, 16, c)
def bc4(v):                                                  # jeden kanał, 8 bajtów na blok
    v = v.astype(np.float32); hi, lo = v.max(1), v.min(1); hi8, lo8 = np.ceil(hi).astype(np.uint8), np.floor(lo).astype(np.uint8); same = hi8 == lo8; span = np.where(same, 1, hi8.astype(np.float32) - lo8)
    t = np.clip(np.round((hi8[:, None] - v) / span[:, None] * 7), 0, 7).astype(np.uint64); code = np.where(t == 0, 0, np.where(t == 7, 1, t + 1)).astype(np.uint64); code[same] = 0
    bits = np.zeros(len(v), np.uint64)
    for i in range(16): bits |= code[:, i] << np.uint64(3 * i)
    return (hi8.astype(np.uint64) | lo8.astype(np.uint64) << np.uint64(8) | bits << np.uint64(16)).astype("<u8")
def bc1(c):                                                  # barwa: końce wzdłuż głównej osi rozrzutu
    c = c.astype(np.float32); m = c.mean(1, keepdims=True); d = c - m; cov = np.einsum("nij,nik->njk", d, d); ax = np.ones((len(c), 3), np.float32)
    for _ in range(6): ax = np.einsum("nij,nj->ni", cov, ax) + 1e-6; ax /= np.linalg.norm(ax, axis=1, keepdims=True)
    t = np.einsum("nij,nj->ni", d, ax); a, b = (m[:, 0] + ax * t.max(1, keepdims=True)), (m[:, 0] + ax * t.min(1, keepdims=True)); q = np.array([31, 63, 31], np.float32)
    e = [np.clip(np.round(np.clip(x, 0, 255) / 255 * q), 0, q).astype(np.uint32) for x in (a, b)]; p = [x[:, 0] << 11 | x[:, 1] << 5 | x[:, 2] for x in e]; swap = p[0] < p[1]; p0, p1 = np.where(swap, p[1], p[0]), np.where(swap, p[0], p[1]); f = lambda v: np.stack([(v >> 11) / 31, (v >> 5 & 63) / 63, (v & 31) / 31], -1).astype(np.float32) * 255
    c0, c1 = f(p0), f(p1); pal = np.stack([c0, c1, (2 * c0 + c1) / 3, (c0 + 2 * c1) / 3], 1); idx = ((c[:, :, None] - pal[:, None]) ** 2).sum(-1).argmin(-1).astype(np.uint64); bits = np.zeros(len(c), np.uint64)
    for i in range(16): bits |= idx[:, i] << np.uint64(2 * i)
    return (p0.astype(np.uint64) | p1.astype(np.uint64) << np.uint64(16) | bits << np.uint64(32)).astype("<u8")
def cloth(a, head):                                          # alfa: 1 ubranie, 0 skóra; wzorcem skóry jest środek twarzy tej samej osoby
    lab = lambda x: cv2.cvtColor(x.astype(np.float32) / 255, cv2.COLOR_BGR2Lab); h = lab(cv2.resize(head[..., :3], (256, 256), interpolation=cv2.INTER_AREA)); ref = np.median(h[55:85, 100:150].reshape(-1, 3), 0); b = lab(cv2.resize(a[..., :3], (256, 256), interpolation=cv2.INTER_AREA))
    d = np.sqrt(((b[..., 1:] - ref[1:]) ** 2).sum(-1) + ((b[..., 0] - ref[0]) * .35) ** 2); m = cv2.medianBlur(((d < 13) * 255).astype(np.uint8), 9); n, lab2, st, _ = cv2.connectedComponentsWithStats(m)
    for k in range(1, n):
        if st[k, 4] < 250: m[lab2 == k] = 0                  # drobne plamy na tkaninie to nie skóra
    return 255 - cv2.resize(cv2.GaussianBlur(m, (0, 0), 1.2), (a.shape[1], a.shape[0]))
def tga(path):                                               # OpenCV nie czyta TGA
    im = Image.open(path); a = np.array(im.convert("RGBA" if "A" in im.getbands() else "RGB")); return np.dstack([a[..., 2], a[..., 1], a[..., 0]] + ([a[..., 3]] if a.shape[2] == 4 else []))
def layer(job):                                              # warstwa tekstury ze wszystkimi pomniejszeniami
    path, kind = job; size = NS if kind == "n" else CS; a = None
    if path: a = tga(path)
    elif kind != "o": raise SystemExit("brak tekstury")
    if a is None: a = np.zeros((size, size, 4), np.uint8); a[..., :3] = 128; a[..., 3] = 0 if kind == "o" else 255
    if a.ndim == 2: a = cv2.cvtColor(a, cv2.COLOR_GRAY2BGRA)
    if a.shape[2] == 3: a = np.dstack([a, np.full(a.shape[:2], 255, np.uint8)])
    a = cv2.resize(a, (size, size), interpolation=cv2.INTER_AREA).astype(np.float32); out = []
    if kind == "b": a[..., 3] = cloth(a, tga(str(path).replace("_body_", "_head_")))
    if kind == "o":                                          # pod przezroczystością barwa najbliższych włosów, inaczej kosmyki mają jasną obwódkę
        w = a[..., 3:] / 255; blur = cv2.GaussianBlur(a[..., :3] * w, (0, 0), 6); ww = cv2.GaussianBlur(w, (0, 0), 6)[..., None]; a[..., :3] = a[..., :3] * w + (1 - w) * blur / np.maximum(ww, 1e-3)
    while a.shape[0] >= 4:
        b = blocks(a[..., [2, 1, 0, 3]]); out.append((np.stack([bc4(b[..., 0]), bc4(b[..., 1])], -1) if kind == "n" else np.stack([bc4(b[..., 3]), bc1(b[..., :3])], -1)).tobytes()); a = cv2.resize(a, (a.shape[1] // 2,) * 2, interpolation=cv2.INTER_AREA) if a.shape[0] > 4 else a[:2]
    return out

def main():
    tmp = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(tempfile.mkdtemp(prefix="ludzie-")); src, npz = tmp / "src", tmp / "npz"; src.mkdir(parents=True, exist_ok=True); npz.mkdir(exist_ok=True); OUT.mkdir(parents=True, exist_ok=True); jobs = []
    for name, code, _, folder in PEOPLE:
        a = f"Avatars/{folder}/{name}/"; jobs.append((a + f"Export/{name}.fbx", src / f"{name}.fbx")); jobs += [(a + f"Textures/{code}_{k}.tga", src / f"{code}_{k}.tga") for k in ("body_color", "head_color", "body_normal", "head_normal")]; jobs.append((a + f"Textures/{code}_opacity_color.tga", src / f"{code}_opacity_color.tga"))
    for m, _, g in MOTIONS: jobs.append((f"Animations/all_animations_max_motextr_{'xy' if g == 0 else 'static'}/{m}.max.fbx", src / f"{m}.fbx"))
    jobs.append(("../LICENSE.md", OUT / "LICENCJA-Rocketbox.md"))   # MIT wymaga dołączenia treści licencji
    with ThreadPoolExecutor(6) as net: got = list(net.map(get, jobs))
    miss = [j[1].name for j, ok in zip(jobs, got) if not ok and "opacity" not in j[1].name]; print("pobrane:", sum(got), "z", len(jobs), "brak:", miss, flush=True)
    todo = [f"a:{n}" for n, *_ in PEOPLE if not (npz / f"{n}.npz").exists()] + [f"c:{m}" for m, *_ in MOTIONS if (src / f"{m}.fbx").exists() and not (npz / f"{m}.npz").exists()]
    run = lambda part: subprocess.run(["blender", "-b", "-P", str(ROOT / "tools/people_blender.py"), "--", str(src), str(npz), ",".join(part)], capture_output=True, text=True)
    with ThreadPoolExecutor(8) as ex:
        for r in ex.map(run, [p for p in (todo[k::8] for k in range(8)) if p]): print("\n".join(l for l in r.stdout.splitlines() if l.startswith(("POSTA", "RUCH"))), "\n".join(l for l in r.stderr.splitlines() if "Error" in l), flush=True)
    A = [np.load(npz / f"{n}.npz") for n, *_ in PEOPLE]; full = list(A[0]["names"]); names = full[:KEEP]; clips = [(m, s, g, np.load(npz / f"{m}.npz")) for m, s, g in MOTIONS if (npz / f"{m}.npz").exists()]; B = len(names)
    for (n, *_), a in zip(PEOPLE, A): assert list(a["names"]) == full, n
    verts, index, people = [], [], []; nv = ni = 0; par = A[0]["parent"]; near, far = np.arange(len(full)), np.arange(len(full))
    for k in range(len(full)):                               # twarz jedzie z głową, a w dali także palce z dłonią
        while near[k] >= KEEP: near[k] = par[near[k]]
        while far[k] >= BODY: far[k] = par[far[k]]
    for (n, _, s, _), a in zip(PEOPLE, A):
        lods = []
        for l in range(4):
            v, i = a[f"v{l}"], a[f"i{l}"]; r = np.zeros(len(v), [("p", "<f4", 3), ("n", "u1", 4), ("uv", "<u2", 2), ("b", "u1", 4), ("w", "u1", 4)]); r["p"] = v[:, :3]; r["n"][:, :3] = np.clip(np.round(v[:, 3:6] * 127 + 127.5), 0, 255); r["n"][:, 3] = v[:, 8]; uv = v[:, 6:8]; r["uv"] = np.round((uv - np.floor(np.where(uv == 1, 0, uv))) * 65535); b = v[:, 9:13].astype(int); r["b"] = (far if l > 1 else near)[b]
            w = np.round(v[:, 13:17] * 255).astype(int); w[:, 0] += 255 - w.sum(1); r["w"] = np.clip(w, 0, 255); lods += [ni, len(i), nv]; verts.append(r.tobytes()); index.append(i.astype("<u4").tobytes()); nv += len(v); ni += len(i)
        people.append(struct.pack("<32sIf", n.encode(), s, float(a["v0"][:, 2].max())) + a["rest"][:B, :3, :].astype("<f4").tobytes() + struct.pack("<12I", *lods))
    head2, quats, roots, at = [], [], [], 0
    for m, s, g, c in clips:
        o = [list(c["names"]).index(n) for n in names]; q = c["quat"][:, o].copy(); go = c["helper"] - c["helper"][:1]; root = c["root"].copy(); root[:, :2] -= go[:, :2] if g == 0 and np.abs(go[-1, :2]).max() > .1 else 0
        for f in range(1, len(q)): q[f] *= np.where((q[f] * q[f - 1]).sum(-1, keepdims=True) < 0, -1, 1)
        if g == 0 and np.abs(go[-1, :2]).max() <= .1: raise SystemExit(f"{m}: brak drogi")
        if g == 3: q, root = q[36:58], root[36:58]           # tylko chwile z aparatem przy oku
        T = (len(q) - 1) / float(c["fps"]); head2.append(struct.pack("<32sIIIfffI", m.encode(), s, g, len(q), float(c["fps"]), float(np.hypot(*go[-1, :2])), T, at)); quats.append(np.clip(np.round(q * 32767), -32767, 32767).astype("<i2").tobytes()); roots.append(root.astype("<f4").tobytes()); at += len(q)
    pic = lambda code, k: (lambda p: p if p.exists() else None)(src / f"{code}_{k}.tga"); color = [j for _, c, *_ in PEOPLE for j in ((pic(c, "body_color"), "b"), (pic(c, "head_color"), "c"), (pic(c, "opacity_color"), "o"))]; normal = [j for _, c, *_ in PEOPLE for j in ((pic(c, "body_normal"), "n"), (pic(c, "head_normal"), "n"))]
    with ProcessPoolExecutor(12) as pool: C, N = list(pool.map(layer, color)), list(pool.map(layer, normal))
    with open(OUT / "ludzie.bin", "wb") as f:
        f.write(struct.pack("<4s12I", b"LUDZ", 1, len(PEOPLE), len(clips), B, CS, NS, len(C), len(N), len(C[0]), len(N[0]), nv, ni)); f.write(par[:B].astype("<i4").tobytes())
        for part in (people, head2, verts, index, quats, roots): f.write(b"".join(part))
        for T in (C, N):
            for m in range(len(T[0])): f.write(b"".join(t[m] for t in T))
    print("gotowe:", OUT / "ludzie.bin", (OUT / "ludzie.bin").stat().st_size // 10**6, "MB,", len(PEOPLE), "postaci,", len(clips), "ruchów")

if __name__ == "__main__": main()
