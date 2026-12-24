// Wysokość terenu. Ten plik kompiluje się i jako GLSL, i jako C++ (src/terrain.hpp), więc bez swizzli i "out".
// Miejsce na ścianie sześcianu: liczba całkowita kratek o boku ściana/2^g i ułamek. Dzięki temu nawet kratki
// co kilka centymetrów trafiają dokładnie tam, gdzie trzeba, choć float ma tylko 24 bity.
struct Spot { uint face; uint g; uint x; uint y; float fx; float fy; };
const float FACE_M = 10007543.0;   // przybliżona długość ściany na powierzchni Ziemi
const uint MAP_G = 12u, FIRST_G = 12u, LAST_G = 24u; // mapa co 2,4 km, dalej szum do 0,6 m

Spot toLevel(Spot s, uint k) {
    float ix = floor(s.fx), iy = floor(s.fy);
    uint x = s.x + uint(int(ix)), y = s.y + uint(int(iy));   // przez int: przesunięcie bywa ujemne
    float fx = s.fx - ix, fy = s.fy - iy;
    if (k >= s.g) {
        float m = float(1u << (k - s.g)), X = fx * m, Y = fy * m;
        float a = floor(X), b = floor(Y);
        return Spot(s.face, k, (x << (k - s.g)) + uint(a), (y << (k - s.g)) + uint(b), X - a, Y - b);
    }
    uint sh = s.g - k, mask = (1u << sh) - 1u;
    float d = float(1u << sh);
    return Spot(s.face, k, x >> sh, y >> sh, (float(x & mask) + fx) / d, (float(y & mask) + fy) / d);
}
// Wartość losowa w węźle siatki. Węzeł liczony na sześcianie, więc sąsiednie ściany mają na krawędzi te same.
float node(uint face, uint k, uint i, uint j) {
    uint side = (face & 1u) << k, a = face >> 1u;
    uint x = a == 0u ? side : (a == 1u ? j : i), y = a == 0u ? i : (a == 1u ? side : j), z = a == 0u ? j : (a == 1u ? i : side);
    uint h = x * 0x9E3779B1u ^ y * 0x85EBCA77u ^ z * 0xC2B2AE3Du ^ k * 0x27D4EB2Fu;
    h ^= h >> 15u; h *= 0x2C1B3C6Du; h ^= h >> 12u; h *= 0x297A2D39u; h ^= h >> 15u;
    return float(h >> 8u) * (2.0 / 16777216.0) - 1.0;
}
// Szum -1..1 i jego pochodne po położeniu w kratce.
vec3 noise(Spot c) {
    float x = c.fx, y = c.fy;
    float u = x * x * x * (x * (x * 6.0 - 15.0) + 10.0), v = y * y * y * (y * (y * 6.0 - 15.0) + 10.0);
    float du = 30.0 * x * x * (x * (x - 2.0) + 1.0), dv = 30.0 * y * y * (y * (y - 2.0) + 1.0);
    float a = node(c.face, c.g, c.x, c.y), b = node(c.face, c.g, c.x + 1u, c.y), p = node(c.face, c.g, c.x, c.y + 1u), q = node(c.face, c.g, c.x + 1u, c.y + 1u);
    float k = a - b - p + q;
    return vec3(a + (b - a) * u + (p - a) * v + k * u * v, du * (b - a + k * v), dv * (p - a + k * u));
}
float step01(float a, float b, float x) { float t = clamp((x - a) / (b - a), 0.0, 1.0); return t * t * (3.0 - 2.0 * t); }
// Żleby: fale biegnące w dół zbocza, posklejane z dziewięciu węzłów o losowej fazie. gx, gy: kierunek poziomicy.
// Wagi to kwadratowa krzywa B-sklejana: przejścia są szerokie, więc nie widać kwadratowej siatki (cztery węzły dawały schodki).
vec3 gully(Spot c, float gx, float gy) {
    float x = c.fx - 0.5, y = c.fy - 0.5, wx[3], wy[3], vx[3], vy[3];
    wx[0] = 0.5 * (0.5 - x) * (0.5 - x); wx[1] = 0.75 - x * x; wx[2] = 0.5 * (0.5 + x) * (0.5 + x);
    wy[0] = 0.5 * (0.5 - y) * (0.5 - y); wy[1] = 0.75 - y * y; wy[2] = 0.5 * (0.5 + y) * (0.5 + y);
    vx[0] = x - 0.5; vx[1] = -2.0 * x; vx[2] = x + 0.5; vy[0] = y - 0.5; vy[1] = -2.0 * y; vy[2] = y + 0.5;
    float h = 0.0, dx = 0.0, dy = 0.0;
    for (int k = 0; k < 9; k++) {
        int i = k % 3, j = k / 3; float w = wx[i] * wy[j];
        float p = 6.2831853 * ((x - float(i - 1)) * gx + (y - float(j - 1)) * gy) + 3.1415927 * node(c.face, c.g, c.x + uint(i) - 1u, c.y + uint(j) - 1u);
        float co = cos(p), si = -6.2831853 * sin(p) * w;
        h += w * co; dx += vx[i] * wy[j] * co + si * gx; dy += wx[i] * vy[j] * co + si * gy;
    }
    return vec3(h * 1.35, dx * 1.35, dy * 1.35);
}
struct Relief { float h; float dx; float dy; float slope; float wood; };   // wood: jaka część okolicy to las
// Szesnaście próbek mapy wokół punktu. Wczytane raz służą całej kratce 2,4 km, np. przy szukaniu cienia.
struct Cell { uint face; uint x; uint y; float m[16]; float w[4]; };
Cell loadCell(Spot c) {
    Cell r; r.face = c.face; r.x = c.x; r.y = c.y;
    for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) r.m[j * 4 + i] = mapAt(c.face, int(c.x) + i - 1, int(c.y) + j - 1);
    for (int k = 0; k < 4; k++) r.w[k] = woodAt(c.face, int(c.x) + (k & 1), int(c.y) + (k >> 1));
    return r;
}
// Mapa wygładzona krzywą Catmulla-Roma; slope: nachylenie okolicy, z którego wynika szorstkość.
Relief relief(Cell c, float x, float y) {
    float wx[4], wy[4], gx[4], gy[4];
    wx[0] = x * (-0.5 + x * (1.0 - 0.5 * x)); wx[1] = 1.0 + x * x * (-2.5 + 1.5 * x); wx[2] = x * (0.5 + x * (2.0 - 1.5 * x)); wx[3] = x * x * (-0.5 + 0.5 * x);
    wy[0] = y * (-0.5 + y * (1.0 - 0.5 * y)); wy[1] = 1.0 + y * y * (-2.5 + 1.5 * y); wy[2] = y * (0.5 + y * (2.0 - 1.5 * y)); wy[3] = y * y * (-0.5 + 0.5 * y);
    gx[0] = -0.5 + x * (2.0 - 1.5 * x); gx[1] = x * (-5.0 + 4.5 * x); gx[2] = 0.5 + x * (4.0 - 4.5 * x); gx[3] = x * (-1.0 + 1.5 * x);
    gy[0] = -0.5 + y * (2.0 - 1.5 * y); gy[1] = y * (-5.0 + 4.5 * y); gy[2] = 0.5 + y * (4.0 - 4.5 * y); gy[3] = y * (-1.0 + 1.5 * y);
    float h = 0.0, dx = 0.0, dy = 0.0;
    for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) { float v = c.m[j * 4 + i]; h += v * wx[i] * wy[j]; dx += v * gx[i] * wy[j]; dy += v * wx[i] * gy[j]; }
    float g[4];
    for (int k = 0; k < 4; k++) {
        int o = 5 + (k & 1) + 4 * (k >> 1); uint nx = c.x + uint(k & 1), ny = c.y + uint(k >> 1);
        // Na krawędzi ściany liczy się tylko różnica wzdłuż niej: tę samą widzi sąsiednia ściana, więc nie ma uskoku.
        float ex = nx == 0u || nx == 4096u ? 0.0 : c.m[o + 1] - c.m[o - 1], ey = ny == 0u || ny == 4096u ? 0.0 : c.m[o + 4] - c.m[o - 4];
        g[k] = length(vec2(ex, ey));
    }
    float s0 = g[0] + (g[1] - g[0]) * x, s1 = g[2] + (g[3] - g[2]) * x;
    return Relief(h, dx, dy, (s0 + (s1 - s0) * y) * 0.5 * 4096.0 / FACE_M, (c.w[0] + (c.w[1] - c.w[0]) * x) * (1.0 - y) + (c.w[2] + (c.w[3] - c.w[2]) * x) * y);
}
// Kwadrat z dokładnego modelu (lądowiska Apollo, okolice łazików, Olympus Mons): 2048 kratek danego poziomu, wysokość gładką krzywą B-sklejaną. w: na ile się liczy.
struct Plot { float w; float h; float dx; float dy; };
const int PLOT_N = 2048;
Plot plotAt(Spot s, int i) {
    if (plotFace(i) == s.face) {
        uint level = plotLevel(i); Spot c = toLevel(s, level); float whole = float(1u << level);
        int ix = int(c.x) - plotX(i), iy = int(c.y) - plotY(i); if (ix < 3 || iy < 3 || ix >= PLOT_N - 3 || iy >= PLOT_N - 3) return Plot(0.0, 0.0, 0.0, 0.0);
        float x = c.fx - 0.5, y = c.fy - 0.5; if (x < 0.0) { x += 1.0; ix -= 1; } if (y < 0.0) { y += 1.0; iy -= 1; }
        float wx[4], wy[4], gx[4], gy[4], a = 1.0 - x, b = 1.0 - y;
        wx[0] = a * a * a / 6.0; wx[1] = (4.0 - 6.0 * x * x + 3.0 * x * x * x) / 6.0; wx[3] = x * x * x / 6.0; wx[2] = 1.0 - wx[0] - wx[1] - wx[3]; gx[0] = -a * a * 0.5; gx[1] = (1.5 * x - 2.0) * x; gx[3] = x * x * 0.5; gx[2] = -gx[0] - gx[1] - gx[3];
        wy[0] = b * b * b / 6.0; wy[1] = (4.0 - 6.0 * y * y + 3.0 * y * y * y) / 6.0; wy[3] = y * y * y / 6.0; wy[2] = 1.0 - wy[0] - wy[1] - wy[3]; gy[0] = -b * b * 0.5; gy[1] = (1.5 * y - 2.0) * y; gy[3] = y * y * 0.5; gy[2] = -gy[0] - gy[1] - gy[3];
        float h = 0.0, dx = 0.0, dy = 0.0;
        for (int j = 0; j < 4; j++) for (int k = 0; k < 4; k++) { float v = plotCell(i, ix + k - 1, iy + j - 1); h += v * wx[k] * wy[j]; dx += v * gx[k] * wy[j]; dy += v * wx[k] * gy[j]; }
        int e = min(min(ix, PLOT_N - 1 - ix), min(iy, PLOT_N - 1 - iy));
        return Plot(step01(3.0, 70.0, float(e)), h, dx * whole, dy * whole);
    }
    return Plot(0.0, 0.0, 0.0, 0.0);
}
// Drobne kratery, których mapa nie widzi: w każdej skali najwyżej jeden na kratkę, więc jest ich tyle, ile na prawdziwym Księżycu,
// czyli o połowę mniejszych cztery razy więcej. z: jak świeży (jasny) jest najbliższy z nich.
struct Pit { float h; float dx; float dy; float young; };
Pit pits(Spot q) {
    int ox = q.fx < 0.5 ? -1 : 0, oy = q.fy < 0.5 ? -1 : 0; uint last = (1u << q.g) - 1u; float h = 0.0, dx = 0.0, dy = 0.0, young = 0.0;
    for (int k = 0; k < 4; k++) {
        int ix = ox + (k & 1), iy = oy + (k >> 1); uint nx = q.x + uint(ix), ny = q.y + uint(iy);
        if (nx == 0u || ny == 0u || nx >= last || ny >= last) continue;                    // przy krawędzi ściany sześcianu bez kraterów: byłyby ucięte
        float luck = node(q.face, q.g + 160u, nx, ny); if (luck < 0.05) continue;
        float cx = float(ix) + 0.5 + 0.21 * node(q.face, q.g + 40u, nx, ny), cy = float(iy) + 0.5 + 0.21 * node(q.face, q.g + 80u, nx, ny), u = node(q.face, q.g + 120u, nx, ny) * 0.5 + 0.5;
        float R = 0.10 + 0.17 * u * u, ex = q.fx - cx, ey = q.fy - cy, l = sqrt(ex * ex + ey * ey), d = l / R; if (d >= 1.6) continue;
        float fresh = step01(0.55, 0.98, luck), D = 0.07 + 0.30 * fresh, rim = 0.20 * D, z, dz;   // świeży krater ma głębokość 1/5 średnicy, stary zasypały nowsze
        if (d < 1.0) { z = (d * d - 1.0) * D + rim; dz = 2.0 * d * D; } else { float t = (1.6 - d) / 0.6; z = rim * t * t; dz = -2.0 * rim * t / 0.6; }
        h += z * R; float g = l > 1e-6 ? dz / l : 0.0; dx += g * ex; dy += g * ey; young = max(young, fresh * (1.0 - step01(0.7, 1.6, d)));
    }
    return Pit(h, dx, dy, young);
}
const float MOON_M = 2714179.0, MARS_M = 5310074.0, IO_M = 2855062.0, EUROPA_M = 2448551.0, GANYMEDE_M = 4132922.0, CALLISTO_M = 3781378.0, IAPETUS_M = 1134900.0, PLUTO_M = 1857153.0, CHARON_M = 928341.0, MERCURY_M = 3822376.0, CERES_M = 724137.0, ENCELADUS_M = 391285.0, VENUS_M = 9498605.0, TITAN_M = 4040409.0, TRITON_M = 2121989.0;   // długość ściany sześcianu na innych światach
float faceLong() { return WORLD == 2 ? MARS_M : WORLD == 4 ? IO_M : WORLD == 5 ? EUROPA_M : WORLD == 6 ? GANYMEDE_M : WORLD == 7 ? CALLISTO_M : WORLD == 10 ? IAPETUS_M : WORLD == 11 ? PLUTO_M : WORLD == 12 ? CHARON_M : WORLD == 13 ? MERCURY_M : WORLD == 14 ? CERES_M : WORLD == 15 ? ENCELADUS_M : WORLD == 16 ? VENUS_M : WORLD == 17 ? TITAN_M : WORLD == 20 ? TRITON_M : MOON_M; }
// h: wysokość nad morzem (m); dx, dy: pochodne na całą ścianę; rel: ok. -1 w żlebie, ok. 1 na grani; mount: 0 równina, 1 góry.
// Kallisto: lodowe iglice wysokie na 50-100 m, które sfotografował Galileo. Ciemny pył zsuwa się z nich i zbiera u stóp. young: 1 na iglicy.
Pit spires(Spot s, float finest) {
    float w = step01(finest * 1.2, finest * 3.5, 60.0); if (w <= 0.0) return Pit(0.0, 0.0, 0.0, 0.0); float field = step01(-0.10, 0.45, noise(toLevel(s, 8u)).x + 0.4 * noise(toLevel(s, 10u)).x); if (field <= 0.0) return Pit(0.0, 0.0, 0.0, 0.0);
    vec3 bow1 = noise(toLevel(s, 12u)), bow2 = noise(toLevel(s, 11u)); Spot q = toLevel(s, 14u); q.fx += bow1.x * 0.5 + bow2.x * 1.6; q.fy += bow2.y * 0.55 + bow1.y * 0.15; q = toLevel(q, 14u); uint last = (1u << 14u) - 1u; int ox = q.fx < 0.5 ? -1 : 0, oy = q.fy < 0.5 ? -1 : 0; float h = 0.0, dx = 0.0, dy = 0.0, near1 = 0.0; float w3 = step01(finest * 1.2, finest * 4.0, 1.8); vec3 e = vec3(0.0, 0.0, 0.0), f = e, g3 = e; bool known = false;
    for (int k = 0; k < 4; k++) {
        int ix = ox + (k & 1), iy = oy + (k >> 1); uint nx = q.x + uint(ix), ny = q.y + uint(iy); if (nx == 0u || ny == 0u || nx >= last || ny >= last || node(q.face, 51u, nx, ny) < 0.25 - 0.55 * field) continue;
        float cx = float(ix) + 0.5 + 0.28 * node(q.face, 52u, nx, ny), cy = float(iy) + 0.5 + 0.28 * node(q.face, 53u, nx, ny), size = 0.5 + 0.5 * node(q.face, 54u, nx, ny), R = 0.10 + 0.11 * size, ex = q.fx - cx, ey = q.fy - cy, l = sqrt(ex * ex + ey * ey); if (l > R * 1.32) continue;
        if (!known) { known = true; e = noise(toLevel(s, 17u)); f = noise(toLevel(s, 19u)); if (w3 > 0.0) g3 = noise(toLevel(s, 21u)); }   // rzeźba tylko tam, gdzie stoi iglica: liczona wszędzie kosztowała 2 ms
        float d = l / R + e.x * 0.14 + f.x * 0.10 + g3.x * 0.045 * w3; if (d >= 1.0) continue;
        float t = 1.0 - max(d, 0.0), up = (30.0 + 75.0 * size) * field * w; h += t * (0.30 + 0.70 * t) * up; float z = d > 0.0 ? -(0.30 + 1.40 * t) * up * 16384.0 : 0.0, g = l > 1e-6 ? 1.0 / (R * l) : 0.0; dx += z * (g * ex + e.y * 1.12 + f.y * 3.20 + g3.y * 5.76 * w3); dy += z * (g * ey + e.z * 1.12 + f.z * 3.20 + g3.z * 5.76 * w3); near1 = max(near1, step01(0.0, 0.22, t) * field);
    }
    return Pit(h, dx, dy, near1);
}
// Ganimedes: drobne równoległe bruzdy między dużymi, które zna mapa. Kierunek zmienia się płynnie co kilkadziesiąt kilometrów.
Pit furrows(Spot s, float finest) {
    float h = 0.0, dx = 0.0, dy = 0.0, low = 0.0, turn = step01(-0.25, 0.25, noise(toLevel(s, 7u)).x), where1 = step01(-0.35, 0.25, noise(toLevel(s, 6u)).x); if (where1 <= 0.0) return Pit(0.0, 0.0, 0.0, 0.0);
    for (uint k = 11u; k <= 14u; k++) {
        float cell = GANYMEDE_M / float(1u << k), w = step01(finest * 1.0, finest * 7.0, cell * 0.12); if (w <= 0.0) break; Spot a = toLevel(s, k), b = toLevel(s, k + 3u), p = a, q = a; p.g = k + 32u; q.g = k + 64u; p.y = b.y; p.fy = b.fy; q.x = b.x; q.fx = b.fx;
        vec3 e = noise(p), g = noise(q); float up = cell * 0.017 * w * where1, z = up * float(1u << k); h += (e.x * (1.0 - turn) + g.x * turn) * up; low += (e.x * (1.0 - turn) + g.x * turn) * w * where1; dx += z * (e.y * (1.0 - turn) + g.y * 8.0 * turn); dy += z * (e.z * 8.0 * (1.0 - turn) + g.z * turn);
    }
    return Pit(h, dx, dy, low);
}
// Kierunek od środka planety dla miejsca na ścianie sześcianu.
vec3 wayOf(Spot s) {
    float n = float(1u << s.g), u = tan(0.785398 * (2.0 * (float(s.x) + s.fx) / n - 1.0)), v = tan(0.785398 * (2.0 * (float(s.y) + s.fy) / n - 1.0)), l = 1.0 / sqrt(1.0 + u * u + v * v), a = (s.face & 1u) == 1u ? l : -l; uint k = s.face >> 1u; u *= l; v *= l;
    return k == 0u ? vec3(a, u, v) : k == 1u ? vec3(v, a, u) : vec3(u, v, a);
}
// Sputnik Planitia: czy tu leży miękki lód azotowy. Niecka jest płaska i kilka km niżej niż okolica, więc wystarczy położenie i wysokość z pomiaru. Świeży lód nie ma ani jednego krateru.
float nitrogen(Spot s, Relief r) { if (r.h > 5400.0) return 0.0; vec3 d = wayOf(s); float a = max(-0.8554 * d.x + 0.1355 * d.y + 0.5000 * d.z, -0.9505 * d.x + 0.0332 * d.y + 0.3090 * d.z), b = -0.9976 * d.x + 0.0000 * d.y + 0.0698 * d.z, c = -0.9901 * d.x + -0.0173 * d.y + -0.1392 * d.z; return max(step01(0.956, 0.968, a), max(step01(0.970, 0.980, b), step01(0.988, 0.994, c))) * step01(5400.0, 5200.0, r.h); }
// Pluton: na lodzie azotowym dołki po sublimacji, a na Tartarus Dorsa ostrza z lodu metanowego wysokie na kilkaset metrów, ustawione z północy na południe. young: 1 na krawędzi ostrza, -1 w dołku.
float bladed(Spot s) { vec3 d = wayOf(s); return step01(0.955, 0.985, max(-0.6086 * d.x - 0.7790 * d.y + 0.1478 * d.z, -0.4820 * d.x - 0.8520 * d.y + 0.2060 * d.z)); }
Pit plutoIce(Spot s, float finest, float soft, float field) {
    float h = 0.0, dx = 0.0, dy = 0.0, edge = 0.0;
    if (soft > 0.0) for (uint k = 12u; k <= 14u; k++) {
        float cell = PLUTO_M / float(1u << k), w = step01(finest * 1.2, finest * 3.5, cell) * soft; if (w <= 0.0) break; float patch1 = step01(-0.15, 0.45, noise(toLevel(s, k - 5u)).x); if (patch1 <= 0.0) continue;
        vec3 e = noise(toLevel(s, k)); float m = sqrt(e.x * e.x + 0.02), up = cell * 0.075 * w * patch1, f = up * e.x / m * float(1u << k); h += (m - 0.45) * up; dx += f * e.y; dy += f * e.z; edge -= w * patch1 * step01(0.30, 0.12, m) * 0.6; }
    if (field <= 0.0 || soft > 0.0) return Pit(h, dx, dy, edge);
    for (uint k = 10u; k <= 13u; k++) {
        float cell = PLUTO_M / float(1u << k), w = step01(finest * 1.2, finest * 4.0, cell * 0.5) * field; if (w <= 0.0) break; Spot a = toLevel(s, k - 3u), b = toLevel(s, k), p = a; p.g = k + 32u; p.y = b.y; p.fy = b.fy; vec3 bend = noise(toLevel(s, k - 1u)); p.fx += bend.x * 0.25; p.fy += bend.x * 0.9; p = Spot(p.face, p.g, p.x, p.y, p.fx, p.fy); { float ix = floor(p.fx), iy = floor(p.fy); p.x += uint(int(ix)); p.y += uint(int(iy)); p.fx -= ix; p.fy -= iy; }
        vec3 e = noise(p); float m = sqrt(e.x * e.x + 0.0025), top = 1.0 - 1.9 * m, up = (k == 10u ? 420.0 : k == 11u ? 170.0 : k == 12u ? 60.0 : 22.0) * w, f = -1.9 * e.x / m * up; h += top * up; float full = float(1u << k); dx += f * (e.y * full * 0.125 + e.z * 0.9 * bend.y * full * 0.5); dy += f * (e.z * full + e.z * 0.9 * bend.z * full * 0.5); edge = max(edge, step01(0.55, 0.95, top) * w * (k == 10u ? 1.0 : 0.6)); }
    return Pit(h, dx, dy, edge);
}
// Ostre żebra skał zamiast kopców. e: szum z pochodnymi, ridge: 0 kopce, 1 same żebra.
vec3 jagged(vec3 e, float ridge) { float m = sqrt(e.x * e.x + 0.02), f = -2.0 * e.x / m; return vec3(e.x * (1.0 - ridge) + (1.0 - 3.2 * m) * ridge * 0.7, e.y * (1.0 - ridge + f * 1.12 * ridge), e.z * (1.0 - ridge + f * 1.12 * ridge)); }
// Tytan: wydmy z organicznego piasku wzdłuż równoleżników, co 2-3 km, wysokie na ok. 100 m (Cassini). Leżą tylko przy równiku. young: 1 na grani wydmy.
Pit sandSeas(Spot s, float finest) {
    float h = 0.0, dx = 0.0, dy = 0.0, crest = 0.0; vec3 d = wayOf(s); float field = step01(0.50, 0.36, d.z > 0.0 ? d.z : -d.z) * step01(-0.25, 0.20, noise(toLevel(s, 5u)).x + 0.5 * noise(toLevel(s, 7u)).x); if (field <= 0.0) return Pit(0.0, 0.0, 0.0, 0.0); bool flip = s.face < 2u;   // na ścianach x i y inna oś biegnie wzdłuż równoleżnika
    for (uint k = 11u; k <= 12u; k++) {
        float cell = TITAN_M / float(1u << k), w = step01(finest * 1.0, finest * 4.0, cell * 0.5) * field; if (w <= 0.0) break; Spot a = toLevel(s, k - 3u), b = toLevel(s, k), p = a; p.g = k + 32u; vec3 bend = noise(toLevel(s, k - 2u)); if (flip) { p.y = b.y; p.fy = b.fy + bend.x * 0.7; } else { p.x = b.x; p.fx = b.fx + bend.x * 0.7; } { float ix = floor(p.fx), iy = floor(p.fy); p.x += uint(int(ix)); p.y += uint(int(iy)); p.fx -= ix; p.fy -= iy; }
        vec3 e = noise(p); float m = sqrt(e.x * e.x + 0.01), top = 1.0 - 1.8 * m, up = (k == 11u ? 95.0 : 28.0) * w, f = -1.8 * e.x / m * up, full = float(1u << k); h += top * up; if (flip) { dx += f * (e.y * full * 0.125); dy += f * e.z * full; } else { dx += f * e.y * full; dy += f * (e.z * full * 0.125); } crest = max(crest, step01(0.45, 0.9, top) * w); }
    return Pit(h, dx, dy, crest);
}
// Tryton: „skórka melona”, owalne zagłębienia szerokie na 30-40 km z wałami między nimi (Voyager 2). Na południowej czapie przykrywa je lód azotowy. young: 1 na wale.
Pit melons(Spot s) {
    vec3 way = wayOf(s); float field = step01(-0.30, -0.05, way.z + 0.10 * noise(toLevel(s, 4u)).x + 0.05 * noise(toLevel(s, 6u)).x); if (field <= 0.0) return Pit(0.0, 0.0, 0.0, 0.0);
    Spot q = toLevel(s, 6u); vec3 b1 = noise(toLevel(s, 8u)), b2 = noise(toLevel(s, 10u)); float ax = q.fx + 0.10 * b1.x + 0.03 * b2.x, ay = q.fy + 0.10 * b1.y * 0.5 + 0.03 * b2.y * 0.5, a = 9.0, b = 9.0, gax = 0.0, gay = 0.0, gbx = 0.0, gby = 0.0; uint last = (1u << 6u) - 1u;
    for (int k = 0; k < 9; k++) { int i = k % 3 - 1, j = k / 3 - 1; uint x = q.x + uint(i), y = q.y + uint(j); if (x > last || y > last) continue; float ex = ax - float(i) - 0.5 - 0.27 * node(s.face, 61u, x, y), ey = ay - float(j) - 0.5 - 0.27 * node(s.face, 62u, x, y), l = max(sqrt(ex * ex + ey * ey), 1e-4); if (l < a) { b = a; gbx = gax; gby = gay; a = l; gax = ex / l; gay = ey / l; } else if (l < b) { b = l; gbx = ex / l; gby = ey / l; } }
    if (b > 8.0) return Pit(0.0, 0.0, 0.0, 0.0); float v = b - a, k2 = clamp(1.0 - v / 0.55, 0.0, 1.0), rim = k2 * k2, up = 620.0 * field, bowl = clamp(1.0 - a / 0.55, 0.0, 1.0); float h = (rim * 1.0 - 0.35) * up, f = -2.0 * k2 / 0.55 * up * 64.0; return Pit(h, f * (gbx - gax), f * (gby - gay), step01(0.35, 0.85, rim) * field - 0.4 * bowl * field);
}
struct Ground { float h; float dx; float dy; float rel; float mount; };
// Światy bez roślin i wody: mapa, na niej dokładne kwadraty, a niżej drobne kratery i nierówności, których żadna mapa nie widzi.
Ground bareGround(Spot s, Relief r, float finest) {
    bool mars = WORLD == 2; float M = faceLong(), spike = 0.0, h = r.h, gx = r.dx * 4096.0, gy = r.dy * 4096.0, bright = 0.0, cell = M / 2048.0, w1 = 0.0, w2 = 0.0, c1 = 1.0, c2 = 1.0; int n = plotCount();
    for (int i = 0; i < n; i++) { Plot p = plotAt(s, i); if (p.w <= 0.0) continue; h += (p.h - h) * p.w; gx += (p.dx - gx) * p.w; gy += (p.dy - gy) * p.w; w2 = w1; c2 = c1; w1 = p.w; c1 = M / float(1u << plotLevel(i)); }   // od zgrubnych do dokładnych
    float steep = sqrt(gx * gx + gy * gy) / M, rough = mars ? 0.008 + 0.10 * min(steep, 0.6) : 0.010 + 0.11 * min(r.slope * FACE_M / M, 0.5), ridge = mars ? step01(0.12, 0.40, steep) : 0.0;
    uint first = WORLD == 10 ? 9u : WORLD == 12 ? 10u : 11u, end = WORLD == 10 || WORLD == 12 ? 23u : WORLD == 11 ? 24u : WORLD == 14 ? 22u : WORLD == 15 ? 21u : 25u; if (WORLD == 10) cell *= 4.0; if (WORLD == 12) cell *= 2.0; float soft = 0.0, sharp2 = 0.0; if (WORLD == 11) { soft = nitrogen(s, r); if (soft <= 0.0) sharp2 = bladed(s); rough *= 1.0 - 0.85 * soft; } if (WORLD == 17) { soft = step01(2030.0, 1990.0, r.h); rough *= 2.4 * (1.0 - soft); } if (WORLD == 20) rough *= 1.7; if (WORLD == 16) rough *= 1.6; if (WORLD == 15) soft = 0.45 - 0.35 * step01(-0.1, 0.5, wayOf(s).z);   // Japet jest mały, więc te same poziomy siatki to na nim drobniejsze kratery
    for (uint k = first; k <= end; k++, cell *= 0.5) {
        float w = step01(finest * 1.2, finest * 3.5, cell); if (w <= 0.0) break; if (cell > 3.0 * c1) w *= 1.0 - w1; if (cell > 3.0 * c2) w *= 1.0 - w2; if (k == first) w *= 0.5;   // skale, które zna mapa albo model, zostawiamy prawdzie
        if (w <= 0.0) continue; Spot q = toLevel(s, k); Pit c = Pit(0.0, 0.0, 0.0, 0.0); if (WORLD >= 10 && WORLD != 13 ? k < 20u && soft + sharp2 < 0.5 : !mars || (k < 23u && ridge < 0.9)) c = pits(q); vec3 e = noise(q); float a = rough * (k > 17u ? 0.7 : 1.0), few = mars ? (1.0 - ridge) * (k < 17u ? 0.75 : 0.30) : WORLD == 15 ? 1.0 - 2.0 * soft : WORLD == 16 || WORLD == 17 ? 0.0 : WORLD == 20 ? 0.12 : 1.0;   // na Marsie małe kratery zasypał piasek
        if (ridge > 0.0) e = jagged(e, ridge);   // ściany kanionów: ostre żebra zamiast kopców
        h += (c.h * few + e.x * a) * w * cell; gx += (c.dx * few + e.y * a) * w * M; gy += (c.dy * few + e.z * a) * w * M; bright = max(bright, c.young * few * w * (k < 20u ? 1.0 : 0.6));
    }
    if (WORLD == 6) { Pit g = furrows(s, finest); h += g.h; gx += g.dx; gy += g.dy; spike = g.young; }
    if (WORLD == 11) { Pit g = plutoIce(s, finest, soft, sharp2); h += g.h; gx += g.dx; gy += g.dy; spike = g.young; }
    if (WORLD == 17 && soft < 1.0) { Pit g = sandSeas(s, finest); g.h *= 1.0 - soft; h += g.h; gx += g.dx * (1.0 - soft); gy += g.dy * (1.0 - soft); spike = g.young; } if (WORLD == 17) h = max(h, 1980.0);
    if (WORLD == 20) { Pit g = melons(s); h += g.h; gx += g.dx; gy += g.dy; spike = g.young; }
    if (WORLD == 7) { Pit g = spires(s, finest); h += g.h; gx += g.dx; gy += g.dy; spike = g.young; }
    return Ground(h, gx, gy, bright, WORLD == 6 || WORLD == 7 || WORLD == 11 || WORLD == 17 || WORLD == 20 ? spike : mars ? 0.42 + 0.5 * ridge : 0.42);
}
// Wyspy na jeziorze Loki: szerokie na 2,5-4,5 km, co ok. 11 km, zakotwiczone w dnie (sonda Juno, 2024). young: 1 na wyspie, mniej w pasie przy brzegu.
Pit isles(Spot s) {
    if (s.face != 3u) return Pit(0.0, 0.0, 0.0, 0.0); Spot q = toLevel(s, 8u); float X = float(q.x) + q.fx - 174.95, Y = float(q.y) + q.fy - 238.36, inside = 1.0 - step01(8.0, 9.5, sqrt(X * X + Y * Y)); if (inside <= 0.0) return Pit(0.0, 0.0, 0.0, 0.0);
    int ox = q.fx < 0.5 ? -1 : 0, oy = q.fy < 0.5 ? -1 : 0; float h = 0.0, dx = 0.0, dy = 0.0, near1 = 0.0; vec3 e = noise(toLevel(s, 11u)), f = noise(toLevel(s, 13u)); float wild = e.x * 0.30 + f.x * 0.14;
    for (int k = 0; k < 4; k++) {
        int ix = ox + (k & 1), iy = oy + (k >> 1); uint nx = q.x + uint(ix), ny = q.y + uint(iy); if (node(3u, 41u, nx, ny) < -0.35) continue;
        float cx = float(ix) + 0.5 + 0.22 * node(3u, 42u, nx, ny), cy = float(iy) + 0.5 + 0.22 * node(3u, 43u, nx, ny), R = 0.15 + 0.045 * node(3u, 44u, nx, ny), ex = q.fx - cx, ey = q.fy - cy, l = sqrt(ex * ex + ey * ey), d = l / R + wild; near1 = max(near1, 1.0 - step01(1.0, 1.35, d)); if (d >= 1.0) continue;
        float t = clamp((1.0 - d) / 0.28, 0.0, 1.0), up = 170.0 + 90.0 * node(3u, 45u, nx, ny); h += t * t * (3.0 - 2.0 * t) * up; float g = l > 1e-6 ? -6.0 * t * (1.0 - t) / 0.28 * up / (R * l) * 256.0 : 0.0; dx += g * ex; dy += g * ey;
    }
    return Pit(h * inside, dx * inside, dy * inside, near1 * inside);
}
// Io: żadnych kraterów, bo wszystko zalewa lawa. Równiny z czołami potoków o wysokości kilku metrów, a góry to ostre, osuwające się bloki.
Ground sulfurGround(Spot s, Relief r, float finest) {
    float h = r.h, gx = r.dx * 4096.0, gy = r.dy * 4096.0, steep = sqrt(gx * gx + gy * gy) / IO_M, ridge = step01(0.03, 0.15, steep); Pit isle = isles(s); h += isle.h; gx += isle.dx; gy += isle.dy; ridge = max(ridge, 0.7 * step01(5.0, 60.0, isle.h)); float rough = 0.006 + 0.05 * step01(5.0, 60.0, isle.h) + 0.42 * min(steep, 0.35), cell = IO_M / 2048.0;
    for (uint k = 11u; k <= 25u; k++, cell *= 0.5) {
        float w = step01(finest * 1.2, finest * 3.5, cell); if (w <= 0.0) break; vec3 e = noise(toLevel(s, k)); float a = rough * (k > 17u ? 0.75 : 1.0);
        if (ridge > 0.0) e = jagged(e, ridge);
        h += e.x * a * w * cell; gx += e.y * a * w * IO_M; gy += e.z * a * w * IO_M;
        if ((k == 12u || k == 14u || k == 16u) && ridge < 1.0) { float t = clamp((e.x + 0.12) / 0.34, 0.0, 1.0), up = (k == 12u ? 9.0 : k == 14u ? 3.0 : 0.8) * w * (1.0 - ridge) * step01(0.0, 0.5, noise(toLevel(s, k - 3u)).x), z = 6.0 * t * (1.0 - t) / 0.34 * up * float(1u << k); h += t * t * (3.0 - 2.0 * t) * up; gx += z * e.y; gy += z * e.z; }   // stopień na skraju potoku
    }
    return Ground(h, gx, gy, isle.young, ridge);
}
// Podwójny grzbiet wzdłuż linii, na której szum przechodzi przez zero, z bruzdą pośrodku. x: wartość szumu; zwraca wysokość 0..1 i jej pochodną.
vec2 twin(float x, float wide) { float a = x / wide, t = a * a, q = 1.0 + t * t; return vec2(2.0 * t / q, 4.0 * a * (1.0 - t * t) / (q * q) / wide); }
// Europa: lód pocięty podwójnymi grzbietami we wszystkich kierunkach i skalach. Długie linie to szum rozciągnięty ośmiokrotnie. mount: bliskość bruzdy.
Ground iceGround(Spot s, Relief r, float finest) {
    float h = r.h, gx = r.dx * 4096.0, gy = r.dy * 4096.0, groove = 0.0; Spot m = toLevel(s, 12u); float ex = float(m.x) + m.fx, ey = float(m.y) + m.fy, rim = step01(0.0, 6.0, min(min(ex, 4096.0 - ex), min(ey, 4096.0 - ey)));   // rozciągnięty szum nie pasuje na krawędziach ścian, więc tam gaśnie
    for (uint k = 7u; k <= 17u; k += 2u) {
        float cell = EUROPA_M / float(1u << k), fine = step01(finest * 1.5, finest * 4.5, cell * 0.036); if (fine <= 0.0) break; float up = cell * (k > 13u ? 0.007 : k > 10u ? 0.0125 : 0.021);
        Spot a = toLevel(s, k), b = toLevel(s, k + 3u); uint turn = ((k - 7u) / 2u) % 4u;   // każda skala ma inny kierunek, bo linie zgodne z siatką układały się w kratę
        for (int j = 0; j < 2; j++) {   // 0: długie linie, ośmiokrotnie węższe, więc i niższe; 1: zwykłe
            float w = j == 1 ? fine : step01(finest * 1.5, finest * 4.5, cell * 0.012); if (w <= 0.0) continue; float ax = 1.0, ay = 0.0, bx = 0.0, by = 1.0, gone = up * w; Spot q = a; q.g = k + 32u * uint(j + 1);   // ax..by: pochodne osi szumu po osiach ściany
            if (j == 0) {
                gone *= rim * 0.30;
                if (turn == 0u) { q.y = b.y; q.fy = b.fy; by = 8.0; }
                else if (turn == 2u) { q.x = b.x; q.fx = b.fx; ax = 8.0; }
                else {
                    bool flip = turn == 1u; Spot u = flip ? a : b, v = flip ? b : a; float X = u.fx + u.fy, Y = v.fx - v.fy, c = floor(X), f = floor(Y);
                    q.x = u.x + u.y + uint(int(c)); q.fx = X - c; q.y = v.x - v.y + (1u << v.g) + uint(int(f)); q.fy = Y - f; ax = ay = flip ? 1.0 : 8.0; bx = flip ? 8.0 : 1.0; by = -bx; }
            }
            vec3 e = noise(q); float off = e.x + (j == 1 ? 0.0 : 0.12), wide = j == 1 ? 0.075 : 0.19; vec2 t = twin(off, wide); if (k > 9u) gone *= step01(-0.25, 0.35, noise(toLevel(s, k - 3u + uint(j))).x); if (j == 1) gone *= 0.75;   // przerwy, żeby linie nie zamykały się w pętle
            h += t.x * gone; float z = t.y * gone * float(1u << k); gx += z * (e.y * ax + e.z * bx); gy += z * (e.y * ay + e.z * by); groove = max(groove, w * (j == 0 ? rim : k > 9u ? 0.3 : 0.8) * (1.0 - step01(0.0, wide * 0.9, off * (off < 0.0 ? -1.0 : 1.0))));
        }
    }
    // Kry: grunt podzielony na płyty o różnej wysokości, z poszarpanymi urwiskami do 150 m; tylko tam, gdzie lód popękał.
    { vec3 a = noise(toLevel(s, 9u)), b = noise(toLevel(s, 11u)), c = noise(toLevel(s, 13u)), g = noise(toLevel(s, 15u)); float broken = step01(0.0, 0.5, noise(toLevel(s, 6u)).x) * step01(-0.5, 0.2, noise(toLevel(s, 8u)).y * 0.5), st = 2.1 * (a.x + b.x * 0.45 + c.x * 0.16 + g.x * 0.05) + 0.3, f = st - floor(st), t = step01(0.46, 0.54, f), w = step01(finest * 2.0, finest * 6.0, 60.0), up = 150.0 * broken, z = f > 0.46 && f < 0.54 ? 6.0 * (f - 0.46) * (0.54 - f) / 0.000512 * w * 2.1 * up : 0.0;
      h += (floor(st) + t) * up; gx += z * (a.y * 512.0 + b.y * 921.6 + c.y * 1310.7 + g.y * 1638.4); gy += z * (a.z * 512.0 + b.z * 921.6 + c.z * 1310.7 + g.z * 1638.4); }
    // Spiętrzony lód. Każdą skalę wygina poprzednia, inaczej krawędzie układają się w bruk.
    float cell = EUROPA_M / 8192.0, crest = 0.0, u1 = noise(toLevel(s, 11u)).x, u2 = noise(toLevel(s, 12u)).x; for (uint k = 13u; k <= 25u; k++, cell *= 0.5) { float sharp = k < 21u ? 3.0 : 1.0, w = step01(finest * 1.2 * sharp, finest * 3.5 * sharp, cell); if (w <= 0.0) { if (k < 21u) continue; break; } Spot q = toLevel(s, k); q.fx += u1 * 0.8; q.fy += u2 * 0.8; vec3 e = noise(toLevel(q, k)); u1 = u2; u2 = e.x; float a = k < 20u ? 0.030 : 0.020;
        if (k < 21u) { float m = sqrt(e.x * e.x + 0.01), f = -2.6 * e.x / m; e = vec3(0.55 - 2.6 * m, f * e.y, f * e.z); crest += e.x * w * 0.30; }   // spiętrzone krawędzie lodu zamiast gładkich fal
        h += e.x * a * w * cell; gx += e.y * a * w * EUROPA_M; gy += e.z * a * w * EUROPA_M; }
    return Ground(h, gx, gy, crest, groove);
}
// Mapa plus szum. c: miejsce na poziomie mapy; finest: najmniejsza kratka (m), którą jeszcze widać.
Ground detail(Spot s, Spot c, Relief r, float finest) {
    if (WORLD == 4) return sulfurGround(s, r, finest);
    if (WORLD == 5) return iceGround(s, r, finest);
    if (WORLD != 0) return bareGround(s, r, finest);
    float h = r.h, sx = 0.0, sy = 0.0, cell = FACE_M / 4096.0;   // sx, sy: nachylenie dodane przez szum
    float rough = min(0.012 + r.slope * 0.9, 0.42), ridge = step01(0.06, 0.22, r.slope);
    // Żleby biegną wzdłuż spadku z mapy. Przy krawędzi ściany gasną, bo kierunek liczony po obu stronach nieco się różni.
    float gl = max(length(vec2(r.dx, r.dy)), 1e-6), gx = -r.dy / gl, gy = r.dx / gl;
    float ex = float(c.x) + c.fx, ey = float(c.y) + c.fy, rim = min(min(ex, 4096.0 - ex), min(ey, 4096.0 - ey));
    float cut = ridge * step01(0.03, 0.12, gl * 4096.0 / FACE_M) * step01(0.0, 3.0, rim);
    for (uint k = FIRST_G; k <= LAST_G; k++) {
        float w = step01(finest, 2.0 * finest, cell);
        if (w <= 0.0) break;
        Spot q = toLevel(s, k);
        vec3 n = vec3(0.0, 0.0, 0.0);
        float t = k < 19u ? ridge : 0.0, e1 = k > FIRST_G && k < 19u ? cut : 0.0;   // tańszy szum w drobnych skalach dawał schodki
        if (e1 < 0.999) {                                        // w górach ostre granie zamiast kopców
            n = noise(q); float m = sqrt(n.x * n.x + 0.02), f = -2.0 * n.x / m;   // zaokrąglona wartość bezwzględna: ostra dawała łuski
            n = vec3(n.x * (1.0 - t) + (1.0 - 3.2 * m) * t * 0.7, n.y * (1.0 - t + f * 1.12 * t), n.z * (1.0 - t + f * 1.12 * t));
        }
        if (e1 > 0.0) { vec3 g = gully(q, gx, gy); n = vec3(n.x + (g.x * 0.55 - n.x) * e1, n.y + (g.y * 0.55 - n.y) * e1, n.z + (g.z * 0.55 - n.z) * e1); }
        float a = rough * 0.34 * (k > 18u ? pow(0.72, float(k - 18u)) : 1.0);
        if (k >= 17u && k <= 22u) a = max(a, r.wood * (k < 19u ? 0.050 : 0.075));   // las nie rośnie na stole: garby, dołki i wykroty od 2 do 80 m
        float e = w * a / (1.0 + 3.0 * (sx * sx + sy * sy));   // na stromych zboczach mniej drobnicy, jak po erozji
        h += n.x * e * cell; sx += n.y * e; sy += n.z * e;
        cell *= 0.5;
    }
    return Ground(h, r.dx * 4096.0 + sx * FACE_M, r.dy * 4096.0 + sy * FACE_M, (h - r.h) / (rough * 1000.0), ridge);
}
Ground terrain(Spot s, float finest) {
    Spot c = toLevel(s, MAP_G);
    return detail(s, c, relief(loadCell(c), c.fx, c.fy), finest);
}
