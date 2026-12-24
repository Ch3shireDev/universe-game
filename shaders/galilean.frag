#version 460
#extension GL_GOOGLE_include_directive : require
// Grunt księżyców olbrzymów, Plutona i Charona. Barwę daje mozaika USGS, kształt mapa wysokości i height.glsl.
#include "common.glsl"
#include "ground.glsl"
#include "jupiterlight.glsl"
layout(set=0, binding=50) uniform sampler2D bodies[BODIES];   // 4 Io: barwa i żar lawy, 5 Europa: jasność i rdzawy nalot soli
layout(location=0) in vec3 vPos; layout(location=1) in vec2 vLocal;
layout(location=2) in vec3 vTu; layout(location=3) in vec3 vTv; layout(location=4) flat in uint vPatch;
layout(location=0) out vec4 outColor; layout(location=1) out vec2 outDist; layout(location=2) out vec4 outDirect; layout(location=3) out vec4 outAmb;
// Płyty lodu: 1 w szczelinie między sąsiednimi krami. Szczelina to miejsce równie odległe od dwóch najbliższych środków, wygięte drobnym szumem.
float plates(Spot c) {
    float a = 9., b = 9.; vec2 at = vec2(c.fx, c.fy) + noise(toLevel(c, c.g + 2u)).yz * .035; for (int k = 0; k < 9; k++) { int i = k % 3 - 1, j = k / 3 - 1; uint x = c.x + uint(i), y = c.y + uint(j); float d = length(vec2(i, j) + .5 + .42 * vec2(node(c.face, c.g + 32u, x, y), node(c.face, c.g + 64u, x, y)) - at); if (d < a) { b = a; a = d; } else b = min(b, d); }
    return smoothstep(.055, .008, b - a);
}
void main() {
    Patch q = patches[vPatch]; Spot s = Spot(q.face, q.level + 6u, q.x, q.y, vLocal.x, vLocal.y); float dist = length(vPos); vec3 v = -vPos / dist, up = normalize(vPos + vec3(0, 0, U.R + U.h)); bool io = U.world == 4; float M = faceLong();
    float px = dist * 2. * U.ty / float(U.res.y) / sqrt(max(dot(v, up), .04)); Ground e = terrain(s, px * 1.3); vec3 n = normalize(cross(vTu + up * e.dx, vTv + up * e.dy)); if (dot(n, up) < 0.) n = -n;
    vec3 d = vec3(dot(up, U.axis[0]), dot(up, U.axis[1]), dot(up, U.axis[2])); vec2 uv = vec2(atan(d.y, d.x) / (2. * PI) + .5, .5 - asin(clamp(d.z, -1., 1.)) / PI);
    float steep = 1. - dot(n, up), grain = 0., blot = 0.; vec2 bump = vec2(0); vec3 albedo, glow = vec3(0); float gloss = 0., shore = 0.;
    // Szczegół drobniejszy niż piksel mapy: plamy od kilometra do metrów i ziarno pod nogami.
    uint fine = U.world == 10 ? 24u : 28u; for (uint k = 11u; k <= 17u; k += 2u) { float w = 1. - smoothstep(.25, .8, px * float(1u << k) / M); if (w <= 0.) break; blot += noise(toLevel(s, k)).x * w * .5; }
    for (uint k = 20u; k <= fine; k += 2u) { float w = 1. - smoothstep(.2, .55, px * float(1u << k) / M); if (w <= 0.) break; vec3 g = noise(toLevel(s, k)) * w; grain += g.x * .07; bump += g.yz * (io ? .10 : .07); }
    float crumb = 0.; for (uint k = 18u; k <= 24u; k += 2u) { float w = 1. - smoothstep(.2, .7, px * float(1u << k) / M); if (w <= 0.) break; crumb += noise(toLevel(s, k)).x * w * .55; }
    float rag = blot * .7 + crumb;   // poszarpanie od kilometra do decymetrów: bez niego brzegi plam wyglądały jak namalowane
    if (io) {
        vec4 m = textureLod(bodies[4], uv, max(log2(px * 8192. / (4. * M)) + .2, 0.)); albedo = m.rgb * .80; float lum = dot(albedo, vec3(.3, .59, .11));
        albedo *= 1. + blot * .22 + grain; albedo = mix(albedo, albedo * vec3(1.12, .92, .70), smoothstep(.1, .6, blot) * .5); albedo *= 1. + .16 * crumb; albedo = mix(albedo, vec3(.60, .58, .48), .42 * smoothstep(.05, 1.0, -rag) * smoothstep(.10, .35, lum));   // szron dwutlenku siarki
        albedo = mix(albedo, vec3(.23, .17, .10), smoothstep(.06, .30, steep) * .65);   // na stromych ścianach siarka się nie trzyma
        float hot = m.a * (.86 + .30 * noise(toLevel(s, 12u)).x + .10 * noise(toLevel(s, 15u)).x * (1. - smoothstep(3., 14., px))) + .10 * blot * step(.05, m.a); hot = smoothstep(.16, .55, hot) * (1. - smoothstep(.80, .97, e.rel)); shore = smoothstep(.02, .45, hot) * smoothstep(.98, .55, hot) + .6 * smoothstep(.05, .5, e.rel) * hot;
        albedo = mix(albedo, vec3(.46, .38, .20) * (1. + .25 * rag), smoothstep(.85, 1., e.rel) * smoothstep(.30, .05, steep) * .8);   // na wyspach osiada siarka
        if (hot > 0.) {   // skorupa z płyt: od kilometrowych do metrowych. Świeża jest czarna i gładka jak obsydian, starsza szarzeje
            float net = 0., known = 0., fade = 1.; for (uint k = 11u; k <= 20u; k += 3u) { float w = 1. - smoothstep(.010, .040, px * float(1u << k) / M); if (w > 0.) { net = max(net, plates(toLevel(s, k)) * w * fade); known = max(known, w); } fade *= .62; }
            float age = noise(toLevel(s, 6u)).x * .5 + noise(toLevel(s, 8u)).x * .3 + noise(toLevel(s, 10u)).x * .2, young = smoothstep(-.15, .35, age), open = mix(.055, net * net, known);
            albedo = mix(albedo, mix(vec3(.050, .044, .040), vec3(.013, .012, .013), young) * (1. + grain * 2. + .20 * blot), hot * .96); gloss = hot * (.35 + .65 * young);
            glow = hot * (vec3(1., .28, .045) * open * mix(.010, .050, young) + vec3(1., .33, .06) * shore * .020 * mix(.35, .2 + net, known) + vec3(1., .16, .02) * .0003 * (1. + 3. * young)); }
    } else if (U.world == 6) {   // Ganimedes: jasny lód i stare, ciemne pustkowia; świeże kratery i strome stoki odsłaniają czysty lód
        vec4 m = textureLod(bodies[6], uv, max(log2(px * 8192. / (4. * M)) + .2, 0.)); vec3 pure = mix(vec3(.60, .60, .585), vec3(.56, .63, .70), smoothstep(.1, .5, steep)); albedo = mix(vec3(dot(m.rgb, vec3(.3, .55, .15))), m.rgb, .72) * .85 * (1. + .20 * rag + grain * .9);
        float bare2 = clamp(smoothstep(.05, .30, steep) * (.25 + .55 * m.a) + .45 * e.rel * (.4 + .6 * m.a) + .25 * smoothstep(.25, .9, rag) * m.a, 0., .85); albedo = mix(albedo, pure * (1. + .10 * rag + grain * .5), bare2); albedo *= 1. - .30 * smoothstep(.02, .0, steep) * smoothstep(-.2, .5, -rag) * (1. - m.a); albedo *= clamp(1. + .38 * e.mount, .55, 1.2); gloss = .035 * m.a * smoothstep(.0, .5, blot);   // na dnie bruzd zbiera się ciemny pył
    } else if (U.world == 10) {   // Japet: czysty lód i pył czarny jak smoła. Granica jest ostra, bo ciemny grunt się grzeje, lód z niego paruje i osiada tam, gdzie już jest jasno
        vec2 m = textureLod(bodies[9], uv, max(log2(px * 8192. / (4. * M)) + .2, 0.)).rg; float ice = clamp(m.y + (rag * .55 + .35 * dot(n - up, U.axis[2]) * sign(d.z)) * (1. - abs(2. * m.y - 1.)) * 1.4, 0., 1.), l = m.x * m.x, k = clamp(l / mix(.062, .62, m.y), .5, 1.6); ice = smoothstep(.30, .70, ice);
        vec3 eye = vec3(.313912, .938174, .146083) - d; eye -= d * dot(eye, d); vec3 e1 = normalize(vec3(-d.y, d.x, 0.)); float oval = length(vec2(dot(eye, e1) / .030, dot(eye, cross(d, e1)) / .019)) + rag * .03;   // Oko Japeta z powieści Clarke'a: biały owal z czarną kropką pośrodku. Tu wymyślony, półosie 22 i 14 km
        float eye2 = 1. - smoothstep(.985, 1.015, oval); ice = max(ice, eye2);
        vec3 dust = vec3(.068, .050, .036) * (1. + .30 * rag + grain * 1.5), pure = mix(vec3(.64, .625, .59), vec3(.60, .64, .68), smoothstep(.15, .6, steep)) * mix(.66, 1.22, eye2) * mix(k, 1., eye2) * (1. + .10 * rag + grain * .7); pure *= 1. - .45 * smoothstep(.02, .0, steep) * smoothstep(.35, .75, -rag) * (1. - eye2); dust = mix(dust, dust * 3.2, .5 * e.rel * smoothstep(.55, .95, e.rel)); albedo = mix(dust, pure, ice); gloss = .02 * ice * smoothstep(.0, .5, blot);
    } else if (U.world == 11) {   // Pluton: lód azotowy, metanowy i wodny, a na nim czerwone toliny, które opadają z mgły
        { vec3 w1 = noise(toLevel(s, 11u)), w2 = noise(toLevel(s, 13u)); float k = 1. - smoothstep(400., 1600., px); uv += k * (w1.yz * .22 + w2.yz * .20 + vec2(crumb, -crumb) * .8) / vec2(12288., 6144.); }   // mapa ma 600 m na piksel: z bliska jej brzegi plam muszą się strzępić, a nie rozmywać
        vec4 m = textureLod(bodies[11], uv, max(log2(px * 12288. / (4. * M)) + .1, 0.)); float n2 = smoothstep(.35, .75, m.a), l = dot(m.rgb, vec3(.3, .55, .15)), lat = degrees(asin(clamp(d.z, -1., 1.)));
        vec3 tar = vec3(.115, .046, .024), water = vec3(.66, .61, .56); { float k = (1. - smoothstep(200., 900., px)) * .75, t = clamp((l - .20) / .42 + rag * .55, 0., 1.); vec3 crisp = m.rgb * mix(.55, 1.22, smoothstep(.36, .64, t)); m.rgb = mix(m.rgb, crisp, k * (1. - n2) * smoothstep(.0, .5, 1. - abs(2. * t - 1.) * .6)); }
        albedo = m.rgb * (1. + .20 * rag + grain); albedo = mix(albedo, tar * (1. + .4 * rag), .35 * smoothstep(.35, .12, l) * smoothstep(-.2, .6, rag)); albedo = mix(albedo, water, smoothstep(.16, .42, steep) * .65 * (1. - n2));   // na stromych stokach spod nalotu wychodzi lód wodny, twardy jak skała
        vec3 pure = m.rgb * (1. + .05 * rag + grain * .5); float wet = 0.;
        if (n2 > 0.) {   // komórki konwekcji mają po 20-40 km, a między nimi biegną bruzdy. Na północy są ciemne: według analizy z lipca 2026 r. mógł je zwilżyć ciekły azot spod lodowca
            float rim2 = plates(toLevel(s, 6u)) * .35 + plates(toLevel(s, 9u)) * .22 * (1. - smoothstep(.01, .05, px * 512. / M)), around = dot(textureLod(bodies[11], uv, max(log2(px * 12288. / (4. * M)), 0.) + 4.6).rgb, vec3(.3, .55, .15)), north = smoothstep(27., 42., lat + 5. * noise(toLevel(s, 5u)).x); wet = north * n2 * smoothstep(.035, .13, around - l + .02 * rag);   // żyła to miejsce ciemniejsze od otoczenia; próg na samą jasność dawał z orbity szarą czapę
            pure *= 1. - .18 * rim2; pure = mix(pure, pure * vec3(.34, .33, .36), wet * .9); pure *= 1. + .12 * min(e.mount, 0.); }
        albedo = mix(albedo, pure, n2); albedo = mix(albedo, vec3(.80, .70, .60), max(e.mount, 0.) * .55 * (1. - n2)); gloss = max(.05 * n2 * smoothstep(.0, .5, blot), wet * .9);
    } else if (U.world == 12) {   // Charon: szary lód wodny z amoniakiem, na biegunie czerwony od metanu z Plutona
        vec4 m = textureLod(bodies[12], uv, max(log2(px * 8192. / (4. * M)) + .1, 0.)); albedo = m.rgb * (1. + .20 * rag + grain); albedo = mix(albedo, vec3(.56, .56, .55), clamp(.55 * smoothstep(.12, .38, steep) + .35 * m.a * smoothstep(-.2, .6, rag) + .35 * e.rel * smoothstep(.6, .95, e.rel), 0., .8)); gloss = .02 * m.a;
    } else if (U.world == 13) {   // Merkury: ciemny, brunatnoszary pył; niebieskawe zagłębienia (hollows), z których ulatniają się lotne związki
        vec4 m = textureLod(bodies[13], uv, max(log2(px * 8192. / (4. * M)) + .1, 0.)); albedo = m.rgb * .82 * (1. + .20 * rag + grain); albedo = mix(albedo, vec3(.42, .46, .50), .55 * m.a * smoothstep(-.2, .6, rag)); albedo = mix(albedo, albedo * 1.7, .45 * e.rel * smoothstep(.6, .95, e.rel) + .25 * smoothstep(.15, .45, steep));
    } else if (U.world == 14) {   // Ceres: ciemna glina, a w Occatorze biały węglan sodu z wyschniętej solanki
        vec4 m = textureLod(bodies[14], uv, max(log2(px * 8192. / (4. * M)) + .1, 0.)); albedo = m.rgb * .95 * (1. + .20 * rag + grain); float salt = clamp(m.a + .55 * rag * (1. - abs(2. * m.a - 1.)), 0., 1.); albedo = mix(albedo, vec3(.80, .79, .76) * (1. + .10 * rag + grain * .6), mix(smoothstep(.22, .75, salt), m.a, smoothstep(800., 5000., px))); albedo = mix(albedo, albedo * 1.5, .4 * e.rel * smoothstep(.6, .95, e.rel));
    } else if (U.world == 15) {   // Enceladus: świeży śnieg z gejzerów, w szczelinach błękitny, gruboziarnisty lód
        vec2 m = textureLod(bodies[15], uv, max(log2(px * 8192. / (4. * M)) + .1, 0.)).rg; float blue = clamp(m.y + .4 * rag * (1. - abs(2. * m.y - 1.)), 0., 1.); albedo = vec3(.90, .915, .93) * (.35 + .65 * m.x) * (1. + .07 * rag + grain * .6); albedo = mix(albedo, vec3(.42, .66, .78) * (1. + .10 * rag), .75 * smoothstep(.15, .8, blue)); albedo = mix(albedo, vec3(.62, .76, .85), .45 * smoothstep(.18, .5, steep)); gloss = .05 * smoothstep(-.1, .5, blot);
    } else if (U.world == 16) {   // Wenus: ciemny bazalt w płytach, jak na zdjęciach Wenery; radar mówi, gdzie jest szorstko, a na szczytach osiada metaliczny szron
        vec2 m = textureLod(bodies[16], uv, max(log2(px * 8192. / (4. * M)) + .1, 0.)).rg; float crack = 0.; for (uint k = 21u; k <= 24u; k++) { float w = 1. - smoothstep(.010, .045, px * float(1u << k) / M); if (w > 0.) crack = max(crack, plates(toLevel(s, k)) * w * smoothstep(-.6, .2, noise(toLevel(s, k - 3u)).x)); }
        albedo = mix(vec3(.085, .078, .072), vec3(.20, .185, .17), m.x) * (1. + .30 * rag + grain * 1.4) * (1. - .55 * crack); albedo = mix(albedo, vec3(.46, .44, .40), .8 * smoothstep(.3, .8, m.y + .4 * rag * (1. - abs(2. * m.y - 1.))));
    } else if (U.world == 17) {   // Tytan: lodowe otoczaki i ląd pokryte organicznym osadem, ciemne wydmy, jeziora ciekłego metanu
        vec4 m = textureLod(bodies[17], uv, max(log2(px * 8192. / (4. * M)) + .1, 0.)); float l = m.r * m.r, lake = smoothstep(1996., 1986., e.h); albedo = mix(vec3(.10, .066, .040), vec3(.42, .31, .19), clamp(l * 1.35, 0., 1.)) * (1. + .22 * rag + grain * 1.2); albedo = mix(albedo, vec3(.060, .042, .030) * (1. + .2 * rag), .75 * max(e.mount, m.b * m.b * .8)); albedo *= 1. - .45 * smoothstep(2060., 2000., e.h) * (1. - lake);   // wilgotny, ciemny brzeg
        albedo = mix(albedo, vec3(.006, .005, .004), lake); if (lake > 0.) { vec3 r2 = reflect(-v, normalize(mix(n, up, .97))); float F = .02 + .98 * pow(1. - max(dot(up, v), 0.), 5.); glow += lake * F * veilGlow(500., dot(up, U.sun), vec3(r2.xy, dot(r2, up))) * 1.15; }
    } else if (U.world == 20) {   // Tryton: różowawy szron azotu i metanu, na północy starszy, szarozielony lód
        { vec3 w1 = noise(toLevel(s, 11u)), w2 = noise(toLevel(s, 13u)); float k = 1. - smoothstep(400., 1600., px); uv += k * (w1.yz * .22 + w2.yz * .20 + vec2(crumb, -crumb) * .8) / vec2(8192., 4096.); }
        vec4 m = textureLod(bodies[20], uv, max(log2(px * 8192. / (4. * M)) + .1, 0.)); { float l = dot(m.rgb, vec3(.3, .55, .15)); m.rgb *= clamp(pow(l / .43, 1.1), .45, 1.5); } albedo = m.rgb * (1. + .24 * rag + grain); albedo *= 1. + .30 * clamp(e.mount, -1., 1.) * (1. - m.a); albedo = mix(albedo, vec3(.80, .72, .67) * (1. + .06 * rag), .40 * smoothstep(-.1, .6, rag) * m.a); albedo = mix(albedo, vec3(.58, .60, .60), .5 * smoothstep(.12, .4, steep)); gloss = .03 * m.a * smoothstep(.0, .5, blot);
        if (m.a > .05) {   // ciemne smugi pyłu z gejzerów, rozwiane z wiatrem na dziesiątki km: Voyager naliczył ich ok. 120
            vec3 e1 = normalize(cross(U.axis[2], up)); vec2 w = normalize(vec2(dot(e1, normalize(vTu)), dot(e1, normalize(vTv))) + vec2(.0, .25)); Spot c = toLevel(s, 4u); float dark = 0.;
            for (int k = 0; k < 9; k++) { int i = k % 3 - 1, j = k / 3 - 1; uint x = c.x + uint(i), y = c.y + uint(j); if (x > 15u || y > 15u || node(s.face, 71u, x, y) < .22) continue; vec2 o = vec2(c.fx, c.fy) - vec2(i, j) - .5 - .4 * vec2(node(s.face, 72u, x, y), node(s.face, 73u, x, y)); float l = .16 + .70 * pow(.5 + .5 * node(s.face, 74u, x, y), 2.5), a = dot(o, w) / l, b = dot(o, vec2(-w.y, w.x)) + .012 * blot + .05 * a * a * node(s.face, 75u, x, y), wide = .009 + .20 * l * max(a, 0.); dark = max(dark, smoothstep(-.02, .02, a) * exp(-max(a, 0.) * 2.6) * exp(-b * b / (wide * wide)) * smoothstep(-1.1, -.2, rag * .8 - a * .4)); }
            albedo *= 1. - .62 * dark * m.a; }
    } else if (U.world == 7) {   // Kallisto: lód przykryty ciemnym pyłem, który zsunął się z iglic i grani
        vec2 m = textureLod(bodies[7], uv, max(log2(px * 8192. / (4. * M)) + .2, 0.)).rg; vec3 dust = vec3(.42, .365, .30) * m.x * (1. + .24 * rag + grain * 1.2), pure = mix(vec3(.62, .595, .56), vec3(.55, .59, .63), smoothstep(.15, .6, steep)) * (1. + .14 * rag + grain);
        float bare2 = clamp(max(e.mount * (.25 + .75 * smoothstep(-.45, .55, rag * 1.4 + .35 * steep)), smoothstep(.09, .34, steep) * .75) + .55 * m.y * smoothstep(-.3, .6, rag) + .30 * e.rel, 0., .92); albedo = mix(dust * (1. - .25 * smoothstep(.02, .0, steep)), pure, bare2);
    } else {
        vec2 m = textureLod(bodies[5], uv, max(log2(px * 12288. / (4. * M)) + .2, 0.)).rg; float l = clamp((m.x * 255. - 70.) / 130., 0., 1.), stain = clamp(m.y * .85 + .16 * rag + .55 * e.mount * e.mount * smoothstep(-.55, .75, rag + m.y - .1), 0., 1.), crack = 0.;
        for (uint k = 14u; k <= 20u; k += 3u) { float w = 1. - smoothstep(.012, .045, px * float(1u << k) / M); if (w > 0.) crack = max(crack, plates(toLevel(s, k)) * w * smoothstep(-.5, .3, noise(toLevel(s, k - 2u)).x)); }
        stain = clamp(stain + crack * .35, 0., 1.);   // mount: bruzda między grzbietami, tam wychodzi brudny lód
        albedo = mix(vec3(.70, .73, .76), vec3(.36, .215, .125), stain * .85) * (.62 + .55 * l) * (1. + .15 * rag + grain * .9) * (1. - .45 * crack) * (1. + .30 * clamp(e.rel, -1., .6));   // zagłębienia ciemniejsze nawet przy Słońcu nad głową
        albedo = mix(albedo, vec3(.60, .72, .82), smoothstep(.05, .28, steep) * .45 * (1. - stain)); albedo *= 1. - .30 * smoothstep(.08, .40, steep) * smoothstep(-.4, .6, rag);   // na świeżych stokach lód jest niebieskawy
        gloss = .07 * smoothstep(-.25, .45, blot) * (1. - stain) * (1. - crack);
    }
    n = normalize(n - normalize(vTu) * bump.x - normalize(vTv) * bump.y);
    { float back = dot(n, v); if (back < .03) n = normalize(n + v * (.03 - back)); }   // na samej krawędzi grzbietu normalna uciekała od kamery i zostawiała czarne kreski
    float mu0 = max(dot(n, U.sun), 0.), mu = max(dot(n, v), .02), g = acos(clamp(dot(v, U.sun), -1., 1.)), surge = 1. + .45 * exp(-g / .10), rough = mix(mu0, 2. * mu0 / (mu0 + mu), .35), shadow = mu0 > 0. && dist < 400. ? sunShadow(vPos + n * .03) : 1., day = smoothstep(-.02, .02, dot(up, U.sun)), shine = 0.;
    if (U.world == 5 && dist < 3e4) { vec3 h = normalize(v + U.sun); shine = pow(max(dot(n, h), 0.), 90.) * (.04 + .96 * pow(1. - max(dot(v, h), 0.), 5.)) * 3. * smoothstep(3e4, 3e3, dist); }   // szkliwo na lodzie
    if (gloss > 0. && mu0 > 0.) {   // droga światła na jeziorze: długa smuga aż po horyzont mówi oku, że to tafla, a nie kałuża
        vec3 m = normalize(mix(n, up, .75)), h = normalize(v + U.sun); float z = max(dot(m, h), 0.), a2 = (io ? 1. : 6.) * mix(.0025, .012, smoothstep(5., 400., px)), D = a2 / (PI * pow(z * z * (a2 - 1.) + 1., 2.)), F = .05 + .95 * pow(1. - max(dot(v, h), 0.), 5.); shine += min(D * F / (4. * max(dot(m, v), .06)) * PI, 60.) * gloss * (.75 + .5 * blot); }
    vec3 fill = vec3(.0045, .0043, .0040) * smoothstep(-.05, .3, dot(up, U.sun)) * U.sunSeen + vec3(.00004, .00005, .00007) + NIGHT * .3;
    if (U.world > 5) fill += .5 * dot(albedo, vec3(.33)) * max(dot(up, U.sun), 0.) * (.25 + .75 * smoothstep(1., .3, dot(n, up))) * U.sunSeen / PI * .45;   // światło odbite od sąsiednich stoków i gruntu
    if (veiled()) { vec3 day2 = veilDown(e.h - veilZero(), dot(up, U.sun)); outDirect = vec4(0); outAmb = vec4(albedo * day2 * (.22 + .78 * pow(max(dot(n, normalize(up + .55 * (U.sun - up * dot(U.sun, up)))), 0.) * 1.1, 2.5)) / PI, 1); outColor = vec4(glow, 1); outDist = vec2(dist, 1); return; }   // pod grubą atmosferą nie ma cieni, światło idzie z całego nieba
    outDirect = vec4((albedo * rough * surge + shine * mu0) * shadow * day * U.sunSeen / PI, 0); outAmb = vec4(albedo * (fill * (.6 + .4 * dot(n, up)) + jupiterLight(n, up)), 1); outColor = vec4(glow, 1); outDist = vec2(dist, 1);
}
