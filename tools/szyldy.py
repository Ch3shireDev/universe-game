"""Litery i napisy na szyldy sklepów -> shaders/signs.glsl. Uruchom po zmianie listy: python3 -P tools/szyldy.py
Kształty liter: DejaVu Sans Mono Bold (wolna licencja). Napisy to rodzaje sklepów, bez marek; kraj wybiera signTongue w facade.glsl."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
W, H, LONG = 12, 20, 12   # siatka litery i najdłuższy napis
WORDS = [["APTEKA", "KWIATY", "PIEKARNIA", "KSIĄŻKI", "FRYZJER", "OPTYK", "KAWIARNIA", "SZEWC", "LODY", "ZEGARKI", "WĘDLINY", "DELIKATESY", "OBUWIE", "FOTO", "HERBATA", "ANTYKI"],
         ["PHARMACY", "FLOWERS", "BAKERY", "BOOKS", "BARBER", "OPTICIAN", "COFFEE", "SHOE REPAIR", "ICE CREAM", "JEWELRY", "BUTCHER", "DELI", "SHOES", "LAUNDRY", "HARDWARE", "ANTIQUES"],
         ["CAFE", "HOTEL", "BAR", "FOTO", "MODA", "PIZZA", "RADIO", "TABAC", "AUTO", "SPORT", "OPTIC", "BAZAR", "KIOSK", "SALON", "TEXTIL", "MUSIC"]]   # reszta świata: słowa zrozumiałe prawie wszędzie
letters = " " + "".join(sorted({c for t in WORDS for w in t for c in w} - {" "})); assert len(letters) <= 64 and all(len(t) == 16 for t in WORDS)
font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf", 80); bits = []
x0, y0, x1, y1 = font.getbbox("M"); x1 = font.getlength("M"); top, low = font.getbbox("Ż")[1] - 2, font.getbbox("Ą")[3] + 2
for c in letters:
    im = Image.new("L", (int(x1), low - top), 0); ImageDraw.Draw(im).text((0, -top), c, 255, font); im = im.resize((W, H), Image.BOX); v = 0
    for y in range(H):
        for x in range(W): v |= (im.getpixel((x, y)) > 118) << (y * W + x)
    bits += [(v >> 30 * k) & 0x3FFFFFFF for k in range(8)]
words = []
for t in WORDS:
    for w in t:
        assert len(w) <= LONG, w; code = [letters.index(c) for c in w] + [0] * (LONG - len(w)); words += [sum(q << 6 * i for i, q in enumerate(code[k:k+5])) for k in (0, 5, 10)]; words[-1] |= len(w) << 24
array = lambda name, v: f"const uint {name}[{len(v)}] = uint[](" + ", ".join(f"{q}u" for q in v) + ");\n"
Path(__file__).resolve().parent.parent.joinpath("shaders/signs.glsl").write_text(f"""// Z tools/szyldy.py, nie poprawiaj ręcznie. Litera to {W}x{H} punktów po 30 w liczbie, napis to numery liter po 6 bitów.
{array("GLYPHS", bits)}{array("SIGNS", words)}// Jak mocno punkt p (0..1 w poziomie i w pionie, od góry) leży w literze: gładko między punktami siatki.
float dotAt(uint c, ivec2 i) {{ if (i.x < 0 || i.y < 0 || i.x > {W-1} || i.y > {H-1}) return 0.; int n = i.y * {W} + i.x; return float(GLYPHS[int(c) * 8 + n / 30] >> uint(n % 30) & 1u); }}
float glyphAt(uint c, vec2 p) {{ vec2 q = p * vec2({W}, {H}) - .5, f = fract(q); ivec2 i = ivec2(floor(q)); return mix(mix(dotAt(c, i), dotAt(c, i + ivec2(1, 0)), f.x), mix(dotAt(c, i + ivec2(0, 1)), dotAt(c, i + ivec2(1, 1)), f.x), f.y); }}
uint signLength(uint w) {{ return SIGNS[w * 3u + 2u] >> 24; }}
uint signLetter(uint w, uint i) {{ return SIGNS[w * 3u + i / 5u] >> 6u * (i % 5u) & 63u; }}
""")
print(len(letters), "liter:", letters)
