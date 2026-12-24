// Jowisz: barwa chmur z mapy Cassini, ruch pasów i wirów, szczegół drobniejszy niż mapa, spłaszczona bryła i powietrze nad chmurami.
// Dołączaj po clouds.glsl (shapeT, turn) i po bodies[]. U.gas: (wysokość kamery)*(...) do równania elipsoidy, spłaszczenie, promień równikowy, faza ruchu chmur.
// Saturn ma 2,4 raza słabsze ciążenie, więc warstwy są mniej więcej dwa razy grubsze: liczymy go wzorami Jowisza w połowie skali. Każda długość wchodząca z U. jest mnożona przez GK, a wychodząca dzielona.
const float GKS = .5; float GK = U.world == 9 ? GKS : 1., GH = U.h * GK, GR = U.R * GK; int ice = U.world == 18 ? 1 : U.world == 19 ? 2 : 0; bool ringed = U.world == 9 || ice > 0; float mapK = GK;   // ringed: liczymy barwę Saturna albo lodowego olbrzyma (ice: 1 Uran, 2 Neptun), czyli bez Plamy i cyklonów Jowisza; mapK: skala, w jakiej podano px
float degM() { return ice == 1 ? 4.461e5 : ice == 2 ? 4.322e5 : ringed ? 1.0519e6 * mapK : 1.247e6; }
const vec2 SPOT_SIZE = vec2(8.9, 5.4);   // półosie ściany w stopniach; te same w src/jupiter.hpp
const vec2 SPOT = vec2(-49., -20.2);     // Wielka Czerwona Plama na mapie z grudnia 2000: długość wschodnia i szerokość
const float FLOW_DAYS = 2.4;             // tyle trwa jedna faza przesuwania wzoru; dwie na zmianę, żeby nic się nie rozciągnęło w nitki
// Prędkość wiatru wzdłuż równoleżnika, m/s na wschód: prądy strumieniowe na granicach pasów (przybliżenie pomiarów z sond).
float joveWind(float la) {
    const float W[27] = float[](5., 20., 35., -5., 30., -10., 30., -20., 45., -60., 10., 135., 95., 90., 105., 50., -25., 40., 150., -30., 30., -15., 30., -5., 25., 5., 5.); float x = clamp((la + 65.) / 5., 0., 25.999); int i = int(x); float f = x - float(i); return mix(W[i], W[i + 1], f * f * (3. - 2. * f));
}
float saturnWind(float la) { float e = la / 13.; return 390. * exp(-e * e * e * e * .5) * step(abs(la), 40.) + 60. * cos(radians(la * 24.)) * smoothstep(12., 35., abs(la)) + 95. * exp(-pow((la - 77.) / 2.5, 2.)); }   // prąd równikowy 1400 km/h i prąd sześciokąta
// Wiatr względem wnętrza, m/s; ringWind przelicza go na promień Jowisza, bo tak dzieli go reszta kodu. Uran: na równiku 180 km/h pod prąd obrotu, w stronę biegunów do 900 km/h z prądem. Neptun: do 1500 km/h pod prąd.
float ringWind(float la) { float a = abs(la); return ice == 1 ? 2.80 * (-50. * exp(-la * la / 500.) + 240. * exp(-pow((a - 58.) / 18., 2.))) : ice == 2 ? 2.89 * (-400. * exp(-la * la / 1700.) + 230. * exp(-pow((a - 70.) / 11., 2.))) : saturnWind(la) * 1.18; }
vec3 joveMap(vec2 ll, float lod) { if (ice == 1) return textureLod(bodies[18], vec2(ll.x / 360. + .5, .5 - ll.y / 180.), lod).rgb; if (ice == 2) return textureLod(bodies[19], vec2(ll.x / 360. + .5, .5 - ll.y / 180.), lod).rgb; if (ringed) return textureLod(bodies[8], vec2(ll.x / 360. + .5, .5 - ll.y / 180.), lod).rgb; return textureLod(bodies[3], vec2(ll.x / 360. + .5, .5 - ll.y / 180.), lod).rgb; }
// Cyklony wokół bieguna: na północy osiem wokół jednego, na południu pięć (Juno). Zwraca jasność wzoru -1..1. a: długość, r: odległość od bieguna w stopniach.
float joveCyclones(float lon, float colat, bool north) {
    vec2 p = colat * vec2(cos(lon), sin(lon)); int n = north ? 8 : 5; float s = 0.;
    for (int i = 0; i <= n; i++) { float a = float(i) * 6.2832 / float(n) + (north ? .2 : .9); vec2 c = i == n ? vec2(.4, .2) : (north ? 7.2 : 6.6) * vec2(cos(a), sin(a)), d = p - c; float r = length(d) / (north ? 2.35 : 3.1); if (r > 1.6) continue;
        float arm = sin(3. * atan(d.y, d.x) * 1. + (north ? 1. : -1.) * 7.5 * log(r + .10) + float(i) * 1.7), fine = sin(7. * atan(d.y, d.x) + (north ? 1. : -1.) * 13. * log(r + .06) + float(i)); s += (arm * .65 + fine * .35) * smoothstep(1.55, .55, r) - .9 * smoothstep(.16, .04, r); }
    return s;
}
float hash2(ivec2 i) { uint n = uint(i.x) * 0x9E3779B1u ^ uint(i.y) * 0x85EBCA77u; n ^= n >> 15; n *= 0x2C1B3C6Du; n ^= n >> 13; n *= 0x297A2D39u; n ^= n >> 15; return float(n >> 8) / 8388608. - 1.; }
float ripple(vec2 p, int N) { vec2 b = floor(p), f = p - b; f = f * f * (3. - 2. * f); ivec2 i = ivec2(b); int x = ((i.x % N) + N) % N, z = (x + 1) % N; return mix(mix(hash2(ivec2(x, i.y)), hash2(ivec2(z, i.y)), f.x), mix(hash2(ivec2(x, i.y + 1)), hash2(ivec2(z, i.y + 1)), f.x), f.y); }   // -1..1, wokół planety bez szwu
// Wiry w wirach: każdy drobniejszy szum czytany jest w miejscu przesuniętym przez grubsze. p: długość i szerokość w stopniach; zwraca przesunięcie, a w z jasność włókien.
vec3 swirl(vec2 p, float px, float wide) {
    vec2 o = p; float s = .62, g = .34, grain = 0.; for (int k = 0; k < 7; k++) {
        float w = 1. - smoothstep(.22, .60, px / (s * degM())); if (w <= 0.) break; int N = max(int(360. / (s * wide)), 4); vec2 c = vec2(p.x / 360. * float(N) + float(k) * 17., p.y / s + float(k) * 31.); float a = ripple(c, N), b = ripple(c + vec2(5., 91.3), N), r = 1. - 2. * abs(a * .6 + b * .4);
        p += w * s * vec2(1.25 * wide * .6 * b, .62 * a); grain += w * g * (r * .6 + a * .4); s *= .37; g *= .86; }
    return vec3(p - o, grain);
}
// Chmury w jednym miejscu mapy: rgb barwa, a włókna; w relief dochodzi różnica jasności stoku od strony Słońca.
vec4 joveSpot(vec2 ll, float px, float lod, float near, vec2 toSun, float share, inout float relief) {
    vec3 sw = near > 0. ? swirl(ll, px, 2.4) * near : vec3(0);
    if (near > 0. && px < 4e4 && dot(toSun, toSun) > 0.) relief += share * (sw.z - swirl(ll + toSun * max(px * 1.8, 1.5e3) / degM(), px, 2.4).z * near) * (1. - smoothstep(1.5e4, 4e4, px));
    return vec4(joveMap(ll + sw.xy * .62, lod), sw.z);
}
vec3 joveTint(vec3 c) { if (ice > 0) return c * .92; if (ringed) return c * vec3(1.0, .97, .90); return pow(max(mix(vec3(dot(c, vec3(.3, .55, .15))), c, 1.22), vec3(0)), vec3(1.45)) * vec3(1.16, 1.0, .84); }   // z jasności mapy na barwę chmur
// d: kierunek od środka w osiach planety; px: metrów na piksel; toSun: ku Słońcu w stopniach długości i szerokości; relief: o ile jaśniejszy jest stok od strony Słońca.
vec3 joveColor(vec3 d, float px, vec2 toSun, out float relief) {
    float la = degrees(asin(clamp(d.z, -1., 1.))), lo = degrees(atan(d.y, d.x)), co = max(cos(radians(la)), .03), lod = max(log2(px / ((ice > 0 ? 77e3 : ringed ? 105190. * mapK : 124800.) * co)) + log2(max(co, .25)), 0.), pole = smoothstep(66., 78., abs(la)), near = (1. - smoothstep(60e3, 220e3, px)) * (ice > 0 ? .20 : ringed ? .35 : 1.); relief = 0.; vec4 sum = vec4(0); float cs = cos(radians(SPOT.y));
    vec2 s = vec2((mod(lo - SPOT.x + 180., 360.) - 180.) * cs, la - SPOT.y), v = s / vec2(1.62, 1.); float r = ringed ? 99. : length(s / vec2(9.2, 5.6)), core = smoothstep(1.04, .74, r);   // v: Plama ściśnięta do koła
    if (core > 0.) {   // wnętrze Plamy obraca się jak płyta, raz na 6 dni przeciwnie do zegara, więc obrót może trwać bez przewijania
        float a = U.spotTurn; mat2 m = mat2(cos(a), -sin(a), sin(a), cos(a)); vec2 w = m * v, g = m * (toSun * vec2(cs / 1.62, 1.)); sum += core * joveSpot(SPOT + vec2(w.x * 1.62 / cs, w.y), px, lod, near, g * vec2(1.62 / cs, 1.), core, relief); }
    if (core < 1. && pole < 1.) for (int k = 0; k < 2; k++) {   // reszta: dwie fazy przesuwania na zmianę, bo pasy ścierają się ze sobą
        float f = fract(U.gas.w + .5 * float(k)), w = (1. - abs(2. * f - 1.)) * (1. - core), t = (f - .5) * FLOW_DAYS * 86400.; if (w < .004) continue; vec2 ll = vec2(lo, la);
        if (r < 1.7) { float a = 1.0472 * t / 86400. * smoothstep(1.45, .74, r); vec2 q = mat2(cos(a), -sin(a), sin(a), cos(a)) * v; ll = SPOT + vec2(q.x * 1.62 / cs, q.y); }
        ll.x -= (ringed ? ringWind(la) : joveWind(la)) * t / (71.4e6 * co) * 57.29578 * smoothstep(1.0, 1.7, r); sum += w * joveSpot(ll, px, lod, near, toSun, w, relief); }
    else if (core < 1.) sum += (1. - core) * vec4(joveMap(vec2(lo, la), lod), 0.);
    vec3 c = joveTint(sum.rgb); float grain = sum.a;
    if (ringed && ice == 0 && abs(la) > 66.) {   // Sześciokąt na północy (Cassini): zygzak prądu strumieniowego na 78. równoleżniku, w środku oko wiru. Na południu jest tylko okrągły wir
        float co2 = 90. - abs(la), a = radians(lo), six = la > 0. ? mix(1., cos(mod(a, PI / 3.) - PI / 6.) / .955, .78) * (1. - .020 * smoothstep(.40, .52, abs(mod(a, PI / 3.) - PI / 6.))) : 1., R2 = co2 * six; vec2 polar = co2 * vec2(cos(a), sin(a)); vec3 sw = near > 0. ? swirl(polar + 40., px, 1.) * near : vec3(0); float edge = la > 0. ? 12.2 : 15., w = smoothstep(66., 72., abs(la));
        float jet = exp(-pow((R2 - edge) / .55, 2.)) - .6 * exp(-pow((R2 - edge - 1.3) / .6, 2.)), rings2 = .10 * sin(R2 * 3.1 + sw.x) + .07 * sin(R2 * 6.7 + 2.), in3 = smoothstep(edge + 1.5, edge, R2), eye = smoothstep(1.7, 1.2, co2), wall = exp(-pow((co2 - 1.9) / .35, 2.)); vec3 in2 = la > 0. ? vec3(.40, .36, .20) : vec3(.36, .33, .22); vec3 p2 = mix(c, in2, smoothstep(edge + .3, edge - .3, R2) * .65) * (1. + rings2 * in3 * .7 - .36 * jet) * (1. - .62 * eye) + vec3(.16, .14, .09) * wall; c = mix(c, p2, w); grain = mix(grain, sw.z, w); pole = 0.; }
    if (ringed) { pole = 0.; grain *= .55; }   // chmury Saturna leżą głębiej pod mgłą, więc rysunek jest łagodniejszy
    if (pole > 0.) {   // mapa z równika nie widziała biegunów; kształt według zdjęć z Juno
        vec2 polar = (90. - abs(la)) * vec2(cos(radians(lo)), sin(radians(lo))); vec3 sw = near > 0. ? swirl(polar + 40., px, 1.) * near : vec3(0); vec2 p2 = polar + sw.xy * .9; float cy = joveCyclones(atan(p2.y, p2.x), length(p2), la > 0.) * (1. - smoothstep(6e5, 2.4e6, px));
        vec3 base = mix(vec3(.060, .095, .130), vec3(.30, .275, .235), clamp(.36 + .40 * cy + sw.z * .9, 0., 1.)); c = mix(c, base * (1. + .25 * cy), pole); grain = mix(grain, sw.z, pole); }
    return max(c * (1. + grain * .95), 0.);
}
// Promień a elipsoida na wysokości „lift” nad poziomem 1 bara. F(t) = aa t^2 + 2 bb t + cc, a F / 2a to wysokość; liczone od kamery, więc bez drżenia mimo ogromnego promienia.
void joveRay(vec3 d, out float aa, out float bb) { vec3 A = U.axis[2]; float q = U.gas.y * U.gas.y - 1., R = GR + GH, dA = dot(d, A); aa = 1. + q * dA * dA; bb = R * (d.z + q * dA * A.z); }
// Cienie księżyców na chmurach. p: miejsce na Jowiszu względem kamery. Własny księżyc, na którym stoimy, też rzuca cień.
float moonShade(vec3 p) {
    float lit = 1.; if (U.world > 7) return 1.; for (int i = 0; i <= OTHERS; i++) { bool own = i == OTHERS; if (own ? U.world < 4 : U.otherId[i] < 4 || U.otherId[i] > 7) continue; vec3 r = (own ? vec3(0, 0, -U.R - U.h) : U.other[i]) - p; float R = own ? U.R : U.otherR[i], t = dot(r, U.sun), soft = max(t, 0.) * 9e-4 + 1e3; if (t > 0.) lit *= smoothstep(R - soft, R + soft, length(r - U.sun * t)); }
    return lit;
}
// Ile światła dziennego zostaje na tej wysokości, uśrednione po chmurach. Metan i amoniak zjadają czerwień, więc dzień gaśnie w brudną zieleń.
vec3 joveLight(float h) { return exp(-max(12e3 - h, 0.) / 24e3) * mix(vec3(1), ice > 0 ? vec3(.04, .44, .74) : vec3(.20, .74, .66), smoothstep(5e3, -75e3, h)); }
float gasRatio(float h) { return h > 0. ? exp(-h / 24e3) : (1. - h / 60e3) * (1. - h / 60e3); }   // gęstość względem poziomu 1 bara
// Czysty gaz wzdłuż promienia od kamery do odległości end.
vec3 joveAir(vec3 d, float end, int N, out vec3 T) {
    float aa, bb, a = (U.gas.z * GK), cc = (U.gas.x * GK * GK); joveRay(d, aa, bb); const float TOP = 280e3, DEEP = -330e3; T = vec3(1); vec3 A = U.axis[2], S = U.sun, up0 = vec3(0, 0, GR + GH), sum = vec3(0); float q = U.gas.y * U.gas.y - 1., r = bb * bb - aa * (cc - TOP * (2. * a + TOP)); if (r <= 0.) return sum; r = sqrt(r);
    float s0 = max((-bb - r) / aa, 0.), s1 = min(end, (-bb + r) / aa), low = bb * bb - aa * (cc - DEEP * (2. * a + DEEP)); if (low > 0. && bb < 0.) s1 = min(s1, (-bb - sqrt(low)) / aa); if (s1 <= s0) return sum;
    float c = dot(d, S), pr = .0597 * (1. + c * c), pm = .0796 * .64 / pow(1.36 - 1.2 * c, 1.5) * .7 + .024, prev = 0.; bool close = GH < TOP, down = end < 1e29;
    for (int i = 0; i < N; i++) {
        float x = float(i + 1) / float(N); x = close ? x * x : down ? 1. - (1. - x) * (1. - x) : x; float t = s0 + (s1 - s0) * (x + prev) * .5, ds = (s1 - s0) * (x - prev); prev = x; float h = (aa * t * t + 2. * bb * t + cc) / (2. * a); vec3 y = d * t + up0; float mu0 = dot(normalize(y + A * (q * dot(y, A))), S), n = gasRatio(h);
        vec3 ray = (ice > 0 ? vec3(2.0, 4.0, 6.4) : vec3(2.1, 4.3, 10.)) * 1e-6 * n, gone = (ice > 0 ? vec3(9., 1.3, .3) : vec3(3.6, .5, .9)) * 1e-6 * n * (ice > 0 ? smoothstep(70e3, -20e3, h) : smoothstep(5e3, -30e3, h)); float haze = 3.5e-6 * exp(-max(h, 0.) / 20e3); vec3 sun = smoothstep(-.04, .10, mu0) * exp(-vec3(.05, .10, .24) * min(n, 1.) / max(mu0, .12)) * joveLight(h), ext = ray + gone + haze;
        vec3 S1 = sun * (ray * mix(.27, pr, smoothstep(-12e3, 12e3, h)) + haze * (ice > 0 ? vec3(.74, .86, .90) : vec3(.86, .82, .74)) * mix(.24, pm, smoothstep(-12e3, 12e3, h))), st = exp(-ext * ds); sum += T * S1 * (1. - st) / max(ext, vec3(1e-12)); T *= st; if (T.g < .003) break;
    }
    return sum;
}
vec3 boltLight(vec3 p);
float joveNear() { return U.clouds != 0 ? 1. - smoothstep(110e3, 420e3, GH) : 0.; }   // na ile blisko widać bryłowate chmury zamiast płaskiego pokładu
// Zwraca światło, a w alfie krycie tła.
vec4 jove(vec3 d) {
    if (GH < -260e3) return vec4(0, 0, 0, 1);   // tu nie dociera nic z góry, świeci tylko joveglow.glsl
    float aa, bb, a = (U.gas.z * GK), cc = (U.gas.x * GK * GK); joveRay(d, aa, bb); float disc = bb * bb - aa * cc, tm = -bb / aa, low = (cc - bb * bb / aa) / (2. * a), px1 = 2. * U.ty / float(U.res.y); const float TOP = 280e3;
    bool inside = GH <= 0.; if (GH > 0. && tm < 0. && GH > TOP) return vec4(0);   // patrzymy od planety
    if (low > TOP && GH > TOP) { return vec4(0); }
    vec3 A = U.axis[2], S = U.sun; float q = U.gas.y * U.gas.y - 1.; vec3 up0 = vec3(0, 0, GR + GH), sum = vec3(0), T = vec3(1);
    #define NORMAL(p) normalize((p) + up0 + A * (q * dot((p) + up0, A)))
    float cover = 0., t1 = 1e30; vec3 deck = vec3(0);
    if (!inside) {
        float px = max(tm, 1.) * px1, edge = clamp(.5 - low / max(px, 1.), 0., 1.);   // brzeg tarczy z krokiem poniżej piksela
        if (bb < 0. && edge > 0.) {
            float t = disc > 0. ? cc / (-bb + sqrt(disc)) : tm; t1 = t; if (joveNear() > .99 && t < 6e5) { cover = 0.; } else { vec3 p = d * t, n = NORMAL(p); float mu0 = dot(n, S), mu = max(dot(n, -d), .015), px2 = t * px1 / max(sqrt(mu), .15); vec3 x = p + up0, dir = normalize(vec3(dot(x, U.axis[0]), dot(x, U.axis[1]), dot(x, U.axis[2])));
            vec3 g = S - n * mu0, gp = vec3(dot(g, U.axis[0]), dot(g, U.axis[1]), dot(g, U.axis[2])), ea = normalize(vec3(-dir.y, dir.x, 0.)); vec2 toSun = vec2(dot(gp, ea) / max(length(dir.xy), .05), dot(gp, cross(dir, ea))); toSun /= max(length(toSun), 1e-3); float re; vec3 c = joveColor(dir, px2, toSun, re);
            if (px2 < 700.) { vec3 k = turn(p) + (U.drift * GK); float e = (textureLod(shapeT, k / 16384., log2(max(px2 / 128., 1.))).r - .54) * .5 + (textureLod(shapeT, k.yzx / 4096., log2(max(px2 / 32., 1.))).r - .54) * .3; c *= 1. + e * (1. - smoothstep(250., 700., px2)); }
            float lit = pow(clamp(mu0 + .012, 0., 1.), .96) * mix(1., pow(mu, .30), .75) * clamp(1. + re * 2.2 * (1.3 - mu0), .35, 1.8); deck = c * lit * moonShade(p / GK) * (ringed ? ringShade(p / GK + vec3(0, 0, U.R + U.h), U.axis[2], U.sun, t * px1 / GK) : 1.) * smoothstep(-.02, .06, mu0) * .92 / PI * 1.05 + c * boltLight(p) * .10; cover = edge; }
        }
    }
    cover *= mix(1., smoothstep(6e5, 1e6, t1), joveNear());   // blisko pokład zastępują bryły z jovecloud.glsl
    sum = joveAir(d, cover > 0. ? t1 : 1e30, 22, T); if (cover < 1. && cover > 0.) { vec3 T2, s2 = joveAir(d, 1e30, 22, T2); sum = mix(s2, sum, cover); T = mix(T2, T, cover); }
    float back = disc > 0. && bb < 0. && !inside ? 0. : inside && bb < 0. ? 0. : T.g * (1. - cover); return vec4(sum + T * deck * cover, 1. - back);
}
