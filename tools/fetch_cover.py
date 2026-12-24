#!/usr/bin/env python3
"""Pokrycie terenu: ESA WorldCover 2021 (CC BY 4.0) -> udziały klas w siatce reliefu, assets/earth/cover.bin.

Z każdego kafla 3x3 stopnie bierzemy tylko najmniejszy podgląd (ok. 530 m na piksel), który leży na początku pliku.
Wynik: uint32 na węzeł, osiem udziałów po 4 bity: las, krzewy, trawa, uprawy, zabudowa, woda, śnieg, mokradła i tundra.
Reszta do 15 to goły grunt. Układ jak w relief.bin. Uruchom po fetch_relief.py: python3 -P tools/fetch_cover.py
"""
import os, re, shutil, struct, subprocess, sys, zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from threading import Lock
import numpy as np

N, HEAD = 4096, 131072
ROOT = Path(__file__).resolve().parent.parent / "assets/earth"
OUT, TMP, BASE = ROOT / "cover.bin", ROOT / "worldcover", "https://esa-worldcover.s3.eu-central-1.amazonaws.com"
CURL = ["curl", "-4", "-sSf", "--retry", "4", "-A", "Mozilla/5.0"]   # -4: IPv6 na tej maszynie nie działa
GROUP = np.zeros(256, np.uint8)                                     # kod klasy -> numer grupy (8: goły grunt, 9: brak danych)
GROUP[:] = 9
for code, g in {10: 0, 95: 0, 20: 1, 30: 2, 40: 3, 50: 4, 80: 5, 70: 6, 90: 7, 100: 7, 60: 8}.items(): GROUP[code] = g

def names():
    out, token = [], ""
    while True:
        url = f"{BASE}/?list-type=2&prefix=v200/2021/map/" + (f"&continuation-token={token}" if token else "")
        x = subprocess.run(CURL + [url], capture_output=True, check=True).stdout.decode()
        out += re.findall(r"<Key>v200/2021/map/([^<]+_Map\.tif)</Key>", x)
        t = re.search(r"<NextContinuationToken>([^<]+)<", x)
        if not t: return out
        token = t[1].replace("+", "%2B").replace("/", "%2F").replace("=", "%3D")

def download(files):
    TMP.mkdir(parents=True, exist_ok=True)
    for _ in range(4):
        todo = [f for f in files if not (TMP / f).exists()]
        if not todo: return
        print("do pobrania:", len(todo), "podglądów", flush=True)
        cfg = "".join(f'url = "{BASE}/v200/2021/map/{f}"\noutput = "{TMP}/{f}"\n' for f in todo)
        subprocess.run(CURL + ["--remove-on-error", "-r", f"0-{HEAD-1}", "--parallel", "--parallel-max", "48", "-K", "-"], input=cfg.encode())
    sys.exit("Nie udało się pobrać wszystkiego, uruchom ponownie.")

def overview(name):
    """Najmniejszy podgląd z pliku TIFF (kafle 1024x1024, Deflate)."""
    b = (TMP / name).read_bytes()
    assert b[:4] == b"II*\0", name
    o, last = struct.unpack_from("<I", b, 4)[0], None
    while o:
        n, d = struct.unpack_from("<H", b, o)[0], {}
        for i in range(n):
            t, ty, c = struct.unpack_from("<HHI", b, o + 2 + i * 12)
            size = {3: 2, 4: 4}.get(ty)
            if not size: continue
            p = o + 10 + i * 12
            if size * c > 4: p = struct.unpack_from("<I", b, p)[0]
            if p + size * c <= len(b): d[t] = struct.unpack_from("<%d%s" % (c, "HI"[ty == 4]), b, p)
        last, o = d, struct.unpack_from("<I", b, o + 2 + n * 12)[0]
    w, h, tw, th = last[256][0], last[257][0], last[322][0], last[323][0]
    assert last[259][0] == 8 and last.get(317, (1,))[0] == 1, name
    out, across = np.zeros((-(-h // th) * th, -(-w // tw) * tw), np.uint8), -(-w // tw)
    for i, (at, size) in enumerate(zip(last[324], last[325])):
        if not size: continue
        raw = b[at:at+size]
        if at + size > len(b): raw = subprocess.run(CURL + ["-r", f"{at}-{at+size-1}", f"{BASE}/v200/2021/map/{name}"], capture_output=True, check=True).stdout
        y, x = divmod(i, across)
        out[y*th:y*th+th, x*tw:x*tw+tw] = np.frombuffer(zlib.decompress(raw), np.uint8).reshape(th, tw)
    return out[:h, :w]

def main():
    if OUT.exists() and "--force" not in sys.argv: sys.exit(f"{OUT} już jest (--force tworzy od nowa)")
    files = names(); print("kafli:", len(files), flush=True); download(files)
    side = N + 1; count = np.zeros((6 * side * side, 9), np.uint16); lock = Lock()
    def add(name):
        s, la, e, lo = re.search(r"_([NS])(\d+)([EW])(\d+)_Map", name).groups()
        south, west = int(la) * (1 if s == "N" else -1), int(lo) * (1 if e == "E" else -1)
        g = GROUP[overview(name)]; h, w = g.shape
        lat = np.radians(south + 3 - (np.arange(h) + .5) * 3 / h)[:, None]; lon = np.radians(west + (np.arange(w) + .5) * 3 / w)[None]
        c = np.stack(np.broadcast_arrays(np.cos(lat) * np.cos(lon), np.cos(lat) * np.sin(lon), np.sin(lat)))[:, g < 9]; g = g[g < 9]
        if not g.size: return
        a = np.abs(c).argmax(0); i = np.arange(g.size); m = c[a, i]
        uv = [np.rint((np.arctan(c[(a + k) % 3, i] / np.abs(m)) * 4 / np.pi + 1) / 2 * N).astype(np.int64) for k in (1, 2)]
        cell, n = np.unique(((a * 2 + (m > 0)) * side + uv[1]) * side * 9 + uv[0] * 9 + g, return_counts=True)
        with lock: count.reshape(-1)[cell] += n.astype(np.uint16)
    with ThreadPoolExecutor(12) as p: list(p.map(add, files))
    total = count.sum(1, dtype=np.uint32); known = total > 0
    print("węzłów z danymi: %.1f%%" % (known.mean() * 100)); share = count[known].sum(0) / count[known].sum()
    print("udziały:", dict(zip("las krzewy trawa uprawy zabudowa woda śnieg mokradła goły".split(), (share * 100).round(1))))
    packed = np.zeros(len(total), np.uint32)
    for k in range(8): packed[known] |= (np.rint(count[known, k] * 15. / total[known]).astype(np.uint32)) << (4 * k)
    relief = np.fromfile(ROOT / "relief.bin", np.int16).reshape(6, N + 3, N + 3)[:, 1:-1, 1:-1].reshape(-1)
    packed[~known & (relief <= 0)] = 15 << 20                       # bez danych: ocean
    packed[~known & (relief > 0)] = 7 << 8                          # nieliczne wyspy i Antarktyda (tę i tak przykryje śnieg)
    full = np.pad(packed.reshape(6, side, side), ((0, 0), (1, 1), (1, 1)), mode="edge")
    tmp = OUT.with_suffix(".part"); full.tofile(tmp); os.replace(tmp, OUT); shutil.rmtree(TMP)
    print("gotowe:", OUT, OUT.stat().st_size // 10**6, "MB")

if __name__ == "__main__": main()
