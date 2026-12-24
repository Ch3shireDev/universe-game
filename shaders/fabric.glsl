// Materiały brył: płótno, drewno, metal, kamień, tynk. Wzór leży w bryle (p: metry od jej środka), a nie na ścianach, więc nie rozciąga się
// na skosach. seed jest inny dla każdego przedmiotu. Zwraca barwę; bump: pochylenie w osiach bryły, gloss: połysk.
float g3(vec3 p, vec3 n) {   // szum na powierzchni bryły: rzut na płaszczyznę, na którą patrzy ściana
    vec3 a = abs(n); return a.z > a.x && a.z > a.y ? grit(p.xy + p.z * .37) : a.x > a.y ? grit(p.yz + p.x * .37 + 40.) : grit(p.xz + p.y * .37 + 80.);
}
Scan scan3(float layer, vec3 p, vec3 n, float size) { vec3 a = abs(n); return scan(layer, a.z > a.x && a.z > a.y ? p.xy : a.x > a.y ? p.yz : p.xz, size); }
vec3 stuff(uint kind, vec3 c, vec3 p, vec3 n, uint seed, float w, out vec3 bump, inout float gloss) {
    bump = vec3(0); float r1 = h1(seed), r2 = h1(seed + 1u), r3 = h1(seed + 2u), near = 1. - smoothstep(.002, .010, w), mid = 1. - smoothstep(.02, .10, w); vec3 o = vec3(r1, r2, r3) * 50.; const vec2 AX = vec2(.755, .656);
    if (kind == 4u) {   // płótno: cztery kliny ze szwami, zmarszczki od szczytu, zacieki z obwódką, wyblakłe i zabrudzone miejsca, splot z bliska
        vec2 q = vec2(dot(p.xy, AX), dot(p.xy, vec2(-AX.y, AX.x))), a = abs(q); float edge = max(a.x, a.y), side = a.x > a.y ? q.y : q.x, slope = side / max(edge, .05), wedge = a.x > a.y ? (q.x > 0. ? 0. : 1.) : (q.y > 0. ? 2. : 3.); bool flap = abs(n.z) < .35;
        float roll2 = r1; if (roll2 > .86) c = vec3(.235, .050, .042); else if (roll2 > .76) c = vec3(.060, .125, .085); else c *= mix(vec3(.80, .72, .56), vec3(1.02, 1., .97), r2);   // większość kremowa, każda inaczej wypłowiała
        if (r3 > .70 && roll2 <= .76) c = mix(c, r2 > .5 ? vec3(.24, .06, .05) : vec3(.07, .13, .20), step(.5, fract((flap ? side : side) * 2.1 + .25)) * (flap ? .85 : .0));   // lambrekin w pasy
        c *= .90 + .20 * h1(seed + uint(wedge) * 7u + 9u);
        float fold = grit(vec2(slope * 9. + wedge * 13., edge * .8) + o.xy), fine = grit(vec2(slope * 31., edge * 2.2 + wedge * 7.) + o.yz), sag = grit(q * 1.6 + o.xy); bump.xy += (a.x > a.y ? vec2(-AX.y, AX.x) : AX) * ((fold - .5) * .50 + (fine - .5) * .28 * mid) * (flap ? .5 : 1.); c *= .80 + .26 * fold + .14 * fine * mid;
        float tide = sag * .7 + grit(q * 5.1 + o.zx) * .3, ring = smoothstep(.035, .0, abs(tide - .58)) + .7 * smoothstep(.025, .0, abs(tide - .40)); c = mix(c, c * vec3(.62, .53, .40), clamp(U.grime * (.32 * ring + .38 * smoothstep(.45, .85, tide) + .45 * smoothstep(1.45, 1.92, edge) * fine), 0., .85));
        float seam = min(abs(a.x - a.y) * .7, flap ? 9. : abs(edge - 1.80)); c *= 1. - .32 * smoothstep(.012 + w, .004, seam) * mid; bump.z += .5 * smoothstep(.05, .0, seam) * mid; if (near > 0.) { vec2 t = fract(vec2(side, flap ? p.z : edge) * 330.); c *= mix(1., .84 + .32 * abs(t.x - .5) + .32 * abs(t.y - .5), 1. - smoothstep(.0006, .002, w)); }
        vec2 cell = floor(q * 2.6 + o.xy), in2 = fract(q * 2.6 + o.xy) - .5; uint k = seed + uint(int(cell.x) + 99) * 131u + uint(int(cell.y) + 99) * 977u; if (h1(k) > .93 && n.z > .3) c = mix(c, vec3(.52, .51, .46), smoothstep(.075, .05, length(in2 - (vec2(h1(k + 1u), h1(k + 2u)) - .5) * .6) + .04 * grit(q * 40.)));   // ślady gołębi
        Scan q9 = scan(S_LINEN, vec2(side, edge) + r1 * 9., .55); c *= mix(vec3(1), vec3(dot(q9.rel, vec3(.333))), .9); bump.xy += q9.n * .5; gloss = .03; return c;
    }
    if (kind == 6u) {   // drewno: deski o własnym odcieniu, słoje wygięte wokół sęków, spękania, starty lakier na krawędziach
        vec3 a = abs(n); bool flat3 = a.z > .7; vec2 q = flat3 ? vec2(dot(p.xy, AX), dot(p.xy, vec2(-AX.y, AX.x))) : vec2(dot(p.xy, normalize(vec2(-n.y, n.x) + 1e-5)), p.z); float board = floor(q.y / .118 + r2), v = fract(q.y / .118 + r2); uint k = seed + uint(int(board) + 50) * 613u; float b1 = h1(k), b2 = h1(k + 1u);
        Scan q9 = scan(S_PLANKS, vec2(q.y + b2 * .4, q.x + b1 * 7.), 1.6); c *= mix(vec3(1), q9.rel, .85);
        vec2 g = vec2(q.x * 1.1 + b1 * 30., (v - .5) * .118); float kx = fract(g.x * .55) - .5; float knot = length(vec2(kx * 1.8, g.y - (b2 - .5) * .07) * vec2(1., 1.6)); float bend = .035 * exp(-knot * knot * 260.) * step(.45, b1);
        float ring = grit(vec2(g.x * .9, (g.y + bend * sign(g.y + .001)) * 120. + 2.5 * grit(vec2(g.x * 2.2, b2 * 9.)))), pore = grit(vec2(g.x * 14., g.y * 900.)); c *= (.62 + .62 * b1) * mix(vec3(1), mix(vec3(1.10, .98, .85), vec3(.85, .95, 1.05), b2), .7); c *= mix(1., .60 + .72 * ring, mid) * mix(1., .80 + .40 * pore, near);
        c = mix(c, c * .28, smoothstep(.020, .008, knot * step(.45, b1) + 9. * step(b1, .45)) * mid); float gap = min(v, 1. - v) * .118; c *= 1. - .70 * smoothstep(.0045 + w, .0015, gap) * mid; bump.z += (v - .5) * .25 * smoothstep(.02, .0, gap) * mid + (ring - .5) * .12 * mid;
        float worn = smoothstep(.55, .80, grit(q * vec2(2.3, 5.) + o.xy) * .6 + grit(q * vec2(9., 17.)) * .4); c = mix(c, vec3(dot(c, vec3(.33))) * 1.7 + .03, .55 * worn); gloss = .22 * (1. - worn) * (.5 + .5 * ring); c = mix(c, c * .55, .5 * U.grime * smoothstep(.4, .8, grit(q * 1.7 + o.yz))); return c;
    }
    if (kind == 3u || kind == 5u) {   // metal: malowane żeliwo z rdzą tam, gdzie odpryskło, albo brąz z patyną spływającą w dół
        bool bronze = c.r > c.b * 1.25 || c.g > c.r * 1.08; float run = grit(vec2(dot(p.xy, vec2(7., 5.)), p.z * .9) + o.xy), blot = g3(p * 3.1 + o, n), fine = g3(p * 21. + o, n), chip = smoothstep(.60, .68, blot * .55 + fine * .45);
        if (bronze) { float green = smoothstep(.42, .78, run * .55 + blot * .45 + .18 * n.z); c = mix(c * (.75 + .5 * fine), vec3(.105, .185, .145) * (.7 + .6 * fine), green * .80); c = mix(c, vec3(.22, .14, .07), .5 * smoothstep(.72, .9, blot) * (1. - green)); gloss = .55 * (1. - .8 * green); }
        else { c *= .75 + .5 * blot; c = mix(c, mix(vec3(.17, .070, .032), vec3(.09, .042, .026), fine), chip * min(U.grime, 1.) * .85); c = mix(c, c + vec3(.05, .024, .012), .7 * smoothstep(.55, .8, run) * min(U.grime, 1.)); gloss = .35 * (1. - chip) * (.6 + .4 * blot); }
        Scan q9 = scan3(bronze ? S_METAL : S_RUST, p + o, n, 1.3); c *= mix(vec3(1), vec3(dot(q9.rel, vec3(.333))), .7); bump = (vec3(fine, g3(p * 21. + o + 9., n), g3(p * 21. + o + 17., n)) - .5) * .22 * mid; return c;
    }
    // Kamień: ciepły to piaskowiec w warstwach z wykwitami żelaza, chłodny to granit z ziarnem kwarcu, skalenia i miki.
    float warm = smoothstep(1.12, 1.45, c.r / max(c.b, .01)), big = g3(p * 1.3 + o, n), med = g3(p * 5.3 + o, n), fine = g3(p * 26. + o, n); vec3 sand = c, grain = c;
    if (warm > 0.) { float bed = grit(vec2(p.z * 23. + 2.2 * big + 1.1 * med, r1 * 40.)), iron = smoothstep(.50, .72, grit(vec2(p.x * .9 + p.y * .4, p.y * 2.7 + p.z * 5.) + 2.4 * big + o.xy)); sand = c * (.68 + .40 * big + .16 * med) * (.86 + .28 * bed) * (.88 + .24 * fine * mid); sand = mix(sand, c * vec3(.88, .70, .52), .55 * iron); sand = mix(sand, c * .52, .55 * smoothstep(.58, .85, med)); }
    if (warm < 1.) { grain = c * (.78 + .28 * big + .16 * med); if (mid > 0.) { vec3 a = abs(n); vec2 q = (a.z > .6 ? p.xy : a.x > a.y ? p.yz : p.xz) * 105.; vec2 i = floor(q + .7 * vec2(grit(q * .8), grit(q * .8 + 9.))); float s = h1(uint(int(i.x) + 9000) * 73u + uint(int(i.y) + 9000) * 9176u); grain *= mix(1., s < .18 ? .38 : s < .55 ? .92 : s < .85 ? 1.22 : 1.55, 1. - smoothstep(.004, .016, w)); } float vein = smoothstep(.012, .0, abs(big - .5)) * step(.6, r3); grain = mix(grain, c * 1.6, .5 * vein); }
    bump = (vec3(med, g3(p * 5.3 + o + 9., n), g3(p * 5.3 + o + 21., n)) - .5) * .16 * mid + (vec3(fine, g3(p * 26. + o + 9., n), g3(p * 26. + o + 21., n)) - .5) * .14 * near; gloss = .06 * (1. - warm); Scan q9 = scan3(warm > .5 ? S_PLASTER : S_CONCRETE, p + o, n, 1.7); return mix(grain, sand, warm) * mix(vec3(1), q9.rel, .75);
}
