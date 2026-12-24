#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "buildings.glsl"
#include "facade.glsl"
#include "scan.glsl"
#include "oldtown.glsl"
#include "grime.glsl"
#include "fabric.glsl"
layout(location=0) in vec3 vPos; layout(location=1) in vec2 vUv; layout(location=2) flat in uint vKind; layout(location=3) flat in uint vSeed; layout(location=4) flat in vec4 vShape;
layout(location=5) flat in vec3 vSun; layout(location=6) flat in vec3 vSky; layout(location=7) flat in uint vBits; layout(location=8) in vec3 vIn; layout(location=9) in vec3 vFlat;   // vFlat: miejsce sprzed wygięcia, daje gładką normalną
layout(location=0) out vec4 outColor; layout(location=1) out vec2 outDist; layout(location=2) out vec4 outDirect;
layout(location=3) out vec4 outAmb;   // światło otoczenia osobno, bo mnoży je wynik promieni

layout(constant_id=0) const uint WHO = 10u;   // 0 i 1: miarki z prop.vert. Tylko one mają discard, bo sam jego zapis wyłącza wczesny test głębi i drożeje wszystko
float level() { return vKind >= 12u && vKind < 15u ? vUv.y : vKind == 3u ? vShape.x : vKind >= 5u ? 2. : vUv.y; }   // metry nad ulicą
void light(vec3 n, vec3 v, Surface s, float ao, float gloss) {
    if (U.sky1.x > .1 && n.z > .1) { float k = snowOn(n, grit(vUv * 1.7) * .3 - .15) * (1. - s.glass * .6); s.albedo = mix(s.albedo, SNOW, k); s.glass *= 1. - k; gloss *= 1. - k; }
    vec3 r = reflect(-v, normalize(n + vec3(s.tilt.x, s.tilt.x, s.tilt.y))); float ns = dot(n, U.sun), shadow = ns > 0. ? sunShadow(vPos + n * .25) * s.lit : 0., F = mix(.05, .22, step(38., vShape.x) * step(float(vKind), .5) * s.glass) + .95 * pow(1. - max(dot(n, v), 0.), 5.);
    // W szybie: niebo jaśniejsze ku horyzontowi i Słońcu, a nisko ciemna pierzeja z naprzeciwka.
    float az = atan(r.y, r.x) * 7., line = (.10 + .30 * h1(uint(int(floor(az)) + 40) + vSeed)) * (1. - smoothstep(10., 90., level())) * float(vKind == 0u || vKind == 3u || vKind == 7u || vKind == 8u || vKind >= 12u), opp = smoothstep(line + .02, line - .02, r.z), toSun = max(dot(r, U.sun), 0.);
    vec3 street = vec3(.17, .165, .155) * (vSky + vSun * max(U.sun.z, 0.) * .7), heaven = vSky * mix(vec3(1.45, 1.25, 1.08), vec3(.60, .78, 1.02), clamp(r.z * 1.4, 0., 1.)) + vSun * .035 * pow(toSun, 6.);
    if (s.glass > .01 && opp > .01) {   // w dole szyby odbija się druga strona ulicy: domy z oknami, witryny i ciemniejsza jezdnia, a nie jednolita szarość
        float a2 = az * .5, i = floor(a2), one = h1(uint(int(i) + 77) + vSeed), storey = r.z * 40. + one * 3., e = max(fwidth(storey), fwidth(a2) * 11.), fine = 1. - smoothstep(.25, .9, e); vec2 g = vec2(fract(fract(a2) * (7. + floor(one * 4.))), fract(storey));
        vec3 wall = mix(mix(vec3(1.55, 1.40, 1.15), vec3(1.20, .78, .62), step(.55, one)), vec3(.95, 1.0, 1.05), step(.82, one)); float win = step(.24, g.x) * step(g.x, .78) * step(.28, g.y) * step(g.y, .80) * step(0., r.z); wall *= mix(.66, mix(.80, .46, win), fine * .8); wall *= mix(.42, 1., smoothstep(-.10, .02, r.z)); wall *= 1. - .5 * smoothstep(.04, .0, min(fract(a2), 1. - fract(a2))) * fine; street *= wall;
    }
    vec3 mirror = mix(heaven, street, opp) / PI;
    outDirect = vec4((s.albedo * max(ns, 0.) / PI + s.glass * (F + .12) * 14. * smoothstep(.9985, .99995, dot(r, U.sun)) + gloss * (F + .02) * 2.5 * pow(toSun, 60.)) * vSun * shadow, 0);
    // Niebo jest jaśniejsze od strony Słońca, a ulica odbija ciepłe światło na dolne piętra i pod okapy.
    vec2 flat2 = U.sun.xy / max(length(U.sun.xy), .01); vec3 dome = vSky * (.55 + .45 * n.z) * (1. + .30 * dot(n.xy, flat2)), bounce = vSun * max(U.sun.z, 0.) * vec3(.105, .092, .074) * (1. - n.z) * .5 * (1. - .5 * smoothstep(10., 60., level()) * float(vKind == 0u || vKind == 3u));
    float rt = rtShare(length(vPos)); outAmb = vec4(s.albedo * mix(dome * mix(.42, 1., ao) * s.open + bounce * mix(1., s.open, .5) + vSky * .05, vSky * (.55 + .45 * n.z) * mix(.35, 1., s.open), rt) / PI, 1);
    outColor = vec4(mirror * (s.glass * (F + .05) * glassTint + gloss * F) + s.glow * .030, 1); outDist = vec2(length(vPos), 1);
    if (any(isnan(outColor)) || any(isinf(outColor)) || any(isnan(outDirect)) || any(isinf(outDirect)) || any(isnan(outAmb)) || any(isinf(outAmb))) { outColor = outDirect = vec4(0); outAmb = vec4(vSky * .1, 1); }   // wygięta ściana widziana dokładnie z kantu: jeden NaN rozlewał się poświatą na cały obraz
}
void main() {
    vec3 px = dFdx(vFlat), py = dFdy(vFlat), n = normalize(cross(px, py)), v = normalize(-vPos); if (dot(n, v) < 0.) n = -n;
    vec2 ux = dFdx(vUv), uy = dFdy(vUv); float dark = nightLamps(vSun.g + vSky.g), gloss = 0.; Surface s;
    if (WHO < 2u && vKind >= 100u) {   // wystające drobiazgi z prop.vert
        uint k = vKind - 100u; float r = h1(vSeed + 5u), w = max(length(px), length(py)); s.lit = s.open = 1.; s.tilt = vec2(0); s.glass = 0.; s.glow = vec3(0);
        if (k == 14u) { float bar = fract(vUv.x / .11), lace = (vSeed & 2u) == 2u ? step(abs(length(vec2(bar - .5, fract(vUv.y / .11) - .5)) - .38), .09) : 0.; if (w < .03 && bar > .22 && lace < .5) discard; if (w >= .03 && (uint(gl_FragCoord.x) + uint(gl_FragCoord.y)) % 3u != 0u) discard; s.albedo = joinery(.45 + .25 * r); }
        else if (k == 12u) { s.albedo = mix(vec3(.17, .175, .17), joinery(h1(vSeed + 8u)), step(.45, r)) * (.65 + .6 * grit(vUv * vec2(9., 2.3) + r * 50.)); s.albedo = mix(s.albedo, vec3(.17, .075, .035), .7 * smoothstep(.62, .80, grit(vUv * vec2(13., 3.1) + r * 80.))); gloss = .25; }
        else if (k == 15u) { float slat = step(.45, fract(vUv.y / .045)), fan = smoothstep(.0, .02, .20 - length(vUv - vec2(-.12, .28))); s.albedo = vec3(.52, .51, .47) * mix(1., .55, slat * fan * (1. - smoothstep(.01, .04, w))) * (.7 + .4 * grit(vUv * 5. + r * 30.)); }
        else { vec3 c[6] = vec3[](vec3(.50, .49, .46), vec3(.30, .16, .10), vec3(.12, .20, .28), vec3(.42, .36, .22), vec3(.16, .24, .14), vec3(.36, .37, .38)); s.albedo = c[int(r * 5.99)] * (.7 + .5 * grit(vIn.xz * 3.1 + r * 40.)); }
        if (k >= 16u) { vec3 I = vIn; float near = 1. - smoothstep(.004, .03, w);
            if (k == 16u) { Scan q = scan(S_BARK, vUv.yx, 1.1); s.albedo = q.col * 1.1; s.albedo = mix(s.albedo, vec3(.045, .070, .020) * (.6 + .9 * grit(I.xy * 37.)), smoothstep(.35, .75, grit(I.xy * 2.7 + r * 30.) * .7 + .45 * n.z)); n = normalize(n + vec3(q.n, 0.) * .7); }   // kora, a z wierzchu mech
            else if (k == 17u) { float ln = step(.45, fract(vUv.y * 13.)) * step(.08, vUv.x) * step(vUv.x, .92) * step(.12, vUv.y); s.albedo = mix(vec3(.50, .48, .43), joinery(r) * 1.3, step(.7, r)) * (1. - .35 * ln * near) * (.7 + .4 * grit(I.xy * 19.)); }
            else if (k == 18u) { s.glass = .8; s.albedo = r < .5 ? vec3(.02, .05, .025) : vec3(.05, .055, .055); }
            else if (k == 19u) { s.albedo = r < .7 ? vec3(.018, .019, .021) : vec3(.045, .075, .14); gloss = .55; n = normalize(n + (vec3(grit(I.xz * 17.), grit(I.yz * 17.), grit(I.xy * 17.)) - .5) * 1.1 * near); }
            else if (k == 20u) s.albedo = vec3(.27, .185, .11) * (.75 + .4 * grit(I.xz * 7.)) * mix(1., .8, step(.5, fract(vUv.x * 60.)) * near);
            else if (k == 21u && U.world != 0) { s.albedo = (U.world == 2 ? mix(vec3(.105, .080, .066), vec3(.22, .115, .062), smoothstep(-.1, .8, n.z) * .75) : U.world == 4 ? vec3(.34, .29, .16) : U.world == 5 ? vec3(.52, .56, .60) : U.world == 11 ? vec3(.46, .36, .28) : U.world == 12 ? vec3(.34, .335, .32) : U.world == 14 ? vec3(.10, .098, .095) : U.world == 16 ? vec3(.12, .11, .10) : U.world == 17 ? vec3(.34, .26, .17) : U.world == 20 ? vec3(.60, .55, .52) : U.world == 15 ? vec3(.80, .83, .86) : U.world == 10 ? mix(vec3(.085, .062, .045), vec3(.62, .62, .60), U.camp[0].w) : U.world == 6 ? vec3(.40, .39, .37) : U.world == 7 ? vec3(.24, .215, .185) : vec3(.125, .120, .110)) * (.7 + .5 * grit(I.xy * 3.1 + I.z * 2.)); n = normalize(n + (vec3(grit(I.xz * 6.), grit(I.yz * 6. + 9.), grit(I.xy * 6. + 4.)) - .5) * .5); s.glow += s.albedo * (U.world == 2 ? 0. : .012) * smoothstep(-.02, .2, U.sun.z) * (1. - n.z); }
            else if (k == 21u) { Scan q = scan(S_CONCRETE, I.xy + I.z, 1.3); s.albedo = vec3(.105, .100, .090) * q.rel * (.7 + .6 * grit(I.xy * 3.)); s.albedo = mix(s.albedo, vec3(.05, .072, .025), smoothstep(.35, .65, grit(I.xy * 2.1 + r * 9.) * .7 + .35 * n.z)); s.open = .45; }
            else if (k == 22u) s.albedo = mix(vec3(.21, .135, .075), vec3(.26, .24, .21), .5 * r) * (.6 + .6 * grit(vec2(I.x * 1.5, I.y * 31. + I.z * 31.) + r * 30.));
            else if (k == 23u) { s.albedo = mix(vec3(.36, .37, .35), joinery(r), .4) * (.8 + .3 * grit(vUv * 4.)); s.albedo *= 1. - .6 * near * step(abs(fract(vUv.x * 1.2) - .5), .008); float tag = smoothstep(.035, .015, abs(grit(vUv * 3.4 + r * 70.) - .5)) * step(.35, r) * step(.35, vUv.y); s.albedo = mix(s.albedo, h1(vSeed + 9u) < .5 ? vec3(.02) : vec3(.30, .03, .05), tag * .85); }
            else if (k == 24u) { vec2 g = vUv / vec2(1.25, 1.75); vec2 c = floor(g); uint pk = vSeed + uint(int(c.x) + 9) * 97u + uint(int(c.y) + 9) * 13u; g = fract(g); vec3 a = joinery(h1(pk)) * 1.5, b = joinery(h1(pk + 1u)) * 1.7; float cut = step(length(g - vec2(.5, .62)), .18 + .16 * h1(pk + 2u)), txt = step(.5, fract(g.y * 26.)) * step(g.y, .28) * step(.12, g.x) * step(g.x, .4 + .5 * h1(pk + uint(int(g.y * 26.)) + 5u)); s.albedo = mix(a, b, clamp(cut + txt * near + step(.88, g.y), 0., 1.)); s.albedo = mix(s.albedo, vec3(.42, .40, .36), step(.62, grit(vUv * 3.1 + r * 50.)) * .8); s.glow += s.albedo * dark * .25; }
            else if (k == 25u) { float R = length(vUv), tri = max(abs(vUv.x) * .87 + vUv.y * .5, -vUv.y); if (r < .55) { if (R > 1.) discard; s.albedo = R > .78 ? vec3(.40, .02, .02) : r < .2 ? vec3(.03, .09, .34) : vec3(.58); if (r > .2 && r < .4) s.albedo = mix(s.albedo, vec3(.40, .02, .02), step(abs(vUv.x + vUv.y), .16) * step(R, .78)); else if (r >= .4 && abs(vUv.x) < .38 && abs(vUv.y) < .28 && fract(vUv.x * 2.6 + .5) > .25) s.albedo = vec3(.02); } else if (r < .8) { if (tri > .55) discard; s.albedo = tri > .43 ? vec3(.40, .02, .02) : vec3(.55, .42, .03); if (abs(vUv.x) < .06 && abs(vUv.y) < .25) s.albedo = vec3(.02); } else { s.albedo = vec3(.03, .10, .36); if (abs(abs(vUv.x) - .22) < .06 && abs(vUv.y) < .55) s.albedo = vec3(.58); } if (dot(n, v) < 0.) s.albedo = vec3(.3); }
            else if (k == 26u) { s.albedo = vec3(.022); bool walk = vUv.y > 3.5; float y = walk ? vUv.y - 4. : vUv.y, id = floor(y), R = length(vec2(vUv.x, (fract(y) - .5) * 2.)), t = fract(U.wind / 38. + r); bool go = walk ? t > .55 : t < .45; float on2 = walk ? (go ? 0. : 1.) : (t < .45 ? 0. : t < .52 ? 1. : 2.); vec3 c2 = id == 0. ? vec3(.08, 1., .45) : id == 1. && !walk ? vec3(1., .55, .05) : vec3(1., .05, .03); float disc = smoothstep(.80, .72, R); s.albedo = mix(s.albedo, c2 * .05, disc); if (id == on2) s.glow = c2 * disc * (1.4 + 5. * dark); }
            else if (k == 27u) s.albedo = mix(vec3(.50, .11, .02), vec3(.58), step(.5, fract(vUv.y / .24)) * step(.06, vUv.y));
        }
        if (U.world == 0) if (k == 16u || k == 21u || (k == 22u && vShape.y < 1.)) { s.open = .20; s.albedo *= .7; gloss = 0.; }   // pod koronami nieba prawie nie widać
        s.albedo = mix(s.albedo, SOOT + s.albedo * .4, clamp(U.grime * .4 * grit(vIn.xz * vec2(7., 1.7) + r * 20.), 0., .7)); s.glow += U.world == 0 ? s.albedo * vec3(1., .66, .36) * dark * .03 : vec3(0); light(n, v, s, .8, gloss); return;
    }
    if (WHO >= 2u && vKind >= 12u) {   // Starówka: kamienice i pomniki według zdjęć
        float w = max(max(length(px), length(py)), 1e-4), ao = 1., street = vPos.z + U.h - vShape.w; vec3 along = normalize(vec3(-n.y, n.x, 1e-6));
        if (vKind == 15u && ((vSeed >> 16) & 15u) == 12u) {   // wnętrze tunelu: promień trafia w ścianę, strop albo jezdnię za płaską zasłoną
            vec3 t = normalize(vec3(-n.y, n.x, 1e-6)); if (dot(vec2(ux.x, uy.x), vec2(dot(px, t), dot(py, t))) < 0.) t = -t;
            vec3 d = vec3(-dot(v, t), -v.z, max(dot(v, n), 1e-3)), o = vec3(vUv.x, street, 0.); vec2 k = vec2(((d.x > 0. ? 8. : -8.) - o.x) / (abs(d.x) < 1e-5 ? 1e-5 : d.x), ((d.y > 0. ? 5.6 : 0.) - o.y) / (abs(d.y) < 1e-5 ? 1e-5 : d.y)); k = max(k, vec2(0)); float e = min(min(k.x, k.y), 190. / d.z), z = d.z * e; vec3 q = o + d * e; float far = w * (1. + z / max(length(vPos), 1.)), fine = 1. - smoothstep(.15, 1.2, far / max(d.z, .05));
            vec3 a; float lamp = 0.; if (z > 189.) a = vec3(2.6); else if (k.x < k.y) { a = vec3(.40, .38, .33) * (.8 + .3 * grit(vec2(z * .4, q.y * 1.3))); a *= mix(1., .72, fine * (1. - step(.06, fract(z / 3.)))); a *= mix(.5, 1., smoothstep(.2, 1.6, q.y)); }
            else if (d.y > 0.) { a = vec3(.24); lamp = smoothstep(.45, .30, abs(abs(q.x) - 4.2)) * mix(.45, step(fract(z / 7.), .5), fine); } else { a = vec3(.075) * (.8 + .4 * grit(q.xz)); a = mix(a, vec3(.42), smoothstep(.12, .08, abs(q.x)) * mix(.5, step(fract(z / 6.), .6), fine)); }
            float day = z > 189. ? 1. : exp(-z / 9.) + .5 * exp(-(190. - z) / 9.); s.albedo = vec3(0); s.glass = 0.; s.tilt = vec2(0); s.lit = s.open = 1.; s.glow = a * vSky * (day * .55 + .035) / (PI * .030) + a * vec3(1., .78, .48) * (.55 + .45 * cos(z * .8976) * fine) * (.5 + dark) + lamp * vec3(1., .80, .50) * (3. + dot(vSky, vec3(4.)));
            light(n, v, s, 1., 0.); return;
        }
        if (vKind == 15u) { s = oldSolid(vUv, vSeed, w, dark, gloss); uint what = (vSeed >> 16) & 15u; vec2 m = vec2(dot(vPos - vec3(0, 0, 0), along), street); m.x = vUv.x;
            vec3 lx = dFdx(vIn), ly = dFdy(vIn), ln = normalize(cross(lx, ly)); if (what == 0u || what == 3u || what == 4u || what == 5u || what == 6u) {   // wzór w osiach bryły; bump przenosimy do osi kamery tym samym obrotem
                vec3 face = cross(px, py); if (dot(face, n) < 0.) ln = -ln; if (dot(ln, vec3(0, 0, 1)) * n.z < 0.) ln = -ln; vec3 bump; s.albedo = stuff(what, unpack15(vSeed), vIn, ln, vBits, w, bump, gloss); vec3 O = U.oldAxis, Q = cross(vec3(0, 0, 1), O); bump -= ln * dot(bump, ln); n = normalize(n - ((O * .755 - Q * .656) * bump.x + (O * .656 + Q * .755) * bump.y + vec3(0, 0, bump.z)));   // oldAxis to (0.755, 0.656) w osiach miasta
            }
            if (what == 4u) { if (dot(n, U.sun) < 0.) s.glow += s.albedo * vSun * .10;   // płótno prześwituje pod słońce
            } else if (what == 10u) {   // żywopłot: listki o własnym pochyleniu i ciemne prześwity zamiast gładkiej bryły
                vec2 q = vec2(vUv.x, street) * 62.; q += 3.2 * vec2(grit(q * .23), grit(q * .29 + 9.)); vec2 i = floor(q), f2 = fract(q) - .5; uint l = uint(int(i.x) + 9000) * 7919u + uint(int(i.y) + 9000) * 104729u; float a = h1(l) * 6.28, fine = 1. - smoothstep(.008, .03, w), leaf = smoothstep(.62, .25, length(f2 * vec2(1., 1.25)));
                n = normalize(n + (along * cos(a) + vec3(0, 0, sin(a))) * .75 * fine); s.albedo = mix(s.albedo * .8, vec3(.046, .074, .026) * mix(.45, 1.5, h1(l + 3u)) * mix(.35, 1., leaf) * mix(.55, 1.25, grit(q * .12)), fine); gloss = .12 * fine;
            } else if (what < 3u || what == 6u || what == 11u) { float g0 = 0.; if (abs(n.z) < .6) { vec3 dirty = s.albedo; wallGrime(dirty, m, street, street + 2.2, w, (vSeed & 1020u) | 2u, g0); s.albedo = mix(s.albedo, dirty, .5); if (what != 6u) { vec2 k = plaster(m, w); n = normalize(n - along * k.x * .2 - vec3(0, 0, k.y * .2)); } } else s.albedo = mix(s.albedo, SOOT + s.albedo * .45, clamp(U.grime * .55 * smoothstep(.45, .8, grit(vIn.xy * 1.9 + float(vBits & 63u))), 0., .7)); gloss += g0; } }
        else {
            vec3 t = normalize(vec3(-n.y, n.x, 1e-6)); if (dot(vec2(ux.x, uy.x), vec2(dot(px, t), dot(py, t))) < 0.) t = -t;
            s = oldFacade(vUv, vShape.z, vShape.x, vSeed, vBits, vKind == 12u ? 0 : vKind == 13u ? 1 : 2, dark, Look(vec3(-dot(v, t), dot(v, n), -v.z), vec3(dot(U.sun, t), dot(U.sun, n), U.sun.z), 1., vShape.y), w); ao = smoothstep(-4., 12., level());
            float solid2 = 1. - s.glass, g0 = 0.; vec3 dirty = s.albedo; wallGrime(dirty, vUv, vUv.y, vShape.x, w, vSeed ^ vBits, g0); s.albedo = mix(s.albedo, dirty, solid2); gloss += g0 * solid2;
            vec2 k = plaster(vUv, w) * solid2; Scan q = scan(S_PLASTER, vUv + float(vBits & 63u) * 3.7, 2.6); s.albedo *= mix(vec3(1), q.rel, .62 * solid2); k = k * .5 + vec2(-q.n.x, -q.n.y) * .85 * solid2; n = normalize(n - t * k.x - vec3(0, 0, k.y));   // tynk ze skanu: rysy, przebarwienia, zacieki
        }
        s.glow += s.albedo * (1. - s.glass) * vec3(1., .66, .36) * dark * (.10 * exp(-max(level(), 0.) / 7.) + .010); light(n, v, s, ao, gloss); return;
    }
    if (vKind == 0u || vKind == 3u) {
        vec2 uv = vUv; if (vKind == 3u) { uv = vec2(vUv.x * 3., max(vPos.z + U.h - vShape.w, vShape.x + .02)); ux.x *= 3.; uy.x *= 3.; }   // szczyt: trzy pola, okno strychu w środkowym
        vec3 t = normalize(vec3(-n.y, n.x, 0.)); float a = dot(px, t), b = dot(py, t), k = (ux.x * a + uy.x * b) / max(a * a + b * b, 1e-12); if (k < 0.) { t = -t; k = -k; flipText = true; }   // okna rosną wzdłuż t
        s = facade(uv, vShape.x > 0. ? vShape.x : 3., vShape.z, vSeed, dark, Look(vec3(-dot(v, t), dot(v, n), -v.z), vec3(dot(U.sun, t), dot(U.sun, n), U.sun.z), clamp(round(k * 256.) / 256., .05, 2.), vShape.y));
        float w = max(max(length(px), length(py)), 1e-4), solid2 = 1. - s.glass, g0 = 0.; if (vShape.x < 75.) { vec2 m = vec2(uv.x * 3.2, uv.y); vec3 dirty = s.albedo; wallGrime(dirty, m, uv.y, max(vShape.x, 3.), w, vSeed, g0); s.albedo = mix(s.albedo, dirty, solid2); gloss += g0 * solid2; vec2 r = plaster(m, w) * solid2; Scan q = scan(S_PLASTER, m + float(vSeed & 63u) * 3.7, 3.1); s.albedo *= mix(vec3(1), q.rel, .70 * solid2); r = r * .5 - q.n * .75 * solid2; n = normalize(n - t * r.x - vec3(0, 0, r.y)); }
    }
    else if (vKind == 4u) {   // dachy całego kwartału: w każdej działce inny, w środku podwórze
        vec2 c = floor(vUv / 19.); uint k = vSeed + uint(int(c.x) + 9) * 31u + uint(int(c.y) + 9) * 1009u; float w = max(fwidth(vUv.x), fwidth(vUv.y)), r = h1(k); s.lit = s.open = 1.; s.tilt = vec2(0);
        vec3 tile = r < .26 ? vec3(.25, .105, .065) : r < .75 ? vec3(.15, .145, .14) : vec3(.29, .28, .26); s.albedo = mix(tile, vec3(.150, .150, .143), smoothstep(8., 30., w)); s.glass = 0.; s.glow = vec3(1., .66, .36) * dark * .020;   // średnio tyle dają z góry ulice i okna
    }
    else if (vKind >= 5u) {   // miarki z prop.vert
        s.lit = s.open = 1.; s.tilt = vec2(0); s.glass = 0.; s.glow = vec3(0); float r = h1(vSeed + 5u), r2 = h1(vSeed + 6u), w = max(length(px), length(py));
        if (vKind == 5u) s.albedo = bricks(vUv, r < .6 ? vec3(.30, .14, .095) : vec3(.42, .39, .34), w) * (.75 + .4 * grit(vUv * 3.));
        else if (vKind == 6u) s.albedo = vec3(.36, .355, .34) * (1. - .45 * band(fract(vUv.x * 9.), .0, .35, w * 9.) * (1. - smoothstep(.05, .15, w)));
        else if (vKind == 7u) {   // lakier; uv: długość i wysokość w metrach, od 10 w górę: powierzchnie poprzeczne
            vec3 paint[8] = vec3[](vec3(.56), vec3(.028), vec3(.20, .205, .21), vec3(.36, .37, .38), vec3(.20, .022, .020), vec3(.030, .050, .110), vec3(.42, .40, .36), vec3(.09, .095, .10)); s.albedo = paint[int(r * 7.99)]; gloss = .9; vec2 q = vUv;
            if (q.y < 9.) {
                float arch = min(length(q - vec2(-1.33, .33)), length(q - vec2(1.36, .33))), seam = min(min(abs(q.x + 1.0), abs(q.x + .05)), abs(q.x - .95)); s.albedo = mix(s.albedo, vec3(.012), smoothstep(.40 + w, .40 - w, arch)); s.albedo *= mix(1., .35, smoothstep(.012 + w, .012, seam) * (1. - smoothstep(.01, .04, w)));
                s.albedo = mix(s.albedo, vec3(.03), smoothstep(.40 + w, .40 - w, q.y)); n = normalize(n + vec3(0, 0, (q.y - .66) * 1.1)); if (q.y > .62 && q.y < .78) { if (q.x < -1.95) s.albedo = vec3(.32, .01, .01); if (q.x > 1.80) s.albedo = vec3(.60); }
            } else {
                float y = abs(q.y - 11.); if (q.x > 1.97 && q.x < 2.09 && y > .58) s.albedo = vec3(.62); if (q.x < -2.118 && y > .62) { s.albedo = vec3(.34, .012, .01); } if (((q.x > 2.112 && q.x < 2.128) || (q.x < -2.092 && q.x > -2.112)) && y < .30) s.albedo = vec3(.45);   // światła i tablica
            }
        }
        if (vKind == 7u) {   // auto: kurz wszędzie, błoto przy progach i za kołami; każde brudne inaczej
            float y = vPos.z + U.h - vShape.w, own = .35 + .9 * r2, f = grit(vec2(vUv.x * 5., y * 9.) + r * 40.) * .6 + grit(vec2(vUv.x * 27., y * 31.)) * .4, back = min(abs(vUv.x + 1.95), abs(vUv.x - .80)), low = smoothstep(.95, .32, y) + .5 * smoothstep(.40, .0, back) * smoothstep(1., .4, y);
            float d = clamp(U.grime * own * (.10 + .85 * low * smoothstep(.20, .75, f + low * .30)), 0., .9); s.albedo = mix(s.albedo, vec3(.150, .122, .090), d); gloss *= 1. - d; }
        else if (vKind == 8u) { float post = vUv.y < 9. ? min(abs(vUv.x + .38), 1.) : 1.; s.glass = smoothstep(.035, .035 + w, post); s.albedo = vec3(.016); float d = clamp(U.grime * r2 * .30 * smoothstep(.1, .9, .6 * grit(vUv * vec2(1.3, 2.) + r * 30.) + .4 * grit(vUv * 23.)), 0., .6); s.albedo = mix(s.albedo, vec3(.16, .14, .11), d); s.glass *= 1. - d; }
        else if (vKind == 9u) s.albedo = length(vUv) < .62 ? vec3(.30) : vec3(.03);
        else if (vKind == 10u) s.albedo = vec3(.10, .11, .11);
        else { s.albedo = vec3(.55); s.glow = vec3(1., .72, .42) * dark * 2.6; }
    }
    else {
        float det = ux.x * uy.y - ux.y * uy.x, bump; vec2 g = abs(det) > 1e-14 ? vec2(px.z * uy.y - py.z * ux.y, py.z * ux.x - px.z * uy.x) / det : vec2(0); if (length(g) > 6.) g = vec2(0);
        s = roof(vUv, -g, vKind == 2u, vSeed, max(length(px), length(py)) * .7 + 1e-4, bump);
        if (vKind == 2u && s.glass < .5) { vec2 down = length(g) > .05 ? -normalize(g) : vec2(0, 1), at2 = vec2(dot(vUv, vec2(-down.y, down.x)), dot(vUv, down) * sqrt(1. + dot(g, g))); Scan q = scan(S_ROOF, at2 + float(vSeed & 31u), 2.4); if (s.albedo.r > s.albedo.b * 1.5) s.albedo = q.col * mix(vec3(1.30, .80, .62), vec3(1.05, .95, .90), h1(vSeed + 77u)) * (.70 + .45 * h1(vSeed + 78u)); else s.albedo *= q.rel; vec3 D = normalize(vec3(down, 0.)); n = normalize(n + (vec3(-D.y, D.x, 0.) * q.n.x - D * q.n.y) * .9); bump = 0.; }   // dachówka ze skanu, ułożona wzdłuż spadku
        float w = max(length(px), length(py)), sooty = smoothstep(.45, .85, grit(vUv * .37 + 11.) * .6 + grit(vUv * 1.9) * .4); s.albedo = mix(s.albedo, SOOT + s.albedo * .40, clamp(U.grime * .55 * sooty, 0., .8)); s.albedo *= 1. - .22 * U.wet * (1. - s.glass); gloss += .20 * U.wet * (1. - s.glass) * (1. - smoothstep(.1, .5, w));
        if (bump != 0.) { vec3 d = normalize(vec3(n.xy, 1e-5)); n = normalize(n + vec3(-d.y, d.x, 0.) * bump); }
    }
    if (vKind >= 5u) { s.glow += s.albedo * vec3(1., .66, .36) * dark * .05; light(n, v, s, .8, gloss); return; }
    // Blask ulicy na dolnych piętrach i słaba łuna miasta wyżej.
    s.glow += s.albedo * (1. - s.glass) * vec3(1., .66, .36) * dark * (vKind == 0u || vKind == 3u ? .085 * exp(-max(level(), 0.) / 7.) + .012 : .009);
    light(n, v, s, vKind == 0u || vKind == 3u ? smoothstep(-4., 14., level()) : 1., gloss);
}
