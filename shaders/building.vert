#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "buildings.glsl"
layout(constant_id=1) const uint SHADOW = 0u;   // 1: cień blisko, 2: cień daleko
struct Vertex { float x, y, z, u; uint id; };
layout(set=0, binding=19, scalar) readonly buffer Verts { Vertex verts[]; };
layout(set=0, binding=20, scalar) readonly buffer Infos { Building infos[]; };
layout(location=0) out vec3 vPos; layout(location=1) out vec2 vUv; layout(location=2) flat out uint vKind; layout(location=3) flat out uint vSeed; layout(location=4) flat out vec4 vShape;   // góra ścian, kalenica, pole, wysokość n.p.m.
layout(location=5) flat out vec3 vSun; layout(location=6) flat out vec3 vSky; layout(location=7) flat out uint vBits; layout(location=8) out vec3 vIn; layout(location=9) out vec3 vFlat; layout(location=10) out vec3 vWhere; layout(location=11) flat out vec2 vAxis;   // miejsce w bryle: metry od jej środka
float foot(float z) { return z < .01 ? min(z, -5.) : z; }   // fundament schodzi pod grunt, na stoku głębiej (City::sink)
void main() {
    Vertex v = verts[gl_VertexIndex]; Building b = infos[v.id & 0xFFFFFFFu]; CityFrame c = U.city[gl_InstanceIndex];
    float H = b.base + foot(v.z), k = 1. + H / U.R;
    vec3 p = c.pos + c.ax * v.x * k + c.ay * v.y * k + c.az * (H - (v.x * v.x + v.y * v.y) / (2. * U.R));
    vIn = vec3(v.x - b.x, v.y - b.y, v.z); vPos = vFlat = p; vWhere = vec3(v.x, v.y, foot(v.z)); vAxis = c.ax.xy; vUv = (v.id >> 28) == 1u || (v.id >> 28) == 2u ? vec2(v.x - b.x, v.y - b.y) : vec2(v.u, foot(v.z)); vKind = v.id >> 28; vSeed = b.seed; vBits = (v.id >> 28) == 15u ? (v.id & 0xFFFFFFFu) * 2654435761u : b.low; vShape = vec4((v.id >> 28) == 0u || (v.id >> 28) == 3u || (v.id >> 28) >= 12u ? b.eave : b.height, b.height, b.area, b.base);
    if (SHADOW == 1u) { gl_Position = vec4((dot(p, U.lightX) - U.lightOff.x) / U.lightSpan, (dot(p, U.lightY) - U.lightOff.y) / U.lightSpan, dot(p, U.sun) / 1200. + .5, 1); return; }
    if (SHADOW == 2u) { gl_Position = vec4((dot(p, U.lightX) - U.farOff.x) / U.farSpan, (dot(p, U.lightY) - U.farOff.y) / U.farSpan, dot(p, U.sun) / 12000. + .5, 1); return; }
    float mu = dot(normalize(p + vec3(0, 0, U.R + U.h)), U.sun);
    vSun = sunlight(max(H, 0.), mu) * smoothstep(-.02, .05, mu + .02); vSky = skylight(max(H, 0.), mu) + NIGHT;
    gl_Position = vec4(dot(p, U.right) / U.tx, -dot(p, U.up) / U.ty, .1, dot(p, U.fwd));
}
