#version 460
#extension GL_GOOGLE_include_directive : require
// Żaden mur nie jest idealnie prosty, ale odchyłki to centymetry: przy 10–15 cm miasto wyglądało jak z kreskówki. Odchyłka zależy tylko od miejsca, więc nic nie drży,
// a stykające się ściany, gzymsy i dachy wyginają się razem.
#include "common.glsl"
layout(triangles, fractional_odd_spacing, ccw) in;
layout(location=0) in vec3 iPos[]; layout(location=1) in vec2 iUv[]; layout(location=2) flat in uint iKind[]; layout(location=3) flat in uint iSeed[]; layout(location=4) flat in vec4 iShape[];
layout(location=5) flat in vec3 iSun[]; layout(location=6) flat in vec3 iSky[]; layout(location=7) flat in uint iBits[]; layout(location=8) in vec3 iIn[]; layout(location=10) in vec3 iWhere[]; layout(location=11) flat in vec2 iAxis[];
layout(location=0) out vec3 vPos; layout(location=1) out vec2 vUv; layout(location=2) flat out uint vKind; layout(location=3) flat out uint vSeed; layout(location=4) flat out vec4 vShape;
layout(location=5) flat out vec3 vSun; layout(location=6) flat out vec3 vSky; layout(location=7) flat out uint vBits; layout(location=8) out vec3 vIn; layout(location=9) out vec3 vFlat;
vec3 rnd3(ivec3 c) { uvec3 u = uvec3(c) * uvec3(0x9E3779B1u, 0x85EBCA77u, 0xC2B2AE3Du); uint h = u.x ^ u.y ^ u.z; h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15; return vec3(h & 1023u, (h >> 10) & 1023u, (h >> 20) & 1023u) / 511.5 - 1.; }
vec3 wave(vec3 p) { vec3 i = floor(p), f = p - i; f = f * f * (3. - 2. * f); ivec3 c = ivec3(i); vec3 s = vec3(0); for (int k = 0; k < 8; k++) { ivec3 o = ivec3(k & 1, (k >> 1) & 1, k >> 2); vec3 w = mix(1. - f, f, vec3(o)); s += rnd3(c + o) * w.x * w.y * w.z; } return s; }
void main() {
    vec3 b = gl_TessCoord; vec3 p = iPos[0] * b.x + iPos[1] * b.y + iPos[2] * b.z, q = iWhere[0] * b.x + iWhere[1] * b.y + iWhere[2] * b.z; vFlat = p; float d = length(p), up = smoothstep(.1, 3.5, q.z);
    vUv = iUv[0] * b.x + iUv[1] * b.y + iUv[2] * b.z; vIn = iIn[0] * b.x + iIn[1] * b.y + iIn[2] * b.z; vKind = iKind[0]; vSeed = iSeed[0]; vShape = iShape[0]; vSun = iSun[0]; vSky = iSky[0]; vBits = iBits[0];
    if (d < 220. && q.z > .1) {
        float far = 1. - smoothstep(130., 220., d), old = vKind >= 12u ? 1. : .85, roof = vKind == 2u ? 1. : 0.;
        vec3 m = wave(q / vec3(5.7, 5.7, 4.9)) * vec3(.020, .020, .024) + wave(q / 1.55 + 31.) * vec3(.009, .009, .010); if (d < 60.) m += wave(q / .52 + 77.) * vec3(.007, .007, .007) * (1. - smoothstep(30., 60., d));
        m *= far * old * up; m.xy = iAxis[0] * m.x + vec2(-iAxis[0].y, iAxis[0].x) * m.y; p += m;
    }
    vPos = p; gl_Position = vec4(dot(p, U.right) / U.tx, -dot(p, U.up) / U.ty, .1 * (vKind < 4u ? 1. + .18 * float((vSeed * 2654435761u) >> 24) / 255. / max(dot(p, U.fwd), .5) : 1.), dot(p, U.fwd));   // przylegające ściany dwóch domów leżą w jednym miejscu: numer rozstrzyga, która jest z przodu
}
