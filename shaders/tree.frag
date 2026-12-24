#version 460
#extension GL_GOOGLE_include_directive : require
// Liście, igły i kora rysowane wzorem; krawędzie wygładza pokrycie próbek (alpha to coverage).
#include "common.glsl"
layout(constant_id=0) const uint LOD = 0u;
layout(constant_id=1) const uint SHADOW = 0u;
layout(location=0) in vec3 vPos; layout(location=1) in vec3 vNormal; layout(location=2) in vec2 vUv; layout(location=3) in float vAo;
layout(location=4) flat in vec3 vAlbedo; layout(location=5) flat in vec3 vSun; layout(location=6) flat in vec3 vSky; layout(location=7) flat in uint vKind; layout(location=8) flat in float vCard; layout(location=9) flat in uint vKindOf;
layout(location=0) out vec4 outColor; layout(location=1) out vec2 outDist; layout(location=2) out vec4 outDirect;
layout(location=3) out vec4 outAmb;   // światło otoczenia osobno, bo mnoży je wynik promieni
#include "scan.glsl"
float vn(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f); return mix(mix(fract(sin(dot(i, vec2(127.1, 311.7))) * 43758.5453), fract(sin(dot(i + vec2(1, 0), vec2(127.1, 311.7))) * 43758.5453), f.x), mix(fract(sin(dot(i + vec2(0, 1), vec2(127.1, 311.7))) * 43758.5453), fract(sin(dot(i + 1., vec2(127.1, 311.7))) * 43758.5453), f.x), f.y); }
float h2(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }

// Kępka listków o danej liczbie na kartę: przykrycie, odcień i przechył listka na wierzchu.
float leaves(float LEAVES, float unit, out float tone, out float one, out vec3 tilt) {
    vec2 g = vUv * LEAVES, i = floor(g); float best = -1.; tone = 1.; one = 0.; tilt = vec3(0);
    for (int y = 0; y < 2; y++) for (int x = 0; x < 2; x++) {
        vec2 c = i + vec2(x, y) - step(fract(g), vec2(.5)), o = c + .5 + .6 * (vec2(h2(c + vCard * 99.), h2(c.yx + vCard * 31. + 7.3)) - .5); float rag = .80 + .20 * h2(c + 5.1); if (length(o / LEAVES) > rag) continue;
        float a = h2(c + 3.1) * 6.28; vec2 d = g - o; d = vec2(d.x * cos(a) + d.y * sin(a), -d.x * sin(a) + d.y * cos(a)); float e = 1. - length(d * vec2(1.25, 2.1 + 1.1 * d.x)); if (e > best) { best = e; one = h2(c + 9.7); tilt = vec3(h2(c + 1.7), h2(c + 2.9), h2(c + 4.3)) - .5; tone = .72 + .50 * one + .10 * smoothstep(.10, .0, abs(d.y)); }
    }
    return clamp(best / max(LEAVES * unit, .02) + .5, 0., 1.);
}
// Gałązka z liśćmi po obu stronach: każdy ma ogonek, nerw i kształt swojego gatunku. uv: x -1..1, y 0..1 wzdłuż gałązki.
float twig(float unit, out float tone, out float one, out vec3 tilt) {
    const float MANY[8] = float[](8., 8., 11., 1., 1., 6., 14., 7.), WIDE[8] = float[](.29, .33, .29, 1., 1., .24, .17, .30); float n = MANY[vKindOf], wide = WIDE[vKindOf], best = -9.; tone = 1.; one = 0.; tilt = vec3(0); vec2 q = vec2(abs(vUv.x) * .42, vUv.y); float s = vUv.x > 0. ? 1. : 0., row = q.y * n - s * .5;
    for (int k = -3; k < 2; k++) {
        float i = floor(row) + float(k); bool top = i >= n - 1.; if (i < 0. || i > n) continue; float h = h2(vec2(i + 17. * s, vCard * 91.)), y = top ? .84 : (i + .5 + s * .5) / n * .82, len = 2.05 / n * (1. - .30 * y) * (.80 + .40 * h), a = top ? .12 : .85 + .45 * h; vec2 ax = vec2(sin(a), cos(a)), d = q - vec2(0., y); if (top) len = min(len, .98 - y);
        float u = dot(d, ax) / len, w = (d.x * ax.y - d.y * ax.x) / len; if (u < 0. || u > 1.) continue; float body = clamp((u - .12) / .88, 0., 1.), edge = wide * pow(sin(PI * pow(body, .72)), .8);
        if (vKindOf == 0u) edge *= .76 + .24 * cos(body * 20.); if (vKindOf == 2u) edge *= .94 + .06 * cos(body * 60.); edge = max(edge, .018); float e = (edge - abs(w)) * len; if (e > best) { best = e; one = h; tone = .56 + .74 * h + .22 * smoothstep(.02, .0, abs(w)) - .10 * smoothstep(.35, .5, abs(fract(body * 6. - abs(w) * 4.) - .5)); tilt = vec3(h - .5, sign(w) * .35, h2(vec2(i, vCard * 13.)) - .5); }
    }
    float stem = q.y < .84 ? .006 - q.x : -1.; if (stem > best) { best = stem; tone = .55; } return clamp(best / max(unit, .002) + .5, 0., 1.);
}
void main() {
    float alpha = 1., tone = 1., gloss = 0.; vec3 tint = vec3(1), tilt = vec3(0);
    if (vKind == 0u || vKind == 5u) {          // 5: krzaczek w donicy, na małej karcie mieści się mniej listków
        // kępka listków. Gdy listek byłby mniejszy niż parę pikseli, rysujemy rzadsze i większe
        // Wielkość zmienia się przez zmieszanie dwóch sąsiednich, bo skok z jednej na drugą było widać jako mrugnięcie całej kępki.
        float base = vKind == 5u ? (LOD == 0u ? 3.2 : 9.) : LOD == 0u ? 8.5 : 13., unit = max(fwidth(vUv.x) + fwidth(vUv.y), 1e-4), lv = clamp(log2(base * unit / .30) + vCard * .6, 0., 2.), k = floor(min(lv, 1.99)), f = smoothstep(.25, .75, lv - k), one, one2, tone2; vec3 tilt2;
        float LEAVES = base * exp2(-lv), soft = max(LEAVES * unit, .02);
        alpha = leaves(base * exp2(-k), unit, tone, one, tilt); if (f > 0.) { float b = leaves(base * exp2(-k - 1.), unit, tone2, one2, tilt2); alpha = mix(alpha, b, f); tone = mix(tone, tone2, f); one = mix(one, one2, f); tilt = mix(tilt, tilt2, f); }
        // Listki drobniejsze niż piksel stają się równą, półprzejrzystą plamą o tym samym średnim kryciu.
        float blur = smoothstep(.55, 1.5, soft); alpha = mix(alpha, smoothstep(1., .55, length(vUv)) * .80, blur); tone = mix(tone, .97, blur); tint = mix(vec3(1), vec3(1.30, 1.12, .62), smoothstep(.72, 1., one) * (1. - blur)); gloss = 1. - blur; tilt *= 1.1 * (1. - blur);
    } else if (vKind == 6u) {
        float unit = max(length(vec2(dFdx(vUv.x), dFdy(vUv.x))) * .42, length(vec2(dFdx(vUv.y), dFdy(vUv.y)))), one, blur = smoothstep(.035, .13, unit); alpha = twig(unit, tone, one, tilt);
        alpha = mix(alpha, clamp((.36 - .20 * abs(vUv.y - .5) - abs(vUv.x) * .42) / .16, 0., 1.) * (vKindOf == 7u ? .92 : .70), blur); tone = mix(tone, .98, blur); tint = mix(vec3(1), vec3(1.30, 1.12, .62), smoothstep(.80, 1., one) * (1. - blur)); gloss = 1. - blur; tilt *= .9 * (1. - blur);
    } else if (vKind == 7u) {   // bezlistna gałązka: pęd i naprzemienne boczne pędy; dalej niż parę metrów równa, rzadka mgiełka gałęzi
        vec2 q = vec2(vUv.x * .5, vUv.y * .5 + .5); float unit = max(length(vPos) * 2. * U.ty / float(U.res.y) * .75, 1e-4), best = 9.; q.x += .05 * sin(q.y * 7. + vCard * 40.); best = abs(q.x) / (1.6 - q.y); float s = q.x > 0. ? 1. : 0., row = q.y * 6. - s * .5 - vCard;
        for (int k = -2; k < 1; k++) { float i = floor(row) + float(k), y0 = (i + .5 + s * .5 + vCard) / 6., h = h2(vec2(i + 9. * s, vCard * 71.)), a = .55 + .45 * h, len = (.16 + .30 * h) * (1.15 - y0); vec2 e = vec2(sin(a), cos(a)), p = vec2(abs(q.x), q.y - y0); float u = clamp(dot(p, e), 0., len); if (y0 > 0. && y0 < .95) best = min(best, length(p - e * u) / (1.1 - .7 * u / len)); }
        float w = max(.012, unit * .62), blur = smoothstep(.07, .20, unit); alpha = clamp((w - best) / unit + .5, 0., 1.); alpha = mix(alpha, step(.60, h2(floor(vUv * 5.) + vCard * 77.)) * step(length(vUv), .95), blur); tone = .8 + .4 * h2(vec2(vCard, 3.));
    } else if (vKind == 1u) {   // gałąź świerka: z osi wychodzą skośne gałązki obrośnięte igłami. Z dala gałązek jest mniej, za to są grubsze
        float along = vUv.y * .5 + .5, x = abs(vUv.x), wide = (1. - along * .80) * smoothstep(-.02, .12, along), soft = max(fwidth(vUv.x) + fwidth(vUv.y), .003), lv = clamp(log2(soft * 34.), 0., 2.), K1 = 15. * exp2(-floor(lv)), mixK = smoothstep(.2, .8, fract(lv)); float cov = 0., mid2 = 0.;
        for (int i = 0; i < 2; i++) {
            float K2 = i == 0 ? K1 : K1 * .5, w1 = i == 0 ? 1. - mixK : mixK; if (w1 <= 0.) continue; float g = along * K2 - x * K2 * .34 + vCard * 5., id = floor(g), f = abs(fract(g) - .5) * 2., one = h2(vec2(id, vCard * 91. + sign(vUv.x) * 3.)), tip = wide * (.62 + .50 * one);
            float comb = abs(fract((along * 2.6 + x * 1.9) * K2 * 2.2 + one) - .5) * 2., body = .70 - .45 * comb * (1. - smoothstep(.010, .035, soft)) - .35 * smoothstep(tip * .55, tip, x); cov += w1 * min(clamp((body - f) / max(soft * K2 * 1.3, .10) + .5, 0., 1.), clamp((tip - x) / max(soft, .03) + .5, 0., 1.)); mid2 += w1 * (1. - f);
        }
        cov = mix(cov, smoothstep(wide * 1.15, wide * .25, x) * .92, smoothstep(.05, .16, soft)); float axis = clamp((.045 - x) / max(soft, .02) + .5, 0., 1.) * step(along, .96); alpha = max(cov, axis); tone = .72 + .75 * mix(mid2, .5, smoothstep(.05, .16, soft)) + .42 * along; tint = mix(vec3(1), vec3(1.40, 1.35, .80), smoothstep(.75, 1., along + .35 * x) * .8); if (axis > cov) tint = vec3(1.5, .95, .7); tilt = vec3(vUv.x * .4, 0, mid2 - .5) * .7;
    } else if (vKind == 2u && vAlbedo.g < .3) { Scan q = scan(vKindOf == 4u || vKindOf == 3u ? S_PINE : S_BARK, vUv * vec2(.70, 1.) * .9, 1.3); tint = mix(vec3(.62), q.rel * .72, .75); tilt = vec3(q.n * .9, 0); }
    else if (vKind == 2u) { float f = vn(vec2(vUv.x * 5., vUv.y * 1.6)) * .6 + vn(vec2(vUv.x * 13., vUv.y * 4.)) * .4; tone = vAlbedo.g > .3 ? mix(1., .25, smoothstep(.68, .74, vn(vec2(vUv.x * 1.3, vUv.y * 7.)))) : .45 + 1.1 * f; }
    else if (vKind == 4u) tone = .72 + .56 * vn(vUv);
    else {   // daleka korona: wypukłości konarów i postrzępiony brzeg zamiast gładkiej bryły
        float a = vn(vUv * 1.3), b = vn(vUv * 3.4 + 9.), c = vn(vUv * 8. + 3.); tone = .30 + .75 * a + .55 * b + .20 * c; tilt = vec3(a - .5, b - .5, .7 * (a + b - 1.)) * 1.5;
        if (vCard > .5) { float tier = fract(vUv.y * 1.9 + .25 * a); tone *= .55 + .75 * (1. - tier); b = mix(b, tier, .7); }   // świerk: piętra gałęzi
        if (vCard < .5 && U.sky2.y < 1.) alpha = mix(smoothstep(.62, .40, b * .5 + c * .5), 1., U.sky2.y);   // goła korona to siatka gałęzi, przez którą widać niebo
        if (LOD == 2u) { float rim = abs(dot(normalize(vNormal), normalize(vPos))); alpha *= smoothstep(.0, .22, rim - .55 * (b * .6 + c * .4) + .10); }
    }
    if (SHADOW == 1u) { if (alpha < .5) discard; outColor = vec4(0); outDist = vec2(0); outDirect = outAmb = vec4(0); return; }
    if (vKind < 2u || vKind == 5u || vKind == 6u || vKind == 7u) {   // Karta widziana z kantu to kreska, która zapala się i gaśnie, a tuż przed okiem wielka płachta: obie znikają płynnie.
        vec3 flat3 = normalize(cross(dFdx(vPos), dFdy(vPos))); alpha *= smoothstep(.0, vKind == 1u ? .10 : vKind == 6u ? .12 : .28, abs(dot(flat3, normalize(vPos)))) * (vKind == 5u || vKindOf == 7u ? 1. : smoothstep(.3, 1.2, length(vPos)));
    }
    if (alpha < .1) discard;
    vec3 n = normalize(normalize(vNormal) + tilt), v = normalize(-vPos), albedo = vAlbedo * tone * tint; if (vKind != 2u && vKind != 7u) albedo = mix(albedo, vec3(dot(albedo, vec3(.3, .6, .1))), .20) * vec3(.96, .92, 1.); albedo = mix(albedo, SNOW, snowOn(n, vKind == 1u ? tone * .5 - .15 : vKind == 2u ? -.1 : 0.) * (vKind == 1u ? .85 : vKind == 2u ? .6 : .55));   // świeża zieleń z wzoru jest dla oka zbyt limonkowa
    float wrap = vKind == 2u ? 0. : .30, lit = clamp((dot(n, U.sun) + wrap) / (1. + wrap), 0., 1.);
    float through = vKind == 2u ? 0. : pow(clamp(dot(-v, U.sun), 0., 1.), 3.) * .55 + (vKind != 3u && vKind != 4u ? .16 * clamp(-dot(n, U.sun) + .2, 0., 1.) * .8 : 0.);       // słońce prześwieca przez liście
    float shadow = leafShadow(vPos + U.sun * .35);
    outDirect = vec4(albedo * vSun * (lit + through * vec3(1.05, 1.10, .5)) * mix(.45, 1., vAo) * shadow / PI, 0);
    if (gloss > 0.) outDirect.rgb += gloss * vSun * shadow * vAo * .035 * pow(max(dot(n, normalize(v + U.sun)), 0.), 18.);   // woskowy połysk liści
    outAmb = vec4(0, 0, 0, alpha);   // liście zostają przy przybliżeniu: ich normalne z obrazu to szum
    outColor = vec4(albedo * (vSky * (.6 + .4 * n.z) + vSun * max(U.sun.z, 0.) * .06 * vec3(.9, 1., .55)) * vAo * mix(vec3(1), vec3(.80, 1., .62), clamp(1.3 - vAo, 0., 1.)) / PI, alpha); outDist = vec2(length(vPos), 1);
}
