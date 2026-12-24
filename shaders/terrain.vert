#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "ground.glsl"
#include "cityground.glsl"
layout(location=0) out vec3 vPos; layout(location=1) out vec2 vLocal;
layout(location=2) out vec3 vTu; layout(location=3) out vec3 vTv; layout(location=4) flat out uint vPatch;
const float SPLIT = 2.;   // jak w src/terrain.hpp
void face(Patch q, vec2 l, out vec3 p, out vec3 up, out vec3 tu, out vec3 tv) {
    float n = float(64u << q.level);
    frameAt(q.face, (vec2(q.x, q.y) + l) / n, up, tu, tv);
    if (q.level < 8u) { p = up * U.R - vec3(0, 0, U.R + U.h); return; }
    vec2 t = l / 64.; vec3 w = vec3((2. * t.x - 1.) * (t.x - 1.), 4. * t.x * (1. - t.x), t.x * (2. * t.x - 1.)), v = vec3((2. * t.y - 1.) * (t.y - 1.), 4. * t.y * (1. - t.y), t.y * (2. * t.y - 1.));
    p = (q.ctrl[0] * w.x + q.ctrl[1] * w.y + q.ctrl[2] * w.z) * v.x + (q.ctrl[3] * w.x + q.ctrl[4] * w.y + q.ctrl[5] * w.z) * v.y + (q.ctrl[6] * w.x + q.ctrl[7] * w.y + q.ctrl[8] * w.z) * v.z;
    up = normalize(p + vec3(0, 0, U.R + U.h));
}
void main() {
    Patch q = patches[gl_InstanceIndex];
    ivec2 g = ivec2(gl_VertexIndex % 65, gl_VertexIndex / 65);
    vec3 p, up, tu, tv; vec2 l = vec2(g);
    face(q, l, p, up, tu, tv);
    // Płynne przejście do siatki dwa razy rzadszej, zanim zacznie się rzadszy sąsiad: brak szczelin i przeskoków.
    float size = FACE_M * (U.R / 6371008.8) / float(1u << q.level), d = length(p + up * U.groundH);
    float m = q.level == 0u ? 0. : smoothstep(1.5, 1.95, d / (SPLIT * size));
    if (m > 0.) { l -= vec2(g & 1) * m; face(q, l, p, up, tu, tv); d = length(p + up * U.groundH); }
    float h = 0., w = 0., c = 0.; if (U.cities > 0) { int i; vec2 uv; w = cityGround(p, max(d / 128., .5), c, i, uv); }
    if (w < 1.) h = max(terrain(Spot(q.face, q.level + 6u, q.x, q.y, l.x, l.y), d / 60.).h, 0.); h = mix(h, max(c, 0.), w);
    p += up * h;
    vPos = p; vLocal = l; vTu = tu; vTv = tv; vPatch = uint(gl_InstanceIndex);
    gl_Position = vec4(dot(p, U.right) / U.tx, -dot(p, U.up) / U.ty, .1, dot(p, U.fwd)); // głębia odwrócona, bez dalekiej granicy
}
