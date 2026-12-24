#version 460
#extension GL_GOOGLE_include_directive : require
// Dzieli krawędzie budynków na krótkie odcinki, żeby wall.tese mogło je powyginać. Liczba odcinków zależy tylko od końców krawędzi, więc sąsiednie ściany się nie rozchodzą.
#include "common.glsl"
layout(vertices=3) out;
layout(location=0) in vec3 iPos[]; layout(location=1) in vec2 iUv[]; layout(location=2) flat in uint iKind[]; layout(location=3) flat in uint iSeed[]; layout(location=4) flat in vec4 iShape[];
layout(location=5) flat in vec3 iSun[]; layout(location=6) flat in vec3 iSky[]; layout(location=7) flat in uint iBits[]; layout(location=8) in vec3 iIn[]; layout(location=9) in vec3 iFlat[]; layout(location=10) in vec3 iWhere[]; layout(location=11) flat in vec2 iAxis[];
layout(location=0) out vec3 oPos[]; layout(location=1) out vec2 oUv[]; layout(location=2) flat out uint oKind[]; layout(location=3) flat out uint oSeed[]; layout(location=4) flat out vec4 oShape[];
layout(location=5) flat out vec3 oSun[]; layout(location=6) flat out vec3 oSky[]; layout(location=7) flat out uint oBits[]; layout(location=8) out vec3 oIn[]; layout(location=10) out vec3 oWhere[]; layout(location=11) flat out vec2 oAxis[];
float cuts(vec3 a, vec3 b) {   // odcinek od pół metra z bliska; dalej niż ok. 160 m nie ma czego dzielić
    vec3 m = (a + b) * .5, d = b - a; float l = length(d), near = max(length(m) - l * .5, 0.); if (l > 6.) near = max(length(a + d * clamp(dot(-a, d) / (l * l), 0., 1.)), 0.); return near > 150. || l < 1.4 ? 1. : clamp(l / max(.55, near * .034), 1., 63.);
}
void main() {
    #define I gl_InvocationID
    oPos[I] = iPos[I]; oUv[I] = iUv[I]; oKind[I] = iKind[I]; oSeed[I] = iSeed[I]; oShape[I] = iShape[I]; oSun[I] = iSun[I]; oSky[I] = iSky[I]; oBits[I] = iBits[I]; oIn[I] = iIn[I]; oWhere[I] = iWhere[I]; oAxis[I] = iAxis[I];
    if (I == 0) {
        vec3 z = vec3(dot(iPos[0], U.fwd), dot(iPos[1], U.fwd), dot(iPos[2], U.fwd)), x = vec3(dot(iPos[0], U.right), dot(iPos[1], U.right), dot(iPos[2], U.right)), y = vec3(dot(iPos[0], U.up), dot(iPos[1], U.up), dot(iPos[2], U.up)), wx = z * U.tx + .5, wy = z * U.ty + .5;
        bool out2 = iPos[0] == iPos[1] || all(lessThan(z, vec3(-.3))) || all(greaterThan(x, wx)) || all(lessThan(x, -wx)) || all(greaterThan(y, wy)) || all(lessThan(y, -wy));   // poza kadrem i puste trójkąty (house.vert): nic
        float a = out2 ? 0. : cuts(iPos[1], iPos[2]), b = out2 ? 0. : cuts(iPos[2], iPos[0]), c = out2 ? 0. : cuts(iPos[0], iPos[1]); gl_TessLevelOuter[0] = a; gl_TessLevelOuter[1] = b; gl_TessLevelOuter[2] = c; gl_TessLevelInner[0] = max(a, max(b, c)) * (min(a, min(b, c)) > 1.01 ? .8 : .5);
    }
}
