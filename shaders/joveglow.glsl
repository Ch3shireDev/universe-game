// Wnętrze Jowisza poniżej światła dziennego: gaz rozgrzany ściskaniem świeci sam. Dołączaj po jovecloud.glsl.
// Temperatura z tabeli w src/jupiter.hpp (JOVE), tu wzorem: poniżej 5% błędu między 187 a 1500 km.
float joveKelvin(float h) { if (ice > 0) return (ice == 1 ? 76. : 72.) + (ice == 1 ? .85e-3 : 1.1e-3) * max(-h, 0.); return 537. * pow(max(-h * 1e-3, 90.) / 187., .73); }
// Żar ciała doskonale czarnego w trzech barwach (wzór Wiena). Od pierwszego żaru do bieli jasność rośnie sto milionów razy; tu ta skala jest ściśnięta potęgą 0,6.
vec3 glowOf(float T) { return .085 * exp(min(-14152. * (1. / T - 1. / 1250.), 9.)) * vec3(1., 1.26 * exp(-2573. / T), 3.6 * exp(-7355. / T)); }
// Piętra skroplonych soli i skał: x chlorek potasu (ok. 350 barów), y siarczek sodu (ok. 800), z krzemiany. Dwa pierwsze według modeli równowagi chemicznej, trzecie w przybliżeniu.
vec3 saltDecks(float h) { if (ice > 0) return vec3(0); vec3 z = (vec3(h) + vec3(385e3, 520e3, 1120e3)) / vec3(22e3, 34e3, 110e3); return exp(-z * z); }
float glowCell(vec3 q, float tile, float ds) { float l = max(log2(ds * 64. / tile), 0.); return (textureLod(shapeT, q / tile, l).r - .54) * .64 + (textureLod(shapeT, q.yzx / tile * 4., l + 2.).r - .54) * .26 + (textureLod(shapeT, q.zxy / tile * 16., l + 4.).r - .54) * .10; }
// Zwraca światło żaru; thru: ile widać zza niego, far: skąd mniej więcej pochodzi.
// Sam gaz dawał jednolitą barwną mgłę. Rysunek tworzą chłodne smugi opadające między gorącymi słupami: są gęstsze i ciemniejsze, a od dołu rozświetla je głębia.
vec3 joveGlow(vec3 d, float jitter, out vec3 thru, out float far) {
    float n0 = gasRatio(GH), free = 1. / (.75e-6 * n0), L = min(4.2 * free, 240e3), k = log2(clamp(free * 1.15, 1024., 262144.)), tile = exp2(floor(k)), blend = smoothstep(0., 1., fract(k)); const int N = 72;   // free: jak daleko widać; przy 1000 barach ok. 12 km
    vec3 sum = vec3(0), up = turn(vec3(0, 0, 1)); thru = vec3(1); float dist = 0., weight = 0.;
    for (int i = 0; i < N; i++) {
        float x = (float(i) + jitter) / float(N), t = L * pow(x, 1.7), ds = max(1.7 * L * pow(x, .7) / float(N), 1.), h = GH + t * d.z + t * t * (1. - d.z * d.z) / (2. * GR), n = gasRatio(h); vec3 q = turn(d * t) + (U.drift * GK);
        vec3 tall = q - up * (h * .58) + turn(vec3(0, 0, 1)) * U.wind * 40.; float cell = blend < .5 ? glowCell(tall, tile, ds) : glowCell(tall, tile * 2., ds), other = blend < .5 ? glowCell(tall, tile * 2., ds) : glowCell(tall, tile, ds); cell = mix(cell, other, blend < .5 ? blend : 1. - blend);
        float T = joveKelvin(h); vec3 ext = vec3(.27, .40, .60) * 1e-6 * n, S = glowOf(T * (1. - .10 * cell)); vec3 deck = saltDecks(h); float salt = max(deck.x * .8, max(deck.y, deck.z)), open = smoothstep(.02, .30, t / free), cool = smoothstep(.078, .118, cell) * open;
        vec3 where2 = tall; float wide = deck.x > max(deck.y, deck.z) ? 65536. : deck.y > deck.z ? 32768. : 8192.; if (salt > .04) { vec3 flat3 = q + up * (h * .9); float sea = glowCell(flat3, wide, ds) + .16 * salt - .06, thick2 = smoothstep(.03, .07, sea) * open; if (thick2 > cool) { cool = thick2; cell = sea; where2 = flat3; } else salt = 0.; }   // morza chmur solnych leżą płasko
        if (cool > 0.) {
            float below = salt > .04 ? glowCell(where2 - up * wide * .08, wide, ds) + .16 * salt - .06 : mix(glowCell(where2 - up * tile * .075, tile, ds), glowCell(where2 - up * tile * .15, tile * 2., ds), blend), under = clamp((cell - below) * 7. + .12, 0., 1.), deepT = joveKelvin(h - free * .9); vec3 tint = mix(vec3(1), deck.z > max(deck.x, deck.y) ? vec3(1., .95, .88) : deck.y > deck.x ? vec3(1., .92, .72) : vec3(1., .96, .94), salt);
            vec3 body2 = glowOf(T * .70) + glowOf(deepT) * tint * (.02 + .95 * under * under) * (1. - .55 * cool); float thick = cool * mix(26., 40., salt) / free; S = (S * ext + body2 * thick) / (ext + thick); ext += thick; }
        vec3 st = exp(-ext * ds); float w = thru.r * (1. - st.r); dist += t * w; weight += w; sum += thru * S * (1. - st); thru *= st; if (thru.r < .004) break;
    }
    far = weight > 1e-3 ? dist / weight : L; sum += thru * glowOf(joveKelvin(GH + L * d.z)) * smoothstep(-2.0e5, -3.2e5, GH); return sum;   // co dalej, świeci jak gaz na końcu drogi
}
