// Dane terenu wspólne dla obu etapów rysowania.
struct Patch { uint face, level, x, y; vec3 ctrl[9]; float pad; };  // ctrl: 3x3 punkty względem kamery, liczone w double
layout(set=0, binding=4, scalar) readonly buffer Patches { Patch patches[]; };
layout(set=0, binding=5, scalar) readonly buffer Map { int map[]; };  // po dwie wartości int16
float value(int k) { return float(bitfieldExtract(map[k >> 1], (k & 1) * 16, 16)); }
#define WORLD U.world
#define SLOT (U.world > 9 ? U.world - 3 : U.world > 3 ? U.world - 1 : U.world)   // Jowisz nie ma mapy gruntu
const int MAP_LONG = 6 * 4099 * 4099 + 6 * 64 * 64;   // tyle liczb ma mapa jednego świata razem z najwyższymi punktami; po Ziemi, Księżycu, Marsie i księżycach Jowisza leżą dokładne kwadraty
int plotCount() { return U.plots; }
uint plotLevel(int i) { return uint(U.plotInfo[i].x); }
uint plotFace(int i) { return uint(U.plot[i].x); }
int plotX(int i) { return U.plot[i].y; }
int plotY(int i) { return U.plot[i].z; }
float plotCell(int i, int x, int y) { return value(10 * MAP_LONG + ((U.plotFrom + i) * 2048 + y) * 2048 + x) * U.plotInfo[i].y + float(U.plot[i].w); }
float mapAt(uint face, int i, int j) { return value(SLOT * MAP_LONG + int(face) * 4099 * 4099 + clamp(j + 1, 0, 4098) * 4099 + clamp(i + 1, 0, 4098)); }
float peak(uint face, int i, int j) { return value(SLOT * MAP_LONG + 6 * 4099 * 4099 + (int(face) * 64 + clamp(j, 0, 63)) * 64 + clamp(i, 0, 63)); }
layout(set=0, binding=15, scalar) readonly buffer Cover { uint cover[]; };   // osiem udziałów po 4 bity na węzeł mapy
float woodAt(uint face, int i, int j) { if (U.world != 0) return 0.; uint v = cover[int(face) * 4099 * 4099 + clamp(j + 1, 0, 4098) * 4099 + clamp(i + 1, 0, 4098)]; return float(v & 15u) / 15. * (1. - float((v >> 16) & 15u) / 15.); }
#include "height.glsl"

// Kierunek od środka planety zamieniony na miejsce na ścianie sześcianu (dokładność ok. 1 m).
Spot onCube(vec3 d) {
    vec3 q = abs(d); uint a = q.x > q.y ? (q.x > q.z ? 0u : 2u) : (q.y > q.z ? 1u : 2u);
    vec2 uv = (atan(vec2(d[(a + 1u) % 3u], d[(a + 2u) % 3u]) / q[a]) * 4. / PI + 1.) * .5 * 4096., i = min(floor(uv), vec2(4095));
    return Spot(a << 1 | (d[a] > 0. ? 1u : 0u), 12u, uint(i.x), uint(i.y), uv.x - i.x, uv.y - i.y);
}
// Pion i osie ściany (metry na całą ścianę) w układzie kamery.
void frameAt(uint face, vec2 uv, out vec3 up, out vec3 tu, out vec3 tv) {
    vec2 s = tan(PI / 4. * (2. * uv - 1.));
    uint a = face >> 1; vec3 N = U.axis[a] * ((face & 1u) == 1u ? 1. : -1.), A = U.axis[(a + 1u) % 3u], B = U.axis[(a + 2u) % 3u];
    vec3 d = N + A * s.x + B * s.y; float len = length(d); up = d / len;
    tu = (A - up * dot(A, up)) * (PI / 2. * (1. + s.x * s.x) * U.R / len);
    tv = (B - up * dot(B, up)) * (PI / 2. * (1. + s.y * s.y) * U.R / len);
}
// Miejsce, które wyszło poza ścianę sześcianu, przeniesione na właściwą sąsiednią ścianę.
Spot refit(Spot s) {
    float n = float(1u << s.g); vec2 uv = (vec2(float(int(s.x)), float(int(s.y))) + vec2(s.fx, s.fy)) / n;
    if (all(greaterThanEqual(uv, vec2(0))) && all(lessThan(uv, vec2(1)))) return s;
    uint a = s.face >> 1; vec3 d; d[a] = (s.face & 1u) == 1u ? 1. : -1.; d[(a + 1u) % 3u] = tan(PI / 4. * (2. * uv.x - 1.)); d[(a + 2u) % 3u] = tan(PI / 4. * (2. * uv.y - 1.));
    return onCube(d);
}
// Ile Słońca dociera do punktu ponad okolicznymi górami: 0 cień, 1 światło, pomiędzy półcień.
// Idzie po gruncie w stronę Słońca coraz dłuższymi krokami; im dalej, tym mniej drobiazgów trzeba sprawdzać.
// Kroki mają stałe długości, niezależne od kamery: inaczej cień tego samego miejsca przeskakiwał przy każdym ruchu.
// steepest: największe nachylenie, jakie może mieć okolica; przy wyższym Słońcu pobliski grunt nie zasłoni niczego.
float sunVisible(Spot s, float h, float px, float steepest, vec3 up, vec3 tu, vec3 tv) {
    float mu = dot(up, U.sun); if (mu < -.06 || mu > .87) return 1.;
    vec3 flat3 = U.sun - up * mu; float fl = length(flat3); flat3 /= fl; float rise = mu / fl;
    float a = dot(tu, tu), b = dot(tu, tv), c = dot(tv, tv), e = dot(tu, flat3), f = dot(tv, flat3), det = a * c - b * b;
    vec2 go = vec2(e * c - f * b, f * a - e * b) / det * 16777216.;   // kratki poziomu 24 na metr drogi
    Spot o = toLevel(s, 24u), z = toLevel(s, 6u);
    float top = peak(z.face, int(z.x), int(z.y)); if (h >= top) return 1.;
    float reach = min(U.R * (sqrt(rise * rise + 2. * (top - h) / U.R) - rise), 250e3), t = .6 * pow(1.22, max(ceil(log(px * 4.) / log(1.22)), 0.)), vis = 1.;
    if (rise > steepest) t = max(t, .6 * pow(1.22, 39.));
    if (t >= reach) return 1.;
    Cell cell; cell.face = 99u; cell.x = cell.y = 0u;
    float lt = 0., lo = 0., ls = 0.; bool known = false;              // poprzedni punkt: odległość, prześwit, jego zmiana
    for (int i = 0; i < 72 && t < reach; i++) {
        Spot q = refit(Spot(o.face, 24u, o.x, o.y, o.fx + go.x * t, o.fy + go.y * t)), m = toLevel(q, MAP_G);
        if (m.x != cell.x || m.y != cell.y || m.face != cell.face) cell = loadCell(m);
        Ground g = detail(q, m, relief(cell, m.fx, m.fy), max(px, t / 4.));
        float over = h + rise * t + t * t / (2. * U.R) - max(g.h, 0.) + px * .5;
        float slope = rise + t / U.R - (g.h > 0. && q.face == o.face ? dot(vec2(g.dx, g.dy), go) / 16777216. : 0.);
        // Grań może wypaść między punktami. Nachylenie znamy, więc prześwit pomiędzy nimi odtwarza krzywa trzeciego stopnia;
        // bez tego brzeg cienia układał się w schodki.
        if (known) for (int k = 1; k < 4; k++) {
            float u = float(k) * .25, v = 1. - u, d = t - lt, a = lt + d * u;
            float y = v * v * (1. + 2. * u) * lo + u * u * (1. + 2. * v) * over + d * u * v * (v * ls - u * slope);
            vis = min(vis, y / (a * .0093 + px) + .5);
        }
        vis = min(vis, over / (t * .0093 + px) + .5);                 // tarcza Słońca ma 0,53 stopnia
        if (vis <= 0.) return 0.;
        lt = t; lo = over; ls = slope; known = true;
        // Wysoko nad gruntem: zbocza nie są bardziej strome niż ok. 2:1, więc bliżej promień niczego nie zahaczy.
        float leap = over / max(2.2 - rise, .8);
        if (leap > min(t * .22, 1100. + t * .04)) { t += leap; known = false; continue; }
        t += min(t * .22, 1100. + t * .04);   // krok krótszy niż najmniejsza sprawdzana góra, także na mapie co 2,4 km
    }
    return smoothstep(0., 1., vis);
}
