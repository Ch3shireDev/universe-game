#version 460
#extension GL_GOOGLE_include_directive : require
// Człowiek z gotowej siatki (src/body.hpp), zginany przez 52 kości, a w dali przez 22. Pozę liczy procesor, tylko dla widocznych.
#include "common.glsl"
layout(constant_id=1) const uint SHADOW = 0u;
struct Person { vec3 pos; vec2 ax; float size; uint kind, seed; };  // kind: 8 bitów postaci, 4 bity znaczników (1 telefon, 2 aparat), 20 bitów numeru pierwszej kości
struct Vertex { vec3 p; uint normal, uv, bones, weights; };
layout(set=0, binding=32, scalar) readonly buffer People { Person people[]; };
layout(set=0, binding=33, scalar) readonly buffer Bodies { Vertex body[]; };
layout(set=0, binding=34, scalar) readonly buffer Bones { vec4 bone[]; };
layout(location=0) out vec3 vPos; layout(location=1) out vec3 vNormal; layout(location=2) out vec2 vUv; layout(location=3) flat out uint vMat; layout(location=4) flat out uint vSeed; layout(location=5) flat out vec3 vSun; layout(location=6) flat out vec3 vSky; layout(location=7) out float vAo; layout(location=8) flat out uint vKind;
void main() {
    Person t = people[gl_InstanceIndex]; Vertex v = body[gl_VertexIndex]; vec4 r0 = vec4(0), r1 = vec4(0), r2 = vec4(0); uint base = (t.kind >> 12) * 3u;
    for (uint k = 0u; k < 4u; k++) { float w = float((v.weights >> (8u * k)) & 255u) / 255.; if (w == 0.) continue; uint b = base + ((v.bones >> (8u * k)) & 255u) * 3u; r0 += bone[b] * w; r1 += bone[b + 1u] * w; r2 += bone[b + 2u] * w; }
    vec4 q = vec4(v.p, 1); vec3 p = vec3(dot(r0, q), dot(r1, q), dot(r2, q)) * t.size, m = vec3(v.normal & 255u, (v.normal >> 8) & 255u, (v.normal >> 16) & 255u) / 127.5 - 1., n = vec3(dot(r0.xyz, m), dot(r1.xyz, m), dot(r2.xyz, m)), F = vec3(t.ax, 0), R = vec3(t.ax.y, -t.ax.x, 0);
    vPos = t.pos + R * p.x + F * p.y + vec3(0, 0, p.z); vNormal = R * n.x + F * n.y + vec3(0, 0, n.z); vUv = vec2(v.uv & 65535u, v.uv >> 16) / 65535.; vMat = v.normal >> 24; vSeed = t.seed; vKind = t.kind & 255u;
    if ((vMat == 3u && (t.kind & 256u) == 0u) || (vMat == 4u && (t.kind & 512u) == 0u)) { gl_Position = vec4(0, 0, -1, 1); return; }
    if (SHADOW == 1u) { gl_Position = vec4((dot(vPos, U.lightX) - U.lightOff.x) / U.lightSpan, (dot(vPos, U.lightY) - U.lightOff.y) / U.lightSpan, dot(vPos, U.sun) / 1200. + .5, 1); return; }
    float hh = max(vPos.z + U.h, 0.), mu = U.sun.z; vSun = sunlight(hh, mu) * smoothstep(-.02, .05, mu + .02); vSky = skylight(hh, mu) + NIGHT; vAo = mix(.62, 1., smoothstep(.0, .9, p.z));
    gl_Position = vec4(dot(vPos, U.right) / U.tx, -dot(vPos, U.up) / U.ty, .1, dot(vPos, U.fwd));
}
