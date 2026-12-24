#version 460
#extension GL_GOOGLE_include_directive : require
// Kępka: trzynaście źdźbeł po trzy trójkąty. Część kępek to babka o szerokich liściach albo mniszek z żółtym kwiatem.
#include "common.glsl"
#include "verge.glsl"
layout(set=0, binding=36, scalar) readonly buffer Tufts { Tuft tufts[]; };
layout(location=0) out vec3 vPos; layout(location=1) out vec3 vNormal; layout(location=2) out vec4 vColor; layout(location=3) flat out vec3 vSun; layout(location=4) flat out vec3 vSky; layout(location=5) out vec2 vLeaf;
float rnd(uint x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return float(x >> 8) / 16777216.; }
const ivec2 P[9] = ivec2[](ivec2(-1, 0), ivec2(1, 0), ivec2(1, 1), ivec2(-1, 0), ivec2(1, 1), ivec2(-1, 1), ivec2(-1, 1), ivec2(1, 1), ivec2(0, 2));
void main() {
    Tuft t = tufts[gl_InstanceIndex]; int k = gl_VertexIndex / 9; ivec2 e = P[gl_VertexIndex % 9]; uint s = t.seed * 16u + uint(k); float ring = float(t.seed & 3u); bool fern = t.height > 1.95 && t.height < 3.5, berry = t.height > 3.9; if (fern) t.height -= 2.; if (berry) t.height -= 4.; bool bloom = t.height > .9; if (bloom) t.height -= 1.; float d = length(t.pos), kind = rnd(t.seed + 77u), px = d * 2. * U.ty / float(U.res.y); bool broad = kind < .05, flower = bloom && k < 2;
    float a = rnd(s) * 6.2832, r = sqrt(rnd(s + 1u)) * (ring == 0. ? .10 : ring == 1. ? .19 : .37), y = float(e.y) * .5, H = t.height * (.55 + .75 * rnd(s + 2u)) * (broad ? .8 : 1.), lean = (broad ? 1.5 : .25 + .75 * rnd(s + 3u)), wide = broad ? .017 : .0032 + .0022 * rnd(s + 4u);
    if (flower) { s = t.seed * 16u; a = rnd(s) * 6.2832; r = 0.; H = t.height * 1.2 + .05; lean = .15; wide = .0025; } vec3 dir = vec3(cos(a), sin(a), 0), across = vec3(-dir.y, dir.x, 0); float b = rnd(s + 5u) * 6.28; vec3 root = t.pos + vec3(cos(b), sin(b), 0) * r;
    wide = max(wide, px * (ring == 2. ? 1.0 : .7)); float taper = e.y == 0 ? .8 : e.y == 1 ? 1. : 0.; vec3 p = root + dir * H * lean * y * y + vec3(0, 0, H * (y - .22 * lean * y * y) - .01) + across * wide * taper * float(e.x);
    float gust = sin(U.wind * 1.7 + root.x * .0 + float(t.seed & 63u) * .2) + .5 * sin(U.wind * 4.1 + float(s & 255u)); p.xy += vec2(.8, .5) * gust * H * .10 * y * y; vNormal = normalize(mix(vec3(0, 0, 1), dir * -.8 + vec3(0, 0, .5) + across * float(e.x) * .5, .45));
    vec4 c = unpackUnorm4x8(t.color); vec3 col = c.rgb * c.rgb / 1.7; col = mix(col, vec3(.26, .21, .10), .75 * step(.86, rnd(s + 6u))); if (broad) col = mix(col, vec3(.050, .085, .026), .7); col *= mix(.42, 1.35, y);   // przy ziemi ciemno, czubek prześwituje
    if (flower && k == 1) {   // główka: sześciokąt zwrócony do patrzącego
        int j = gl_VertexIndex % 9, tri = j / 3; float q = j % 3 == 0 ? 0. : float(tri) * 2.0944 + (j % 3 == 1 ? 0. : 2.0944); float R = max(.017, px * .8); p = root + dir * H * lean + vec3(0, 0, H * (1. - .22 * lean)) + (j % 3 == 0 ? vec3(0) : (U.right * cos(q) + normalize(U.up + vec3(0, 0, .8)) * sin(q)) * R * 1.25); col = vec3(.60, .40, .02) * (j % 3 == 0 ? .7 : 1.); vNormal = vec3(0, 0, 1);
    }
    vLeaf = vec2(9.);
    if (fern) {   // paproć: łukowate liście z ząbkowanym brzegiem, wycinanym w grass.frag
        a = (float(k) + .7 * rnd(s)) / 13. * 6.2832; dir = vec3(cos(a), sin(a), 0); across = vec3(-dir.y, dir.x, 0); float L = t.height * (.75 + .5 * rnd(s + 2u)), f = y, up2 = 1.1 + .5 * rnd(s + 3u); float w = L * .17 * (e.y == 0 ? .55 : e.y == 1 ? 1. : .0); p = t.pos + dir * L * (f * .95 + .05) + vec3(0, 0, L * (up2 * f - 1.05 * f * f)) + across * w * float(e.x) - vec3(0, 0, abs(float(e.x)) * w * .25); p.xy += vec2(.8, .5) * gust * L * .03 * f; vNormal = normalize(vec3(0, 0, 1) - dir * .5 * f + across * float(e.x) * .3); col = mix(vec3(.022, .046, .011), vec3(.050, .078, .019), rnd(t.seed + 5u)) * mix(.45, 1.15, f); if (rnd(s + 6u) > .94) col = vec3(.10, .060, .024); vLeaf = vec2(float(e.x), f * 13.);
    } else if (berry) {   // jagodziny: drobne listki rozsypane w krzaczku
        int j = gl_VertexIndex % 9, tri = j / 3, c3 = j % 3; uint q = s * 3u + uint(tri); vec3 o = vec3(rnd(q) - .5, rnd(q + 1u) - .5, 0) * 1.0; o.z = t.height * (.35 + .65 * rnd(q + 2u)) * (1. - dot(o.xy, o.xy) * 1.6); float b2 = rnd(q + 3u) * 6.28, z2 = .035 + .03 * rnd(q + 4u); z2 = max(z2, px * 1.6); vec3 d2 = vec3(cos(b2), sin(b2), rnd(q + 5u) - .3), c4 = vec3(-d2.y, d2.x, 0); p = t.pos + o + (c3 == 0 ? -d2 : c3 == 1 ? c4 * .55 : d2 * .9) * z2; vNormal = normalize(vec3(o.xy * .8, 1.)); col = mix(vec3(.020, .042, .013), vec3(.046, .070, .021), rnd(q + 6u)) * mix(.5, 1.2, o.z / max(t.height, .01)); if (rnd(q + 7u) > .97) col = vec3(.02, .025, .07);
    }
    vPos = p; vColor = vec4(col, c.a); float mu = U.sun.z, h = max(p.z + U.h, 0.); vSun = sunlight(h, mu) * smoothstep(-.02, .05, mu + .02); vSky = skylight(h, mu) + NIGHT;
    gl_Position = vec4(dot(p, U.right) / U.tx, -dot(p, U.up) / U.ty, .1, dot(p, U.fwd));
}
