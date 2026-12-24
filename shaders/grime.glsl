// Wilgoć i brud. U.wet: 0 sucho, 1 po ulewie; U.grime: 0 czysto, 1 zwykłe miasto, 2 zaniedbane. Potrzebuje grit i h1.
const vec3 MUD = vec3(.088, .064, .042), SOOT = vec3(.030, .028, .027);
// Zacieki: w każdej kolumnie muru jedna smuga o własnym początku, długości i szerokości. m: metry na ścianie.
float drips(vec2 m, float top, float step1, uint seed) {
    float c = floor(m.x / step1); uint k = seed + uint(int(c) + 4096) * 733u; float a = h1(k), b = h1(k + 1u), d = h1(k + 2u), wide = mix(.03, .16, b * b), from = top * (1. - .75 * d * d), len = mix(.7, 4.5, a), y = from - m.y;
    float x = abs(m.x - (c + .25 + .5 * h1(k + 3u)) * step1 - .05 * (grit(vec2(m.y * 1.3, float(k & 255u))) - .5));
    return step(.35, h1(k + 4u)) * smoothstep(wide, wide * .25, x) * smoothstep(-.05, .10, y) * smoothstep(len, len * .15, y) * (.55 + .45 * grit(vec2(m.x * 40., m.y * 2.)));
}
// Ściana: sadza pod okapem, zacieki, wilgoć ciągnąca od ziemi i błoto rozbryzgane przez deszcz. y: metry nad ulicą, w: piksel w metrach.
void wallGrime(inout vec3 c, vec2 m, float y, float top, float w, uint seed, inout float gloss) {
    if (U.grime + U.wet <= 0. || y < -4.) return; float near = 1. - smoothstep(.02, .10, w), mid = 1. - smoothstep(.15, .80, w), g = min(U.grime, 2.), o = float(seed & 63u);
    float wide = grit(vec2(m.x * .21 + o, m.y * .17)), fine = grit(m * vec2(1.7, .9) + o), film = smoothstep(.40, .85, wide * .65 + fine * .35);
    c = mix(c, SOOT + c * .42, clamp(g * (.42 * film + .75 * smoothstep(3.2, .0, top - y) * grit(vec2(m.x * 2.3, m.y * .25) + o)), 0., .8));
    if (mid > 0.) c = mix(c, SOOT + c * .30, clamp(g * .95 * mid * max(drips(m, top, .85, seed), near > 0. ? .7 * drips(m + 31., top, .37, seed + 9u) : 0.), 0., .8));
    if (y < 3.4 && (seed & 3u) == 1u && mid > 0.) {   // co czwarty dom: odpadł tynk i widać cegłę
        float hole = grit(m * vec2(.55, .75) + o) * .62 + grit(m * 2.9) * .26 + grit(m * 11.) * .12, lim = .62 + .10 * smoothstep(.6, 3.4, y) + .12 * (1. - min(g, 1.)), open = smoothstep(lim, lim + .012 + w * .5, hole) * min(g, 1.) * smoothstep(3.4, 2.6, y);
        c = mix(c, c * .55, smoothstep(lim - .05, lim, hole) * (1. - open) * near * .6); c = mix(c, scan(S_OLDBRICK, m, 1.9).col * (.60 + .5 * fine), open * mid);
    }
    if (y > 2.2) return;
    float edge = .30 + .75 * grit(vec2(m.x * .8 + o, 1.)) + .25 * grit(vec2(m.x * 4., 2.)), damp = smoothstep(edge + .12, edge - .25, y) * U.wet; c *= mix(vec3(1), vec3(.60, .56, .50), damp); gloss += .35 * damp;
    c = mix(c, vec3(.46, .45, .42), .30 * g * near * smoothstep(.10, .0, abs(y - edge - .10)) * grit(m * 9.));   // wykwity soli nad wilgocią
    if (y < 1.6) {   // im niżej, tym gęstsze kropki błota; w dali zostaje ich średnia
        float dense = exp(-max(y, 0.) * 3.2) * (.55 + .45 * fine), dots = smoothstep(1.02 - dense, 1.10 - dense, max(grit(m * 23. + o), grit(m * 61.) * .96)); c = mix(c, MUD * (.8 + .5 * fine), clamp(g * mix(dense * .55, dots * .85 + .35 * dense * dense, near), 0., .9));
    }
}
// Nierówności tynku: pochylenie w poprzek i w pionie. W ostrym świetle to one odróżniają mur od papieru.
vec2 plaster(vec2 m, float w) {
    float a = 1. - smoothstep(.05, .28, w), b = 1. - smoothstep(.004, .02, w); if (a <= 0.) return vec2(0); vec2 e = vec2(.02, 0);
    #define LUMP(q) (grit((q) * 2.1) * .026 + grit((q) * 7.3 + 5.) * .011 + (b > 0. ? b * grit((q) * 31.) * .0028 : 0.))
    float h = LUMP(m); return vec2(LUMP(m + e.xy) - h, LUMP(m + e.yx) - h) / e.x * a;
}
