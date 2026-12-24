#!/usr/bin/env python3
"""Odgłosy tła -> assets/sound/tlo.bin. Z Wikimedia Commons (CC BY-SA 4.0): gwar placu, ulica, ptaki, świerszcze.
Z nagrań NASA (bez ochrony prawami autorskimi): fale radiowe Saturna, chór pasów radiacyjnych, fale przy Ganimedesie, wiatr i sejsmometr na Marsie.
Każde nagranie jest przycięte, wyrównane głośnością i zapętlone z trzysekundowym przenikaniem. Autorzy: assets/sound/autorzy.txt i README.
Uruchom: python3 -P tools/fetch_sounds.py   (wymaga: gst-launch-1.0 do odczytu mp3 i ogg, numpy)
"""
import json, re, struct, subprocess, sys, tempfile, time, wave
from pathlib import Path
import numpy as np
OUT = Path(__file__).resolve().parent.parent / "assets/sound"; RATE = 48000; CURL = ["curl", "-4", "-sSfL", "--retry", "4", "--retry-delay", "8", "-m", "120", "-A", "Mozilla/5.0"]
# tytuł na Commons, od której sekundy, najwięcej sekund, dolna granica pasma w Hz
CLIPS = [("2023-Mai-20 15h35min Stephansplatz voller Gemurmel.wav", 0, 44, 90), ("2023-Mai-20 14h34min Wien innerer Lerchenfelder Gürtel Thaliagasse drei Ampelphasen Verkehr.wav", 2, 100, 45), ("Atmo – Vögel, Stadt.mp3", 4, 100, 250), ("Audio Hörbild Grillenzirpen - nachts um 3 im Föhrenwald Mödling.wav", 1, 38, 300)]

N = "https://www.nasa.gov/wp-content/uploads/"
# opis, części (adres, udział), ile razy zwolnić, dolna i górna granica pasma; zwolnione i przytłumione, bo w oryginale piszczą
SPACE = [("Fale radiowe Saturna, sonda Cassini (NASA/JPL/University of Iowa)", [(N + "2015/01/584791main_spookysaturn.mp3", 1)], 2.6, 40, 1100), ("Chór fal plazmowych w pasach radiacyjnych Ziemi, Van Allen Probes (NASA/University of Iowa)", [(N + "2015/01/693857main_emfisis_chorus_1.mp3", 1)], 2, 120, 1500),
         ("Fale przy Ganimedesie, sonda Juno (NASA/JPL-Caltech/SwRI/University of Iowa)", [(N + "2024/05/e2-wave-ganymede-flyby-compressed.wav", 1)], 3, 40, 800), ("Wiatr na Marsie, łazik Perseverance (NASA/JPL-Caltech/LANL/CNES/ISAE-Supaéro), i sejsmometr InSight (NASA/JPL-Caltech/CNES/IPGP)", [(N + "2024/05/scam-mic-sol004-run001.wav", 1), (N + "2015/01/08-Brian-Cook_raw_velocity_0.6_normalisedx1_2octavesUp_03.wav", .30)], 1, 110, 9000)]

def decode(url, f):
    z = f.with_suffix(".out.wav"); subprocess.run(CURL + ["-o", str(f), url], check=True); subprocess.run(["gst-launch-1.0", "-q", "filesrc", f"location={f}", "!", "decodebin", "!", "audioconvert", "!", "audioresample", "!", "audio/x-raw,format=S16LE,channels=2,rate=48000", "!", "wavenc", "!", "filesink", f"location={z}"], capture_output=True, check=True)
    with wave.open(str(z)) as w: return np.frombuffer(w.readframes(w.getnframes()), "<i2").reshape(-1, 2).astype(np.float32) / 32768
def loop(d, rate, start, most, low, high=20000):
    d = d.reshape(len(d), -1)[:, :2]; d = np.repeat(d, 2, 1) if d.shape[1] == 1 else d; d = d[int(start * rate):int((start + most) * rate)]
    if rate != RATE: t = np.arange(int(len(d) * RATE / rate)) * rate / RATE; d = np.stack([np.interp(t, np.arange(len(d)), d[:, c]) for c in (0, 1)], 1)
    F = np.fft.rfft(d, axis=0); f = np.fft.rfftfreq(len(d), 1 / RATE); d = np.fft.irfft(F * np.clip((f - low * .6) / (low * .4), 0, 1)[:, None] / (1 + (f[:, None] / high) ** 4), len(d), axis=0)
    n = 3 * RATE; w = np.sin(np.linspace(0, np.pi / 2, n))[:, None]; body = d[:-n].copy(); body[:n] = body[:n] * w + d[-n:] * w[::-1]   # koniec wchodzi pod początek, więc szwu nie słychać
    level = np.sqrt((body.reshape(-1, RATE // 10, 2)[:len(body) // (RATE // 10)] ** 2).mean((1, 2))) if len(body) % (RATE // 10) == 0 else np.array([np.sqrt((body[i:i + RATE // 10] ** 2).mean()) for i in range(0, len(body) - RATE // 10, RATE // 10)])
    body *= .1 / np.median(level); peak = .7; body = np.tanh(body / peak) * peak; return np.round(body * 32767).astype("<i2"), level

if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True); parts, who = [], []
    with tempfile.TemporaryDirectory() as tmp:
        for k, (title, start, most, low) in enumerate(CLIPS):
            q = json.loads(subprocess.run(CURL + ["-G", "https://commons.wikimedia.org/w/api.php", "--data-urlencode", "format=json", "--data-urlencode", "action=query", "--data-urlencode", "titles=File:" + title, "--data-urlencode", "prop=imageinfo", "--data-urlencode", "iiprop=url|extmetadata"], capture_output=True, check=True).stdout); i = next(iter(q["query"]["pages"].values()))["imageinfo"][0]; m = i["extmetadata"]
            lic = m["LicenseShortName"]["value"]; assert lic.startswith(("CC0", "CC BY")) or "ublic" in lic, (title, lic); who.append(f"{title}: {re.sub('<[^>]+>', '', m.get('Artist', {}).get('value', '?')).strip()}, {lic}, {i['descriptionurl']}")
            a = decode(i["url"], Path(tmp) / f"{k}{Path(title).suffix}")
            d, level = loop(a, RATE, start, most, low); parts.append(d); print(who[-1], f"| {len(d) / RATE:.0f} s, zmienność {20 * np.log10(np.percentile(level, 95) / np.percentile(level, 10)):.0f} dB", flush=True); time.sleep(4)
        for k, (title, src, slow, low, high) in enumerate(SPACE):
            mix = None
            for q, (url, part) in enumerate(src):
                a = decode(url, Path(tmp) / f"s{k}{q}{Path(url).suffix}"); d, _ = loop(a, RATE / slow, .3, 110, low, high); d = d.astype(np.float32) * part; mix = d if mix is None else mix + np.resize(d, mix.shape)
            level = np.array([np.sqrt((mix[i:i + 4800] ** 2).mean()) for i in range(0, len(mix) - 4800, 4800)]); g = np.interp(np.arange(len(mix)), np.arange(len(level)) * 4800 + 2400, np.convolve(np.pad(level, 8, "wrap"), np.ones(17) / 17, "valid")); mix = mix / (g[:, None] + .25 * np.median(level)) * 3000   # wyrównana głośność: tło nie może nagle wyskoczyć
            parts.append(np.round(np.clip(mix, -26000, 26000)).astype("<i2")); who.append(f"{title}: materiał NASA bez ochrony prawami autorskimi, {' '.join(u for u, _ in src)}"); print(title, f"| {len(mix) / RATE:.0f} s", flush=True)
    (OUT / "tlo.bin").write_bytes(struct.pack("<4sI", b"TLO1", len(parts)) + b"".join(struct.pack("<I", len(d)) for d in parts) + b"".join(d.tobytes() for d in parts)); (OUT / "autorzy.txt").write_text("\n".join(who) + "\n"); print("gotowe:", (OUT / "tlo.bin").stat().st_size // 10**6, "MB")
