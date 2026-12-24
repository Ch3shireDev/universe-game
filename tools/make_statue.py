#!/usr/bin/env python3
"""Syrenka z Rynku -> assets/models/syrenka.bin   Uruchom: python3 -P tools/make_statue.py [katalog tymczasowy]  (wymaga Blendera i numpy)

Gotowego skanu na wolnej licencji nie ma, więc rzeźbę składa Blender: ciało z Microsoft Rocketbox (MIT), reszta ze wzorów, poza według zdjęć.
"""
import struct, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
ROOT = Path(__file__).resolve().parent.parent
def main():
    tmp = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(tempfile.mkdtemp(prefix="syrenka-")); out = ROOT / "assets/models"; out.mkdir(parents=True, exist_ok=True); fbx = tmp / "sf.fbx"
    if not fbx.exists(): subprocess.run(["curl", "-4", "-sSf", "-m", "90", "-A", "Mozilla/5.0", "-o", str(fbx), "https://raw.githubusercontent.com/microsoft/Microsoft-Rocketbox/master/Assets/Avatars/Professions/Sports_Female_01/Export/Sports_Female_01.fbx"], check=True)
    subprocess.run(["blender", "-b", "-P", str(ROOT / "tools/statue_blender.py"), "--", str(fbx), str(tmp / "syrenka.npz")], check=True, capture_output=True); d = np.load(tmp / "syrenka.npz"); v, n = d["v"], d["n"]
    r = np.zeros(len(v), [("p", "<f4", 3), ("n", "i1", 4), ("uv", "<f4", 2)]); r["p"] = v; r["n"][:, :3] = np.round(np.clip(n, -1, 1) * 127); r["n"][:, 3] = 3
    with open(out / "syrenka.bin", "wb") as f: f.write(struct.pack("<4s2I", b"POMN", 1, len(v))); f.write(r.tobytes())
    print("gotowe:", len(v) // 3, "trójkątów,", (out / "syrenka.bin").stat().st_size // 10**6, "MB")
if __name__ == "__main__": main()
