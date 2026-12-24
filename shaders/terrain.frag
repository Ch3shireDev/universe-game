#version 460
#extension GL_GOOGLE_include_directive : require
// Proceduralna powierzchnia. Mapa mówi, ile w okolicy jest lasu, pól czy wody; kształt i wygląd tworzy generator.
#include "common.glsl"
#include "ground.glsl"
#define NO_STEP   // barwie wystarczy wysokość bez stopnia przy krawężniku
#include "cover.glsl"
#include "scan.glsl"
const vec3 MUD = vec3(.080, .058, .038);
layout(location=0) in vec3 vPos; layout(location=1) in vec2 vLocal;
layout(location=2) in vec3 vTu; layout(location=3) in vec3 vTv; layout(location=4) flat in uint vPatch;
layout(location=0) out vec4 outColor; layout(location=1) out vec2 outDist; layout(location=2) out vec4 outDirect;   // osobno światło Słońca, bo cień dochodzi później
layout(location=3) out vec4 outAmb;   // światło otoczenia osobno, bo mnoży je wynik promieni

// Pola: wieloboki po kilkaset metrów, każde z własną uprawą. border: 0 na miedzy, 1 w środku.
vec3 fields(Spot s, float px, float green, out float border) {
    Spot c = toLevel(s, 15u); float d1 = 9., d2 = 9.; uvec2 id = uvec2(0);
    for (int i = 0; i < 9; i++) {
        ivec2 o = ivec2(i % 3 - 1, i / 3 - 1); uvec2 n = uvec2(ivec2(c.x, c.y) + o);
        vec2 r = vec2(o) + .5 + .42 * vec2(node(c.face, 15u, n.x, n.y), node(c.face, 55u, n.x, n.y)) - vec2(c.fx, c.fy);
        float a = roll(c.face, 15u, n.x, n.y, 2u) * PI, d = max(abs(dot(r, vec2(cos(a), sin(a)))) * 1.5, abs(dot(r, vec2(-sin(a), cos(a)))) * .8);
        if (d < d1) { d2 = d1; d1 = d; id = n; } else d2 = min(d2, d);
    }
    border = mix(1., smoothstep(.0, .05, d2 - d1), 1. - smoothstep(8., 40., px));
    float t = roll(c.face, 15u, id.x, id.y, 3u), u = roll(c.face, 15u, id.x, id.y, 4u);
    vec3 crop = t < green ? mix(vec3(.060, .105, .030), vec3(.115, .165, .045), u) : t < green + .28 ? mix(vec3(.30, .24, .10), vec3(.40, .32, .15), u) : mix(vec3(.15, .105, .065), vec3(.23, .17, .11), u);
    float a = roll(c.face, 15u, id.x, id.y, 5u) * PI, rows = 1. - smoothstep(.5, 1.6, px);   // rzędy co ok. 5 m
    Spot f = toLevel(s, 21u); if (rows > 0.) crop *= 1. + .16 * rows * sin(2. * PI * (f.fx * round(cos(a) * 2.) + f.fy * round(sin(a) * 2. + .5)));
    return crop;
}

// Kratka ściekowa przy krawężniku: najwyżej jedna na kratkę 9,5 m. xy: metry wzdłuż krawężnika i od niego, z: odległość od środka.
vec3 gully(Spot s, int town, vec2 uv, float px) {
    Spot c = toLevel(s, 20u); if (node(c.face, 110u, c.x, c.y) < -.15) return vec3(9); vec2 full = vec2(2. * U.city[town].extent), away = (vec2(.5) - vec2(c.fx, c.fy)) * (FACE_M / 1048576.);   // do środka kratki, wzdłuż osi ściany
    vec3 to = normalize(vTu) * away.x + normalize(vTv) * away.y; vec2 here = uv * full, q = here + vec2(dot(to, U.city[town].ax), dot(to, U.city[town].ay)), g = vec2(1, 0);
    for (int k = 0; k < 2; k++) { float f = cityPlan(town, q / full).x; if (abs(f) > 3.4) return vec3(9); g = vec2(cityPlan(town, (q + vec2(.5, 0)) / full).x - cityPlan(town, (q - vec2(.5, 0)) / full).x, cityPlan(town, (q + vec2(0, .5)) / full).x - cityPlan(town, (q - vec2(0, .5)) / full).x); if (length(g) < .4) return vec3(9); g = normalize(g); q -= g * (f - .27); }
    vec2 d = here - q; return vec3(dot(d, vec2(-g.y, g.x)), dot(d, g), length(d));
}
float green2(vec4 plan, float px) { return smoothstep(-.1, .1, plan.z); }
void main() {
    Patch q = patches[vPatch];
    Spot s = Spot(q.face, q.level + 6u, q.x, q.y, vLocal.x, vLocal.y);
    float dist = length(vPos); vec3 v = -vPos / dist, up = normalize(vPos + vec3(0, 0, U.R + U.h));
    float px = dist * 2. * U.ty / float(U.res.y) / sqrt(max(dot(v, up), .04));   // ile metrów zajmuje piksel
    float mu = dot(up, U.sun), exact = 0., c = 0.; int i = -1; vec2 uv; vec3 lean = up; if (U.cities > 0) exact = cityGround(vPos, px, c, i, uv);
    Ground e; if (exact < 1.) e = terrain(s, px * 1.5); else { e.h = c; e.dx = e.dy = e.rel = e.mount = 0.; }   // w mieście gór nie ma, więc nie warto ich liczyć
    if (U.cities > 0) {   // miasto: wysokość i pochylenie z dokładnej mapy
        if (exact > 0.) { float n = float(i == 0 ? textureSize(heightT[0], 0).x : i == 1 ? textureSize(heightT[1], 0).x : i == 2 ? textureSize(heightT[2], 0).x : textureSize(heightT[3], 0).x), step1 = max(1., px), du = step1 / (2. * U.city[i].extent);
            vec2 g = vec2(cityLevel(i, uv + vec2(du, 0), n, px) - cityLevel(i, uv - vec2(du, 0), n, px), cityLevel(i, uv + vec2(0, du), n, px) - cityLevel(i, uv - vec2(0, du), n, px)) / (2. * step1); lean = normalize(up - U.city[i].ax * g.x - U.city[i].ay * g.y); e.h = mix(e.h, c, exact); e.mount *= 1. - exact; e.rel *= 1. - exact; } }
    float h = e.h;
    vec3 n = normalize(cross(vTu + up * e.dx, vTv + up * e.dy)); if (dot(n, up) < 0.) n = -n; if (exact > 0.) n = normalize(mix(n, lean, exact));
    float steep = sqrt(max(1. - dot(n, up) * dot(n, up), 0.)) / max(dot(n, up), .05) * (1. - .85 * exact);   // nabrzeża i skarpy w mieście są umocnione albo porośnięte, a nie skalne
    vec3 albedo, extra = vec3(0), glint = vec3(0); float mirror = 0., shine = 0., stoneTop = 0., soil = 0., rugged = .05, paved = 0., kerb = 0., foot = 0.;   // mirror: lustro wody dla scene.comp; stoneTop: jak wysoko wystaje kostka

    // Odcień i ziarno w każdej skali, od kontynentu do centymetrów.
    float tone = 0., grain = 0.; vec2 bump = vec2(0);   // bump: pochylenie drobnych nierówności, do wyboistego bruku
    for (uint k = 4u; k <= 30u; k += 2u) {
        float cell = FACE_M / float(1u << k), w = 1. - smoothstep(.25, .6, px / cell);
        if (w <= 0.) break;
        vec3 grain3 = noise(toLevel(s, k)) * w; float x = grain3.x; if (k >= 22u) bump += grain3.yz * (k == 22u ? .25 : k == 24u ? .45 : k == 26u ? .8 : 1.);
        if (k < 14u) tone += x * .35; else grain += x * (k > 24u ? .10 : .05);
    }
    vec4 plan; bool urban = cityMap(vPos, px, plan), bare3 = urban && plan.z < -.4 - 2. * px; Land land;   // bare3: sam bruk albo asfalt, bez śladu trawy
    if (bare3) land = Land(vec4(0), vec4(0), 0., 0., 0., 0., 0., 0., 0., 999., 1., 0.); else land = landAt(s, px, h);
    vec4 ca = land.ca, cb = land.cb; float bareF = land.bareF, lake = land.lake, forest = land.forest, crop = land.crop, town = land.town, shrub = land.shrub, bare = land.bare;
    if (urban) { forest = crop = town = shrub = bare = 0.; lake = plan.y > 0. ? 1. : 0.; }
    bool water = urban ? lake > .5 : h < 0. ? cb.y > .45 || h < -60. : lake > .5 && steep < .25;   // depresje, np. Holandia, są lądem
    if (h < 0. && !water) h = .5;
    // Śnieg i lód morski według szerokości geograficznej i pory roku. Sama szerokość dałaby okręgi, więc granice
    // są wygięte szumem: zatoki po tysiąc kilometrów, a w nich coraz drobniejsze.
    float sinLat = dot(up, U.axis[2]), lat = degrees(asin(clamp(abs(sinLat), 0., 1.))), bend = 0.;
    float winter = clamp(.5 - .5 * sign(sinLat) * dot(U.sun, U.axis[2]) / .398, 0., 1.);   // 0: środek lata, 1: środek zimy
    vec4 air = climateAt(vec3(dot(up, U.axis[0]), dot(up, U.axis[1]), sinLat)); float chill = air.z - LAPSE * max(h, 0.) - U.chill * smoothstep(1500., 2600., h);   // średnia z ostatnich dni w tym miejscu
    float edge = sinLat > 0. ? mix(79., 71., winter) : mix(69., 62., winter);
    // Szum jest drogi, więc liczymy go tylko tam, gdzie wygięcie do 14 stopni może zmienić wynik.
    bool near = h < 0. ? abs(lat - edge) < 11.5 : abs(chill + .9) < 6.;
    if (lat > 25. && near) {
        float amp = 6.;
        for (uint k = 3u; k <= 22u; k++, amp *= .74) {
            float w = 1. - smoothstep(.25, .6, px / (FACE_M / float(1u << k)));
            if (w <= 0.) break;
            bend += noise(toLevel(s, k)).x * w * amp;
        }
        bend = clamp(bend, -14., 14.);
        bend *= smoothstep(25., 40., lat);
    }
    float patchy = 1. - ramp1(chill - bend * .22 + tone * 1.2 + grain * 5. + e.rel * e.mount, -3., 1.2), snow = smoothstep(.12, .75, patchy) * (1. - smoothstep(.62 + .07 * U.chill, 1.05 + .08 * U.chill, steep + e.rel * .1));   // zsuwa się ze ścian, zostaje w żlebach
    bool ice = h < 0. && water && lat + bend * .8 > edge;
    if (snow > 0.) snow *= urban ? mix(mix(1., .40, smoothstep(-3.6, -2.4, plan.x)), .10, smoothstep(-.3, 1.2, plan.x)) : 1. - .45 * town;   // jezdnie są odśnieżone, chodniki wydeptane
    if (ice) { snow = 1. - .75 * smoothstep(.10, .16, grain); n = up; steep = 0.; h = 0.; water = false; }   // kra z ciemniejszymi szczelinami

    snow = max(snow, smoothstep(.35, .65, cb.z) * (1. - smoothstep(.8, 1.2, steep)));   // lodowce z mapy
    if (water) {
        float depth = h < 0. ? -h : 25.;
        vec2 slope = vec2(0);
        for (uint k = 17u; k <= 25u; k++) { float cell = FACE_M / float(1u << k), w = 1. - smoothstep(.2, .5, px / cell); if (w <= 0.) break; slope += noise(toLevel(s, k)).yz * w * .018; }
        n = normalize(up - normalize(vTu) * slope.x - normalize(vTv) * slope.y);
        albedo = mix(vec3(.045, .15, .16), vec3(.008, .028, .060), 1. - exp(-depth / 60.));
        float nv = max(dot(n, v), .02), F = .02 + .98 * pow(1. - nv, 5.);
        vec3 H = normalize(v + U.sun); float nh = max(dot(n, H), 0.), a2 = .0009 + .004 * smoothstep(2., 200., px), D = a2 / (PI * pow(nh * nh * (a2 - 1.) + 1., 2.));
        extra = skylight(max(h, 0.), mu) * F / PI; glint = sunlight(max(h, 0.), mu) * min(D * (.02 + .98 * pow(1. - max(dot(H, v), 0.), 5.)) / (4. * nv), 40.) * step(0., mu);
        albedo *= 1. - F;
    } else {
        vec3 sand = mix(vec3(.46, .33, .19), vec3(.60, .47, .30), clamp(.5 + tone, 0., 1.));
        sand = mix(sand, vec3(.42, .22, .12), clamp(-tone * .8 - .1, 0., .4));
        sand = mix(sand, vec3(.23, .205, .175) * (1. + tone * .4), max(smoothstep(42., 58., lat), smoothstep(2800., 4200., h)));   // na północy i w górach żwir, nie piasek
        if (ice) forest = crop = town = shrub = 0.;
        float veg = (1. - bare) * (ice ? 0. : 1.);
        // Grań to goła skała, zbocze pod nią to piarg, a dno żlebu zasypują osady.
        float rock = smoothstep(.42, .75, steep + grain * .6 + e.rel * .12 * e.mount);
        float scree = e.mount * smoothstep(.22, .42, steep + grain * .4) * (1. - rock), silt = e.mount * smoothstep(-.1, -.8, e.rel) * (1. - smoothstep(.2, .45, steep));
        // Zmarszczki piasku: 15 cm, 2,4 m i wydmy ok. 80 m, powyginane szumem.
        float slope = 0., tint = 0., flatness = (1. - rock) * (1. - snow) * (1. - smoothstep(.15, .5, steep)) * smoothstep(0., 6., h) * bare * (1. - max(max(forest, crop), town)) * (1. - smoothstep(42., 55., lat));
        if (flatness > 0.) for (uint k = 26u; k >= 17u; k -= k == 26u ? 4u : 5u) {
            float cell = FACE_M / float(1u << k), w = 1. - smoothstep(.12, .35, px / cell);
            if (w > 0.) {
                float ph = 2. * PI * (toLevel(s, k).fx + noise(toLevel(s, k - 2u)).x * .9 + noise(toLevel(s, k - 4u)).x * 2.);
                slope += cos(ph) * w * (k == 17u ? .10 : .16); tint += (sin(ph) * .5 + .5) * w * .07;
            }
            if (k == 17u) break;
        }
        n = normalize(n - normalize(vTu) * slope * flatness);
        albedo = sand * (1. + grain + (tint - .05) * flatness);
        // Trawa: soczysta wśród lasów, płowa na sawannie i stepie.
        float dry = clamp(bareF * 1.4 + ca.y * .9 - ca.x * 1.3 - cb.w * .6 + .30 * smoothstep(38., 22., lat) * smoothstep(4., 12., lat) + tone * .5, 0., 1.);
        vec3 grass = mix(vec3(.080, .120, .034), vec3(.30, .235, .11), dry) * (1. + grain * 1.8);
        grass = mix(grass, vec3(.115, .105, .055) * (1. + grain * 2.), clamp(cb.w * 1.2, 0., 1.));
        // Źdźbła i kępki pod nogami.
        float blade = 0.; if (!bare3) for (uint k = 24u; k <= 30u; k += 2u) { float w = 1. - smoothstep(.2, .5, px / (FACE_M / float(1u << k))); if (w <= 0.) break; blade += noise(toLevel(s, k)).x * w * .20; }
        grass *= 1. + blade + blade * blade * .8;
        if (!bare3) {   // łąka nie jest suknem: plamy suchszej i bujniejszej trawy, kwitnące połacie
            float a = noise(toLevel(s, 16u)).x * (1. - smoothstep(60., 150., px)), b = noise(toLevel(s, 19u)).x * (1. - smoothstep(8., 20., px)), c = noise(toLevel(s, 22u)).x * (1. - smoothstep(1., 2.5, px));
            grass *= 1. + .30 * a + .28 * b + .22 * c; grass = mix(grass, vec3(.19, .165, .080), clamp(.18 + .45 * b + .40 * a + .25 * c, 0., .55)); }
        albedo = mix(albedo, grass, veg);
        if (shrub > 0.) { float bush = noise(toLevel(s, 21u)).x * (1. - smoothstep(1.5, 4., px)); albedo = mix(albedo, vec3(.105, .110, .048) * (1. + grain), shrub * clamp(.5 + bush * 1.6, 0., 1.)); }
        if (crop > 0.) {
            float border; vec3 f = px < 150. ? fields(s, px, mix(.62, .30, dry), border) : vec3(.165, .150, .070);
            if (px < 150.) f = mix(f, vec3(.165, .150, .070), smoothstep(70., 150., px)); else border = 1.;
            albedo = mix(albedo, mix(vec3(.05, .07, .025), f, border) * (1. + grain * .8 + blade * .8), crop * (1. - smoothstep(.25, .5, steep)));
        }
        albedo = mix(albedo, vec3(.33, .29, .245) * (1. + grain * 2.2), scree * .85 * (1. - forest * .8) * mix(1., .55, veg));
        albedo = mix(albedo, vec3(.50, .43, .33) * (1. + grain * .6), silt * .6 * (1. - veg));
        if (forest > 0.) {
            // Korony drzew: z góry ciemne wypukłości po kilka metrów. Same drzewa przyjdą później.
            float needle = smoothstep(48., 62., lat + h * .006), jungle = smoothstep(24., 12., lat);
            vec3 leaf = mix(canopyColor(needle, jungle), mix(vec3(.078, .064, .050), vec3(.215, .125, .035), autumn(chill)), (1. - needle) * (1. - jungle) * max(1. - leafing(chill), autumn(chill) * .8));
            float w1 = 1. - smoothstep(.2, .5, px / 9.5), w2 = 1. - smoothstep(.2, .5, px / 4.8); vec3 c1 = noise(toLevel(s, 20u)) * w1, c2 = noise(toLevel(s, 21u)) * w2;
            float crown = c1.x * .6 + c2.x * .4, under = treeCover(dist);   // tam, gdzie stoją drzewa, widać ściółkę
            crown *= 1. - under; c1 *= 1. - under; c2 *= 1. - under;
            vec3 floor2 = vec3(.050, .042, .024) * (1. + blade * 1.5); if (px < .5 && under > .1) {   // ściółka ze skanu, płaty mchu i igliwia, suche liście
                Spot q8 = toLevel(s, 17u); vec2 m9 = vec2(q8.fx, q8.fy) * (FACE_M / 131072.); float shot = 1. - smoothstep(.12, .5, px); Scan bed9 = scan(S_FOREST, m9, 2.4); floor2 = mix(floor2, bed9.col * vec3(.62, .60, .52), shot); n = normalize(n - (normalize(vTu) * bed9.n.x + normalize(vTv) * bed9.n.y) * -.9 * shot);
                float moss = smoothstep(.05, .35, noise(toLevel(s, 20u)).x * .6 + noise(toLevel(s, 22u)).x * .5), pine = smoothstep(.1, -.3, noise(toLevel(s, 19u)).x); floor2 = mix(floor2, vec3(.040, .066, .018) * (1. + blade), moss * .65); floor2 = mix(floor2, vec3(.085, .052, .028) * (1. + blade * 1.3), pine * .45 * (1. - moss));
                for (int k = 0; k < 2 && px < .03; k++) { Spot q = toLevel(s, 26u + uint(k)); vec2 g = vec2(q.fx, q.fy) - .5 - .28 * vec2(node(q.face, 130u, q.x, q.y), node(q.face, 131u, q.x, q.y)); float a = node(q.face, 132u, q.x, q.y) * 3.14, t = node(q.face, 133u, q.x, q.y); g = mat2(cos(a), sin(a), -sin(a), cos(a)) * g; if (t > .1 && length(g * vec2(1., 1.9)) < .30) floor2 = mix(vec3(.16, .095, .040), vec3(.20, .165, .055), fract(t * 9.)) * (.6 + .8 * smoothstep(.0, .05, abs(g.y))); } }
            leaf = mix(leaf, mix(grass * .85, floor2, smoothstep(.25, .85, land.wild)), under);
            n = normalize(n - (normalize(vTu) * (c1.y + c2.y * .7) + normalize(vTv) * (c1.z + c2.z * .7)) * .32 * forest * (1. - rock));
            albedo = mix(albedo, leaf * (1. + crown * .75 + grain * 2. + tone * .35), forest * (1. - rock * .7));
        }
        if (town > 0.) {
            float block = noise(toLevel(s, 17u)).x * (1. - smoothstep(20., 60., px)) + noise(toLevel(s, 19u)).x * (1. - smoothstep(5., 15., px));
            float thick = px < 400. ? denseAt(s) : cb.x, leafy = (1. - smoothstep(.22, .50, thick)) * .55 + .35 * smoothstep(.22, .0, land.skirt);   // z góry: ogrody między domami, tym więcej, im bliżej skraju
            albedo = mix(albedo, mix(vec3(.168, .164, .150) * (1. + block * .40), grass * .85 + canopyColor(0., 0.) * .25, clamp(leafy, 0., .85)), town * .85);
            float near2 = town * (1. - smoothstep(14., 45., px));
            if (near2 > 0.) {   // ulice, chodniki, podwórza i ogrody według tych samych działek, na których stoją domy
                Lot lot = lotAt(s); float w = max(px * .6, .12), depth = streetDepth(lot), road = lot.type == 1u ? smoothstep(-w, w, depth) : 0., walk = lot.type == 1u ? smoothstep(-w, w, depth + 2.6) * (1. - road) : 0.; bool city = lot.dense > .34;
                vec3 lawn = grass * .95, base = lot.type == 0u ? (city ? mix(lawn, vec3(.24, .225, .20), .35) : lawn) : city ? vec3(.25, .237, .215) * (1. + grain) : lawn;
                if (lot.type == 2u && vacant(lot, land.skirt)) base = lawn; float quiet = smoothstep(-.02, .06, land.skirt); road *= quiet; walk *= quiet;   // ostatnie uliczki giną w trawie
                base = mix(base, vec3(.195, .187, .173) * (1. + grain * 1.2), walk * (city ? 1. : .7)); base = mix(base, vec3(.054, .053, .054) * (1. + grain * 2.6 + tone * .2), road); albedo = mix(albedo, base, near2);
            }
        }
        if (!urban && land.way < 40.) {   // arteria z mapy: dwie jezdnie, pas zieleni, pobocze
            float w = max(px * .6, .15), a = land.way, tar = smoothstep(9.5 + w, 9.5 - w, a) * mix(1., smoothstep(1. - w, 1. + w, a), 1. - smoothstep(1., 3., px)), side2 = smoothstep(12.5 + w, 12.5 - w, a), line = (smoothstep(.10 + w, .10, abs(a - 9.1)) + smoothstep(.10 + w, .10, abs(a - 5.3)) * step(.5, fract(toLevel(s, 20u).fx * 1.5 + toLevel(s, 20u).fy * 1.5))) * (1. - smoothstep(.3, 1.2, px));
            albedo = mix(albedo, vec3(.17, .155, .125) * (1. + grain), side2 * .8); albedo = mix(albedo, vec3(.060, .060, .061) * (1. + grain * 1.4), tar); albedo = mix(albedo, vec3(.42), clamp(line, 0., 1.) * .7 * tar); }
        if (rock > 0.) {
            // Skała w warstwach: grube ławice i cienkie przewarstwienia, lekko pofalowane.
            float fold = h + 90. * noise(toLevel(s, 13u)).x + 25. * noise(toLevel(s, 16u)).x;
            float bed = noise(Spot(0u, 12u, uint(int(floor(fold / 70.)) + 9000), 3u, fract(fold / 70.), 0.)).x, thin = noise(Spot(0u, 13u, uint(int(floor(fold / 9.)) + 90000), 5u, fract(fold / 9.), 0.)).x;
            thin *= 1. - smoothstep(2., 6., px); bed *= 1. - smoothstep(20., 60., px);
            vec3 stone = mix(vec3(.13, .12, .115), vec3(.30, .25, .20), clamp(.5 + tone + bed * .55 + thin * .25 + grain * 2., 0., 1.));
            stone = mix(stone, vec3(.27, .16, .11), clamp(bed * .8 - .15 + tone * .5, 0., .6));
            albedo = mix(albedo, stone, rock * (1. - forest * .5));
        }
        if (urban) {   // place i podwórza, zieleń, chodniki przy jezdniach, asfalt
            float w = max(px * .6, .12), green = smoothstep(-w, w, plan.z), road = smoothstep(-w, w, plan.x), walk = smoothstep(-w, w, plan.x + 3.2) * (1. - road);
            // Płyty 60 cm: każda osiadła i pochyliła się po swojemu, ma stępione krawędzie, a niektóre są pęknięte albo wymienione.
            vec3 pave = vec3(.185, .175, .158) * (1. + grain * 1.2 + tone * .3), slab = vec3(1); vec2 lean2 = vec2(0); float flat2 = (1. - green) * (1. - road), close4 = 1. - smoothstep(.05, .20, px);
            if (close4 > 0. && flat2 > 0.) { Spot q2 = toLevel(s, 24u); vec2 g = vec2(q2.fx, q2.fy) - .5, r2 = vec2(node(q2.face, 95u, q2.x, q2.y), node(q2.face, 96u, q2.x, q2.y)); float r3 = node(q2.face, 97u, q2.x, q2.y), m2 = max(abs(g.x), abs(g.y)), seam = smoothstep(.478 - px * .6, .492, m2);
                lean2 = (r2 * .045 + sign(g) * smoothstep(.40, .49, abs(g)) * .38) * close4; slab *= 1. + .16 * r3 * close4; if (r3 > .72) slab *= vec3(1.16, 1.12, 1.04); float cr = abs(dot(g, normalize(r2 + .01)) + .06 * noise(toLevel(s, 26u)).x); if (r3 < -.62) seam = max(seam, smoothstep(.014 + px, .004, cr)); slab *= 1. - .62 * seam * close4; stoneTop = (.35 - 1.2 * seam + .4 * r2.x) * close4 * flat2; }
            // Skany: beton płyt (każda płyta ma własny wycinek), asfalt i ziemia. m9: metry w stałych osiach ściany sześcianu.
            Spot q8 = toLevel(s, 17u); vec2 m9 = vec2(q8.fx, q8.fy) * (FACE_M / 131072.); float shot = 1. - smoothstep(.15, .6, px); Spot q7 = toLevel(s, 24u); Scan stone9 = scan(S_CONCRETE, m9 + vec2(node(q7.face, 120u, q7.x, q7.y), node(q7.face, 121u, q7.x, q7.y)) * 5. * close4, 1.7), tar9 = scan(S_ASPHALT, m9, 3.2), mud9 = scan(S_MUD, m9, 2.3); vec3 tarN = vec3(0);
            slab *= mix(vec3(1), stone9.rel, .9 * shot); lean2 -= stone9.n * .9 * shot * flat2; vec2 roadN = tar9.n * .8 * (1. - smoothstep(.008, .05, px)) * road;
            pave *= slab; rugged = mix(.055, .045, road);
            
            vec3 turf = grass * .95; if (green > 0.) {   // trawnik: ziemia z grudkami i ściółką, a na niej kępki; im dalej, tym bardziej zlewa się w barwę trawy
                float bare2 = bald(s, px), stand = U.trees == 0 ? 0. : 1. - smoothstep(30., 46., dist); vec3 earth = vec3(.098, .070, .046) * (1. + grain * 1.5) * mix(vec3(1), mud9.rel, shot) * .9, thatch = mix(earth, grass, .45), turf9 = scan(S_FOREST, m9, 2.1).rel; roadN += mud9.n * green * bare2 * shot; turf = mix(mix(grass * .95, thatch, stand * .8), earth, bare2 * mix(.75, .95, stand)); turf *= mix(vec3(1), turf9, .85 * shot); turf = mix(turf, earth, smoothstep(.55, .12, plan.z) * .75 * (1. - smoothstep(.1, .4, px))); rugged = mix(rugged, .16, green); }
            albedo = mix(pave, turf, green); albedo = mix(albedo, vec3(.180, .173, .160) * (1. + grain * 1.2) * slab, walk); n = normalize(n - (normalize(vTu) * lean2.x + normalize(vTv) * lean2.y) * -flat2 - (normalize(vTu) * roadN.x + normalize(vTv) * roadN.y) * -1.);
            float mend = smoothstep(.12, .16, noise(toLevel(s, 21u)).x) * (1. - smoothstep(1., 4., px)), worn = noise(toLevel(s, 23u)).x * (1. - smoothstep(.5, 1.5, px));   // łaty i wytarcia
            albedo = mix(albedo, vec3(.056, .056, .058) * mix(vec3(1), tar9.rel, shot) * (1. + grain * .8 + tone * .2 + .12 * worn) * (1. - .20 * mend), road);
            albedo = mix(albedo, vec3(.215, .208, .198), road * (1. - smoothstep(.12, .12 + w, abs(plan.x - .15))) * (1. - smoothstep(.4, 1.2, px)) * smoothstep(60., 80., dist));   // krawężnik; bliżej stoi prawdziwy z verge.comp
            soil = max(green, .75 * smoothstep(-1.6, 0., plan.z + .5 * worn)); kerb = road * exp(-pow((plan.x - .45) / .45, 2.)); foot = smoothstep(-.9, -.1, plan.w);
            vec3 rel = vPos - U.oldTown; float far2 = length(rel.xy);
            if (U.oldOn > 0. && far2 < 330.) {   // Stare Miasto: granitowa kostka w łukach, a na Rynku jasny rysunek z kręgami jak na zdjęciach
                vec2 m = vec2(dot(rel, U.oldAxis), dot(rel, cross(up, U.oldAxis))); float r = length(m), square = smoothstep(58., 50., max(abs(m.x) * 1.35, abs(m.y) * 1.25)), close2 = 1. - smoothstep(.012, .05, px);
                vec2 fan = vec2(mod(m.x, 1.5) - .75, mod(m.y, 1.06)); float ring = length(fan + vec2(0, .9)) / .105, turn = atan(fan.x, fan.y + .9) * max(floor(ring), 1.) * .95; vec2 cell = vec2(fract(ring), fract(turn)); float one = roll(0u, 12u, uint(int(floor(ring)) + int(floor(m.y / 1.06)) * 37 + 40000), uint(int(floor(turn)) + int(floor(m.x / 1.5)) * 53 + 40000), 9u), gap = min(min(cell.x, 1. - cell.x), min(cell.y, 1. - cell.y));
                vec3 sett = mix(vec3(.225, .218, .208), vec3(.155, .150, .148), smoothstep(-.15, .15, noise(toLevel(s, 20u)).x)); float line = 0.;
                for (int i = 0; i < 4; i++) { vec2 c = vec2((i & 1) == 0 ? -15. : 15., (i & 2) == 0 ? -13. : 13.); line = max(line, 1. - smoothstep(.16, .16 + max(px, .03), abs(length(m - c) - 7.5))); } line = max(line, 1. - smoothstep(.22, .22 + max(px, .03), abs(r - 11.)));
 sett = mix(sett, vec3(.075, .074, .076), line * square * .75); float pass2 = 1. - smoothstep(.9, .9 + max(px, .05), min(abs(m.x), abs(m.y))); sett = mix(sett, vec3(.235, .222, .200), pass2 * square * .55);   // kręgi z ciemnego bazaltu, przejścia z jaśniejszych płyt
                float dirt = noise(toLevel(s, 21u)).x * .5 + noise(toLevel(s, 22u)).x * .3 + noise(toLevel(s, 23u)).x * .3 * (1. - smoothstep(.2, .8, px)); sett *= 1.12 + .17 * dirt; sett = mix(sett, sett * vec3(1.05, 1.0, .92), smoothstep(-.2, .5, noise(toLevel(s, 19u)).x));
                Scan top9 = scan(S_CONCRETE, m9 + one * 9., .9); sett *= mix(vec3(1), top9.rel, .9 * (1. - smoothstep(.03, .12, px))); n = normalize(n + (normalize(vTu) * top9.n.x + normalize(vTv) * top9.n.y) * .8 * close2);
                sett *= mix(1., mix(.80, 1.20, one), close2); sett *= mix(.93, smoothstep(.0, .15, gap) * .52 + .48, close2) * (1. + grain * 1.5); stoneTop = (smoothstep(.0, .22, gap) - .5 + .5 * (one - .5)) * close2 * (1. - green); n = normalize(n + (U.oldAxis * (cell.y - .5) + cross(up, U.oldAxis) * (cell.x - .5)) * .34 * close2 * (1. - green) + (U.oldAxis * (one - .5) + cross(up, U.oldAxis) * (fract(one * 7.) - .5)) * .13 * close2 * (1. - green));
                paved = (1. - green) * (1. - smoothstep(300., 330., far2)); albedo = mix(albedo, sett, paved);
            }
        }
        albedo = winterTint(albedo, (1. - ramp1(chill, 1.5, 9.)) * (urban ? .8 : 1.)); albedo = mix(albedo * mix(.55, 1., smoothstep(0., 3., h)), SNOW, snow * (1. - forest * .45 * (1. - min(U.chill / 8., 1.))));
        if (ice) albedo = mix(vec3(.05, .10, .13), vec3(.74, .80, .85), snow);   // mokry piasek przy wodzie
        // Guma do żucia, niedopałki, suche liście w rynsztoku i olej na miejscach postoju.
        if (urban && px < .035 && plan.z < -.1) {
            Spot q = toLevel(s, 26u); float r1 = node(q.face, 140u, q.x, q.y), r2 = node(q.face, 141u, q.x, q.y), a = node(q.face, 142u, q.x, q.y); vec2 g = (vec2(q.fx, q.fy) - .5 - .3 * vec2(r2, a)) * (FACE_M / 67108864.); float near4 = 1. - smoothstep(.012, .035, px), gutter = smoothstep(.9, .0, abs(plan.x - .15)), foot2 = smoothstep(-1.1, -.1, plan.w); a *= 3.14; g = mat2(cos(a), sin(a), -sin(a), cos(a)) * g;
            if (r1 > .72 && plan.x < 0.) albedo *= mix(1., .45, near4 * smoothstep(.020, .016, length(g * vec2(1., 1.2)))); else if (r1 < -.80 + .5 * gutter + .3 * foot2) { if (abs(g.y) < .0045 && abs(g.x) < .018) albedo = mix(albedo, g.x > .006 ? vec3(.30, .17, .07) : vec3(.48, .47, .44), near4); }
            else if (r2 < -.85 + 1.15 * gutter * U.grime + .4 * foot2 * U.grime && length(g * vec2(1., 1.9)) < .035) albedo = mix(albedo, mix(vec3(.17, .10, .040), vec3(.19, .155, .050), fract(r1 * 9.)) * (.6 + .8 * smoothstep(.0, .006, abs(g.y))), near4); }
        if (urban && px < .3 && plan.x > .4 && plan.x < 2.2) albedo *= 1. - .45 * smoothstep(.25, .6, noise(toLevel(s, 22u)).x) * smoothstep(0., .4, noise(toLevel(s, 24u)).x + .3);
        // Studzienki: właz z żeliwa w betonowym pierścieniu na jezdni i na placach, kratka ściekowa przy krawężniku.
        float iron = 0.; if (urban && px < .10 && plan.z < -.5 && plan.w < -.9) {
            Spot m = toLevel(s, 19u); vec2 at = .5 + .33 * vec2(node(m.face, 112u, m.x, m.y), node(m.face, 113u, m.x, m.y)), q = (vec2(m.fx, m.fy) - at) * (FACE_M / 524288.); float R = length(q);
            bool street = plan.x > .8, square2 = paved > .5 || plan.x < -3.4; if (R < .46 && node(m.face, 111u, m.x, m.y) > (street ? -.55 : .10) && (street || square2)) {
                float turn2 = node(m.face, 114u, m.x, m.y) * 3., e = px * .6 + .002, disc = smoothstep(.315 + e, .315 - e, R), ring = smoothstep(.43 + e, .43 - e, R) * (1. - disc), slit = smoothstep(.013 + e, .013 - e * .5, abs(R - .318)); vec2 t = mat2(cos(turn2), sin(turn2), -sin(turn2), cos(turn2)) * q; float sharp2 = 1. - smoothstep(.006, .025, px);
                vec2 k = fract(t / .052) - .5; float stud = smoothstep(.30, .20, max(abs(k.x), abs(k.y))) * step(R, .262), rib = smoothstep(.008, .004, abs(R - .278)), hole = smoothstep(.016, .011, length(vec2(abs(t.x) - .20, t.y))); float up2 = max(stud, rib);
                vec3 pig = mix(vec3(.060, .056, .054), vec3(.125, .070, .042), smoothstep(-.1, .5, noise(toLevel(s, 24u)).x + .6 * noise(toLevel(s, 27u)).x)) * mix(1., .55 + .85 * up2, sharp2) * (1. - .85 * hole * sharp2);
                albedo = mix(albedo, vec3(.215, .205, .190) * (1. + grain * 2.), ring); albedo = mix(albedo, pig, disc); albedo *= 1. - .75 * slit; iron = max(disc, ring); stoneTop = mix(stoneTop, up2 * sharp2, disc); n = normalize(mix(n, up - (normalize(vTu) * k.x + normalize(vTv) * k.y) * stud * sharp2 * .5, disc));
            }
        }
        if (urban && px < .08 && plan.x > -.05 && plan.x < .75 && paved < .5) {
            vec3 q = gully(s, i, uv, px); vec2 d = abs(q.xy) - vec2(.30, .19); float e = px * .6 + .003, body = smoothstep(e, -e, max(d.x, d.y)), frame = body * smoothstep(-.035 - e, -.035 + e, max(d.x, d.y)), sharp2 = 1. - smoothstep(.008, .030, px); float bar = smoothstep(.22, .30, abs(fract(q.x / .050) - .5)) , mid2 = smoothstep(.016, .010, abs(q.y));
            vec3 grid = mix(vec3(.075, .060, .050) * .55, mix(vec3(.004), vec3(.085, .066, .052), max(bar, mid2)), sharp2); albedo = mix(albedo, mix(grid, vec3(.10, .078, .060), frame), body); iron = max(iron, body); albedo = mix(albedo, MUD * .8, .55 * U.grime * smoothstep(.55, .0, max(d.x, d.y)) * (1. - body));
        }
        // Błoto i kałuże: woda stoi tam, gdzie grunt jest niżej, więc jej brzeg wynika z nierówności, a nie z narysowanej plamy.
        if (!ice && snow < .5) n = normalize(n - (normalize(vTu) * bump.x + normalize(vTv) * bump.y) * rugged * (1. - rock * .5));
        float close3 = 1. - smoothstep(.35, 1.1, px);
        if (close3 > 0. && !ice && U.wet + U.grime > 0.) {
            float level = 1. - smoothstep(.05, .16, steep), desert = bare * (1. - smoothstep(38., 52., lat)), rain = U.wet * (1. - desert) * (1. - snow); if (!urban) soil = clamp(max(max(crop, veg * .8), max(forest, scree)), 0., 1.) * (1. - .75 * town);
            float a = noise(toLevel(s, 20u)).x, b = noise(toLevel(s, 21u)).x, c = noise(toLevel(s, 22u)).x, d = noise(toLevel(s, 23u)).x * (1. - smoothstep(.3, .7, px)), f = noise(toLevel(s, 25u)).x * (1. - smoothstep(.08, .2, px)), k = noise(toLevel(s, 27u)).x * (1. - smoothstep(.02, .05, px));
            float bed = a * .15 + b * .24 + c * .32 + d * .20 + f * .035 + k * .012 + stoneTop * .05 - kerb * .16 - foot * .04;   // względna wysokość gruntu
            float drain = urban && px < .12 && plan.x > -2.5 && plan.x < 4. ? gully(s, i, uv, px).z : 9.;   // przy kratce woda spływa
            float line = mix(-.62, -.25, rain) + .03 * paved - (urban ? .24 : .20) * soil * (1. - .7 * crop), depth = (line - bed) * level - .28 * smoothstep(3.6, .5, drain) * float(paved < .5), pool = (1. - .9 * iron) * smoothstep(0., .012 + px * .25, depth) * step(.001, rain) * close3, damp = max(pool, (.18 + .82 * smoothstep(-.34, .0, depth) - .25 * stoneTop) * rain * 1.5 * close3); damp = min(damp, 1.);
            // Osad: brązowa obwódka po wyschniętej wodzie, ziemia naniesiona z trawników, brud pod ścianami i w fugach.
            float rim = smoothstep(-.17, -.02, depth) * (1. - pool) * level, silt2 = (1. - .92 * snow) * clamp(U.grime * (.55 * rim * (.6 + .8 * d + .6 * f) * (1. - iron) + .60 * foot * (.7 + c) + .50 * kerb + .60 * smoothstep(-.10, .75, c * .5 + d * .5 + a * .4 + f * .2) + .10 - stoneTop * .55 * close3), 0., .85) * close3 * (1. - .9 * iron) * (urban && paved < .5 ? mix(1., .42, smoothstep(.5, 1.6, plan.x)) : 1.);   // koła samochodów zmywają jezdnię, brud zostaje przy krawężniku
            albedo = mix(albedo, MUD * (1.15 + grain * 2. + .25 * f), silt2 * (1. - .6 * veg * float(!urban)) * (1. - .92 * forest));
            if (soil > .3) albedo = mix(albedo, MUD * (1. + .35 * d + .30 * f + grain), clamp(rim * 1.3 + pool, 0., 1.) * soil * min(U.grime + U.wet, 1.) * (1. - .6 * forest) * (1. - snow));
            if (urban && px < .03) { Spot g = toLevel(s, 25u); vec2 at = vec2(node(g.face, 90u, g.x, g.y), node(g.face, 91u, g.x, g.y)) * .33 + .5; float sz = .035 + .035 * node(g.face, 92u, g.x, g.y); albedo *= 1. - .55 * U.grime * step(.35, node(g.face, 93u, g.x, g.y)) * smoothstep(sz + .02, sz, length(vec2(g.fx, g.fy) - at)) * (1. - smoothstep(.012, .03, px)) * (1. - green2(plan, px)); }   // gumy do żucia i kapsle
            albedo = mix(albedo, albedo * albedo * 1.4 + albedo * .34, damp * (1. - .5 * veg * float(!urban)));   // mokre jest ciemniejsze i bardziej nasycone
            albedo = mix(albedo, mix(albedo * .75, MUD * .75, smoothstep(.0, .16, depth) * mix(.45, .95, soil)), pool);
            mirror = max(pool, damp * mix(.27, .40, paved) * (1. - soil)); shine = damp; n = normalize(mix(n, up, pool));
        }
    }
    h = max(h, 0.);
    vec3 light = sunlight(h, mu) * max(dot(n, U.sun), 0.) * smoothstep(-.02, .05, mu + .02);
    float open3 = 1.; if (dist < FAR_CLUMPS) light *= open3 = mix(treeShadow(vPos), 1. - .62 * forest * treeCover(dist), max(smoothstep(U.lightSpan * .75, U.lightSpan, dist), smoothstep(70., 170., U.h - U.groundH)));   // dalej cień lasu z grubsza
    if (light.g > 0. && dist < 3e5 && shadowed(vPos + up * .02)) light = glint = vec3(0);
    if (shine > 0.) {   // blask Słońca na wodzie i na mokrym bruku
        vec3 H = normalize(v + U.sun); float nh = max(dot(n, H), 0.), nv = max(dot(n, v), .05), a2 = mix(.05, .0012, smoothstep(.5, .95, mirror)), D = a2 / (PI * pow(nh * nh * (a2 - 1.) + 1., 2.));
        glint += sunlight(h, mu) * open3 * shine * min(D * (.02 + .98 * pow(1. - max(dot(H, v), 0.), 5.)) / (4. * nv), 12.) * step(0., mu) * max(dot(n, U.sun), 0.) * float(light.g > 0.);
    }
    // Noc: lampy przy ulicach i światła miast, które z orbity zlewają się w plamy.
    float lamps = nightLamps(sunlight(h, mu).g + skylight(h, mu).g); vec3 lampGlow = vec3(0);
    if (lamps > 0. && !water) {
        // Latarnie: krąg światła co ok. 19 m przy jezdni. Z daleka kręgi zlewają się w ich średnią.
        Spot ls = toLevel(s, 19u); vec2 lp = (vec2(ls.fx, ls.fy) - .5 - .12 * vec2(node(ls.face, 80u, ls.x, ls.y), node(ls.face, 81u, ls.x, ls.y))) * 19.; float pool = mix(.42, .16 + 1.45 * exp(-dot(lp, lp) / 26.) * smoothstep(9.4, 5., max(abs(ls.fx - .5), abs(ls.fy - .5)) * 19.), 1. - smoothstep(4., 14., px));
        if (urban) lampGlow = vec3(1., .66, .34) * (smoothstep(-10., 0., plan.x) + .45 * (1. - smoothstep(-1., 1., plan.z)) + .06) * pool * .0062;
        else if (town > 0. || cb.x > 0.) {
            float t = max(town, cb.x * smoothstep(60., 350., px)), near3 = 1. - smoothstep(5., 16., px), street = .36; if (near3 > 0.) { Lot lot = lotAt(s); street = mix(street, lot.type == 1u ? smoothstep(-6., 0., streetDepth(lot)) : .02, near3); }
            float dots = mix(1., .3 + 2. * smoothstep(.15, .7, noise(toLevel(s, 18u)).x), smoothstep(8., 40., px) * (1. - smoothstep(40., 120., px))); lampGlow = vec3(1., .64, .32) * t * street * pool * dots * mix(mix(.0145, .0062, near3), .030, smoothstep(12., 400., px));
        }
        lampGlow *= mix(1., clamp(dot(albedo, vec3(.333)) / .13, 0., 2.), 1. - smoothstep(.3, 2., px));   // z bliska lampa oświetla bruk, a nie zasłania go poświatą
        extra += lampGlow * lamps;
    }
    float open = urban ? mix(.45, 1., smoothstep(0., 11., -plan.w)) : 1.;
    if (urban && px < .06 && !water && plan.z < .02 && plan.z > -1.2) {   // cień murka i zasłonięcie nieba tuż przy nim
        open *= mix(.45, 1., smoothstep(-.06, -.42, plan.z) ); vec3 S = U.sun - up * mu; float reach = min(.18 * length(S) / max(mu, .05), 1.1); S /= max(length(S), 1e-4); float hit = 0.; vec4 at; for (int i = 1; i < 4; i++) { cityMap(vPos + S * reach * float(i) / 3.2, px, at); hit = max(hit, smoothstep(-.09, -.03, at.z)); } light *= 1. - hit * step(plan.z, -.05); glint *= 1. - hit; }   // przy ścianach mniej nieba
    // Pod koronami niebo prawie nie dochodzi, a to, co dochodzi, jest zielonkawe.
    vec3 canopy = mix(vec3(1), vec3(.26, .34, .20), forest * treeCover(dist) * float(!water));
    outDirect = vec4(albedo * light / PI + glint, mirror);
    float rt = rtShare(dist); outAmb = vec4(albedo * mix(canopy, vec3(1), rt * float(urban)) * mix(open, 1., rt) * (skylight(h, mu) * (.55 + .45 * dot(n, up)) * mix(1., mix(.55, 1., smoothstep(-1.1, .4, e.rel)), e.mount) + NIGHT) / PI, 1);
    outColor = vec4(extra, 1);
    outDist = vec2(dist, 1);
}
