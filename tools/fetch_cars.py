#!/usr/bin/env python3
"""Auta: Open Robotics na Gazebo Fuel (CC0) -> assets/cars/auta.bin   Uruchom: python3 -P tools/fetch_cars.py [katalog tymczasowy]  (wymaga Blendera, numpy, opencv-python, Pillow)"""
import importlib.util, struct, subprocess, sys, tempfile, urllib.parse, zipfile
from pathlib import Path
import cv2, numpy as np
ROOT = Path(__file__).resolve().parent.parent; spec = importlib.util.spec_from_file_location("ludzie", ROOT / "tools/fetch_people.py"); P = importlib.util.module_from_spec(spec); spec.loader.exec_module(P)
MODELS = ["Hatchback", "Hatchback blue", "Prius Hybrid", "SUV"]; CARS = [("hatchback", "Hatchback/materials/textures/hatchback.png", "Hatchback/materials/textures/wheels3.png"), ("prius", "Prius_Hybrid/materials/textures/Hybrid.png", "Prius_Hybrid/materials/textures/Wheels3.png"), ("suv", "SUV/materials/textures/suv.png", "SUV/materials/textures/wheels_01.png")]
def mask(rgb, blue=None):   # alfa: 1 lakier do przemalowania, ok. 0,5 szyba, 0 reszta
    f = rgb.astype(np.float32); lum = f.mean(-1); grey = f.max(-1) - f.min(-1)
    if blue is not None: paint = np.clip((np.abs(blue.astype(np.float32) - f).max(-1) - 14) / 40, 0, 1)
    else: paint = np.clip((lum - 168) / 30, 0, 1) * (grey < 26)
    glass = np.clip((lum - 88) / 30, 0, 1) * (grey < 18) * (1 - paint); return np.clip(paint * 255 + glass * 110, 0, 255)
def main():
    tmp = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(tempfile.mkdtemp(prefix="auta-")); out = ROOT / "assets/cars"; out.mkdir(parents=True, exist_ok=True); (tmp / "npz").mkdir(parents=True, exist_ok=True)
    for m in MODELS:
        d = tmp / "m" / m.replace(" ", "_")
        if d.exists(): continue
        z = tmp / (m.replace(" ", "_") + ".zip"); subprocess.run(["curl", "-4", "-sSfL", "-m", "90", "-A", "Mozilla/5.0", "-o", str(z), "https://fuel.gazebosim.org/1.0/OpenRobotics/models/" + urllib.parse.quote(m) + ".zip"], check=True); a = zipfile.ZipFile(z)
        if any(n.startswith("/") or ".." in n for n in a.namelist()): raise SystemExit("podejrzane ścieżki w archiwum")
        a.extractall(d)
    subprocess.run(["blender", "-b", "-P", str(ROOT / "tools/cars_blender.py"), "--", str(tmp / "m"), str(tmp / "npz")], check=True, capture_output=True); verts, rows, T, at = [], [], [], 0
    for name, body, wheel in CARS:
        v = np.load(tmp / "npz" / f"{name}.npz")["v"]; r = np.zeros(len(v), [("p", "<f4", 3), ("n", "i1", 4), ("uv", "<f4", 2)]); r["p"] = v[:, :3]; r["n"][:, :3] = np.round(v[:, 3:6] * 127); r["n"][:, 3] = v[:, 8]; r["uv"] = v[:, 6:8]; rows.append((at, len(v))); at += len(v); verts.append(r.tobytes())
        for k, path in enumerate((body, wheel)):
            a = cv2.resize(cv2.imread(str(tmp / "m" / path))[..., :3], (1024, 1024), interpolation=cv2.INTER_AREA); b = cv2.resize(cv2.imread(str(tmp / "m/Hatchback_blue/materials/textures/hatchback.png"))[..., :3], (1024, 1024), interpolation=cv2.INTER_AREA) if name == "hatchback" and k == 0 else None
            a = np.dstack([a.astype(np.float32), mask(a, b) if k == 0 else np.zeros(a.shape[:2], np.float32)]).astype(np.float32); lv = []
            while a.shape[0] >= 4: q = P.blocks(np.clip(a, 0, 255)); lv.append(np.stack([P.bc4(q[..., 3]), P.bc1(q[..., [2, 1, 0]])], -1).tobytes()); a = cv2.resize(a, (a.shape[1] // 2,) * 2, interpolation=cv2.INTER_AREA)
            T.append(lv)
    with open(out / "auta.bin", "wb") as f:
        f.write(struct.pack("<4s5I", b"AUTA", 1, len(CARS), at, 1024, len(T[0])))
        for r in rows: f.write(struct.pack("<2I", *r))
        f.write(b"".join(verts))
        for m in range(len(T[0])): f.write(b"".join(t[m] for t in T))
    print("gotowe:", rows, (out / "auta.bin").stat().st_size // 10**6, "MB")
if __name__ == "__main__": main()
