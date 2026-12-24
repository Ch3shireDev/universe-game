#version 460
#extension GL_GOOGLE_include_directive : require
// Skóra, włosy i ubranie z tekstur postaci (Microsoft Rocketbox); światło jak reszta miasta.
#include "common.glsl"
layout(set=0, binding=35) uniform sampler2DArray skins[2];   // 0 barwy (ciało, głowa, włosy), 1 wypukłości (ciało, głowa)
layout(location=0) in vec3 vPos; layout(location=1) in vec3 vNormal; layout(location=2) in vec2 vUv; layout(location=3) flat in uint vMat; layout(location=4) flat in uint vSeed; layout(location=5) flat in vec3 vSun; layout(location=6) flat in vec3 vSky; layout(location=7) in float vAo; layout(location=8) flat in uint vKind;
layout(location=0) out vec4 outColor; layout(location=1) out vec2 outDist; layout(location=2) out vec4 outDirect;   // alfa: ile powierzchnia odbija jak woda
layout(location=3) out vec4 outAmb;   // światło otoczenia osobno, bo mnoży je wynik promieni
float h1(uint x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return float(x >> 8) / 16777216.; }
void main() {
    vec3 n = normalize(vNormal), v = normalize(-vPos), c = vec3(.015), px = dFdx(vPos), py = dFdy(vPos); float alpha = 1., skin = 0., gloss = .05, power = 18.; vec2 ux = dFdx(vUv), uy = dFdy(vUv);
    if (dot(cross(px, py), v) * dot(cross(px, py), n) < 0.) n = -n;   // kosmyki są dwustronne
    if (vMat < 3u) {
        vec4 t = texture(skins[0], vec3(vUv, vKind * 3u + vMat)); c = t.rgb;
        // Alfa ciała mówi, co jest ubraniem (liczy ją fetch_people.py): przebarwiać wolno tylko ubrania. Na głowie ciemne włosy to nie skóra.
        skin = vMat == 1u ? smoothstep(.015, .05, c.r) : vMat == 0u ? 1. - t.a : 0.;
        if (vMat == 2u) { alpha = clamp((t.a * (1. + .3 * textureQueryLod(skins[0], vUv).x) - .5) / max(fwidth(t.a), .08) + .5, 0., 1.); if (alpha < .02) discard; gloss = .025; power = 12.; }
        else {
            vec2 m = texture(skins[1], vec3(vUv, vKind * 2u + vMat)).rg * 2. - 1.; vec3 a = cross(py, n), b = cross(n, px), T = a * ux.x + b * uy.x, B = a * ux.y + b * uy.y; float s = inversesqrt(max(max(dot(T, T), dot(B, B)), 1e-20)) * sign(dot(cross(px, py), n)); n = normalize(n * sqrt(max(1. - dot(m, m), .05)) + T * s * m.x - B * s * m.y);
            gloss = mix(vMat == 1u ? .015 : .05, .16, skin); power = 16.;
        }
        if (vMat == 0u) { float l = dot(c, vec3(.3, .55, .15)), h = h1(vSeed + 5u) * 6.2832; vec3 dye = 1. + .35 * cos(h + vec3(0, 2.1, 4.2)); c = mix(mix(c, l * dye, .35 * h1(vSeed + 6u)) * mix(.65, 1.3, h1(vSeed + 7u)), c, skin); }   // to samo ubranie w innym odcieniu
        c = mix(c * .85, mix(c, vec3(dot(c, vec3(.3, .55, .15))), .22) * 1.12, skin);   // skóra z tekstur jest dla tego światła zbyt pomarańczowa
    } else { c = vMat == 3u ? vec3(.015) : vec3(.025); gloss = .5; power = 60.; }
    if (vMat == 0u && vAo < .80) {   // błoto na butach i nogawkach; vAo rośnie z wysokością, więc zastępuje metry nad ziemią
        float low = smoothstep(.78, .62, vAo), own = h1(vSeed + 41u); vec2 q = vUv * 190.; uvec2 i = uvec2(q); vec2 f = fract(q); f = f * f * (3. - 2. * f); float r = mix(mix(h1(i.x * 73u + i.y * 9176u), h1((i.x + 1u) * 73u + i.y * 9176u), f.x), mix(h1(i.x * 73u + (i.y + 1u) * 9176u), h1((i.x + 1u) * 73u + (i.y + 1u) * 9176u), f.x), f.y);
        c = mix(c, vec3(.105, .080, .055), clamp(U.grime * (.15 + .75 * own * own) * low * low * smoothstep(.15, .75, r + low * .35), 0., .8)); c *= 1. - .35 * U.wet * low * low * own;
    }
    float soft = skin * .35, ns = dot(n, U.sun), lit = clamp((ns + soft) / (1. + soft), 0., 1.), shadow = sunShadow(vPos + n * .05 + U.sun * .06), night = nightLamps(vSun.g + vSky.g), edge = pow(1. - max(dot(n, v), 0.), 4.), spark = pow(max(dot(n, normalize(v + U.sun)), 0.), power) * gloss, ao = vAo;
    outDirect = vec4(vSun * shadow * ((c * lit + skin * c * vec3(1., .32, .20) * .20 * smoothstep(-.35, .15, ns) * (1. - smoothstep(.15, .6, ns))) * mix(.8, 1., vAo) / PI + spark * step(0., ns) * .35), 0);   // skóra przepuszcza światło, więc granica cienia jest na niej ciepła
    vec3 bounce = vSun * max(U.sun.z, 0.) * vec3(.090, .084, .072) * (1. - n.z) * .5; float rt = rtShare(length(vPos)); outAmb = vec4(c * mix((vSky * (.55 + .45 * n.z) + bounce) * ao, vSky * (.55 + .45 * n.z), rt) / PI + vSky * edge * .07 * ao / PI, alpha); outColor = vec4(c * vec3(1., .66, .36) * night * .008, alpha); outDist = vec2(length(vPos), 1);
}
