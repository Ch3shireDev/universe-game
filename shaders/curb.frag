#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "buildings.glsl"
#include "facade.glsl"
#include "scan.glsl"
#include "grime.glsl"
layout(location=0) in vec3 vPos; layout(location=1) in vec3 vNormal; layout(location=2) in vec3 vUv; layout(location=3) flat in uint vKind; layout(location=4) flat in vec3 vSun; layout(location=5) flat in vec3 vSky;
layout(location=0) out vec4 outColor; layout(location=1) out vec2 outDist; layout(location=2) out vec4 outDirect;
layout(location=3) out vec4 outAmb;   // światło otoczenia osobno, bo mnoży je wynik promieni
void main() {
    float w = max(length(dFdx(vPos)), length(dFdy(vPos))), near = 1. - smoothstep(.01, .05, w), i = floor(vUv.x), f = vUv.x - i, one = h1(uint(int(i) + 4000) * 97u + vKind); vec3 n = normalize(vNormal); vec2 m = vec2(vUv.x, vUv.y + vUv.z);
    vec3 c = (vKind == 0u ? vec3(.30, .285, .26) : vec3(.27, .27, .265)) * (.72 + .5 * one) * mix(1., .72 + .55 * grit(m * 38.), near) * (.72 + .5 * grit(m * vec2(2.3, 7.)));   // granit albo beton, każdy blok inny
    Scan q0 = scan(S_CONCRETE, m + i * 3.3, 1.1); c *= q0.rel; n = normalize(n + vec3(q0.n * .8, 0.) * near);
    float gap = min(f, 1. - f); c *= mix(1., .30 + .70 * smoothstep(.004, .012 + w, gap), 1. - smoothstep(.02, .10, w)); n = normalize(n + vec3((grit(m * 17.) - .5), (grit(m * 17. + 7.) - .5), 0.) * .35 * near + vec3((one - .5), h1(uint(int(i) + 9000)) - .5, 0.) * .06);
    float low = smoothstep(.10, -.12, vUv.z), film = grit(m * vec2(3.1, 11.) + 3.); c = mix(c, MUD * 1.1, clamp(U.grime * (.75 * low + .45 * smoothstep(.5, .85, film)), 0., .85)); c = mix(c, vec3(.050, .068, .028), .55 * U.grime * smoothstep(.55, .8, grit(m * vec2(1.7, 23.) + 11.)) * step(.02, vUv.y + .05 * float(vKind)));   // mech od strony trawy
    c *= 1. - .35 * U.wet * (.4 + .6 * low); vec3 v = normalize(-vPos); float ns = dot(n, U.sun), night = nightLamps(vSun.g + vSky.g), F = .02 + .98 * pow(1. - max(dot(n, v), 0.), 5.);
    outDirect = vec4(vSun * sunShadow(vPos + n * .06) * (c * max(ns, 0.) / PI + U.wet * F * 1.2 * pow(max(dot(reflect(-v, n), U.sun), 0.), 40.)), 0);
    float rt = rtShare(length(vPos)); outAmb = vec4(c * mix(vSky * (.5 + .5 * n.z) * mix(1., .45, low) + vSun * max(U.sun.z, 0.) * vec3(.09, .084, .072) * (1. - n.z) * .5, vSky * (.55 + .45 * n.z) * mix(1., .75, low), rt) / PI, 1);
    outColor = vec4(vSky * U.wet * F * .4 / PI + c * vec3(1., .66, .36) * night * .011, 1); outDist = vec2(length(vPos), 1);
}
