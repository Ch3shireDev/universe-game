"""Porównuje dwa katalogi z tools/ujecia.sh: python3 -P tools/porownaj.py PRZED PO [próg]. Wychodzi z błędem, gdy obraz się zmienił."""
import sys, pathlib, numpy as np
from PIL import Image
a, b = map(pathlib.Path, sys.argv[1:3]); limit = float(sys.argv[3]) if len(sys.argv) > 3 else 0.02; bad = 0
names = sorted({p.relative_to(d) for d in (a, b) for p in d.rglob("poza*.png")})
if not names: sys.exit("Brak ujęć do porównania")
for n in names:
    if not (a / n).exists() or not (b / n).exists(): print(f"BRAK      {n}"); bad += 1; continue
    x, y = (np.asarray(Image.open(d / n).convert("RGB")).astype(np.int16) for d in (a, b))
    if x.shape != y.shape: print(f"ROZMIAR   {n}"); bad += 1; continue
    d = np.abs(x - y).max(2); share = 100 * float((d > 6).mean()); wrong = share > limit; bad += wrong
    print(f"{'ZMIANA' if wrong else 'ok':9} {n}  średnio {d.mean():.3f}/255, wyraźnie {share:.3f}% pikseli")
sys.exit(1 if bad else 0)
