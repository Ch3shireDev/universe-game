// Słońce: powierzchnia i korona (sol, pełna rozdzielczość), łuki plazmy (solFire) i wnętrze (solDeep), oba w połowie rozdzielczości. Dołączaj po clouds.glsl.
// Jednostka: 1000 km. U.core: położenie statku od środka w osiach Słońca. Kształty i wymiary są prawdziwe, barwy umowne: naprawdę wszystko byłoby oślepiająco białe.
// Ruch jest przyspieszony: granula żyje kilkanaście minut, tutaj kilkanaście sekund.
const float RS = 695.7;
const vec4 SPOTS[9] = vec4[](vec4(0.911780, 0.331861, 0.241922, 24.), vec4(0.867628, 0.451658, 0.207912, 13.), vec4(0.745079, -0.582119, -0.325568, 15.), vec4(0.802025, -0.520841, -0.292372, 8.), vec4(0.191384, 0.900390, 0.390731, 10.), vec4(-0.460846, 0.866725, -0.190809, 17.), vec4(-0.944531, 0.149599, 0.292372, 12.), vec4(-0.562435, -0.719884, -0.406737, 14.), vec4(0.103242, -0.982278, 0.156434, 9.));   // kierunek i promień cienia; z SUN_SPOTS w src/solar.hpp
vec3 solAxes(vec3 v) { return vec3(dot(v, U.axis[0]), dot(v, U.axis[1]), dot(v, U.axis[2])); }
float solT(vec3 q, float tile, float ds) { return textureLod(shapeT, q / tile, max(log2(ds * 100. / tile), 0.)).r - .54; }
float solClock() { return abs(U.wind - 1800.); }   // zegar wraca do zera co godzinę, więc idzie tam i z powrotem, bez skoku
vec3 solRnd(ivec3 c) { uvec3 v = uvec3(c + 65536) * 1664525u + 1013904223u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; v ^= v >> 16; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; return vec3(v & 0xFFFFu) / 65535.; }
// Rozbłyski: co półtorej minuty każda grupa plam błyska, a jej protuberancja odrywa się i odlatuje. x: błysk, y: jak daleko odleciała (0-1), z: jasność protuberancji.
vec3 solFlare(int i) { float c = fract(U.wind / 90. + .30 + float(i) * .381), e = clamp((c - .55) / .40, 0., 1.); return vec3(smoothstep(.540, .556, c) * exp(-max(c - .556, 0.) * 22.), e * e, smoothstep(0., .14, c) * (1. - smoothstep(.80, .97, c))); }
// Barwa z jasności: czerwień, pomarańcz, złoto, prawie biel.
vec3 solTint(float I) { I = max(I, 0.); return vec3(pow(I, .92), .44 * pow(I, 1.75), .085 * pow(I, 3.1)) * 1.15; }
// Komórki: odległość do najbliższego i drugiego środka. Przekrój kuli przez trójwymiarowe komórki przesuwa się w głąb, więc granule rodzą się, rosną i pękają jak prawdziwe.
vec3 solCells(vec3 x) {
    ivec3 i = ivec3(floor(x)); vec3 f = x - floor(x); float a = 9., b = 9., who = 0.;
    for (int k = 0; k < 27; k++) { ivec3 o = ivec3(k % 3, (k / 3) % 3, k / 9) - 1; vec3 h = solRnd(i + o), r = vec3(o) + .12 + .76 * h - f; float d = dot(r, r); if (d < a) { b = a; a = d; who = h.x; } else b = min(b, d); }
    return vec3(sqrt(a), sqrt(b), who);
}
// Plamy w punkcie n: x cień, y półcień, z jasne pola wokół nich.
vec3 solSpots(vec3 n, float px) {
    vec3 s = vec3(0); for (int i = 0; i < 9; i++) {
        float c = dot(n, SPOTS[i].xyz); if (c < .90) continue; vec3 e = SPOTS[i].xyz, t1 = normalize(cross(vec3(0, 0, 1), e)), t2 = cross(e, t1); vec2 v = vec2(dot(n, t1), dot(n, t2)) * RS; float u = SPOTS[i].w, a = atan(v.y, v.x), r = length(v * vec2(.88, 1.12)) / u;
        float rough = solT(n * RS, u * 6., px) * .9 + solT(n.yzx * RS, u * 1.7, px) * .30; r *= 1. + rough;
        float hair = r > .8 && r < 3.4 ? solT(vec3(cos(a), sin(a), 0) * 23. + vec3(0, 0, r * .9 - solClock() * .05 + float(i)), 5.2, px / u * 9.) + .6 * solT(vec3(cos(a), sin(a), 0) * 61. + vec3(0, r * 1.6 - solClock() * .08, float(i)), 5.2, px / u * 24.) : 0.;   // włókna półcienia biegną promieniście i pełzną ku środkowi
        s.x = max(s.x, smoothstep(1.16, .74, r + hair * .55)); s.y = max(s.y, smoothstep(2.75, 1.95, r + hair * 1.2) * clamp(.80 + 2.4 * hair, .35, 1.4)); s.z = max(s.z, smoothstep(8., 2.4, r) * smoothstep(1.9, 2.8, r)); s.z += solFlare(i).x * 7. * smoothstep(5.5, 2.6, r) * smoothstep(1.4, 2.4, r) * smoothstep(-.02, .20, rough); }   // przy rozbłysku zapalają się wstęgi po obu stronach grupy
    return s;
}
float solFar(float D) { return smoothstep(4e3, 2.3e4, D); }   // z daleka tarcza przechodzi w oślepiającą biel, jak na zwykłym niebie
vec4 sol(vec3 d) {
    float h = U.h * 1e-6; if (h <= 0.) return vec4(0, 0, 0, 1); vec3 P = U.core, D = solAxes(d); float b = (RS + h) * d.z, c = h * (h + 2. * RS), disc = b * b - c, angle = 2. * U.ty / float(U.res.y), far = solFar(RS + h), gain = exp2(5.9 * far); vec4 o = vec4(0); float T = solClock() * 2.4;
    if (disc > 0. && b < 0.) {
        float t = c / (-b + sqrt(disc)); vec3 n = normalize(P + D * t); float mu = max(dot(n, -D), 0.), px = t * angle / sqrt(max(mu, .02)); vec3 q = n * (RS + T * .055);
        float I = 1., near = 1. - smoothstep(.20, .75, px);
        if (near > 0.) { vec3 bend = vec3(solT(q, 5.3, px), solT(q.yzx, 5.3, px), solT(q.zxy, 5.3, px)) * .80 + vec3(solT(q.yxz, 1.7, px), solT(q.xzy, 1.7, px), solT(q.zyx, 1.7, px)) * .30, x = (q + bend) / 1.35, g = solCells(x); float gap = .20;
            if (px < .12) { float up = smoothstep(.0, .5, g.y - g.x) * (1. - g.x * g.x); vec3 side = D + n * mu; g = solCells(x + side / max(mu, .22) * (up - .55) * -.20); }   // środki granul wystają o kilkaset kilometrów, szczeliny się zapadają
            float edge = g.y - g.x, lane = smoothstep(.0, gap + px * .3, edge), swell2 = smoothstep(.0, .55, edge) * (1. - .75 * g.x * g.x), grain = mix(.40, .74 + .62 * swell2 + .22 * (g.z - .5), pow(lane, .8)); if (px < .08) grain *= 1. + (solT(n.zxy * (RS + T * .03), 1.6, px) * .55 + solT(n * (RS + T * .05), .42, px) * .40) * (1. - smoothstep(.03, .08, px)); I = mix(1., grain, near); }
        float wide = solT(n * (RS + T * .10), 420., px) * .55 + solT(n.yzx * (RS + T * .14), 110., px) * .55 + solT(n.zxy * (RS + T * .12), 30., px) * .50 * (1. - near * .5), web = solT(n.yxz * (RS + T * .03), 190., px); I *= 1. + wide * 1.5 * (1. - .78 * near); I += .16 * smoothstep(.06, .0, abs(web)) * (.4 + .6 * smoothstep(.0, .2, wide + .1));   // sieć na brzegach supergranul
        vec3 s = solSpots(n, px); I += s.z * (.16 + .55 * max(wide + .08, 0.) + .35 * (1. - mu)); I = mix(I, .30 + .30 * s.y, clamp(s.y * 1.2, 0., 1.)); I = mix(I, .11 + .22 * max(wide, 0.), s.x);
        float limb = 1. - .50 * (1. - mu) - .22 * pow(1. - mu, 3.); o = vec4(mix(solTint(I * limb * 1.08), vec3(1.), far) * gain, 1.);
    }
    // Brzeg tarczy: chromosfera z włoskami spikul i korona. Oba liczone z najbliższego punktu promienia.
    float tc = max(-b, 0.), rp = tc > 0. ? sqrt(max(RS * RS - disc, 1.)) : RS + h, z = tc > 0. ? -disc / (rp + RS) : h; vec3 m = normalize(P + D * tc); float px = tc * angle, lean = b / (RS + h);   // lean: jak stromo patrzymy; w górę słup plazmy szybko maleje
    float thin1 = lean > 0. ? .5 / (1. + 22. * lean) : .5 + .5 * smoothstep(0., 70., tc), thin2 = lean > 0. ? .16 / (1. + 2.5 * lean) : .16 + .84 * smoothstep(0., 700., tc);
    if (z > -2. * px - 4.) {
        float hair = clamp(solT(m * (RS + T * .05), 9., px) * 2.2 + solT(m.yzx * (RS + T * .10), 2.6, px) * 1.5 * (1. - smoothstep(.2, 1., px)) + .42, 0., 1.); hair = mix(.42, hair, smoothstep(0., 45., tc)); float tall = max(1.3 + 8.5 * hair * hair * hair, px * 1.1), up = max(z, 0.);
        float edge = o.a > 0. ? smoothstep(-2. * px - 3., 0., z) : 1.; o.rgb += edge * vec3(1., .15, .075) * 1.15 * exp(-up / tall) * mix(1., 0., far) * thin1;
        if (o.a == 0.) { float rr = 1. + up / RS, lobe = solT(m * 1.0 + 3., 3.6, 0.) * 2.4 + .55, ray = solT(m.yzx * 2.6 + T * .0006, 3.1, 0.) * 1.6 + solT(m.zxy * 7. + T * .001, 3.3, 0.) * .9; float I = .17 * pow(rr, -11.) + .060 * pow(rr, -4.5) + .010 * pow(rr, -2.); I *= clamp(.35 + 1.1 * lobe, .12, 1.8) * clamp(1. + ray * smoothstep(1., 1.5, rr) * 1.3 + ray * .4, .2, 2.4);
            o.rgb += mix(vec3(1., .62, .34), vec3(.72, .86, 1.), smoothstep(1., 1.4, rr)) * I * 1.5 * thin2 * mix(1., .0, far); } }
    if (far > 0.) { float a = max(acos(clamp(-d.z, -1., 1.)) - asin(RS / (RS + h)), 0.); o.rgb += (1. - o.a) * far * (.9 * exp(-a * 160.) + .25 * exp(-a * 45.) + .012 * exp(-a * 9.)); }   // blask w obiektywie, jak na zwykłym niebie
    return o;
}
// Łuki nad grupami plam: plazma świeci wzdłuż linii pola, więc wzór zależy tylko od promienia łuku i położenia w poprzek, a płynie po łuku. Co druga grupa ma też czerwoną protuberancję.
vec3 solFire(vec3 d, float jitter, out float far) {
    float h = U.h * 1e-6, b = (RS + h) * d.z, c = h * (h + 2. * RS), disc = b * b - c, stop = disc > 0. && b < 0. ? c / (-b + sqrt(disc)) : 1e9, T = U.wind, weight = 1e-6; vec3 P = U.core, D = solAxes(d), sum = vec3(0); far = 0.; if (solFar(RS + h) > .98) { far = 1e9; return sum; }
    for (int i = 0; i < 9; i++) {
        float s = SPOTS[i].w * 1.25, reach = s * 10.5; vec3 e = SPOTS[i].xyz, B = e * RS, v = P - B; float vb = dot(v, D), vc = dot(v, v) - reach * reach, k = vb * vb - vc; if (k <= 0.) continue; k = sqrt(k); float t0 = max(-vb - k, 0.), t1 = min(-vb + k, stop); if (t1 <= t0) continue;
        vec3 t1a = normalize(cross(vec3(0, 0, 1), e)), t2a = cross(e, t1a); float turn2 = .25 * (e.z > 0. ? -1. : 1.) + .3 * sin(float(i) * 2.4); vec3 X = t1a * cos(turn2) + t2a * sin(turn2), Y = cross(e, X); const int N = 52; float ds = (t1 - t0) / float(N); bool prom = (i & 1) == 0; vec3 fl = solFlare(i);
        for (int j = 0; j < N; j++) {
            float t = t0 + (float(j) + jitter) * ds; vec3 p = v + D * t; float x = dot(p, X), y = dot(p, Y), z = length(P + D * t) - RS; if (z < 0.) continue; float zz = z + .5 * s, rho = length(vec2(x, zz)), phi = atan(zz, x), yy = y + x * .28; vec3 glow = vec3(0);
            float env = smoothstep(.7 * s, 1.6 * s, rho) * (1. - smoothstep(4.2 * s, 6.8 * s, rho)) * exp(-pow(yy / (1.1 * s + .30 * rho), 2.)); 
            if (env > .02) { vec3 w = vec3(rho, yy * .8, float(i) * 37. + T * .05); float str = solT(w, s * 3.2, ds * .5) + .75 * solT(w.yxz, s * .95, ds * .5) + .50 * solT(w.zxy, s * .30, ds * .5), run = solT(vec3(phi * rho * .30 - T * 2.2, rho, yy), s * 4.5, ds) * 1.8; glow += vec3(1., .56, .20) * env * (pow(smoothstep(.10, .30, str), 1.5) + .05) * clamp(.75 + run, .1, 2.) * (.45 + 1.7 * exp(-z / (1.1 * s))) * (1. + 7. * fl.x) * 1.05 / s; }
            if (prom) { float R0 = (4.6 + .4 * sin(T * .045 + float(i)) + 5.4 * fl.y) * s, body = length(vec2(rho - R0, (y - 2.4 * s) * 1.1)) / ((.80 + .9 * fl.y) * s); if (body < 2.4) { vec3 w = vec3(phi * rho * .55 - T * 1.6, rho, y); float torn = solT(w, s * 2.2, ds * .6) * 1.5 + solT(vec3(w.x * .45, w.yz), s * .62, ds * .6) * 1.5; glow += vec3(1., .085, .022) * pow(smoothstep(1.25, .10, body - torn * 2.1), 1.6) * smoothstep(-.10, .30, torn + .12) * 1.9 / s * fl.z * (1. - .45 * fl.y); } }
            float g = max(glow.r, glow.g); sum += glow * ds; far += t * g; weight += g; }
    }
    far = weight > 1e-5 ? far / weight * 1e6 : 1e9; return sum * (1. - solFar(RS + h));
}
// --- Wnętrze ---
// Barwa temperatury: złoto pod powierzchnią, biel w strefie konwekcji, błękit w promienistej, fiolet w jądrze. Kierunek zmian jest prawdziwy, bo cieplejsze ciało świeci bardziej niebiesko.
vec3 solHeat(float f) { return f > .97 ? mix(vec3(1., .74, .40), vec3(1., .55, .17), smoothstep(.97, 1., f)) : f > .80 ? mix(vec3(1., .93, .80), vec3(1., .74, .40), smoothstep(.80, .97, f)) : f > .60 ? mix(vec3(.62, .80, 1.), vec3(1., .93, .80), smoothstep(.60, .80, f)) : f > .22 ? mix(vec3(.46, .50, 1.), vec3(.62, .80, 1.), smoothstep(.22, .60, f)) : mix(vec3(1., .90, 1.), vec3(.46, .50, 1.), smoothstep(.0, .22, f)); }
float solTurb(vec3 q, float tile, float ds) { ds *= .45; return solT(q, tile, ds) + .62 * solT(q.yzx, tile * .27, ds) + .40 * solT(q.zxy, tile * .075, ds); }
float solVeil(float v, float w, float ds) { float W = w + ds; return exp(-v * v / (W * W)) * w / W; }   // cienka świecąca błona; gdy krok jest od niej grubszy, blednie zamiast migotać
// Iskry: w każdej kratce jeden punkt, który na chwilę rozbłyska. Trzy powłoki w różnej odległości dają głębię.
float solSparks(vec3 P, vec3 D, float size, float rate, float sharp, float tail) {
    float s = 0.; for (int k = 0; k < 4; k++) { float t = size * (2.2 + 2.6 * float(k)); vec3 q = (P + D * t) / size; ivec3 c = ivec3(floor(q)); vec3 in1 = smoothstep(vec3(.5), vec3(.24), abs(q - vec3(c) - .5)); float box = in1.x * in1.y * in1.z; vec3 r = solRnd(c + k * 57), v = q - vec3(c) - .5 - (r - .5) * mix(.42, .55, tail); float life = U.wind * rate * (.6 + .8 * r.y) + r.z, ph = fract(life); vec3 go = normalize(solRnd(c + int(floor(life)) * 13 + 5) - .5); v -= D * dot(v, D); go -= D * dot(go, D); float gl = max(length(go), .05); go /= gl; float al = clamp(dot(v, go), -.22 * gl * tail * smoothstep(0., .25, ph), .22 * gl * tail * smoothstep(0., .25, ph)); vec3 v0 = v; v -= go * al; float glow = exp(-ph * 7.) * smoothstep(0., .02, ph), w = .0065 * (1. + .7 * float(k)); s += glow * box * (exp(-dot(v, v) / (w * w)) + mix(.26, .16, tail) * exp(-dot(v0, v0) / (w * w * mix(42., 40., tail) * (1. + 7. * ph)))) * sharp; } return s;
}
vec3 solDeep(vec3 d, float jitter, out float far) {
    vec3 P = U.core, D = solAxes(d), sum = vec3(0); float r0 = length(P), f0 = r0 / RS, depth = max(-U.h * 1e-6, 0.), T = U.wind, thru = 1., dist = 0., weight = 1e-5;
    float boil = smoothstep(.690, .725, f0), size = clamp(.42 * depth + 1.3, 1.3, 58.), L = mix(mix(95., 240., smoothstep(.68, .3, f0)), size * 3.4, boil), k = log2(size * 2.1), tile = exp2(floor(k)), blend = smoothstep(0., 1., fract(k)); const int N = 60;
    for (int i = 0; i < N && thru > .01; i++) {
        float x = (float(i) + jitter) / float(N), t = L * pow(x, 1.6), ds = 1.6 * L * pow(max(x, .5 / float(N)), .6) / float(N); vec3 p = P + D * t; float r = length(p), f = r / RS; vec3 up = p / max(r, 1e-3), heat = solHeat(f), S; float ext;
        if (r > RS) { S = vec3(0); ext = .2 / size; sum += thru * S; thru *= exp(-ext * ds); continue; }
        float conv = smoothstep(.695, .735, f), tach = exp(-pow((f - .706) / .020, 2.)), core = 1. - smoothstep(.10, .27, f);
        S = heat * heat * mix(.42, .75, core); ext = mix(1.1 / 150., .9 / L, conv);
        if (conv > 0.) {   // gorące słupy w górę, wąskie chłodne warkocze w dół; im głębiej, tym większe
            vec3 q = p - up * (r * .74 + T * size * .06); float a = solTurb(q, tile, ds), b2 = solTurb(q, tile * 2., ds), v = mix(a, b2, blend), open = smoothstep(.03, .20, t / L), blur = ds / size * .055;
            float veil = solVeil(v - .115, .013, blur) + .55 * solVeil(v - .205, .010, blur), sink = solVeil(v + .10, .016, blur), hot = smoothstep(.05, .30, v), cold = smoothstep(.03, .20, -v);
            vec3 body = heat * heat * (.055 + .55 * hot * hot) + mix(heat, vec3(1., .93, .78), .35) * veil * 2.6 * open + vec3(1., .20, .05) * sink * .75 * open; float thick = (cold * 2.6 + hot * .9) * open / size; ext = mix(ext, .55 / L + thick, conv);
            S = mix(S, body, conv); }
        if (tach > .02) {   // liny pola magnetycznego nawijane w poprzek osi przez warstwy wirujące z różną prędkością
            float rc = length(p.xy), lon = atan(p.y, p.x), slip = T * (.8 + 26. * (f - .706)); vec3 q = vec3(r * 1.25, p.z * .9, lon * 230. * .22 - slip); float v = solT(q, 22., ds * .35) + .5 * solT(q.yxz, 7.2, ds * .35) + .30 * solT(q.zyx, 2.6, ds * .35), w = ds * .004, rope = exp(-pow((v - .10) / (.018 + w), 2.)) * .018 / (.018 + w) + .5 * smoothstep(.16, .30, v);
            S = mix(S, S * .16 + vec3(.40, .95, 1.) * rope * 5.5 + vec3(1., .72, .30) * exp(-pow((v + .06) / (.012 + w), 2.)) * .012 / (.012 + w) * 4.5, tach); ext += tach * rope * .03; }
        if (conv < 1. && f > .10) {   // cisza: światło przeciska się bez wirów, falują tylko powolne fale ciążeniowe
            float still = (1. - conv) * (1. - tach) * smoothstep(.12, .25, f), wob = solT(p + up * T * .4, 260., ds) * 14. + solT(p.yzx, 90., ds) * 4., wave = .5 + .5 * sin(r * .33 + wob - T * .55), fine2 = .5 + .5 * sin(r * 1.05 + wob * 2.1 - T * .9); S *= mix(1., .16 + 1.15 * pow(wave, 3.) + .28 * pow(fine2, 5.) * (1. - smoothstep(1.5, 4., ds)), still); }
        if (core > 0.) {   // synteza: złote włókna najgorętszej plazmy w fioletowym blasku; najgęściej w samym środku
            float fuse = exp(-pow(f / .11, 2.)), v = solTurb(p + vec3(T * .9, -T * .6, T * .7), 190., ds), blur = ds * .0010; vec3 gold = vec3(1., .60, .22) * (solVeil(v - .09, .012, blur) * 9. + solVeil(v - .19, .011, blur) * 8.) * (.10 + fuse) + vec3(1., .62, .30) * fuse * .9 * pow(smoothstep(-.05, .34, v), 2.);
            S = mix(S, S * vec3(.24, .05, .50) + gold, core); ext = mix(ext, .010, core * .8); }
        float st = exp(-ext * ds), w = thru * (1. - st); sum += w * S; dist += t * w; weight += w; thru *= st;
    }
    { float top = max(sum.r, max(sum.g, sum.b)); sum *= .10 + 1.25 * top / (top + .38); }   // ciemne tło, świecące włókna
    float calm = 1. - smoothstep(.70, .74, f0), core = 1. - smoothstep(.16, .30, f0); { vec3 last = solHeat(clamp((r0 + L * dot(D, P / max(r0, 1e-3))) / RS, 0., .99)); sum += thru * last * last * .10; }
    if (calm > 0.) sum += calm * vec3(.92, .96, 1.) * (1. - .75 * core) * solSparks(P, D, 9., .30, 1.6, 1.);
    if (core > 0.) sum += core * vec3(1., .80, .50) * solSparks(P.yzx, D.yzx, 19., .75, 5., 0.);   // fotony pochłaniane i wysyłane na nowo; w jądrze błyski syntezy
    if (core > 0. || calm > 0.) {   // neutrina: jako jedyne lecą ze środka prosto na zewnątrz i nic ich nie zatrzymuje
        vec3 out2 = P / max(r0, 1e-3), e1 = normalize(cross(out2, vec3(.13, .31, .94))), e2 = cross(out2, e1); float az = atan(dot(D, e2), dot(D, e1)) * 38., ct = dot(D, out2), id = floor(az), rnd = solRnd(ivec3(int(id), 7, 3)).x, el = acos(clamp(ct, -1., 1.)) / PI, run = fract(el * 1.4 + T * (.55 + .5 * rnd) + rnd * 7.), line = exp(-pow((fract(az) - .5) * sin(el * PI) * 30. / 2.4, 2.)) * smoothstep(.90, 1., run) * step(.45, rnd); sum += calm * mix(.10, .75, core) * smoothstep(2., 40., r0) * line * vec3(.55, 1., .82); }
    far = dist / weight * 1e6; return sum;
}
