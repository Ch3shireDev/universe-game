// Wspólne dla wszystkich shaderów. Osie kamery: x wschód, y północ, z góra, początek w kamerze.
#extension GL_EXT_scalar_block_layout : require
const int OTHERS = 20, BODIES = 23;   // liczba światów poza własnym (WORLD_COUNT - 1) i map w bodies[] (Renderer::BODIES)
struct Box { vec3 c; float hw; vec3 ax; float h; vec3 ay; float top; vec3 az; float below; vec3 color; float bound; };
struct Quad { ivec4 dst; ivec2 src; float alpha; int pad; };
struct CityFrame { vec3 pos, ax, ay, az; float extent; };   // środek miasta i jego osie względem kamery
layout(set=0, binding=0, scalar) uniform UB {
    vec3 right; float tx; vec3 up; float ty; vec3 fwd; float R;
    ivec2 res; float h, cc; int boxes, quads;
    vec3 axis[3]; float groundH; vec4 camInv; uint camFace, camX, camY; float camFx, camFy;
    vec3 drift, drift2; float day, season; vec3 prevPos, prevRight, prevUp, prevFwd; ivec2 prevRes, outRes; uint frame; int reset, clouds; float wind; int trees; vec4 storms[28], storms2[28]; vec3 lightX, lightY; vec2 lightOff; float lightSpan; vec2 farOff; float farSpan; int cities; CityFrame city[4];
      // osie planety w układzie kamery; wysokość gruntu pod kamerą
    vec3 sun; float Rt; vec3 starE; float exposure; vec3 starN; float top; vec3 starU; int air;
    vec3 rayleigh; float hazeScatter; vec3 ozone; float hazeExt; vec3 sunSeen; float mist; vec2 jitter, prevJitter; int taa, look; float bend, focus; vec2 prevTan; vec3 rushDir; float streak, heat, burst; vec3 oldTown; float oldOn; vec3 oldAxis; float wet, grime, rt; int cars; int world, plots, plotFrom; vec3 other[OTHERS]; float otherR[OTHERS]; vec3 otherAx[3 * OTHERS]; int otherId[OTHERS]; ivec4 plot[8]; vec2 plotInfo[8]; vec4 camp[3]; vec4 sky1, sky2;   // pogoda przy kamerze: śnieg na ziemi, deszcz mm/h, sypiący śnieg mm/h, wiatr; zamieć, liście, przyspieszona droga opadu, jesień; opóźniona pora roku i kierunek
    vec3 fall; float late, fallSign; vec4 visor, gas; float visorRun, sunSize, spotTurn, chill, crush, ember; vec3 core; float sense; vec4 bolt[3], swirl, ring; vec3 walk; int mapSlot, host; vec4 dust, dustAt[8], dustIs[8], dustGo[8];   // Mars: pył poza burzami, pył nad kamerą, liczba burz, wiatr m/s; środki burz; promień m i grubość optyczna
      // world: 0 Ziemia, 1 Księżyc; other: środek drugiego ciała względem kamery i jego osie; plot: lądowiska (ściana, x, y, najniższy punkt)
   
    Box box[8]; Quad quad[24];
} U;
layout(set=0, binding=3) uniform sampler2D tex[36];
const int T_DENSITY = 0, T_SUN = 1, T_MULTI = 2, T_SKY = 3, T_STARS = 4, T_SOLID = 5, T_DIST = 6, T_DIRECT = 7, T_SHADE = 8, T_CLOUD = 9, T_FAR = 10, T_HIST0 = 11, T_HIST1 = 12, T_WEATHER = 13, T_MID = 14, T_TREES = 15, T_FARSHADE = 16, T_HDR = 17, T_GLOW = 18, T_SOFT = 23, T_PAST = 28, T_AMB = 30, T_GI = 33, T_CLIMATE = 35;   // T_GI: światło z promieni po filtrze (rays.comp)
const float RT_FAR = 1400.;
const float PI = 3.14159265;

// Promień przez punkt obrazu: straight dla równej siatki, ray dla siatki przesuniętej w tej klatce o ułamek piksela (taa.comp).
vec3 straight(vec2 p) { vec2 n = p / vec2(U.res) * 2. - 1.; return normalize(U.fwd + U.right * (n.x * U.tx) - U.up * (n.y * U.ty)); }

vec3 ray(vec2 p) { return straight(p - U.jitter); }
// Miejsce na mapach cienia rysowanych od strony Słońca: bliskiej i dalekiej.
vec4 sunMap(vec3 p) { return vec4((dot(p, U.lightX) - U.lightOff.x) / U.lightSpan, (dot(p, U.lightY) - U.lightOff.y) / U.lightSpan, dot(p, U.sun) / 1200. + .5, 1); }
vec4 sunMapFar(vec3 p) { return vec4((dot(p, U.lightX) - U.farOff.x) / U.farSpan, (dot(p, U.lightY) - U.farOff.y) / U.farSpan, dot(p, U.sun) / 12000. + .5, 1); }
bool giant() { return U.world == 3 || U.world == 9 || U.world == 18 || U.world == 19; }   // Jowisz, Saturn, Uran, Neptun
float grain(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(.06711056, .00583715)))); }   // równomierny szum po pikselach; grainNow: co klatkę inny
float grainNow(vec2 p) { return grain(p + 5.588238 * float(U.frame & 63)); }
float lut(float x, float n) { return (clamp(x, 0., 1.) * (n - 1.) + .5) / n; }
#include "veil.glsl"
// Światło Słońca docierające na wysokość h przy cosinusie kąta od zenitu mu.
vec3 sunlight(float h, float mu) {
    if (U.air == 0) return vec3(mu > 0. && !veiled() ? 1. : 0.);
    float r = U.R + h, c = -sqrt(max(0., h * (h + 2. * U.R))) / r, vis = smoothstep(-.005, .005, mu - c);
    if (vis == 0.) return vec3(0);
    mu = max(mu, c);
    float H = sqrt((U.Rt - U.R) * (U.Rt + U.R)), rho = sqrt(max(0., h * (h + 2. * U.R)));
    float d = -r * mu + sqrt(max(0., r * r * mu * mu + (U.Rt - r) * (U.Rt + r))), lo = U.Rt - r;
    return vis * textureLod(tex[T_SUN], vec2(lut((d - lo) / (rho + H - lo), 256.), lut(rho / H, 64.)), 0.).rgb;
}
vec3 skylight(float h, float mu) { // światło całego nieba na poziomej powierzchni; wyżej nieba jest mniej
    if (veiled()) return veilDown(h - veilZero(), mu); if (U.air == 0) return vec3(0);
    return textureLod(tex[T_SKY], vec2(lut(mu * .5 + .5, 128.), .5), 0.).rgb * exp(-h / (U.world == 2 ? 40e3 : 9e3));
}
// Powietrze wzdłuż promienia do odległości end (ujemna: do końca atmosfery). Zwraca dodane światło, T: ile przechodzi.
vec3 atmosphere(vec3 d, float end, int N, out vec3 T) {
    T = vec3(1); if (U.air == 0) return vec3(0);
    float D = U.R + U.h, b = D * d.z, q2 = D * D * dot(d.xy, d.xy), disc = U.Rt * U.Rt - q2;
    if (disc <= 0.) return vec3(0);
    float s0 = max(b, -sqrt(disc)), s1 = end > 0. ? min(sqrt(disc), b + end) : sqrt(disc);
    if (s1 <= s0) return vec3(0);
    float c = dot(d, U.sun), g = .8, k = 1. + c * c;
    float pr = 3. / (16. * PI) * k, pm = 3. / (8. * PI) * (1. - g * g) * k / ((2. + g * g) * pow(1. + g * g - 2. * g * c, 1.5));
    vec3 L = vec3(0); float prev = 0.;
    // Próbki gęściej tam, gdzie powietrze: przy kamerze, a z góry przy ziemi.
    float mode = U.h > 15e3 ? (end > 0. ? 2. : 1.) : 0.;
    for (int i = 0; i < N; i++) {
        float x = float(i + 1) / float(N), w = mode == 0. ? x * x : mode == 2. ? 1. - (1. - x) * (1. - x) : x;
        float s = s0 + (s1 - s0) * (prev + w) * .5, ds = (s1 - s0) * (w - prev); prev = w;
        float r = sqrt(q2 + s * s), h = max(r - U.R, 0.), mu = dot(d * (s - b) + vec3(0, 0, D), U.sun) / r;
        vec3 a = textureLod(tex[T_DENSITY], vec2(lut(sqrt(h / U.top), 1024.), .5), 0.).rgb;
        vec3 ray = U.rayleigh * a.x, ext = ray + U.hazeExt * a.y + U.ozone * a.z; float haze = U.hazeScatter * a.y;
        vec3 S = (ray * pr + haze * pm) * sunlight(h, mu) + (ray + haze) * textureLod(tex[T_MULTI], vec2(lut(mu * .5 + .5, 64.), lut(h / U.top, 32.)), 0.).rgb;
        vec3 st = exp(-ext * ds);
        L += T * S * (1. - st) / max(ext, vec3(1e-12)); T *= st;
    }
    return L;
}
#define NUMS(a, b, c, d, e, f, g, h, i, j) float[](a, b, c, d, e, f, g, h, i, j)
#include "climate.glsl"
#undef NUMS
const vec3 NIGHT = vec3(.00015, .0002, .0003); // światło gwiazd
// Ostrosłup ścięty jako przecięcie sześciu półprzestrzeni.
bool block(Box b, vec3 from, vec3 d, inout float t, inout vec3 col) {
    b.c -= from; float dist = length(b.c), pix = 2. * U.ty / float(U.res.y);
    if (b.bound < dist * pix * .25) return false;      // mniejsze niż pół piksela tylko by migotało
    float m = dot(b.c, d); if (dot(b.c, b.c) - m * m > b.bound * b.bound || m < -b.bound) return false;
    vec3 o = -vec3(dot(b.c, b.ax), dot(b.c, b.ay), dot(b.c, b.az)), v = vec3(dot(d, b.ax), dot(d, b.ay), dot(d, b.az));
    float k = b.hw * (1. - b.top) / b.h, t0 = 0., t1 = t; vec3 n = vec3(0);
    vec4 pl[6] = vec4[](vec4(1, 0, k, b.hw), vec4(-1, 0, k, b.hw), vec4(0, 1, k, b.hw), vec4(0, -1, k, b.hw), vec4(0, 0, 1, b.h), vec4(0, 0, -1, b.below));
    for (int i = 0; i < 6; i++) {
        float a = dot(pl[i].xyz, v), e = pl[i].w - dot(pl[i].xyz, o);
        if (a == 0.) { if (e < 0.) return false; continue; }
        float q = e / a;
        if (a < 0.) { if (q > t0) { t0 = q; n = pl[i].xyz; } } else t1 = min(t1, q);
        if (t0 > t1) return false;
    }
    if (t0 <= 0.) return false;                        // kamera w środku bryły
    float z = o.z + v.z * t0;
    float band = (int(floor(z / b.h * 10.)) & 1) == 0 ? 1. : .78;   // podziałka co 1/10 wysokości
    n = normalize(n); vec3 N = normalize(b.ax * n.x + b.ay * n.y + b.az * n.z); if (b.color.r < 0.) { col = N; t = t0; return true; }   // Monolit: barwę liczy scene.comp
    float mu = dot(b.az, U.sun), zh = max(z, 0.);
    col = b.color * band * (sunlight(zh, mu) * max(dot(N, U.sun), 0.) + skylight(zh, mu) * (.5 + .5 * n.z) + NIGHT) / PI;
    t = t0;
    return true;
}

bool shadowed(vec3 p) {
    float t = 1e30; vec3 c;
    for (int i = 0; i < U.boxes; i++) if (block(U.box[i], p, U.sun, t, c)) return true;
    return false;
}


// Cień drzew i budynków. Dwie mapy: ostra do ok. 170 m i zgrubna, tylko z budynkami, do ponad kilometra.
float shadeMap(int id, vec2 uv, float z, float soft, float size) {   // szesnaście próbek z wagami: gładki brzeg zamiast kwadratów
    float s = 0.; vec2 t = (uv * .5 + .5) * size - .5, f = fract(t); ivec2 b = ivec2(floor(t)); vec4 wx = vec4(1. - f.x, 1, 1, f.x), wy = vec4(1. - f.y, 1, 1, f.y);
    for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { ivec2 q = clamp(b + ivec2(x, y) - 1, 0, int(size) - 1); s += wx[x] * wy[y] * clamp((z - (id == 0 ? texelFetch(tex[T_TREES], q, 0).r : texelFetch(tex[T_FARSHADE], q, 0).r)) / soft + 1., 0., 1.); }
    return s / 9.;
}
float sunShadow(vec3 p) {
    vec2 l = vec2(dot(p, U.lightX), dot(p, U.lightY)), a = (l - U.lightOff) / U.lightSpan, b = (l - U.farOff) / U.farSpan;
    float ea = max(abs(a.x), abs(a.y)), eb = max(abs(b.x), abs(b.y)), z = dot(p, U.sun), high = smoothstep(70., 170., U.h - U.groundH), near = max(high, smoothstep(.85, .98, ea)), s = 1., t = 1.;
    if (near < 1.) s = shadeMap(0, a, z / 1200. + .50025, .0005, 2048.);
    if (near > 0. && eb < .98 && U.cities > 0) t = mix(shadeMap(1, b, z / 12000. + .5 + 1.6 / 12000., 1.2 / 12000., 3072.), 1., smoothstep(.88, .98, eb));
    return mix(s, t, near);
}
float treeShadow(vec3 p) { return sunShadow(p); }
// Liście: cztery próbki zamiast szesnastu. Miękkiego brzegu na listku nie widać, a koszt był duży.
float leafShadow(vec3 p) {
    vec2 a = (vec2(dot(p, U.lightX), dot(p, U.lightY)) - U.lightOff) / U.lightSpan; float ea = max(abs(a.x), abs(a.y)); if (ea > .85 || U.h - U.groundH > 70.) return sunShadow(p);
    vec2 t = (a * .5 + .5) * 2048. - .5, f = fract(t); ivec2 b = ivec2(floor(t)); vec4 z = vec4(texelFetch(tex[T_TREES], b, 0).r, texelFetch(tex[T_TREES], b + ivec2(1, 0), 0).r, texelFetch(tex[T_TREES], b + ivec2(0, 1), 0).r, texelFetch(tex[T_TREES], b + 1, 0).r);
    z = clamp((dot(p, U.sun) / 1200. + .50025 - z) / .0005 + 1., 0., 1.); return mix(mix(z.x, z.y, f.x), mix(z.z, z.w, f.x), f.y);
}
float nightLamps(float light) { return 1. - smoothstep(.012, .11, light); }   // lampy zapalają się o zmierzchu

// Jaka część lasu stoi jeszcze jako drzewa lub kępy; reszta to tylko barwa gruntu.
const float FAR_CLUMPS = 10000.;
float treeCover(float dist) { return U.trees == 0 ? 0. : 1. - smoothstep(FAR_CLUMPS * .76, FAR_CLUMPS * .98, dist); }
// Średnia barwa lasu widzianego z góry, zmierzona na prawdziwych drzewach. Mają ją kępy i daleki grunt, więc granicy nie widać.
vec3 canopyColor(float needle, float jungle) { return mix(mix(vec3(.040, .062, .020), vec3(.0235, .0345, .0190), needle), vec3(.0212, .0425, .0148), jungle); }
// Na ile światło otoczenia liczą promienie (rays.comp), a na ile dawne przybliżenia: daleko i poza miastami zostają przybliżenia.
float rtShare(float dist) { return U.rt * (1. - smoothstep(900., 1300., dist)); }

// Mapa klimatu: temperatura przy morzu, opad mm/h, temperatura z ostatnich dni (z niej śnieg i liście), mgła. d: kierunek od środka Ziemi w jej osiach.
vec4 climateAt(vec3 d) { return textureLod(tex[T_CLIMATE], vec2(.5 + atan(d.y, d.x) / (2. * PI), .5 - asin(clamp(d.z / length(d), -1., 1.)) / PI), 0.); }
// Śnieg na wszystkim, co stoi: ile bieli na powierzchni o tej normalnej. Pokrywa jest równa w całej okolicy, więc wystarczy jedna liczba.
float snowOn(vec3 n, float rough) { return U.world == 0 ? smoothstep(.35, .75, n.z + rough) * smoothstep(.35, .8, U.sky1.x + rough * .5) : 0.; }
const vec3 SNOW = vec3(.80, .84, .88);
// Złota jesień: robi się coraz chłodniej, a drzewa jeszcze trzymają liście.
float autumn(float t) { return U.fallSign * ramp1(t, 5., 7.5) * (1. - ramp1(t, 9., 13.5)); }
// Zimą trawa i pola brunatnieją; jesienią żółkną liście. dead: 0 lato, 1 środek zimy.
vec3 winterTint(vec3 c, float dead) { float l = dot(c, vec3(.3, .6, .1)); return mix(c, l * vec3(1.22, 1.0, .66) + vec3(.012, .009, .005), dead * clamp((c.g - max(c.r, c.b) * .96) * 40., 0., 1.) * .9); }
