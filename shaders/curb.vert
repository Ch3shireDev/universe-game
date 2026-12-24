#version 460
#extension GL_GOOGLE_include_directive : require
// Krawężnik: pięć płaszczyzn wzdłuż odcinka z verge.comp, ze ściętą krawędzią, która łapie światło.
#include "common.glsl"
#include "verge.glsl"
layout(set=0, binding=37, scalar) readonly buffer Curbs { Curb curbs[]; };
layout(location=0) out vec3 vPos; layout(location=1) out vec3 vNormal; layout(location=2) out vec3 vUv; layout(location=3) flat out uint vKind; layout(location=4) flat out vec3 vSun; layout(location=5) flat out vec3 vSky;
const vec2 GREEN[6] = vec2[](vec2(-.09, -.16), vec2(-.085, .165), vec2(-.060, .190), vec2(.120, .190), vec2(.145, .165), vec2(.15, -.05)), ROAD[6] = vec2[](vec2(-.05, -.22), vec2(-.04, -.015), vec2(-.015, .012), vec2(.125, .012), vec2(.13, .006), vec2(.135, -.05));
const ivec2 Q[6] = ivec2[](ivec2(0, 0), ivec2(1, 0), ivec2(1, 1), ivec2(0, 0), ivec2(1, 1), ivec2(0, 1));
void main() {
    Curb c = curbs[gl_InstanceIndex]; int f = gl_VertexIndex / 6; ivec2 e = Q[gl_VertexIndex % 6]; vec2 s = c.kind == 0u ? GREEN[f + e.y] : ROAD[f + e.y], s0 = c.kind == 0u ? GREEN[f] : ROAD[f], s1 = c.kind == 0u ? GREEN[f + 1] : ROAD[f + 1];
    vec3 n = e.x == 0 ? c.na : c.nb, up = vec3(0, 0, 1); vec2 t = normalize(s1 - s0); vNormal = normalize(n * -t.y + up * t.x); vPos = (e.x == 0 ? c.a : c.b) + n * s.x + up * s.y;
    vUv = vec3(e.x == 0 ? c.ua : c.ub, s); vKind = c.kind; float mu = U.sun.z, h = max(vPos.z + U.h, 0.); vSun = sunlight(h, mu) * smoothstep(-.02, .05, mu + .02); vSky = skylight(h, mu) + NIGHT;
    gl_Position = vec4(dot(vPos, U.right) / U.tx, -dot(vPos, U.up) / U.ty, .1, dot(vPos, U.fwd));
}
