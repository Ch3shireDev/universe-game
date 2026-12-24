#version 460
#extension GL_GOOGLE_include_directive : require
// Powierzchnia Marsa: pył, zmarszczki piasku, bruk z kamyków, warstwowe skały na zboczach i lodowe czapy. Kształt i barwę daje mapa.
#include "common.glsl"
#include "ground.glsl"
#include "scan.glsl"
layout(set=0, binding=50) uniform sampler2D bodies[3];
layout(location=0) in vec3 vPos; layout(location=1) in vec2 vLocal;
layout(location=2) in vec3 vTu; layout(location=3) in vec3 vTv; layout(location=4) flat in uint vPatch;
layout(location=0) out vec4 outColor; layout(location=1) out vec2 outDist; layout(location=2) out vec4 outDirect; layout(location=3) out vec4 outAmb;
void main() {
    Patch q = patches[vPatch]; Spot s = Spot(q.face, q.level + 6u, q.x, q.y, vLocal.x, vLocal.y); float dist = length(vPos); vec3 v = -vPos / dist, up = normalize(vPos + vec3(0, 0, U.R + U.h)), Tu = normalize(vTu), Tv = normalize(vTv);
    float px = dist * 2. * U.ty / float(U.res.y) / sqrt(max(dot(v, up), .04)); Ground e = terrain(s, px * 1.3); vec3 n = normalize(cross(vTu + up * e.dx, vTv + up * e.dy)); if (dot(n, up) < 0.) n = -n; float steep = sqrt(max(1. - dot(n, up) * dot(n, up), 0.)) / max(dot(n, up), .05);
    vec3 d = vec3(dot(up, U.axis[0]), dot(up, U.axis[1]), dot(up, U.axis[2])); vec2 uv = vec2(atan(d.y, d.x) / (2. * PI) + .5, .5 - asin(clamp(d.z, -1., 1.)) / PI); { float e = 1.5 * max(px / 21340000., 1. / 8192.); uv.x = clamp(uv.x, e, 1. - e); }   // skrajne kolumny mapy dawały cienką linię na południku 180
    vec3 map = textureLod(bodies[2], uv, max(log2(px * 8192. / 21340000.) + .3, 0.)).rgb; float lum = dot(map, vec3(.2126, .7152, .0722)), polar = smoothstep(68., 78., abs(degrees(asin(d.z)))); vec3 ramp = mix(vec3(.070, .049, .038), vec3(.38, .200, .096), smoothstep(.04, .22, lum)), base = mix(ramp, map * .8, .22);   // mozaika Vikingów ma podbite barwy; odcień bierzemy z panoram łazików, a z mapy głównie jasność
    float grain = 0., big = 0.; vec2 bump = vec2(0); for (uint k = 14u; k <= 31u; k++) { float cell = MARS_M / float(1u << k), w = 1. - smoothstep(.2, .55, px / cell); if (w <= 0.) break; vec3 g = noise(toLevel(s, k)) * w; if (k < 21u) big += g.x * .30; else { grain += g.x * .045; bump += g.yz * (k < 26u ? .04 : .075); } }
    // Skała na stromiznach leży warstwami; w kanionach widać je z kilometrów.
    float rock = smoothstep(.34, .72, steep + big * .25 + grain), h = e.h; if (rock > 0.) { float fold = h + 60. * noise(toLevel(s, 13u)).x, thick = noise(Spot(0u, 12u, uint(int(floor(fold / 140.)) + 900), 3u, fract(fold / 140.), 0.)).x * (1. - smoothstep(40., 160., px)), thin = noise(Spot(0u, 13u, uint(int(floor(fold / 17.)) + 9000), 5u, fract(fold / 17.), 0.)).x * (1. - smoothstep(5., 18., px)), fine = noise(Spot(0u, 14u, uint(int(floor(fold / 1.9)) + 90000), 7u, fract(fold / 1.9), 0.)).x * (1. - smoothstep(.6, 2., px));
        base = mix(base, base * mix(vec3(.62, .58, .58), vec3(1.05, .95, .86), clamp(.5 + thick * .5 + thin * .35 + fine * .3, 0., 1.)), rock); }
    // Piasek: metrowe wydmy i zmarszczki po ćwierć metra, tylko w płatach; między nimi bruk z kamyków, z którego wiatr wywiał pył.
    Spot q8 = toLevel(s, 17u); vec2 m = vec2(q8.fx, q8.fy) * (MARS_M / 131072.); float shot = 1. - smoothstep(.10, .5, px), sand = smoothstep(.02, .42, noise(toLevel(s, 17u)).x * .6 + noise(toLevel(s, 19u)).x * .4) * (1. - rock) * (1. - smoothstep(.2, .4, steep)), stony = (1. - sand) * (1. - rock);
    for (int k = 0; k < 2; k++) { float wave = k == 0 ? 3.1 : .27, w = (1. - smoothstep(.10, .32, px / wave)) * sand * (k == 0 ? smoothstep(.0, .3, noise(toLevel(s, 18u)).x) : 1.); if (w <= 0.) continue; vec2 dir = normalize(vec2(.83, .55)); float ph = dot(m, dir) / wave * 6.2832 + noise(toLevel(s, k == 0 ? 19u : 22u)).x * 3.4 + noise(toLevel(s, k == 0 ? 21u : 24u)).x * .9, c = cos(ph), sk = c + .35 * sin(2. * ph); w *= .35 + .65 * smoothstep(-.25, .35, noise(toLevel(s, k == 0 ? 20u : 23u)).x); bump += dir * sk * w * (k == 0 ? .15 : .13); base *= 1. + .10 * sin(ph) * w * (k == 0 ? .6 : 1.); }
    if (shot > 0.) { Scan a = scan(S_CONCRETE, m, 1.9), b = scan(S_MUD, m, 1.3); base *= mix(vec3(1), mix(vec3(dot(b.rel, vec3(.333))), vec3(dot(a.rel, vec3(.333))), rock), shot * mix(.45, .85, max(rock, stony))); bump -= mix(b.n, a.n, rock) * shot * mix(.25, .9, max(rock, stony * .7)); }
    if (stony > .05 && px < .03) for (uint k = 25u; k <= 27u; k++) {   // kamyki od kilku milimetrów do kilku centymetrów
        Spot c = toLevel(s, k); float cell = MARS_M / float(1u << k); vec2 g = vec2(c.fx, c.fy) - .5 - .22 * vec2(node(c.face, 230u + k, c.x, c.y), node(c.face, 236u + k, c.x, c.y)); float r = .10 + .16 * (node(c.face, 242u + k, c.x, c.y) * .5 + .5), l = length(g * vec2(1., 1.2)), w = stony * (1. - smoothstep(.10, .30, px / cell)); if (node(c.face, 248u + k, c.x, c.y) < .15 || w <= 0.) continue; float in2 = smoothstep(r, r * .8, l); bump += g / max(l, 1e-4) * in2 * smoothstep(.2, 1., l / r) * .9 * w; base = mix(base, base * mix(vec3(.45, .48, .52), vec3(.85), fract(r * 97.)), in2 * w); base *= 1. - .35 * w * smoothstep(r * 1.5, r, l) * (1. - in2); }
    base *= 1. + grain + big * .28 + .18 * e.rel;
    // Lód: czapy z mapy, a przy brzegu szron, który trzyma się cienia.
    float ice = polar * smoothstep(.30, .46, lum + big * .06); base = mix(base, vec3(.74, .73, .70) * (1. + grain * .5), ice); bump *= 1. - .7 * ice;
    // Koleiny łazika: ciągną się za nim, bo przyjechał z przeciwnej strony, niż patrzy.
    if (U.camp[0].w > 0. && dist < 160. && U.camp[1].x * U.camp[1].x + U.camp[1].y * U.camp[1].y > .5) {
        vec2 P = vPos.xy - U.camp[0].xy, f = U.camp[1].xy, side = vec2(-f.y, f.x); float t = -dot(P, f), o = dot(P, side) - 2.2 * sin(t * .05) * smoothstep(0., 12., t) - .8 * sin(t * .017), w = abs(abs(o) - 1.12); if (t > -1.2 && t < 90.) { float in2 = smoothstep(.24 + px, .20, w) * smoothstep(90., 60., t), lip = exp(-pow((w - .27) / .05, 2.)); base *= 1. - .22 * in2; bump += f * cos(t * 48.) * .28 * in2 * (1. - smoothstep(.01, .04, px)) + side * sign(o) * lip * .25 * step(t, 60.); }
    }
    n = normalize(n - Tu * bump.x - Tv * bump.y);
    float mu = dot(up, U.sun), alt = max(e.h, 0.); vec3 light = sunlight(alt, mu) * max(dot(n, U.sun), 0.) * smoothstep(-.02, .04, mu); if (dist < 400. && mu > 0.) light *= sunShadow(vPos + n * .03);
    vec3 bounce = sunlight(alt, mu) * max(mu, 0.) * vec3(.10, .055, .032) * (1. - dot(n, up)) * .5;
    outDirect = vec4(base * light / PI, 0); outAmb = vec4(base * (skylight(alt, mu) * (.55 + .45 * dot(n, up)) + bounce + NIGHT) / PI, 1); outColor = vec4(0, 0, 0, 1); outDist = vec2(dist, 1);
}
