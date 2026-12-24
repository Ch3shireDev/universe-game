#!/usr/bin/env python3
"""Jowisz z sondy Cassini -> assets/jupiter/barwa.bin

Mapa PIA07782 (NASA/JPL/Space Science Institute, grudzień 2000), bez ochrony prawami autorskimi. Szczegół ok. 120 km, resztę dopisuje gas.glsl.
Uruchom: python3 -P tools/fetch_jupiter.py   (wymaga: numpy opencv-python)
"""
import struct, subprocess, tempfile, zlib
from pathlib import Path
import cv2, numpy as np
OUT = Path(__file__).resolve().parent.parent / "assets/jupiter"
URL = "https://assets.science.nasa.gov/content/dam/science/psd/photojournal/pia/pia07/pia07782/PIA07782.tif"

with tempfile.TemporaryDirectory() as tmp:
    f = Path(tmp) / "mapa.tif"; subprocess.run(["curl", "-4", "-sSfL", "--retry", "4", "-m", "120", "-A", "Mozilla/5.0", "-o", str(f), URL], check=True); a = cv2.imread(str(f), cv2.IMREAD_COLOR)[..., ::-1]
assert a.shape == (1801, 3601, 3), a.shape
a = a[:1800, :3600].astype(np.float32)                                                          # ostatni wiersz i kolumna powtarzają pierwsze
for rows, near in ((slice(0, 22), 24), (slice(1712, 1800), 1708)): a[rows] = cv2.GaussianBlur(a[near:near + 1], (401, 1), 90, borderType=cv2.BORDER_REFLECT)   # bieguny, których sonda nie widziała
OUT.mkdir(parents=True, exist_ok=True); b = np.clip(np.round(a), 0, 255).astype(np.uint8)
(OUT / "barwa.bin").write_bytes(struct.pack("<4sII", b"JOBA", 3600, 1800) + zlib.compress(np.ascontiguousarray(b).tobytes(), 6)); print("gotowe:", (OUT / "barwa.bin").stat().st_size // 1000, "kB")
