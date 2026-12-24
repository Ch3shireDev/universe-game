#!/usr/bin/env python3
"""Skany prawdziwych powierzchni z Poly Haven (CC0) -> assets/materials/skany.bin

Barwa (BC3, w alfie szorstkość) i wypukłości (BC5), 1024 px, z pomniejszeniami. W grze dają mikrostrukturę: kształt i barwę nadal liczy generator.
Uruchom: python3 -P tools/fetch_materials.py [katalog tymczasowy]   (wymaga numpy, opencv-python, Pillow; pobiera ok. 60 MB)
"""
import hashlib, importlib.util, json, struct, subprocess, sys, tempfile
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path
import cv2, numpy as np
ROOT = Path(__file__).resolve().parent.parent; spec = importlib.util.spec_from_file_location("ludzie", ROOT / "tools/fetch_people.py"); P = importlib.util.module_from_spec(spec); spec.loader.exec_module(P)
# Kolejność wyznacza numery w shaders/scan.glsl.
NAMES = ["grey_plaster_02", "damaged_plaster", "red_brick_plaster_patch_02", "medieval_red_brick", "roof_09", "cobblestone_square", "asphalt_02", "concrete_floor_worn_001", "bark_brown_02", "pine_bark", "weathered_planks", "brown_mud_02", "forrest_ground_01", "leafy_grass", "rough_linen", "green_metal_rust", "rusty_painted_metal"]
SIZE = 1024
def curl(u, o=None): return subprocess.run(["curl", "-4", "-sSf", "--retry", "3", "-m", "120", "-A", "Mozilla/5.0"] + (["-o", str(o)] if o else []) + [u], capture_output=True, check=True).stdout
def fetch(job):
    n, tmp = job; j = json.loads(curl("https://api.polyhaven.com/files/" + n))
    for k, s in (("Diffuse", "d"), ("nor_gl", "n"), ("arm", "a")):
        f, o = j[k]["1k"]["jpg"], tmp / f"{n}_{s}.jpg"
        if not o.exists(): curl(f["url"], o)
        if hashlib.md5(o.read_bytes()).hexdigest() != f["md5"]: raise SystemExit(f"uszkodzony plik {o}")
def pack(job):
    n, tmp, kind = job; read = lambda s: cv2.resize(cv2.imread(str(tmp / f"{n}_{s}.jpg")), (SIZE, SIZE), interpolation=cv2.INTER_AREA).astype(np.float32); out = []
    if kind == "c": arm = read("a"); a = read("d") * (.35 + .65 * arm[..., 2:] / 255); a = np.dstack([a, arm[..., 1]])
    else: a = read("n")
    while a.shape[0] >= 4:
        b = P.blocks(np.clip(a, 0, 255)); out.append((np.stack([P.bc4(b[..., 3]), P.bc1(b[..., [2, 1, 0]])], -1) if kind == "c" else np.stack([P.bc4(b[..., 2]), P.bc4(b[..., 1])], -1)).tobytes()); a = cv2.resize(a, (a.shape[1] // 2,) * 2, interpolation=cv2.INTER_AREA)
    return out
def main():
    tmp = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(tempfile.mkdtemp(prefix="skany-")); tmp.mkdir(parents=True, exist_ok=True); out = ROOT / "assets/materials"; out.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(6) as e: list(e.map(fetch, [(n, tmp) for n in NAMES]))
    with ProcessPoolExecutor(12) as e: C, N = list(e.map(pack, [(n, tmp, "c") for n in NAMES])), list(e.map(pack, [(n, tmp, "n") for n in NAMES]))
    with open(out / "skany.bin", "wb") as f:
        f.write(struct.pack("<4s4I", b"SKAN", 1, SIZE, len(NAMES), len(C[0])))
        for T in (C, N):
            for m in range(len(T[0])): f.write(b"".join(t[m] for t in T))
    print("gotowe:", len(NAMES), "skanów,", (out / "skany.bin").stat().st_size // 10**6, "MB")
if __name__ == "__main__": main()
