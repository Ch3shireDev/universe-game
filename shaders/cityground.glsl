// Dokładny grunt w miastach z tools/fetch_heights.py. Ten sam rachunek jest w City::height (src/city.hpp): obraz musi zgadzać się z kolizjami.
layout(set=0, binding=18) uniform sampler2D cityT[4];     // odległości od brzegu: jezdnia, woda, zieleń, budynek
layout(set=0, binding=31) uniform sampler2D heightT[4];   // r grunt, g poziom wody; oczka 8 m
vec4 cityPick(int i, vec2 uv, float l) { return i == 0 ? textureLod(cityT[0], uv, l) : i == 1 ? textureLod(cityT[1], uv, l) : i == 2 ? textureLod(cityT[2], uv, l) : textureLod(cityT[3], uv, l); }
vec2 heightPick(int i, vec2 uv) { return i == 0 ? textureLod(heightT[0], uv, 0.).rg : i == 1 ? textureLod(heightT[1], uv, 0.).rg : i == 2 ? textureLod(heightT[2], uv, 0.).rg : textureLod(heightT[3], uv, 0.).rg; }
float landLevel(int i, vec2 uv, float n) {   // gładka krzywa B-sklejana, żeby nie było widać oczek mapy
    vec2 t = uv * n - .5, f = fract(t), b = floor(t) + .5, w0 = (1. - f) * (1. - f) * (1. - f) / 6., w1 = (4. - 6. * f * f + 3. * f * f * f) / 6., w3 = f * f * f / 6., w2 = 1. - w0 - w1 - w3, g0 = w0 + w1, g1 = w2 + w3, p0 = (b - 1. + w1 / g0) / n, p1 = (b + 1. + w3 / g1) / n;
    return heightPick(i, p0).r * g0.x * g0.y + heightPick(i, vec2(p1.x, p0.y)).r * g1.x * g0.y + heightPick(i, vec2(p0.x, p1.y)).r * g0.x * g1.y + heightPick(i, p1).r * g1.x * g1.y;
}
float cityLevel(int i, vec2 uv, float n, float px) {
    float wet = smoothstep(-min(max(3.2, px * 2.4), 11.), .2, (cityPick(i, uv, max(log2(px * .5), 0.)).g * 255. - 128.) / 10.);
    return mix(landLevel(i, uv, n), heightPick(i, uv).g, wet) * 1310.7 - 100.;
}
// Mapa miasta gładką krzywą zamiast łamanej: krawężnik miał rogi co 2 m. Z tej funkcji biorą brzeg grunt, trawa i krawężniki, więc się zgadzają.
#define CITY4(T) (textureLod(T, p0, 0.) * g0.x * g0.y + textureLod(T, vec2(p1.x, p0.y), 0.) * g1.x * g0.y + textureLod(T, vec2(p0.x, p1.y), 0.) * g0.x * g1.y + textureLod(T, p1, 0.) * g1.x * g1.y)
vec4 cityPlan(int i, vec2 uv) {
    vec2 sz = vec2(textureSize(cityT[0], 0)); if (i == 1) sz = vec2(textureSize(cityT[1], 0)); if (i == 2) sz = vec2(textureSize(cityT[2], 0)); if (i == 3) sz = vec2(textureSize(cityT[3], 0)); vec2 t = uv * sz - .5, f = fract(t), b = floor(t) + .5; vec2 w0 = (1. - f) * (1. - f) * (1. - f) / 6., w1 = (4. - 6. * f * f + 3. * f * f * f) / 6., w3 = f * f * f / 6., w2 = 1. - w0 - w1 - w3, g0 = w0 + w1, g1 = w2 + w3, p0 = (b - 1. + w1 / g0) / sz, p1 = (b + 1. + w3 / g1) / sz;
    vec4 m = i == 0 ? CITY4(cityT[0]) : i == 1 ? CITY4(cityT[1]) : i == 2 ? CITY4(cityT[2]) : CITY4(cityT[3]); return (m * 255. - 128.) / 10.;
}
// Trawnik leży 14 cm nad chodnikiem, jezdnia 12 cm pod nim. Ten sam rachunek co City::step w city.hpp.
float cityStep(vec4 m, vec3 p) {
    vec2 t = 1. - clamp(m.zx / .45, 0., 1.); t = 1. - t * t; if (U.oldOn > 0. && length(p.xy - U.oldTown.xy) < 330.) t.y = 0.;
    return (.14 * t.x - .12 * t.y * (1. - t.x)) * smoothstep(-1.5, -3., m.y);
}
// Zwraca, na ile liczy się grunt z mapy miasta (przy jego granicy płynnie przechodzi w mapę świata). frame: numer miasta albo -1.
float cityGround(vec3 p, float px, out float h, out int frame, out vec2 uv) {
    h = 0.; frame = -1; uv = vec2(0);
    for (int i = 0; i < U.cities; i++) {
        vec3 q = p - U.city[i].pos; vec2 c = vec2(dot(q, U.city[i].ax), dot(q, U.city[i].ay)) / U.city[i].extent; float e = max(abs(c.x), abs(c.y)); if (e > .997 || dot(q, U.city[i].az) < -9e4) continue;
        float n = float(textureSize(heightT[0], 0).x); if (i == 1) n = float(textureSize(heightT[1], 0).x); if (i == 2) n = float(textureSize(heightT[2], 0).x); if (i == 3) n = float(textureSize(heightT[3], 0).x); if (n < 2.) return 0.;
        uv = c * .5 + .5; frame = i; h = cityLevel(i, uv, n, px); 
#ifndef NO_STEP
        if (px < 2.) h += cityStep(cityPlan(i, uv), p);
#endif
        return 1. - smoothstep(.90, .985, e);
    }
    return 0.;
}
