#version 460
#extension GL_GOOGLE_include_directive : require
// Powierzchnia Księżyca: szary pył bez powietrza. Kształt daje mapa NASA i drobne kratery z height.glsl, barwę mozaika z sondy LRO.
#include "common.glsl"
#include "ground.glsl"
layout(set=0, binding=50) uniform sampler2D bodies[2];   // 0 Księżyc: jasność i ciepło barwy, 1 Ziemia widziana z daleka
layout(location=0) in vec3 vPos; layout(location=1) in vec2 vLocal;
layout(location=2) in vec3 vTu; layout(location=3) in vec3 vTv; layout(location=4) flat in uint vPatch;
layout(location=0) out vec4 outColor; layout(location=1) out vec2 outDist; layout(location=2) out vec4 outDirect; layout(location=3) out vec4 outAmb;
float lift(float x) { return x < .04045 ? x / 12.92 : pow((x + .055) / 1.055, 2.4); }
void main() {
    Patch q = patches[vPatch]; Spot s = Spot(q.face, q.level + 6u, q.x, q.y, vLocal.x, vLocal.y); float dist = length(vPos); vec3 v = -vPos / dist, up = normalize(vPos + vec3(0, 0, U.R + U.h));
    float px = dist * 2. * U.ty / float(U.res.y) / sqrt(max(dot(v, up), .04)); Ground e = terrain(s, px * 1.3); vec3 n = normalize(cross(vTu + up * e.dx, vTv + up * e.dy)); if (dot(n, up) < 0.) n = -n;
    vec3 d = vec3(dot(up, U.axis[0]), dot(up, U.axis[1]), dot(up, U.axis[2])); vec2 uv = vec2(atan(d.y, d.x) / (2. * PI) + .5, .5 - asin(clamp(d.z, -1., 1.)) / PI);
    float lod = max(log2(px * 8192. / 10916000.) + .3, 0.); vec2 skin = textureLod(bodies[0], uv, lod).rg; float a = lift(skin.x) * .27; vec3 tint = vec3(1.0, .965, .90) * mix(vec3(.94, 1., 1.08), vec3(1.10, 1., .86), smoothstep(.44, .60, skin.y));
    // Pył: grudki, ziarno i mikrokratery po kilka centymetrów; młode kratery wyrzuciły jaśniejszą skałę.
    vec2 bump = vec2(0); float grain = 0.; for (uint k = 22u; k <= 30u; k += 2u) { float cell = MOON_M / float(1u << k), w = 1. - smoothstep(.2, .55, px / cell); if (w <= 0.) break; vec3 g = noise(toLevel(s, k)) * w; grain += g.x * .055; bump += g.yz * (k < 26u ? .07 : .12); }
    for (uint k = 26u; k <= 28u; k++) { float cell = MOON_M / float(1u << k), w = 1. - smoothstep(.06, .2, px / cell); if (w <= 0.) break; Pit c = pits(toLevel(s, k)); bump += vec2(c.dx, c.dy) * w * .8; }
    // Ślady ludzi: wydeptane koło lądownika i stacji, ścieżki między nimi, koleiny łazika. Bez wiatru i deszczu leżą tam od pół wieku.
    if (U.camp[0].w > 0. && dist < 260.) {
        vec2 P = vPos.xy, L = U.camp[0].xy; float tread = .75 * exp(-length(P - L) / 9.) + .16 * exp(-length(P - L) / 34.), rut = 0.; vec2 along = vec2(1, 0);
        if (U.camp[1].w > 0.) { vec2 b = U.camp[1].xy - L; float t = clamp(dot(P - L, b) / dot(b, b), 0., 1.); vec2 o = P - L - b * t; float wav = 1.3 * sin(t * length(b) * .11); o -= normalize(vec2(-b.y, b.x)) * wav * sin(t * 3.14); tread = max(tread, .62 * exp(-dot(o, o) / 1.6)); tread = max(tread, .55 * exp(-length(P - U.camp[1].xy) / 5.)); }
        if (U.camp[2].w > 0.) { vec2 b = U.camp[2].xy - L; float len = length(b); vec2 dir = b / len, side = vec2(-dir.y, dir.x); float t = dot(P - L, dir), o = dot(P - L, side) - 5. * sin(clamp(t / len, 0., 1.) * 3.14) - .7 * sin(t * .06); if (t > 7. && t < len) for (int k = 0; k < 3; k++) { float w = abs(abs(o - float(k) * 2.7 * sin(t * .021 + float(k))) - .91); float in2 = smoothstep(.125 + px, .105, w); if (in2 > 0.) { rut = max(rut, in2); bump += vec2(dir * cos(t * 62. + w * 40.)) * .22 * in2 * (1. - smoothstep(.01, .035, px)); } } tread = max(tread, .5 * exp(-length(P - U.camp[2].xy) / 3.)); }
        for (uint k = 0u; k < 2u && px < .05; k++) { Spot c = toLevel(s, 22u + k); float cell = MOON_M / float(1u << (22u + k)), luck = node(c.face, 200u + k, c.x, c.y) * .5 + .5; if (luck > tread) continue; vec2 g = (vec2(c.fx, c.fy) - .5 - .22 * vec2(node(c.face, 202u + k, c.x, c.y), node(c.face, 204u + k, c.x, c.y))) * cell; float an = node(c.face, 206u + k, c.x, c.y) * 3.14; g = mat2(cos(an), sin(an), -sin(an), cos(an)) * g;
            float r = length(vec2(g.x, max(abs(g.y) - .095, 0.))) - .052 - .008 * smoothstep(0., .08, g.y), in2 = smoothstep(.004 + px, -.004, r), lip = exp(-r * r / .00012), near5 = 1. - smoothstep(.006, .03, px); float ridge = cos(g.y * 230.) * in2 * near5; vec2 b2 = vec2(0, ridge * .55) + normalize(g + 1e-6) * lip * .5 * near5; bump += mat2(cos(an), -sin(an), sin(an), cos(an)) * b2; a *= 1. - .16 * in2; }
        a *= (1. - .20 * tread) * (1. - .18 * rut) * (1. + .10 * exp(-length(P - L) / 45.));   // wokół lądownika silnik zdmuchnął wierzchni pył i odsłonił jaśniejszy
    }
    n = normalize(n - normalize(vTu) * bump.x - normalize(vTv) * bump.y);
    float steep = 1. - dot(n, up); a *= 1. + grain + .30 * e.rel + .25 * smoothstep(.10, .35, steep); vec3 albedo = a * tint;
    // Odbicie od pyłu: tarcza w pełni jest równomiernie jasna, a naprzeciw Słońca pył rozbłyska, bo ziarna zasłaniają własne cienie.
    float mu0 = max(dot(n, U.sun), 0.), mu = max(dot(n, v), .02), g = acos(clamp(dot(v, U.sun), -1., 1.)), surge = 1. + .75 * exp(-g / .10) + .25 * exp(-g / .6), rough = mix(mu0, 2. * mu0 / (mu0 + mu), .55); float shadow = mu0 > 0. && dist < 400. ? sunShadow(vPos + n * .03) : 1.;
    float day = smoothstep(-.02, .02, U.sun.z + (dot(up, U.sun) - U.sun.z)); vec3 fill = vec3(.0045, .0043, .0040) * smoothstep(-.05, .3, dot(up, U.sun)) + vec3(.00007, .00009, .00012) + NIGHT * .3;   // odblask oświetlonych zboczy, Ziemia i gwiazdy
    outDirect = vec4(albedo * rough * surge * shadow * day / PI, 0); outAmb = vec4(albedo * fill * (.6 + .4 * dot(n, up)), 1); outColor = vec4(0, 0, 0, 1); outDist = vec2(dist, 1);
}
