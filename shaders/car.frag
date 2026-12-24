#version 460
#extension GL_GOOGLE_include_directive : require
// Lakier z warstwą bezbarwną, szyby, opony; kurz i błoto od dołu. Alfa tekstury: 1 lakier do przemalowania, ok. 0,43 szyba, 0 reszta.
#include "common.glsl"
#include "buildings.glsl"
#include "facade.glsl"
#include "scan.glsl"
#include "grime.glsl"
#include "fabric.glsl"
layout(set=0, binding=49) uniform sampler2DArray skin;
layout(location=0) in vec3 vPos; layout(location=1) in vec3 vNormal; layout(location=2) in vec2 vUv; layout(location=3) flat in uvec3 vId; layout(location=4) flat in vec3 vSun; layout(location=5) flat in vec3 vSky; layout(location=6) in vec3 vIn;
layout(location=0) out vec4 outColor; layout(location=1) out vec2 outDist; layout(location=2) out vec4 outDirect; layout(location=3) out vec4 outAmb;
void main() {
    const vec3 PAINT[10] = vec3[](vec3(.62), vec3(.020), vec3(.16, .165, .17), vec3(.36, .37, .38), vec3(.24, .018, .016), vec3(.025, .055, .15), vec3(.42, .39, .33), vec3(.07, .075, .08), vec3(.03, .075, .05), vec3(.50, .51, .53)); uint s = vId.z; float r2 = h1(s + 6u);
    if (vId.x >= 16u) {   // sprzęt Apollo: złota folia, aluminium, biała tkanina, siatka kół; materiał jest w numerze części
        vec3 n = normalize(vNormal), v = normalize(-vPos), p = vIn; if (dot(n, v) < 0.) n = -n; float w = max(length(dFdx(vPos)), length(dFdy(vPos))), near = 1. - smoothstep(.006, .05, w); uint m = vId.y & 15u; vec3 c = vec3(.42); float metal = 0., rough = 60.;
        if (m == 15u) { uvec2 u = uvec2(vUv + .5); c = vec3(u.x >> 8, u.x & 255u, u.y >> 8) / 255.; c *= c * .74; metal = float(u.y & 255u) / 255.; c *= .85 + .3 * grit(p.xy * 9. + p.z * 7.); }   // modele z własną barwą każdego trójkąta
        else if (m == 0u || m == 6u) { vec3 q = p * (m == 0u ? 7. : 11.); vec3 fold = vec3(g3(q, n), g3(q + 31., n), g3(q + 57., n)) - .5, small = vec3(g3(q * 3.7, n), g3(q * 3.7 + 11., n), g3(q * 3.7 + 23., n)) - .5; n = normalize(n + (fold * 1.5 + small * .8) * mix(.35, 1., near)); c = m == 0u ? vec3(.72, .43, .12) : vec3(.55, .30, .10); metal = .9; rough = 26.; }   // pognieciona folia
        else if (m == 1u) { c = vec3(.46, .46, .45) * (.8 + .4 * grit(p.xy * 3. + p.z * 2.)); metal = .55; rough = 40.; vec2 g = abs(fract(p.xz * 1.6) - .5); c *= 1. - .35 * near * step(.485, max(g.x, g.y)); }
        else if (m == 2u) c = vec3(.030); else if (m == 3u) c = vec3(.62, .61, .58); else if (m == 4u) c = vec3(.40, .16, .13); else if (m == 5u) c = vec3(.17, .20, .32);   // pół wieku ultrafioletu wybieliło flagi
        else if (m == 7u) { vec2 g = fract(vec2(atan(p.z - .41, p.x) * 9., p.y * 24.)); if (near > .3 && min(g.x, g.y) > .34) discard; c = vec3(.26, .25, .24); } else { c = vec3(.25, .30, .36); metal = .8; rough = 200.; }
        float dust = smoothstep(.9, .05, p.z) * .55 * smoothstep(.2, .7, grit(p.xy * 5. + p.z * 3.)); if (U.world == 2) dust = max(dust, (.30 + .45 * smoothstep(.3, .95, n.z)) * smoothstep(.15, .6, grit(p.xy * 4. + p.z * 3.) * .7 + .25)); c = mix(c, U.world == 2 ? vec3(.24, .125, .068) : vec3(.105, .10, .092), dust); metal *= 1. - dust;
        vec3 r = reflect(-v, n); float ns = max(dot(n, U.sun), 0.), sh = ns > 0. ? sunShadow(vPos + n * .04) : 0., spec = pow(max(dot(r, U.sun), 0.), rough) * (rough + 2.) * .10, ground = smoothstep(.15, -.35, r.z) * smoothstep(-.02, .2, U.sun.z), fill = (.5 - .5 * n.z) * smoothstep(-.02, .3, U.sun.z);
        outDirect = vec4((c * ns * (1. - .75 * metal) / PI + mix(vec3(.04), c, metal) * spec * ns) * vSun * sh, 0); vec3 air = U.world == 2 ? vSky * (.55 + .45 * n.z) / PI : vec3(.0008); outAmb = vec4(c * (air + (U.world == 2 ? vec3(.030, .017, .010) : vec3(.050, .048, .045)) * fill), 1); outColor = vec4(c * metal * mix(U.world == 2 ? vSky / PI : vec3(0), vec3(.045, .043, .040), ground), 1); outDist = vec2(length(vPos), 1); return;   // od spodu świeci oświetlony pył, z góry nic, bo nie ma nieba
    }
    if (vId.x == 9u) {   // Syrenka: ciemny brąz, wytarty na wypukłościach, z zielonkawą patyną w zagłębieniach i zaciekami
        vec3 n = normalize(vNormal), v = normalize(-vPos), p = vIn; if (dot(n, v) < 0.) n = normalize(n - v * dot(n, v) * 1.02); float w = max(length(dFdx(vPos)), length(dFdy(vPos))), near = 1. - smoothstep(.004, .03, w), a = g3(p * 5. + 3., n), b = g3(p * 23. + 9., n), run = grit(vec2(dot(p.xy, vec2(9., 7.)), p.z * 1.1)), curve = clamp(length(fwidth(n)) / max(w, 1e-4) * .02, 0., 1.), worn = clamp(.75 * smoothstep(.35, .75, b * .4 + a * .3 + .35 * n.z) + .4 * curve, 0., 1.);
        vec3 c = mix(vec3(.022, .015, .011), vec3(.105, .056, .027), worn * worn); c = mix(c, vec3(.038, .062, .048), .45 * smoothstep(.50, .80, run * .6 + a * .4) * (1. - worn)); n = normalize(n + (vec3(b, g3(p * 23. + 31., n), g3(p * 23. + 57., n)) - .5) * .16 * near);
        vec3 r = reflect(-v, n); float F = .22 + .78 * pow(1. - max(dot(n, v), 0.), 5.), ns = dot(n, U.sun), shadow = ns > 0. ? sunShadow(vPos + n * .05) : 0., toSun = max(dot(r, U.sun), 0.), opp = smoothstep(.30, .05, r.z), night = nightLamps(vSun.g + vSky.g); vec3 street = vec3(.17, .165, .155) * (vSky + vSun * max(U.sun.z, 0.) * .6), heaven = vSky * mix(vec3(1.5, 1.3, 1.12), vec3(.62, .80, 1.02), clamp(r.z * 1.4, 0., 1.)), tint = mix(vec3(.55, .42, .30), vec3(1), .35);
        outDirect = vec4((c * max(ns, 0.) / PI + tint * F * (.55 * pow(toSun, 22.) + 1.6 * pow(toSun, 160.)) * .5) * vSun * shadow, 0); outAmb = vec4((c * vSky * (.55 + .45 * n.z) + mix(heaven, street, opp) * F * tint * .36) / PI, 1); outColor = vec4(c * vec3(1., .66, .36) * night * .02, 1); outDist = vec2(length(vPos), 1); return;
    }
    vec4 t = texture(skin, vec3(vUv, vId.x * 2u + min(vId.y, 1u))); vec3 n = normalize(vNormal), v = normalize(-vPos); if (dot(n, v) < 0.) n = normalize(n - v * dot(n, v) * 1.02); float paint = vId.y == 0u ? smoothstep(.55, .95, t.a) : 0., glass = vId.y == 2u ? 1. : vId.y == 0u ? smoothstep(.12, .36, t.a) * (1. - smoothstep(.50, .66, t.a)) : 0.;
    float shade = dot(t.rgb, vec3(.333)); vec3 c = mix(t.rgb * .8, PAINT[int(h1(s + 5u) * 9.99)] * smoothstep(.0, .80, shade) * 1.05, paint); c = mix(c, vec3(.014, .016, .017), glass); if (vId.y == 1u) c = t.rgb * .7;
    float gloss = mix(mix(.12, 1., paint), 1., glass), y = vIn.z, dust = grit(vIn.xy * 3.1 + vIn.z * 2. + r2 * 40.) * .6 + grit(vec2(vIn.x * 23., y * 27.)) * .4, low = smoothstep(.95, .15, y), d = clamp(U.grime * (.12 + .75 * r2 * r2) * (.05 + .10 * smoothstep(.6, 1., n.z) + .80 * low * smoothstep(.22, .75, dust + low * .3)), 0., .9) * (1. - .6 * glass); c = mix(c, vec3(.145, .118, .088), d); gloss *= 1. - d;
    if ((vId.z >> 31) == 0u) { float k = snowOn(n, dust * .3 - .1); c = mix(c, SNOW, k); gloss *= 1. - k; }   // zaparkowane auta przykrywa śnieg
    vec3 r = reflect(-v, n); float F = .04 + .96 * pow(1. - max(dot(n, v), 0.), 5.), ns = dot(n, U.sun), shadow = ns > 0. ? sunShadow(vPos + n * .06) : 0., opp = smoothstep(.34, .10, r.z), night = nightLamps(vSun.g + vSky.g); vec3 street = vec3(.17, .165, .155) * (vSky + vSun * max(U.sun.z, 0.) * .6), heaven = vSky * mix(vec3(1.5, 1.3, 1.12), vec3(.62, .80, 1.02), clamp(r.z * 1.4, 0., 1.));
    outDirect = vec4((c * max(ns, 0.) / PI + gloss * F * 5. * pow(max(dot(r, U.sun), 0.), 700.) * 4. + gloss * paint * .012 * pow(max(dot(r, U.sun), 0.), 24.)) * vSun * shadow, 0);
    outAmb = vec4(c * vSky * (.55 + .45 * n.z) / PI, 1); outColor = vec4(mix(heaven, street, opp) / PI * F * gloss * mix(.35, 1.1, smoothstep(.1, .7, y)) + c * vec3(1., .66, .36) * night * .012, 1); outDist = vec2(length(vPos), 1);
    if ((vId.z >> 31) == 1u && vIn.z > .45 && vIn.z < .95 && abs(vIn.y) > .42) {   // światła jadącego auta
        float front = smoothstep(1.72, 1.86, vIn.x), back = smoothstep(-1.80, -1.92, vIn.x), spot = smoothstep(.16, .06, abs(vIn.z - .70)) * smoothstep(.30, .12, abs(abs(vIn.y) - .64)); outColor.rgb += (vec3(1., .95, .85) * front * (.45 + 5. * night) * max(dot(n, v), 0.) + vec3(1., .03, .02) * back * (.10 + 1.3 * night)) * spot; }
}
