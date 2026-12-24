// Elewacje i dachy liczone wzorem: styl wynika z wysokości, powierzchni i numeru budynku.
#define SOOTY vec3(.05, .047, .044)
// Okna są naprawdę wgłębione: promień wzroku przesuwa się w głąb muru, a za szybą trafia w ściany pokoju.
struct Surface { vec3 albedo; float glass; vec3 glow; float lit, open; vec2 tilt; };   // glass: szyba odbijająca niebo; lit: ile Słońca wpuszcza gzyms i wnęka; open: ile widać nieba; tilt: krzywizna szyby
struct Look { vec3 eye, sun; float k, top; };   // eye i sun w osiach ściany: wzdłuż, w głąb (Słońce: na zewnątrz), w górę; k: okien na metr; top: kalenica
float band(float x, float a, float b, float w) { return clamp((x - a) / w + .5, 0., 1.) * clamp((b - x) / w + .5, 0., 1.); }
float inside(vec2 p, vec2 lo, vec2 hi, vec2 w) { return band(p.x, lo.x, hi.x, w.x) * band(p.y, lo.y, hi.y, w.y); }
float grit(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f); uvec2 u = uvec2(ivec2(i) + 65536); return mix(mix(h1(u.x * 73u + u.y * 9176u), h1((u.x + 1u) * 73u + u.y * 9176u), f.x), mix(h1(u.x * 73u + (u.y + 1u) * 9176u), h1((u.x + 1u) * 73u + (u.y + 1u) * 9176u), f.x), f.y); }
#include "signs.glsl"
bool flipText = false; vec3 glassTint = vec3(1);   // odcień szyby: czyta go też odbicie w building.frag
// Otwór okna. rise: wysokość łuku u góry, -1: okrągły świetlik.
float opening(vec2 p, vec2 lo, vec2 hi, vec2 w, float rise) {
    float a = inside(p, lo, hi, w); if (rise == 0.) return a; vec2 h = (hi - lo) * .5, c = (hi + lo) * .5; if (rise > 0.) { c.y = hi.y - rise; h.y = rise; if (p.y <= c.y) return a; }
    return a * clamp((1. - length((p - c) / h)) / max(w.x / h.x, w.y / h.y) + .5, 0., 1.);
}
// Stolarka: biały plastik, krem, brązy, antracyt, czarna stal, zieleń, spłowiałe drewno, tlenkowa czerwień, granat.
vec3 joinery(float r) { vec3 c[10] = vec3[](vec3(.66, .66, .65), vec3(.56, .51, .40), vec3(.19, .10, .055), vec3(.085, .050, .032), vec3(.075, .080, .086), vec3(.020, .021, .022), vec3(.055, .11, .075), vec3(.30, .28, .25), vec3(.22, .060, .040), vec3(.045, .075, .13)); return c[int(r * 9.99)]; }
// Szprosy, cut: 0 dwa skrzydła, 1 trzy, 2 dwa i nadświetle, 3 drobna krata, 4 jedna szyba, 5 okno podnoszone, 6 krzyż, 7 szeroka szyba z wąskim uchyłem. g: 0..1 w otworze, t: grubość.
float bars(vec2 g, vec2 t, int cut, vec2 w) {
    #define V(k) band(g.x, (k) - t.x * .5, (k) + t.x * .5, w.x)
    #define H(k) band(g.y, (k) - t.y * .5, (k) + t.y * .5, w.y)
    if (cut == 0) return V(.5); if (cut == 1) return max(V(.333), V(.667)); if (cut == 2) return max(H(.70), V(.5) * step(g.y, .70)); if (cut == 4) return 0.; if (cut == 5) return H(.52); if (cut == 6) return max(V(.5), H(.55)); if (cut == 7) return V(.72);
    t *= .6; return max(max(V(.333), V(.667)), max(H(.25), max(H(.5), H(.75))));
}
vec3 bricks(vec2 m, vec3 c, float w) {   // m: metry na ścianie
    vec2 b = vec2(m.x / .26, m.y / .078); b.x += .5 * float(int(floor(b.y)) & 1); vec2 i = floor(b), f = fract(b); float near = 1. - smoothstep(.02, .06, w);
    float r = h1(uint(int(i.x) + 70000) * 31u + uint(int(i.y) + 900) * 7177u), joint = 1. - band(f.x, .04, .96, w / .26) * band(f.y, .13, .87, w / .078);
    return mix(c, mix(c * (.62 + .72 * r), vec3(.36, .34, .31), joint * .8), near);
}

// Język szyldów: 0 polski, 1 angielski, 2 słowa zrozumiałe wszędzie.
uint signTongue() {
    float la = degrees(asin(clamp(U.axis[2].z, -1., 1.))), lo = degrees(atan(U.axis[1].z, U.axis[0].z)); if (la > 49. && la < 55. && lo > 14.1 && lo < 24.2) return 0u;
    return (la > 25. && la < 60. && lo > -130. && lo < -52.) || (la > 50. && la < 59. && lo > -10.7 && lo < 1.8) || (la < -10. && la > -48. && lo > 112.) ? 1u : 2u;
}
// uv: numer okna w poziomie i wysokość nad gruntem; dark: 0 dzień, 1 noc.
Surface facade(vec2 uv, float height, float area, uint seed, float dark, Look L) {
    float r = h1(seed), r2 = h1(seed + 1u), r3 = h1(seed + 2u); Surface s; s.glow = vec3(0); s.lit = s.open = 1.; s.tilt = vec2(0);
    bool tower = height > 75. || (height > 38. && r < .55), block = !tower && height > 19., hall = !tower && height < 14. && area > 2500., home = area < 190. && height < 10., brick = false;
    float storey = tower ? 3.9 : block ? 2.9 : hall ? 5. : home ? 2.9 : 3.5;
    vec3 wall;
    if (tower) wall = mix(vec3(.16, .18, .20), vec3(.42, .40, .37), step(.45, r2) * r3);
    else if (block) { wall = mix(vec3(.47, .45, .41), mix(vec3(.55, .47, .34), vec3(.42, .43, .42), step(.5, r3)), r2); if (r > .78) { brick = true; wall = mix(vec3(.30, .135, .09), vec3(.36, .25, .17), r3); } }
    else if (hall) wall = mix(vec3(.38, .39, .40), vec3(.50, .48, .45), r2);
    else {   // tynki kamienic i domów, co ósmy z cegły
        vec3 pal[8] = vec3[](vec3(.60, .47, .28), vec3(.56, .38, .23), vec3(.52, .32, .25), vec3(.62, .57, .46), vec3(.44, .43, .40), vec3(.47, .49, .38), vec3(.33, .15, .10), vec3(.63, .53, .37)); int p = int(r2 * 7.99); wall = pal[p] * mix(.78, 1.05, r3); brick = p == 6;
    }
    float floors = max(1., round(height / storey)); storey = height / floors; bool attic = uv.y > height + .01; if (attic) storey = 2.7;   // attic: szczyt nad gzymsem
    vec2 scale = vec2(L.k, 1. / storey);   // metry -> ułamek okna
    vec2 q = vec2(uv.x, (attic ? uv.y - height : uv.y) / storey), id = floor(q), f = fract(q), w = max(fwidth(q), vec2(1e-3)); float fine = max(w.x / max(L.k, .05), w.y * storey);   // piksel w metrach
    float wide = tower ? .90 : block ? .56 : hall ? .30 : .42, tall = tower ? .80 : block ? .52 : hall ? .22 : .58, sill = tower ? .10 : hall ? .60 : .24, deep = tower ? .07 : .20;
    vec2 lo = vec2(.5 - wide * .5, sill), hi = vec2(.5 + wide * .5, sill + tall);
    if (attic) id.y += 40.; bool shop = !attic && !tower && !home && !hall && id.y < .5 && r3 > .45, loggia = !attic && block && !shop && id.y > .5 && h1(seed + uint(int(id.x) + 4096) * 131u) < .28;
    // Okna: styl zmienia się z budynkiem, z częścią elewacji (parter, piętra, góra), a w co trzecim domu z każdym piętrem. Lokator mógł wymienić własne.
    uint fk = seed * 3u + (id.y < .5 ? 0u : id.y > floors - 1.5 ? 977u : 313u) + (h1(seed + 30u) < .34 ? uint(int(id.y) + 64) * 331u : 0u), own = seed + uint(int(id.x) + 4096) * 60493u + uint(int(id.y) + 64) * 19349u; float a1 = h1(fk + 31u), a2 = h1(fk + 32u), a3 = h1(fk + 33u), rise = 0.; int cut = int(a3 * 7.99); float paintF = h1(fk + 36u); bool plainW = !attic && !hall && !tower;
    float swap = h1(own + 3u); if (swap < (block ? .34 : home ? .0 : .16)) { cut = int(h1(own + 4u) * 7.99); paintF = h1(own + 5u) < .5 ? .05 : h1(own + 6u); }
    if (plainW) {
        float every = 2. + floor(h1(seed + 34u) * 4.), col = mod(id.x, every); bool odd = col < .5 && h1(seed + 35u) < .6;   // co trzecia, czwarta oś jest inna: klatka schodowa, łazienki
        wide *= mix(.70, 1.42, a1); tall *= mix(.80, 1.26, a2); if (odd) { wide *= h1(seed + 37u) < .5 ? .46 : 1.35; cut = int(h1(fk + 38u) * 7.99); if (h1(seed + 39u) < .4) { sill += .14; tall *= .62; } } wide = min(wide, .84); tall = min(tall, .70);
        lo = vec2(.5 - wide * .5, sill); hi = vec2(.5 + wide * .5, sill + tall); float f1 = h1(fk + 40u), hm = wide / max(L.k, .05) / storey; if (!block || brick) rise = f1 < .52 ? 0. : f1 < .76 ? tall * .16 : f1 < .93 ? min(hm * .5, tall * .45) : 0.;
        if (id.y > floors - 1.5 && floors > 2.5 && !block && h1(seed + 41u) < .22) { float s1 = .30 / storey; lo = vec2(.5 - .52 * L.k, .5 - .52 / storey); hi = vec2(.5 + .52 * L.k, .5 + .52 / storey); rise = -1.; cut = 6; }
    } else if (tower) { sill = mix(.04, .34, a1 * a1); tall = mix(.93, .97, a2) - sill; wide = mix(.74, .96, h1(seed + 31u)); lo = vec2(.5 - wide * .5, sill); hi = vec2(.5 + wide * .5, sill + tall); }
    if (shop) { lo = vec2(.08, .05); hi = vec2(.92, .80); deep = .32; }
    if (loggia) { lo = vec2(.05, .03); hi = vec2(.95, .90); deep = 1.15; } if (shop || loggia || attic) rise = 0.;
    if (attic) { lo = vec2(.5 - .42 * L.k, .16); hi = vec2(.5 + .42 * L.k, .60); }
    float fade = 1. - smoothstep(.30, .85, max(w.x, w.y)), pane = opening(f, lo, hi, w, rise) * (attic ? step(39.5, id.y) * step(id.y, 40.5) * step(.5, id.x) * step(id.x, 1.5) * step(3.2, L.top - height) : 1.), below = step(0., uv.y); vec2 size = hi - lo;
    uint cell = seed + uint(int(id.x) + 4096) * 7919u + uint(int(id.y) + 64) * 104729u; float n = h1(cell), n2 = h1(cell + 5u), n3 = h1(cell + 6u);
    vec2 m = vec2(attic ? uv.x / max(L.k, .05) : uv.x * 3.2, uv.y);   // stałe 3,2 m na okno: L.k z pochodnych drży i przy dużym uv dawało prążki
    vec3 clean = wall;
    if (brick) wall = bricks(m, wall, fine);
    // Ślady czasu: plamy, zacieki pod parapetami, łaty nowego tynku, brud od ulicy.
    float plain = clamp(1.3 - max(w.x, w.y) * 2., 0., 1.), stain = grit(vec2(m.x * .11 + r * 50., m.y * .12)) * .45 + grit(vec2(m.x * .8, m.y * .33)) * .35 + grit(m * 6.) * .20 * (1. - smoothstep(.05, .2, fine));
    wall *= mix(1., .70 + .52 * stain, plain);
    float streak = grit(vec2(m.x * 7., m.y * .22 + r * 9.)) * (1. - smoothstep(.06, .3, fine)), under = band(f.x, lo.x - .03, hi.x + .03, .04) * smoothstep(lo.y - .30, lo.y, f.y) * step(f.y, lo.y);
    if (!tower) { wall *= 1. - .42 * streak * under * fade; wall *= 1. - .22 * streak * smoothstep(3.5, 0., height - uv.y); }
    if (!brick && !tower) wall = mix(wall, clean * mix(.80, 1.16, r3), .55 * smoothstep(.70, .73, grit(m * .37 + r2 * 70.)) * plain);
    wall *= mix(vec3(.50, .47, .44), vec3(1), smoothstep(-.6, 1.1 + stain * 2., uv.y)) * mix(.84, 1., smoothstep(0., 7., uv.y));
    float drop = L.sun.z / max(L.sun.y, .08), up = L.sun.y > 0. ? 1. : 0.;   // o ile w dół pada cień na metr wysięgu
    if (!tower && !hall && !attic) {   // gzyms wieńczący i pasy między piętrami: jasna krawędź, a pod nią cień
        float top = height - uv.y, cap = band(top, -.1, .30, fine); wall = mix(wall, clean * 1.12, cap * .8); s.lit *= 1. - up * (1. - cap) * smoothstep(.12, -.12, top - .30 - .30 * drop); s.open *= mix(.62, 1., smoothstep(.2, 1.3, top));
        if (!block && !home) { float line = band(f.y, 0., .05, w.y) * step(.5, id.y), sh = .11 * drop / storey; wall = mix(wall, clean * 1.10, line * fade * .8); s.lit *= 1. - fade * up * step(id.y + 1.5, floors) * smoothstep(-w.y, w.y, f.y - 1. + sh); }
        if (block && !brick) { float seam = 1. - band(f.x, .012, .988, w.x) * band(f.y, .02, .98, w.y); wall *= 1. - .28 * seam * fade; }   // złącza płyt
    }
    if (tower) { float mull = band(f.x, .0, .06, w.x) + band(f.y, .0, .10, w.y); wall *= 1. - .3 * clamp(mull, 0., 1.) * fade; }
    if (!tower && !hall && !shop && !loggia && (!attic || (id.y < 40.5 && id.x == 1. && L.top - height > 3.2))) {   // opaska i parapet
        vec2 b = vec2(.07 * L.k, .07 / storey); if (rise != 0. || a1 > .3) b *= mix(.8, 2.1, a2); float rim = opening(f, lo - b, hi + b, w, rise > 0. ? rise + b.y : rise) - pane, ledge = inside(f, vec2(lo.x - 1.6 * b.x, lo.y - 1.5 * b.y), vec2(hi.x + 1.6 * b.x, lo.y - .1 * b.y), w);
        if (r > .35) wall = mix(wall, mix(clean, vec3(.62, .60, .55), .7), clamp(rim, 0., 1.) * fade); wall = mix(wall, vec3(.50, .49, .47), ledge * fade);
    }
    float rail = 0.; if (loggia) { rail = band(f.y, lo.y, lo.y + 1.05 / storey, w.y) * band(f.x, lo.x, hi.x, w.x); wall = mix(wall, mix(vec3(.45, .44, .42), mix(vec3(.24, .30, .28), vec3(.40, .27, .19), r3), step(.62, r2)) * (.8 + .3 * stain), rail * fade); pane *= 1. - rail; }

    // Wnęka: gdzie promień wzroku dochodzi do jej dna i czy dochodzi tam Słońce.
    vec2 g = f + clamp(L.eye.xz / max(L.eye.y, .10) * deep * scale, -size, size); float reach = mix(1., opening(g, lo, hi, w, rise), fade), back = pane * reach, side = pane * (1. - reach);
    vec2 sg = g + L.sun.xz / max(L.sun.y, .06) * deep * scale; float sunny = up * inside(sg, lo, hi, vec2(.03) + w);
    s.lit *= mix(1., mix(.25, 1., .0) * float(g.y < lo.y) + .18, side * fade); s.lit *= mix(1., mix(.6, sunny, fade), back); s.open *= mix(1., g.y > hi.y ? .38 : g.y < lo.y ? .95 : .62, side * fade); s.open *= mix(1., loggia ? .50 : .80, back * fade);
    vec3 reveal = clean * .92;
    float glass = back; vec3 rear = reveal * .9;
    if (loggia) glass = back * mix(.6, inside(g, vec2(.16, .02), vec2(.80, .78), w), fade);
    if (!tower && !hall) {   // rama okna i szczebliny
        vec2 a = loggia ? vec2(.16, .02) : lo, b = loggia ? vec2(.80, .78) : hi, t = vec2(L.k, 1. / storey) * mix(.036, .082, h1(fk + 42u)); if (shop) cut = 4 + int(a3 * 2.) * 3; float sash = 1. - opening(g, a + t, b - t, w, rise > 0. ? max(rise - t.y * .5, 1e-3) : rise); vec2 z = (g - a) / (b - a); sash = max(sash, bars(z, t / (b - a), cut, w / (b - a)));
        vec3 frame = joinery(paintF); float aged = h1(own + 7u) * step(.1, paintF); if (aged > 0. && fine < .03) { frame *= mix(1., .55 + .8 * grit(vec2(g.x * 9., g.y * 90.) + n * 40.), aged * .8 * (1. - smoothstep(.006, .03, fine))); frame = mix(frame, vec3(.27, .24, .20), aged * .6 * smoothstep(.55, .75, grit(m * 21.)) * (1. - smoothstep(.01, .03, fine))); }   // stara farba się łuszczy
        rear = mix(rear, frame, loggia ? inside(g, a, b, w) : 1.); glass *= 1. - sash * fade;
    }
    glass *= below; vec2 zp = clamp((g - lo) / size, 0., 1.);
    // Szyba: odcień i własny poziom brudu. Kurz zbiera się w dolnych rogach, deszcz robi zacieki, ktoś przetarł środek ścierką.
    { float tn = tower ? h1(seed + 50u) : h1(own + 50u); glassTint = tower ? (tn < .28 ? vec3(.62, .92, .80) : tn < .5 ? vec3(.60, .78, 1.08) : tn < .66 ? vec3(1.12, .82, .52) : tn < .82 ? vec3(.95) : vec3(.42, .45, .50)) : mix(vec3(1), tn < .5 ? vec3(.88, 1., .93) : vec3(1.02, .97, .88), .8); }
    float house2 = h1(seed + 51u), one2 = h1(own + 52u), filthy = clamp(U.grime * (tower ? .10 + .22 * one2 * house2 : .05 + .30 * house2 * house2 + .75 * pow(one2, 4.)), 0., .92), film = 0.; vec3 dust = mix(vec3(.17, .155, .13), vec3(.10, .10, .095), house2);
    if (glass <= 0. || fade <= 0.) film = filthy * .5; else if (filthy > .02) { float corner = smoothstep(.55, 1.15, length(vec2(abs(zp.x - .5) * 1.7, 1. - zp.y))), run2 = fine < .09 ? grit(vec2(m.x * 23., m.y * .9 + n * 30.)) * (1. - smoothstep(.02, .09, fine)) : 0., blot = grit(m * 5.3 + n * 60.), wipe = step(.7, one2) * smoothstep(.42, .30, length((zp - vec2(.45, .52)) * vec2(1., .8)) + .08 * blot); film = clamp(filthy * (.42 + .75 * corner + .55 * smoothstep(.45, .85, run2) + .35 * (blot - .4)) * (1. - .75 * wipe), 0., .95); }
    bool boarded = !tower && !shop && !loggia && h1(own + 53u) < .006 + .05 * step(.93, house2);
    // Pokój za szybą: promień trafia w podłogę, sufit, ścianę boczną albo tylną. Zasłony i rolety wiszą tuż za oknem.
    vec3 ray = vec3(L.eye.x * scale.x, L.eye.z * scale.y, max(L.eye.y, .05) / 4.2), from = vec3(clamp(g, .01, .99), 0.), hit = (step(vec3(0), ray) - from) / (ray + vec3(1e-5) * sign(ray + 1e-9)); float t = min(hit.x, min(hit.y, hit.z)); vec3 at = from + ray * t;
    vec3 paper = mix(vec3(.50, .45, .36), vec3(.42, .45, .46), n3) * mix(.7, 1.1, n), room = t == hit.y ? (ray.y > 0. ? vec3(.62) : vec3(.26, .17, .10)) : paper; if (t == hit.z && at.y < .42 && abs(at.x - .3 - .4 * n2) < .26) room = vec3(.17, .11, .08) * (.6 + n);   // mebel pod ścianą
    bool closed = shop && h1(own + 60u) < .16;   // zaciągnięta żaluzja
    if (shop) {   // sklep: półki z towarem, jaśniejszy sufit z lampami, lada
        vec2 q2 = t == hit.z ? vec2(at.x * 9., at.y * 6.) : vec2(at.z * 9., at.y * 6.); vec2 c2 = floor(q2); float goods = h1(cell + uint(int(c2.x) + 40) * 53u + uint(int(c2.y) + 40) * 197u); if (t != hit.y) { room = mix(vec3(.55, .50, .42), .15 + .75 * vec3(goods, fract(goods * 7.3), fract(goods * 13.7)), step(.18, fract(q2.y)) * step(.08, fract(q2.x)) * step(.15, at.y) * step(at.y, .85)); if (at.y < .15) room *= .5; } else if (ray.y > 0.) room = mix(vec3(.7), vec3(2.6, 2.4, 2.1), step(.7, fract(at.x * 3.)) * step(.4, fract(at.z * 4.))); room *= 1.9; }
    float cloth = shop ? 0. : tower ? .75 * step(hi.y - size.y * n3 * step(.45, n), g.y) : max(step(size.x * (.5 - .20 * step(.35, n) * n3), abs(g.x - .5)), step(hi.y - size.y * n3 * step(.80, n2), g.y)); cloth *= float(!loggia);
    vec3 fabric = mix(vec3(.52, .49, .43), mix(vec3(.40, .20, .14), vec3(.30, .33, .30), n2), step(.75, n3)) * (tower ? 1. : .80 + .25 * sin(g.x * 90. + n * 6.) * (1. - smoothstep(.01, .04, w.x)));
    vec3 seen = mix(mix(room, vec3(.34), .45) * .20 * exp(-1.1 * at.z), fabric * .42, cloth), far = vec3(.045, .046, .046) + .05 * n * float(!tower);
    seen *= mix(vec3(1), glassTint, .5); seen = mix(seen, dust, film); far = mix(far, dust, film);
    if (boarded) { vec3 ply = vec3(.27, .19, .115) * (.75 + .5 * grit(vec2(m.x * 2., m.y * 17.) + n * 9.)); rear = seen = far = ply; film = 1.; } if (closed) { vec3 slat = mix(vec3(.30, .31, .32), joinery(n2), .5) * (.65 + .5 * band(fract(m.y / .09), .15, .95, fine / .09)); rear = seen = far = mix(slat, SOOTY, .4 * grit(m * 1.3)); film = 1.; }
    s.albedo = mix(mix(wall, mix(reveal, rear, reach), pane * fade), mix(far, seen, fade), glass); s.glass = glass * (1. - .88 * film); s.lit = mix(s.lit, s.lit * .6, glass);
    s.tilt = (vec2(n2, n3) - .5) * (tower ? .022 : .05) * fade;
    if (boarded || closed) dark = 0.; float awake = tower ? .34 : hall ? .25 : .30, lamp = mix(awake * .8, step(1. - awake, n2 * .5 + n3 * .5 > 0. ? h1(cell + 21u) : 0.) * (.5 + n), fade);
    vec3 cosy = mix(room * 2.1 * (1. - .35 * at.z), fabric * 1.5, cloth);
    s.glow = mix(vec3(1., .62, .28), vec3(.80, .88, 1.), tower ? .45 : step(.85, h1(cell + 9u)) * fade) * glass * lamp * dark * mix(vec3(1), cosy, fade) * (1. - .6 * film);
    if (shop && f.y > .8 && fade > 0.) {   // szyld nad witryną: każdy sklep zajmuje dwie osie, ma własną barwę, napis i czasem świeci
        float u2 = uv.x * .5 + h1(seed + 70u), sid = floor(u2); uint sk = seed + uint(int(sid) + 900) * 6151u; vec2 p = vec2((flipText ? 1. - fract(u2) : fract(u2)) * 6.4, (f.y - .83) * storey); float plate = band(p.x, .25, 6.15, fine) * band(p.y, .0, .50, fine) * step(.14, h1(sk + 1u)); vec3 back2 = joinery(h1(sk + 2u)) * 1.1, ink = dot(back2, vec3(.33)) > .22 ? vec3(.03, .03, .035) : mix(vec3(.75, .73, .68), vec3(.75, .52, .08), step(.7, h1(sk + 3u)));
        uint word = signTongue() * 16u + (uint(int(sid) + 900) * 5u + (seed >> 7u) & 15u), many = signLength(word); float big = .78 + .24 * h1(sk + 4u), wide2 = .25 * big, len = float(many) * wide2, lx = (p.x - 3.2) / wide2 + float(many) * .5, letter = 0.;   // krok 5 z 16: ten sam sklep nie powtarza się w jednej pierzei
        if (lx > 0. && lx < float(many)) { float e = clamp(fine / wide2 * 7., .10, .5); letter = smoothstep(.5 - e, .5 + e, glyphAt(signLetter(word, uint(lx)), vec2(fract(lx), 1. - (p.y - .25) / (.46 * big) - .5))); }
        letter = mix(.33 * band(p.x, 3.2 - len * .5, 3.2 + len * .5, fine) * band(p.y, .11, .39, fine), letter, 1. - smoothstep(.03, .08, fine)); vec3 sign = mix(back2 * (.75 + .35 * stain), ink, letter); s.albedo = mix(s.albedo, sign, plate * fade); s.glass *= 1. - plate; s.glow *= 1. - plate; s.glow += plate * dark * step(.45, h1(sk + 5u)) * mix(back2 * .5, ink * 1.8, letter);
    }
    return s;
}
// Dachy. p: metry względem środka budynku, slope: spadek w tych samych osiach, px: piksel w metrach. bump: pochylenie dachówki w poprzek spadku.
Surface roof(vec2 p, vec2 slope, bool pitched, uint seed, float px, out float bump) {
    float r = h1(seed + 3u), r2 = h1(seed + 4u); Surface s; s.glass = 0.; s.glow = vec3(0); s.lit = s.open = 1.; s.tilt = vec2(0); bump = 0.;
    float spot = grit(p * .22 + r * 90.) * .5 + grit(p * 1.1 + 7.) * .3 * (1. - smoothstep(.4, 1.2, px)) + grit(p * 5.) * .2 * (1. - smoothstep(.08, .3, px)) + .1 * smoothstep(.4, 1.2, px);
    float steep = length(slope); uint u = seed * 13u;
    if (pitched && steep > .05) {
        vec2 dir = slope / steep; float a = dot(p, dir) * sqrt(1. + steep * steep), b = dot(p, vec2(-dir.y, dir.x)), run = grit(vec2(b * 1.6, a * .12) + r * 40.);   // a: w dół połaci, b: w poprzek
        vec3 c; float row, col, near;
        if (r < .82) {   // dachówka: rzędy z cieniem na zakładach, każda sztuka w innym odcieniu
            bool clay = r < .62; row = clay ? .33 : .24; col = clay ? .21 : .28; c = clay ? mix(vec3(.205, .080, .052), vec3(.285, .130, .082), r2) : vec3(.105, .10, .10); near = 1. - smoothstep(row * .22, row * .75, px);
            vec2 g = vec2(b / col, a / row); if (!clay) g.x += .5 * float(int(floor(g.y)) & 1); vec2 i = floor(g), f = fract(g); float one = h1(u + uint(int(i.x) + 5000) * 97u + uint(int(i.y) + 5000) * 7561u);
            c *= mix(1., .66 + .62 * one, near); c = mix(c, c * vec3(.55, .52, .55), step(.94, one) * near); float lap = smoothstep(.0, .22, f.y) * (1. - .55 * smoothstep(.90, 1., f.y)); s.open *= mix(1., .45 + .55 * lap, near); s.lit *= mix(1., .35 + .65 * lap, near); bump = clay ? cos(f.x * 6.2832) * .55 * near : 0.;
        } else {         // blacha na rąbek stojący, zaśniedziała albo malowana
            c = r2 < .3 ? vec3(.16, .29, .24) : mix(vec3(.17, .13, .11), vec3(.24, .245, .25), r2); float f = fract(b / .55), seam = band(f, .0, .07, px / .55); near = 1. - smoothstep(.08, .3, px); c *= 1. - .45 * band(f, .07, .16, px / .55) * near; c *= 1. + .25 * seam * near;
        }
        c *= .66 + .62 * spot; c *= 1. - .30 * run * run; c = mix(c, vec3(.075, .085, .045), .55 * smoothstep(.62, .86, grit(p * .5 + 31.) * .7 + spot * .3) * step(.35, r2));   // zacieki i mech
        vec2 g = vec2(b / 3.4, a / 3.1), i = floor(g), f = (fract(g) - .5) * vec2(3.4, 3.1); uint k = u + uint(int(i.x) + 900) * 613u + uint(int(i.y) + 900) * 3571u;   // okna połaciowe
        if (h1(k) < .13 && steep > .3) { float frame = inside(f, vec2(-.47, -.67), vec2(.47, .67), vec2(px)), glass = inside(f, vec2(-.38, -.58), vec2(.38, .58), vec2(px)); c = mix(c, vec3(.10), frame); c = mix(c, vec3(.05), glass); s.glass = glass; s.open = mix(s.open, 1., frame); bump *= 1. - frame; }
        s.albedo = c; return s;
    }
    // Papa w pasach, żwir albo blacha; zastoiny wody zostawiły ciemniejsze plamy.
    vec3 c = r < .5 ? vec3(.105, .102, .10) : r < .85 ? vec3(.215, .205, .19) : vec3(.33, .32, .30); float turn = r2 < .5 ? p.x : p.y, seam = band(fract(turn), .0, .05, px) * (1. - smoothstep(.1, .5, px)), strip = h1(u + uint(int(floor(turn)) + 5000));
    c *= .60 + .75 * spot; c *= mix(1., .85 + .3 * strip, 1. - smoothstep(.3, 1.2, px)); c *= 1. - .35 * seam; float pool = grit(p * .16 + r2 * 50.); c *= 1. - .30 * smoothstep(.55, .80, pool + (spot - .5) * .35);
    s.albedo = c; return s;
}
