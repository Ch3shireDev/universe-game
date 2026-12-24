// Chmury: gęstość w dowolnym punkcie. Wspólne dla rysowania, cieni na ziemi i atrap.
const float BOTTOM = 700., TOP = 13000., CIRRUS = 10500.;   // granice warstwy nad poziomem morza (m)
const float EXT = .035;                                      // osłabianie światła w gęstej chmurze, 1/m
// Rozmiary kafelków to potęgi dwójki, a U.drift jest brany modulo 2^20 m: inaczej wzór przesuwałby się razem z kamerą.
layout(set=0, binding=12) uniform sampler3D shapeT;          // r: kłęby, g: drobne strzępy; kafelek powtarzalny

vec3 planetDir(vec3 p) { vec3 v = p + vec3(0, 0, U.R + U.h); return vec3(dot(v, U.axis[0]), dot(v, U.axis[1]), dot(v, U.axis[2])); }
vec3 turn(vec3 p) { return vec3(dot(p, U.axis[0]), dot(p, U.axis[1]), dot(p, U.axis[2])); }
// Mapa pogody: r pokrycie, g wypiętrzenie (0 warstwa, 1 burza), b cirrusy, a wysokość gruntu / 8 km.
vec4 weather(vec3 p) {
    vec3 d = planetDir(p); float l = length(d);
    return textureLod(tex[T_WEATHER], vec2(.5 + atan(d.y, d.x) / (2. * PI), .5 - asin(clamp(d.z / l, -1., 1.)) / PI), 0.);
}
vec2 slab(vec4 w) { float base = max(1300., w.a * 8000. * .75 + 900.); return vec2(base, base + mix(450., 9000., w.g * w.g)); }
// size: jaki szczegół jest potrzebny (m).
float cloud(vec3 p, float h, vec4 w, float size, float px, bool fine) {   // px: ile metrów ma piksel; tylko on zmiękcza kształt
    vec2 s = slab(w); float x = (h - s.x) / (s.y - s.x);
    if (x <= 0. || x >= 1. || w.r <= .02) return 0.;
    // Płaska podstawa, kłębiasty wierzch; burze rozlewają się u góry w kowadło.
    float shape = smoothstep(0., .10, x) * mix(1. - smoothstep(.25, 1., x), 1. - smoothstep(.82, 1., x) * .9, w.g);
    vec3 q = turn(p);
    // Układy po kilkadziesiąt kilometrów dziurawią i zagęszczają pokrywę z mapy, a kłęby rosną dopiero w tym, co zostanie.
    float wide = textureLod(shapeT, (q + U.drift2).yzx / 131072., log2(max(size / 1024., 1.))).r;
    float local = clamp(w.r * 1.15 + (wide - .56) * 1.9 * (1. - .45 * w.r), 0., 1.) * shape;
    if (local <= .04) return 0.;
    float n = textureLod(shapeT, (q + U.drift) / 8192., log2(max(size / 64., 1.))).r;
    float big = textureLod(shapeT, (q + U.drift).zxy / 32768., log2(max(size / 256., 1.))).r; n = mix(n, big, .35);
    float d = clamp((n - (1. - local * .80)) / mix(.30, .7, smoothstep(300., 4000., px)), 0., 1.);
    if (d > 0. && fine) {
        float e = textureLod(shapeT, (q + U.drift) / 2048., log2(max(size / 16., 1.))).g;
        if (size < 90.) e = mix(e, textureLod(shapeT, (q + U.drift).yzx / 512., log2(max(size / 4., 1.))).g, .38 * (1. - smoothstep(40., 90., size)));
        d = clamp((d - e * .55 * (1. - d)) / (1. - e * .55), 0., 1.);
    }
    return d * mix(.45, 1., w.g);
}
// Ile światła Słońca przechodzi przez chmury do punktu na wysokości h (nad morzem).
float dustShadow(vec3 p, float h, float size);
float cloudShadow(vec3 p, float h, float size) {
    if (U.world == 2) return U.clouds == 0 ? 1. : dustShadow(p, h, size);
    float storm = U.world == 0 && h < 9500. ? 1. - .86 * min(U.chill / 8., 1.) : 1.;   // w burzy górskiej słońca nie widać
    if (U.clouds == 0 || h > TOP) return storm;
    float mu = dot(normalize(p + vec3(0, 0, U.R + U.h)), U.sun); if (mu < .02) return storm;
    mu = max(mu, .06);
    vec4 w = weather(p + U.sun * max(2500. - h, 0.) / mu); vec2 s = slab(w); if (h >= s.y) return 1.;
    float a = max(s.x, h), dz = (s.y - a) / 5., tau = 0.;
    for (int i = 0; i < 5; i++) { float z = a + dz * (float(i) + .5); tau += cloud(p + U.sun * (z - h) / mu, z, w, max(size, 60.), size, false); }
    return storm * (.06 + .94 * exp(-tau * dz / mu * EXT * .35));   // część światła rozproszona w chmurze i tak dociera
}
#include "dust.glsl"
float dustShadow(vec3 p, float h, float size) {
    float mu = dot(normalize(p + vec3(0, 0, U.R + U.h)), U.sun); if (mu < -.02) return 1.; mu = max(mu, .10);
    return exp(-dustAbove(p + U.sun * 4000. / mu, h, max(size, 400.)) / mu * .85);   // na wprost pył rozprasza głównie do przodu, więc cień jest nieco płytszy
}
