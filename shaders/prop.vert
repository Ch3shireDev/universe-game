#version 460
#extension GL_GOOGLE_include_directive : require
// Kominy, klimatyzatory, samochody i latarnie z numeru wierzchołka. CITY: miejsca z mapy, inaczej wymyślone przez houses.comp.
#include "common.glsl"
#include "buildings.glsl"
#include "props.glsl"
layout(constant_id=0) const uint CITY = 0u;
layout(constant_id=1) const uint SHADOW = 0u;
layout(set=0, binding=22, scalar) readonly buffer Near { Prop near[]; };
layout(set=0, binding=23, scalar) readonly buffer Fixed { Prop fixed_[]; };
layout(location=0) out vec3 vPos; layout(location=1) out vec2 vUv; layout(location=2) flat out uint vKind; layout(location=3) flat out uint vSeed; layout(location=4) flat out vec4 vShape;
layout(location=5) flat out vec3 vSun; layout(location=6) flat out vec3 vSky; layout(location=7) flat out uint vBits; layout(location=8) out vec3 vIn; layout(location=9) out vec3 vFlat;
const vec2 QUAD[6] = vec2[](vec2(0, 0), vec2(1, 0), vec2(1, 1), vec2(0, 0), vec2(1, 1), vec2(0, 1));
// Sylwetka samochodu z boku: długość i wysokość w metrach.
const vec2 CAR[9] = vec2[](vec2(-2.08, .30), vec2(-2.15, .78), vec2(-1.78, .96), vec2(-1.10, 1.42), vec2(.22, 1.45), vec2(1.02, .97), vec2(1.92, .80), vec2(2.14, .58), vec2(2.10, .28));
const int LOWER[7] = int[](0, 1, 2, 5, 6, 7, 8), UPPER[4] = int[](2, 3, 4, 5);
float halfWidth(float z) { return z < .975 ? .89 - .05 * smoothstep(.6, .3, z) : mix(.89, .66, (z - .975) / .475); }
vec3 box(int v, vec3 lo, vec3 hi, float taper, out vec2 uv) {   // pięć ścian, bez spodu
    int f = v / 6; vec2 e = QUAD[v % 6]; uv = e; vec3 c;
    if (f == 4) c = vec3(e, 1.);
    else {
        vec2 a = f == 0 ? vec2(0, 0) : f == 1 ? vec2(1, 0) : f == 2 ? vec2(1, 1) : vec2(0, 1), b = f == 0 ? vec2(1, 0) : f == 1 ? vec2(1, 1) : f == 2 ? vec2(0, 1) : vec2(0, 0);
        c = vec3(mix(a, b, e.x), e.y);
    }
    vec3 p = mix(lo, hi, c), m = (lo + hi) * .5; if (c.z > .5) p.xy = mix(m.xy, p.xy, taper);
    return p;
}
// Bryła obrotowa: dziewięć boków, trzy pasy. r, z: promienie i wysokości czterech pierścieni, rough: nieregularność.
vec3 turned(int v, vec4 r, vec4 z, float rough, uint seed, out vec2 uv) {
    int b = v / 54, k = (v % 54) / 6; vec2 e = QUAD[v % 6]; int side = (k + int(e.x)) % 9, ring = b + int(e.y); float a = float(side) * .69813, R = r[ring] * (1. + rough * (h1(seed + uint(side) * 31u + uint(ring) * 7u) - .5) * 2.); uv = vec2((float(k) + e.x) / 9., mix(z[b], z[b + 1], e.y)); return vec3(cos(a) * R, sin(a) * R, z[ring] * (1. + rough * .5 * (h1(seed + uint(side) * 17u + uint(ring) * 3u) - .5)));
}
void main() { vBits = 0u;
    Prop t; if (CITY == 1u) t = fixed_[gl_InstanceIndex]; else t = near[gl_InstanceIndex];
    int v = gl_VertexIndex; vec3 l = vec3(0); vec2 uv = vec2(0); uint kind = 5u; bool none = false; float H = t.pos.z;
    vec3 A = vec3(t.ax, 0), B = vec3(-t.ax.y, t.ax.x, 0), up = vec3(0, 0, 1), base = t.pos;
    if (CITY == 1u) {
        bool car = (t.kind & 255u) == 2u; CityFrame c = U.city[t.kind >> 8]; float k = 1. + H / U.R; vec2 q = t.pos.xy;
        base = c.pos + c.ax * q.x * k + c.ay * q.y * k + c.az * (H - dot(q, q) / (2. * U.R));
        float far2 = (t.kind & 255u) >= 4u ? ((t.kind & 255u) == 5u || (t.kind & 255u) == 24u || (t.kind & 255u) == 25u || (t.kind & 255u) == 27u ? 90000. : 25600.) : 640000.; if (dot(base, base) > far2) { gl_Position = vec4(0, 0, 0, 1); return; }
        if (car && U.cars > 0 && dot(base, base) < 200. * 200.) { gl_Position = vec4(0, 0, 0, 1); return; }   // bliżej stoi model z car.vert
        A = c.ax * t.ax.x + c.ay * t.ax.y; B = c.ay * t.ax.x - c.ax * t.ax.y; up = c.az; t.kind &= 255u;
    } else H = base.z + U.h;
    if (t.kind == 0u) {          // komin: trzon, czapa i rury
        if (v < 30) { l = box(v, vec3(-t.size.xy, 0), t.size, 1., uv); uv = vec2(uv.x * t.size.x * 2., l.z); }
        else if (v < 60) { l = box(v - 30, vec3(-t.size.xy - .06, t.size.z), vec3(t.size.xy + .06, t.size.z + .10), 1., uv); kind = 6u; uv = vec2(.7); }
        else if (v < 120) { float x = v < 90 ? -.45 : .45; l = box((v - 60) % 30, vec3(x * t.size.x - .10, -.10, t.size.z + .1), vec3(x * t.size.x + .10, .10, t.size.z + .42), .85, uv); kind = 9u; uv = vec2(1); }
        else none = true;
    } else if (t.kind == 1u) {   // skrzynka z żaluzją na dachu
        if (v < 30) { l = box(v, vec3(-t.size.xy, 0), t.size, 1., uv); kind = 6u; uv = vec2(l.z); }
        else if (v < 60) { l = box(v - 30, vec3(-t.size.xy * .55, t.size.z), vec3(t.size.xy * .55, t.size.z + .16), .9, uv); kind = 9u; uv = vec2(1); }
        else none = true;
    } else if (t.kind == 2u) {   // samochód
        if (v < 48) { int i = v / 6; vec2 e = QUAD[v % 6], c = mix(CAR[i], CAR[i + 1], e.x); l = vec3(c.x, mix(-1., 1., e.y) * halfWidth(c.y), c.y); kind = i == 2 || i == 4 ? 8u : 7u; uv = vec2(c.x, 10. + 2. * e.y); }
        else if (v < 90) {        // boki: blacha i szyby
            int i = v - 48, side = i / 21, k = (i % 21) / 3, c = i % 3; vec2 q;
            if (k < 5) { q = CAR[LOWER[c == 0 ? 0 : k + c]]; kind = 7u; } else { q = CAR[UPPER[c == 0 ? 0 : k - 5 + c]]; kind = 8u; }
            l = vec3(q.x, (side == 0 ? -1. : 1.) * halfWidth(q.y), q.y); uv = q;
        } else {                  // koła: ośmiokąty
            int i = v - 90, wheel = i / 18, k = (i % 18) / 3, c = i % 3; float a = c == 0 ? 0. : float(k + c) * .7854; vec2 q = vec2(cos(a), sin(a));
            l = vec3((wheel & 1) == 0 ? -1.33 : 1.36, (wheel & 2) == 0 ? -.90 : .90, .325) + .325 * vec3(q.x, 0, q.y); kind = 9u; uv = q;
        }
        l *= t.size / vec3(2.15, .89, 1.45);
    } else if (t.kind == 4u) {   // rura spustowa: lekko krzywa, z obejmami i kolankiem u dołu; ax to kierunek od ściany
        float H2 = t.size.z, r = .055; int s = v / 30; if (s < 3) { float a = float(s) / 3., b = float(s + 1) / 3.; l = box(v % 30, vec3(-r, -r, H2 * a), vec3(r, r, H2 * b), 1., uv); float w0 = h1(t.seed + uint(s)) - .5, w1 = h1(t.seed + uint(s) + 1u) - .5; l.y += mix(w0, w1, step(H2 * (a + b) * .5, l.z)) * .10; l.x += .09; }
        else if (s == 3) { l = box(v % 30, vec3(-.05, -.10, H2 * .33 - .04), vec3(.16, .10, H2 * .33 + .04), 1., uv); l.y += (h1(t.seed + 1u) - .5) * .10; } else if (s == 4) { l = box(v % 30, vec3(.02, -.12, H2 - .28), vec3(.30, .12, H2), 1.15, uv); } else none = true;
        kind = 12u; uv = vec2(l.y, l.z);
    } else if (t.kind == 5u) {   // balkon: płyta, trzy boki balustrady i to, co ktoś na nim trzyma
        float w2 = t.size.x, d2 = t.size.y; bool solid = (t.seed & 1u) == 1u; vec3 A2 = A; A = vec3(-A2.y, A2.x, 0); B = A2;   // tu ax wskazuje od ściany
        if (v < 30) l = box(v, vec3(-w2, -.05, -.16), vec3(w2, d2, 0), 1., uv);
        else if (v < 60) { l = box(v - 30, vec3(-w2, d2 - .05, solid ? .02 : .92), vec3(w2, d2, 1.02), 1., uv); }
        else if (v < 120) { float x = v < 90 ? -w2 : w2 - .05; l = box((v - 60) % 30, vec3(x, 0, solid ? .02 : .92), vec3(x + .05, d2, 1.02), 1., uv); }
        else if (v < 150) { float x = (h1(t.seed + 3u) - .5) * w2, k2 = h1(t.seed + 4u); l = box(v - 120, vec3(x - .28, d2 * .25, 0), vec3(x + .28, d2 * .25 + .35, k2 < .5 ? .55 : 1.45), k2 < .5 ? .8 : 1., uv); }
        else { vec2 e = QUAD[v % 6]; if (solid) none = true; l = v < 156 ? vec3(mix(-w2, w2, e.x), d2 - .02, mix(.02, .92, e.y)) : vec3(w2 - .02, mix(0., d2, e.x), mix(.02, .92, e.y)); }
        kind = v < 30 ? 6u : v < 120 ? (solid ? 13u : 12u) : v < 150 ? 13u : 14u; uv = kind == 14u ? vec2(v < 156 ? l.x : l.y, l.z) : vec2(.7);
        if (v >= 120 && v < 150) t.seed += 977u;
    } else if (t.kind == 6u) {   // klimatyzator pod oknem, na dwóch wspornikach
        vec3 A2 = A; A = vec3(-A2.y, A2.x, 0); B = A2; if (v < 30) { l = box(v, vec3(-t.size.x, .06, 0), vec3(t.size.x, t.size.y, t.size.z), 1., uv); kind = 15u; uv = l.xz; } else if (v < 90) { float x = v < 60 ? -.5 : .5; l = box((v - 30) % 30, vec3(x * t.size.x - .02, 0, -.05), vec3(x * t.size.x + .02, t.size.y, 0), 1., uv); kind = 12u; } else if (v < 120) { l = box(v - 90, vec3(t.size.x * .8, 0, -1.6), vec3(t.size.x * .8 + .025, .04, .1), 1., uv); kind = 12u; } else none = true;
    } else if (t.kind == 7u) {   // talerz
        vec3 A2 = A; A = vec3(-A2.y, A2.x, 0); B = A2; if (v < 30) { l = box(v, vec3(-.02, 0, -.02), vec3(.02, .45, .02), 1., uv); kind = 12u; } else if (v < 102) { int i = v - 30, k = i / 6, c = i % 6; float a = float(k + (c == 1 || c == 2 || c == 4 ? 1 : 0)) * .5236, r = c == 0 || c == 1 || c == 3 ? .0 : t.size.x; r = c == 0 || c == 3 || c == 5 ? (c == 5 ? 0. : 0.) : t.size.x; vec2 q = vec2(cos(a), sin(a)) * r; l = vec3(q.x, .42 + r * .35, q.y * .95 + .05); l.x += l.y * .4; kind = 13u; } else none = true;
    } else if (t.kind == 8u) {   // kabel zwisający między domami; size.x: długość, size.y: zwis, size.z: spad na drugim końcu
        int s = v / 12; if (s < 13) { vec2 e = QUAD[v % 6]; float x = (float(s) + e.x) / 13., sag = -t.size.y * 4. * x * (1. - x) + t.size.z * x, w2 = max(.011, length(base) * .0006); vec2 o = (v % 12) < 6 ? vec2(e.y * 2. - 1., 0.) : vec2(0., e.y * 2. - 1.); l = vec3(x * t.size.x, o.x * w2, sag + o.y * w2); l.y += .06 * sin(U.wind * 1.3 + float(t.seed & 63u)) * 4. * x * (1. - x); kind = 9u; uv = vec2(1); } else none = true;
    } else if (t.kind == 9u) {   // skrzynka gazowa albo oprawa nad drzwiami
        vec3 A2 = A; A = vec3(-A2.y, A2.x, 0); B = A2; if (v < 30) { l = box(v, vec3(-t.size.x, 0, 0), vec3(t.size.x, t.size.y, t.size.z), 1., uv); kind = 13u; } else if (v < 60) { l = box(v - 30, vec3(-t.size.x - .02, 0, t.size.z), vec3(t.size.x + .02, t.size.y + .03, t.size.z + .03), .9, uv); kind = 12u; } else none = true;
    } else if (t.kind == 10u) {   // zgnieciona gazeta albo ulotka
        if (v < 24) { int q = v / 6; vec2 e = QUAD[v % 6]; vec2 g = (vec2(q & 1, q >> 1) + e) - 1.; ivec2 c = ivec2(g + 1.); l = vec3(g * t.size.xy, .006 + t.size.z * h1(t.seed + uint(c.x * 3 + c.y) * 13u) * (length(g) < .1 ? .3 : 1.)); kind = 17u; uv = g * .5 + .5; } else none = true;
    } else if (t.kind == 11u) { vec3 q = turned(v, vec4(0, .033, .033, 0), vec4(0, 0, .115, .115), .06, t.seed, uv); l = vec3(q.z - .06, q.y, q.x + .032); kind = 13u;
    } else if (t.kind == 12u) { vec3 q = turned(v, vec4(0, .027, .040, .036), vec4(0, 0, .105, .10), .04, t.seed, uv); l = (t.seed & 3u) == 0u ? q : vec3(q.z - .05, q.y, q.x + .034); kind = 17u; uv = vec2(.5, uv.y * 9.);
    } else if (t.kind == 13u) { l = turned(v, vec4(t.size.x * .8, t.size.x, t.size.x * .72, .035), vec4(-.03, t.size.z * .38, t.size.z * .80, t.size.z * 1.12), .16, t.seed, uv); kind = 19u;
    } else if (t.kind == 14u) { if (v < 30) l = box(v, vec3(-t.size.xy, 0), t.size, 1., uv); else if (v < 54) { int f = (v - 30) / 6; vec2 e = QUAD[v % 6]; float open = .6 + .8 * h1(t.seed + uint(f)); vec2 dir = f == 0 ? vec2(1, 0) : f == 1 ? vec2(-1, 0) : f == 2 ? vec2(0, 1) : vec2(0, -1), side = vec2(-dir.y, dir.x); vec2 at = dir * (t.size.xy + .16 * e.y * cos(open)) + side * t.size.xy.yx * (e.x * 2. - 1.) * 1.; if (f > 1) at = dir * (t.size.xy + .16 * e.y * cos(open)) + side * t.size.xy.yx * (e.x * 2. - 1.); l = vec3(at, t.size.z + .16 * e.y * sin(open)); } else none = true; kind = 20u; uv = l.xy + l.z;
    } else if (t.kind == 15u) { vec3 q = turned(v, vec4(0, .034, .034, .012), vec4(0, 0, .15, .25), 0., t.seed, uv); l = vec3(q.z - .12, q.y, q.x + .034); kind = 18u;
    } else if (t.kind == 16u) { vec3 q = turned(v, vec4(0., t.size.y * 1.05, t.size.y * .74, 0.), vec4(0, .0, 1., 1.) * t.size.x, .12, t.seed, uv); float bow = sin(q.z / t.size.x * 3.1) * .12; l = vec3(q.z - t.size.x * .5, q.y + bow, q.x + t.size.y * .55); kind = 16u; uv = vec2(uv.x * 2.4, uv.y);   // kłoda na wpół zapadnięta w ściółkę
    } else if (t.kind == 17u) { l = turned(v, vec4(t.size.x * 1.7, t.size.x * 1.05, t.size.x, 0), vec4(-.12, t.size.z * .45, t.size.z, t.size.z), .16, t.seed, uv); kind = v >= 108 ? 22u : 16u; uv = v >= 108 ? l.xy : vec2(uv.x * 2.4, uv.y);
    } else if (t.kind == 18u) { l = turned(v, vec4(t.size.x * 1.05, t.size.x, t.size.x * .66, 0), vec4(-.3, t.size.z * .30, t.size.z * .80, t.size.z * 1.05), .22, t.seed, uv); l.y *= t.size.y; kind = 21u; uv = l.xy + l.z;
    } else if (t.kind == 19u) { int q = v / 30; if (q < 4) { l = box(v % 30, vec3(0, -.013, 0), vec3(t.size.x * (q == 0 ? 1. : .42), .013, .028), 1., uv); if (q > 0) { float a = (float(q & 1) * 2. - 1.) * (.5 + .4 * h1(t.seed + uint(q))); l.xy = mat2(cos(a), sin(a), -sin(a), cos(a)) * l.xy; l.x += t.size.x * (.2 + .2 * float(q)); } l.x -= t.size.x * .5; l.z += .01; } else none = true; kind = 16u; uv = l.xy;
    } else if (t.kind == 20u) { if ((t.seed & 1u) == 0u) l = turned(v, vec4(.20, .24, .24, .19), vec4(0, .10, .82, .86), 0., t.seed, uv); else if (v < 30) l = box(v, vec3(-.03, -.03, 0), vec3(.03, .03, 1.25), 1., uv); else if (v < 60) l = box(v - 30, vec3(-.19, -.16, .50), vec3(.19, .16, 1.05), 1.1, uv); else none = true; kind = 12u; uv = l.xz;
    } else if (t.kind == 21u) { vec3 A2 = A; A = vec3(-A2.y, A2.x, 0); B = A2; int q = v / 30; if (q == 0) l = box(v, vec3(-.85, -.02, .40), vec3(.85, .38, .45), 1., uv); else if (q == 1) l = box(v - 30, vec3(-.85, -.10, .55), vec3(.85, -.06, .85), 1., uv); else if (q < 4) { float x = q == 2 ? -.68 : .62; l = box(v % 30, vec3(x, -.10, 0), vec3(x + .06, .34, .40), 1., uv); } else none = true; kind = q < 2 ? 22u : 12u; uv = l.xz + l.y;
    } else if (t.kind == 22u) { l = turned(v, vec4(.055, .055, .07, .0), vec4(0, .72, .80, .92), 0., t.seed, uv); kind = 12u; t.seed = 5u;
    } else if (t.kind == 23u) { if (v < 30) l = box(v, vec3(-t.size.xy, .05), t.size, 1., uv); else if (v < 60) l = box(v - 30, vec3(-t.size.xy - .03, t.size.z), vec3(t.size.xy + .03, t.size.z + .06), .85, uv); else if (v < 90) l = box(v - 60, vec3(-t.size.xy - .05, 0), vec3(t.size.xy + .05, .06), 1., uv); else none = true; kind = 23u; uv = vec2(l.x + l.y, l.z);
    } else if (t.kind == 24u) {   // wiata: dach, słupki, szklany tył, ławka i plakat; ax wskazuje jezdnię
        vec3 A2 = A; A = vec3(-A2.y, A2.x, 0); B = A2; if (v < 30) l = box(v, vec3(-2.1, -.75, 2.35), vec3(2.1, .75, 2.47), 1., uv); else if (v < 90) { float x = v < 60 ? -1.95 : 1.88; l = box(v % 30, vec3(x, -.70, 0), vec3(x + .07, -.63, 2.35), 1., uv); } else if (v < 120) { l = box(v - 90, vec3(-1.2, -.5, .42), vec3(.9, -.15, .47), 1., uv); }
        else if (v < 150) l = box(v - 120, vec3(1.86, -.62, .35), vec3(1.98, .55, 2.15), 1., uv); else { vec2 e = QUAD[v % 6]; l = v < 156 ? vec3(mix(-1.9, 1.85, e.x), -.665, mix(.25, 2.25, e.y)) : vec3(0); } kind = v < 90 ? 12u : v < 120 ? 22u : v < 150 ? 24u : 18u; uv = kind == 24u ? vec2(l.y + .6, l.z - .35) : l.xz; if (v >= 156) none = true;
    } else if (t.kind == 25u) { l = turned(v, vec4(.62, .62, .74, .05), vec4(0, 2.55, 2.70, 3.25), 0., t.seed, uv); kind = v < 54 ? 24u : 12u; uv = v < 54 ? vec2(uv.x * 3.9, uv.y - .3) : l.xz;
    } else if (t.kind == 26u) { vec3 A2 = A; A = vec3(-A2.y, A2.x, 0); B = A2; if (v < 30) { l = box(v, vec3(-.028, -.028, 0), vec3(.028, .028, 2.75), 1., uv); kind = 12u; t.seed = 9u; } else if (v < 60) { l = box(v - 30, vec3(-.33, .03, 2.05), vec3(.33, .045, 2.71), 1., uv); kind = 25u; uv = vec2(l.x, l.z - 2.38) / .33; } else none = true;
    } else if (t.kind == 27u) { vec3 A2 = A; A = vec3(-A2.y, A2.x, 0); B = A2; if (v < 30) { l = box(v, vec3(-.06, -.06, 0), vec3(.06, .06, 3.1), .8, uv); kind = 12u; t.seed = 9u; } else if (v < 60) { l = box(v - 30, vec3(-.15, .06, 2.25), vec3(.15, .30, 3.15), 1., uv); kind = 26u; uv = vec2(l.x / .15, (l.z - 2.25) / .30); } else if (v < 90) { l = box(v - 60, vec3(.06, -.12, 2.15), vec3(.26, .12, 2.75), 1., uv); kind = 26u; uv = vec2(l.y / .12, (l.z - 2.15) / .30 + 4.); } else none = true;
    } else if (t.kind == 28u) { if (v < 30) l = box(v, vec3(-.62, -.38, .14), vec3(.62, .38, 1.10), 1.08, uv); else if (v < 60) l = box(v - 30, vec3(-.68, -.44, 1.10), vec3(.68, .44, 1.24), .75, uv); else if (v < 120) { float x = v < 90 ? -.5 : .4; l = box(v % 30, vec3(x, -.3, 0), vec3(x + .1, .3, .16), 1., uv); } else none = true; kind = 13u;
    } else if (t.kind == 29u) { l = turned(v, vec4(.19, .13, .075, .025), vec4(0, .05, .42, .70), 0., t.seed, uv); kind = 27u; uv = l.xz;
    } else {                     // latarnia: słup, wysięgnik, oprawa
        float r = .075, end = t.size.x * 2.;
        if (v < 30) l = box(v, vec3(-r, -r, 0), vec3(r, r, t.size.z), .55, uv);
        else if (v < 60) l = box(v - 30, vec3(-.03, -.03, t.size.z - .06), vec3(end, .03, t.size.z), 1., uv);
        else if (v < 90) l = box(v - 60, vec3(end - .1, -.11, t.size.z - .08), vec3(end + .55, .11, t.size.z + .06), .8, uv);
        else if (v < 96) { vec2 e = QUAD[v - 90]; l = vec3(end - .05 + .55 * e.x, -.09 + .18 * e.y, t.size.z - .085); }
        else none = true;
        kind = v < 90 ? 10u : 11u;
    }
    if (none) { gl_Position = vec4(0, 0, 0, 1); return; }
    vec3 p = base + A * l.x + B * l.y + up * l.z; vIn = l; vPos = vFlat = p; vUv = uv; vKind = kind >= 12u ? kind + 100u : kind; vSeed = t.seed; vShape = vec4(t.size.z, t.size.z, 1., H);
    if (SHADOW == 1u) { gl_Position = vec4((dot(p, U.lightX) - U.lightOff.x) / U.lightSpan, (dot(p, U.lightY) - U.lightOff.y) / U.lightSpan, dot(p, U.sun) / 1200. + .5, 1); return; }
    float mu = dot(normalize(p + vec3(0, 0, U.R + U.h)), U.sun); H = max(H, 0.);
    vSun = sunlight(H, mu) * smoothstep(-.02, .05, mu + .02); vSky = skylight(H, mu) + NIGHT;
    gl_Position = vec4(dot(p, U.right) / U.tx, -dot(p, U.up) / U.ty, .1, dot(p, U.fwd));
}
