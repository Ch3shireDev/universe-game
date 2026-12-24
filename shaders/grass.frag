#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location=0) in vec3 vPos; layout(location=1) in vec3 vNormal; layout(location=2) in vec4 vColor; layout(location=3) flat in vec3 vSun; layout(location=4) flat in vec3 vSky; layout(location=5) in vec2 vLeaf;
layout(location=0) out vec4 outColor; layout(location=1) out vec2 outDist; layout(location=2) out vec4 outDirect;
layout(location=3) out vec4 outAmb;   // światło otoczenia osobno, bo mnoży je wynik promieni
void main() {
    if (vLeaf.x < 2.) { float w = fwidth(vLeaf.y), saw = abs(fract(vLeaf.y - abs(vLeaf.x) * .9) - .5) * 2.; if (w < .9 && abs(vLeaf.x) > .12 && saw < .42 + .30 * abs(vLeaf.x)) discard; }
    vec3 n = normalize(vNormal), v = normalize(-vPos); float lit = clamp((dot(n, U.sun) + .25) / 1.25, 0., 1.), through = .55 * pow(clamp(dot(-v, U.sun), 0., 1.), 3.), night = nightLamps(vSun.g + vSky.g);
    outDirect = vec4(vColor.rgb * vSun * vColor.a * (lit + through * vec3(1.1, 1.25, .5)) / PI + vSun * vColor.a * (.010 + .02 * U.wet) * pow(max(dot(n, normalize(v + U.sun)), 0.), 24.), 0);
    outAmb = vec4(vColor.rgb * vSky * (.6 + .4 * n.z) / PI, 1); outColor = vec4(vColor.rgb * vec3(1., .66, .36) * night * .011, 1); outDist = vec2(length(vPos), 1);
}
