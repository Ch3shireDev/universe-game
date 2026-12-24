#version 460
#extension GL_GOOGLE_include_directive : require
// Dom z numeru wierzchołka: cztery ściany i dach płaski albo dwuspadowy. Elewację maluje building.frag.
#include "common.glsl"
#include "buildings.glsl"
#include "houses.glsl"
layout(constant_id=1) const uint SHADOW = 0u;
layout(set=0, binding=21, scalar) readonly buffer Houses { House houses[]; };
layout(location=0) out vec3 vPos; layout(location=1) out vec2 vUv; layout(location=2) flat out uint vKind; layout(location=3) flat out uint vSeed; layout(location=4) flat out vec4 vShape;
layout(location=5) flat out vec3 vSun; layout(location=6) flat out vec3 vSky; layout(location=7) flat out uint vBits; layout(location=8) out vec3 vIn; layout(location=9) out vec3 vFlat; layout(location=10) out vec3 vWhere; layout(location=11) flat out vec2 vAxis;
const vec2 QUAD[6] = vec2[](vec2(0, 0), vec2(1, 0), vec2(1, 1), vec2(0, 0), vec2(1, 1), vec2(0, 1));
void main() { vIn = vec3(0); vBits = 0u;
    House t = houses[gl_InstanceIndex]; int v = gl_VertexIndex; vec2 A = t.ax, B = vec2(-t.ax.y, t.ax.x), s = t.half2; bool gable = t.roof == 1u;
    float rise = gable ? min(s.y * .80, t.height * .42) : 0., eave = t.height - rise; vec3 l = vec3(0); vec2 uv = vec2(0); uint kind = 0u;
    if (v < 24) {          // ściany
        int f = v / 6; vec2 e = QUAD[v % 6]; vec2 a = f == 0 ? vec2(-1, -1) : f == 1 ? vec2(1, -1) : f == 2 ? vec2(1, 1) : vec2(-1, 1), b = f == 0 ? vec2(1, -1) : f == 1 ? vec2(1, 1) : f == 2 ? vec2(-1, 1) : vec2(-1, -1);
        float len = (f & 1) == 0 ? 2. * s.x : 2. * s.y, n = max(1., round(len / 3.2)); l = vec3(mix(a, b, e.x) * s, e.y > .5 ? eave : -4.); uv = vec2(float(f) * 24. + e.x * n, l.z);
    } else if (!gable) {   // dach płaski
        if (v >= 30) { vPos = vFlat = vWhere = vec3(0); vUv = vAxis = vec2(0); vKind = vSeed = 0u; vShape = vec4(0); vSun = vSky = vec3(0); gl_Position = vec4(0, 0, 0, 1); return; } vec2 e = QUAD[v - 24] * 2. - 1.; l = vec3(e * s, t.height); uv = l.xy + 40.; kind = t.roof == 2u ? 4u : 1u;
    } else if (v < 36) {   // połacie z okapem
        int f = (v - 24) / 6; vec2 e = QUAD[(v - 24) % 6]; float side = f == 0 ? -1. : 1.; l = vec3((e.x * 2. - 1.) * (s.x + .35), side * mix(s.y + .45, 0., e.y), mix(eave - .30, t.height + .06, e.y)); uv = l.xy + 40.; kind = 2u;
    } else {               // szczyty
        int f = (v - 36) / 3, c = (v - 36) % 3; float side = f == 0 ? -1. : 1.; l = c == 2 ? vec3(side * s.x, 0, t.height) : vec3(side * s.x, c == 0 ? -s.y : s.y, eave); uv = vec2(c == 2 ? .5 : float(c), 0.); kind = 3u;
    }
    vec3 p = t.pos + vec3(A * l.x + B * l.y, l.z); vPos = vFlat = p; vWhere = l + vec3(float(t.seed & 4095u) * 3., 0, 0); vAxis = A; vUv = uv; vKind = kind; vSeed = t.seed; vShape = vec4(gable ? eave : t.height, t.height, 4. * s.x * s.y, t.ground);
    if (SHADOW == 1u) { gl_Position = vec4((dot(p, U.lightX) - U.lightOff.x) / U.lightSpan, (dot(p, U.lightY) - U.lightOff.y) / U.lightSpan, dot(p, U.sun) / 1200. + .5, 1); return; }
    if (SHADOW == 2u) { gl_Position = vec4((dot(p, U.lightX) - U.farOff.x) / U.farSpan, (dot(p, U.lightY) - U.farOff.y) / U.farSpan, dot(p, U.sun) / 12000. + .5, 1); return; }
    float mu = dot(normalize(p + vec3(0, 0, U.R + U.h)), U.sun), H = max(t.ground, 0.); vSun = sunlight(H, mu) * smoothstep(-.02, .05, mu + .02); vSky = skylight(H, mu) + NIGHT;
    gl_Position = vec4(dot(p, U.right) / U.tx, -dot(p, U.up) / U.ty, .1, dot(p, U.fwd));
}
