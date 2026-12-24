#version 460
#extension GL_GOOGLE_include_directive : require
// Auto z gotowej siatki (tools/fetch_cars.py). Z bliska zastępuje bryłę z prop.vert.
#include "common.glsl"
layout(constant_id=1) const uint SHADOW = 0u;
struct Part { vec3 p; uint normal; vec2 uv; };
struct Car { vec3 pos; vec2 ax; vec2 size; uint kind, seed; vec2 lean; };   // lean: poziome składowe normalnej gruntu, żeby pojazd stał na stoku, a nie w nim
//   // size: skala w poziomie i w pionie
layout(set=0, binding=47, scalar) readonly buffer Parts { Part parts[]; };
layout(set=0, binding=48, scalar) readonly buffer Cars { Car cars[]; };
layout(location=0) out vec3 vPos; layout(location=1) out vec3 vNormal; layout(location=2) out vec2 vUv; layout(location=3) flat out uvec3 vId; layout(location=4) flat out vec3 vSun; layout(location=5) flat out vec3 vSky; layout(location=6) out vec3 vIn;
void main() {
    Car c = cars[gl_InstanceIndex]; Part a = parts[gl_VertexIndex]; vec3 N = normalize(vec3(c.lean, 1.)), F = normalize(vec3(c.ax, -dot(c.ax, c.lean))), S = cross(N, F), q = a.p * vec3(c.size.x, c.size.x, c.size.y); vec3 m = vec3(bitfieldExtract(int(a.normal), 0, 8), bitfieldExtract(int(a.normal), 8, 8), bitfieldExtract(int(a.normal), 16, 8)) / 127.;
    vPos = c.pos + F * q.x + S * q.y + N * q.z; vNormal = F * m.x + S * m.y + N * m.z; vUv = a.uv; vId = uvec3(c.kind & 255u, a.normal >> 24, c.seed); vIn = q; if (c.kind >= 256u) vId.z |= 0x80000000u; else vId.z &= 0x7FFFFFFFu;
    if (SHADOW == 1u) { gl_Position = vec4((dot(vPos, U.lightX) - U.lightOff.x) / U.lightSpan, (dot(vPos, U.lightY) - U.lightOff.y) / U.lightSpan, dot(vPos, U.sun) / 1200. + .5, 1); return; }
    float h = max(vPos.z + U.h, 0.), mu = U.sun.z; vSun = sunlight(h, mu) * smoothstep(-.02, .05, mu + .02); vSky = skylight(h, mu) + NIGHT; gl_Position = vec4(dot(vPos, U.right) / U.tx, -dot(vPos, U.up) / U.ty, .1, dot(vPos, U.fwd));
}
