#version 460
#extension GL_GOOGLE_include_directive : require
// Kształt drzewa z samego numeru wierzchołka: pień, a wokół niego kępki liści albo gałęzie; daleko jedna bryła.
#include "common.glsl"
#include "trees.glsl"
layout(constant_id=0) const uint LOD = 0u;      // 0-3
layout(constant_id=1) const uint SHADOW = 0u;   // 1: mapa cienia
layout(set=0, binding=16, scalar) readonly buffer Trees { Tree trees[]; };
layout(location=0) out vec3 vPos; layout(location=1) out vec3 vNormal; layout(location=2) out vec2 vUv; layout(location=3) out float vAo;
layout(location=4) flat out vec3 vAlbedo; layout(location=5) flat out vec3 vSun; layout(location=6) flat out vec3 vSky; layout(location=7) flat out uint vKind; layout(location=8) flat out float vCard; layout(location=9) flat out uint vKindOf;   // 0 liście, 1 igły, 2 pień, 3 bryła

uint mixer(uint x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; return x ^ (x >> 16); }
float rnd(uint seed, uint n) { return float(mixer(seed + n * 0x9E3779B9u) >> 8) / 16777216.; }
struct Grown { vec3 p; uint n; uint uv, misc; };   // jak Vertex w src/growth.hpp
layout(set=0, binding=39, scalar) readonly buffer Grove { Grown grove[]; };
const vec2 QUAD[6] = vec2[](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1));

void main() {
    Tree t = trees[gl_InstanceIndex]; int v = gl_VertexIndex; uint seed = t.seed;
    bool clump = t.kind >= 8u; if (clump) t.kind -= 8u;
    vec3 p = vec3(0), n = vec3(0, 0, 1); vec2 uv = vec2(0); float ao = 1.; uint part = 0u; vCard = 0.; vKindOf = 0u;
    // Korona: środek i połowa wysokości w częściach drzewa.
    float mid = t.kind == 2u ? .80 : t.kind == 3u ? .86 : t.kind == 5u ? .48 : .58, tall = t.kind == 2u ? .20 : t.kind == 3u ? .13 : t.kind == 5u ? .52 : .41;
    uint pick = mixer(seed * 7u + 11u), species = speciesOf(t.kind, seed); if (species == 2u) t.radius *= .74;
    vec3 C = vec3(0, 0, mid * t.height), A = vec3(t.radius, t.radius, tall * t.height);
    if (LOD < 2u) {   // drzewo wyhodowane przy starcie, obrócone i przeskalowane po swojemu
        const uint FIRST[8] = uint[](0u, 3u, 6u, 9u, 12u, 14u, 16u, 18u), MANY[8] = uint[](3u, 3u, 3u, 3u, 2u, 2u, 2u, 2u); const vec2 SIZE[8] = vec2[](vec2(5.4, 15), vec2(4.7, 17), vec2(4.0, 18), vec2(3.75, 19), vec2(3.7, 21), vec2(6.8, 30), vec2(4.1, 7.5), vec2(1.1, 1.6));
        uint tree = FIRST[species] + pick % MANY[species]; Grown g = grove[LOD == 0u ? tree * GROWN_NEAR + uint(v) : 20u * GROWN_NEAR + tree * GROWN_FAR + uint(v)]; if (g.misc == 0u && g.uv == 0u) { gl_Position = vec4(0, 0, 0, 1); return; }
        vec2 k = vec2(t.radius, t.height) / SIZE[species]; float a = rnd(seed, 1u) * 6.2832, c = cos(a), s = sin(a), mirror = (pick & 256u) == 0u ? 1. : -1.; vec3 q = g.p, m = vec3(bitfieldExtract(int(g.n), 0, 8), bitfieldExtract(int(g.n), 8, 8), bitfieldExtract(int(g.n), 16, 8)) / 127.; q.x *= mirror; m.x *= mirror;
        q.xy *= k.x; q.z *= k.y; p = vec3(c * q.x - s * q.y, s * q.x + c * q.y, q.z); n = normalize(vec3(c * m.x - s * m.y, s * m.x + c * m.y, m.z)); uv = vec2(bitfieldExtract(int(g.uv), 0, 16), bitfieldExtract(int(g.uv), 16, 16)) / 4096.; ao = float(g.n >> 24) / 255.;
        part = g.misc & 255u; vCard = float((g.misc >> 8) & 255u) / 256. + .0017; float sway = float((g.misc >> 16) & 255u) / 255.; vKindOf = species;
        if (part == 0u && species == 7u && t.radius < .5) part = 5u;
        // Wiatr: korona kołysze się wolno, gałązki szybciej i każda po swojemu.
        float big = p.z / 20.; p.xy += big * big * .05 * vec2(sin(U.wind * 1.1 + float(seed & 255u)), cos(U.wind * .9 + float(seed & 511u))); if (LOD == 0u && part != 2u) p += (sin(U.wind * 3.7 + vCard * 40.) * vec3(.6, .3, .5) + sin(U.wind * 6.3 + vCard * 97.) * vec3(-.2, .4, .3)) * .016 * sway * min(t.height / 8., 1.);
    } else {   // daleko: gruszka albo stożek o kilku bokach
        int side = LOD == 2u ? 6 : 4, bands = LOD == 2u ? 3 : 2, k = v / 6, row = k / side; vec2 e = QUAD[v % 6] * .5 + .5;
        float y = (float(row) + e.y) / float(bands); int corner = (k % side + int(e.x)) % side; float a = 6.2832 * (float(corner) + .5 * float((row + int(e.y)) & 1)) / float(side) + rnd(seed, 3u) * 6.28;
        vec3 dir = vec3(cos(a), sin(a), 0); float wob = .82 + .36 * rnd(seed, uint(corner) + 11u * uint(row + int(e.y)));
        if (t.kind == 1u) { p = dir * t.radius * .82 * (1. - y) * wob + vec3(0, 0, mix(.10, 1., y) * t.height); n = normalize(dir + vec3(0, 0, .45)); }
        else { float cz = -cos(y * PI), r = sin(max(y, .02) * PI); p = C + vec3(dir.xy * r * wob, cz) * A; n = normalize(dir * r + vec3(0, 0, cz * .9 + .25)); }
        if (clump) { p = vec3(dir.xy * t.radius * (1. - y * y) * wob, t.height * (y * (1.6 - .6 * y))); n = normalize(vec3(dir.xy * .30 * (1. - y), 1.)); }
        ao = clump ? 1. : mix(.38, 1., y); part = clump ? 4u : 3u; vCard = t.kind == 1u ? 1. : 0.; uv = clump ? p.xy / 5.5 + rnd(seed, 5u) * 50. : vec2(a * 2.2, y * 6.) + rnd(seed, 5u) * 50.;
    }
    bool sheds = t.kind != 1u && t.kind != 2u && t.kind != 3u && t.kind != 4u && species != 4u && species != 7u; float full = sheds ? U.sky2.y : 1.;
    if (LOD < 2u && full < 1. && (part == 0u || part == 5u || part == 6u) && fract(vCard * 61.7 + float(pick & 255u) / 256.) > full * 1.02) { if (part == 6u) uv.y = uv.y * 2. - 1.; part = 7u; ao = max(ao, .55); }   // liść opadł, została gałązka
    vPos = t.pos + p; vNormal = n; vUv = uv; vAo = clump ? 1. : ao * (part == 2u ? mix(1., .45, t.shade) : 1.) * mix(1., mix(.55, 1., clamp(p.z / t.height, 0., 1.)), t.shade); vKind = part;
    // Barwa: gatunek, a do tego każde drzewo trochę inne.
    float r1 = rnd(seed, 90u), r2 = rnd(seed, 91u);
    vec3 leaf = t.kind == 1u ? mix(vec3(.032, .050, .022), vec3(.050, .070, .028), r1) : t.kind == 2u ? mix(vec3(.030, .078, .020), vec3(.070, .120, .030), r1) : t.kind == 4u ? mix(vec3(.040, .085, .022), vec3(.095, .135, .036), r1) : t.kind == 3u ? mix(vec3(.10, .115, .040), vec3(.15, .15, .06), r1) : mix(vec3(.050, .095, .024), vec3(.105, .145, .036), r1);
    if (species == 2u) leaf = mix(vec3(.075, .118, .030), vec3(.120, .150, .042), r1); if (species == 4u) leaf = mix(vec3(.040, .062, .030), vec3(.058, .080, .036), r1);
    if (t.kind == 5u) leaf = t.radius < .5 ? mix(vec3(.036, .066, .020), vec3(.052, .088, .026), r1) : mix(vec3(.045, .080, .022), vec3(.100, .120, .036), r1);
    if (t.kind == 0u && r2 > .97) leaf = vec3(.16, .15, .045);
    if (sheds) { leaf = mix(leaf, mix(vec3(.30, .20, .035), vec3(.27, .090, .025), r2 * r2), U.sky2.w * (.55 + .45 * r1)); if (LOD >= 2u) leaf = mix(vec3(.080, .066, .053), leaf, full); }
    vAlbedo = part == 7u ? (species == 2u ? vec3(.105, .075, .062) : mix(vec3(.072, .056, .044), vec3(.115, .095, .076), r1)) : part == 2u ? (species == 2u ? vec3(.45, .43, .40) : species == 4u ? mix(vec3(.13, .10, .08), vec3(.32, .155, .075), smoothstep(.25, .55, p.z / t.height)) : mix(vec3(.10, .075, .055), vec3(.17, .14, .11), r1)) : leaf * (LOD >= 2u ? .85 : 1.);
    if (clump) vAlbedo = canopyColor(t.kind == 1u ? 1. : 0., t.kind == 2u || t.kind == 4u ? 1. : 0.) * (.96 + .28 * r2); if (clump && sheds) vAlbedo = mix(mix(vec3(.078, .064, .050), vec3(.215, .125, .035), U.sky2.w), vAlbedo, full * (1. - .7 * U.sky2.w));
    if (SHADOW == 1u) { gl_Position = vec4((dot(vPos, U.lightX) - U.lightOff.x) / U.lightSpan, (dot(vPos, U.lightY) - U.lightOff.y) / U.lightSpan, dot(vPos, U.sun) / 1200. + .5, 1); return; }
    float mu = dot(normalize(t.pos + vec3(0, 0, U.R + U.h)), U.sun), hh = max(t.pos.z + U.h, 0.);
    vSun = sunlight(hh, mu) * smoothstep(-.02, .05, mu + .02); vSky = skylight(hh, mu) + NIGHT;
    gl_Position = vec4(dot(vPos, U.right) / U.tx, -dot(vPos, U.up) / U.ty, .1, dot(vPos, U.fwd));
}
