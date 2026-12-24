// Trzy piętra chmur Jowisza. Wysokości w metrach nad poziomem 1 bara: amoniak ok. 0,6-0,9 bara, wodorosiarczek amonu 1-2, woda 3-7. Dołączaj po gas.glsl.
const float JTOP = 34e3, JLOW = -72e3, JWALL = 150e3;   // JWALL: dokąd sięga ściana Wielkiej Czerwonej Plamy
struct Site { vec3 map; float zone, hot, rim, along; vec3 at, gRim, gAlong; };   // rim: metry od ściany Plamy (ujemne w środku), along: metry wzdłuż niej; dalej punkt odniesienia i gradienty, bo liczymy to rzadziej niż gęstość
// zone: jasny pas (gruby pokład), hot: „gorąca plama”, sucha dziura aż do dna, w jaką wpadła sonda Galileo
Site joveSite(vec3 p) {
    vec3 x = p + vec3(0, 0, GR + GH), d = normalize(vec3(dot(x, U.axis[0]), dot(x, U.axis[1]), dot(x, U.axis[2]))); float la = degrees(asin(clamp(d.z, -1., 1.))), lo = degrees(atan(d.y, d.x)), co = max(cos(radians(la)), .03); vec3 m = vec3(0);
    for (int k = 0; k < 2; k++) { float f = fract(U.gas.w + .5 * float(k)), w = 1. - abs(2. * f - 1.), t = (f - .5) * FLOW_DAYS * 86400.; if (w > .02) m += w * joveMap(vec2(lo - (ringed ? ringWind(la) : joveWind(la)) * t / (71.4e6 * co) * 57.29578, la), 0.); }
    vec2 s = vec2((mod(lo - SPOT.x + 180., 360.) - 180.) * cos(radians(SPOT.y)), la - SPOT.y), e = s / SPOT_SIZE, g = e / SPOT_SIZE; float r = max(length(e), .02); g /= r;
    float rim = (r - 1.) * 1.245e6 / max(length(g), .02), along = atan(e.y, e.x) * 8198277.; vec2 ga = vec2(-e.y / SPOT_SIZE.x, e.x / SPOT_SIZE.y) / (r * r) * 6.585;   // obwód to 393 kafle szumu, więc wzór domyka się bez szwu
    if (ringed) { rim = 1e9; } float l = dot(m, vec3(.3, .55, .15)), pole = smoothstep(62., 74., abs(la)); m = mix(m, vec3(.30, .33, .36), ringed ? 0. : pole); return Site(m, ice == 1 ? .10 : ice == 2 ? .10 + .9 * smoothstep(.46, .66, l) : mix(smoothstep(.20, .52, l), .45, pole), smoothstep(.015, .09, m.b - m.r) * (1. - smoothstep(.34, .55, l)) * (1. - pole) * (ringed ? 0. : 1.), rim, along, turn(p) + (U.drift * GK), turn(vec3(g / max(length(g), 1e-6), 0)), turn(vec3(ga, 0)));
}
float jshape(vec3 q, float tile, float size) { return textureLod(shapeT, q / tile, log2(max(size * 128. / tile, 1.))).r - .54; }
// Wielka Czerwona Plama z bliska. Wokół niej naprawdę leży cieplejszy pas z rzadszymi chmurami; za nim wyrastają piętra wiru. Wir jest prawdziwy, a wysokość (ok. 100 km zamiast kilku) i tempo (ok. 45 razy) podkręcone, żeby było go widać.
vec3 spotWall(vec3 q, float h, Site s, float size, out float moat) {
    float D = s.rim + dot(q - s.at, s.gRim), A = s.along + dot(q - s.at, s.gAlong); moat = smoothstep(-1.4e6, -9e5, D) * (1. - smoothstep(210e3, 330e3, D)); vec3 rags = vec3(0);
    if (D > -2e4 && D < 2.6e5 && h > -34e3 && h < 17e3) {   // strzępy porwane ze ściany, pędzące przez rów tuż obok statku: po nich najlepiej widać prędkość
        float x = A * .42 - U.wind * 36.409 * 100., n = jshape(vec3(x, D, h * 1.6), 32768., size) * .8 + jshape(vec3(D, h * 2., x), 8192., size) * .75; if (size < 700.) n += jshape(vec3(h * 2., x, D), 2048., size) * .4 * (1. - smoothstep(350., 700., size));
        rags = vec3(1, .5, 0) * 4.0e-4 * smoothstep(.235, .40, n - .05 * smoothstep(6e4, 2.2e5, D)) * smoothstep(-34e3, -20e3, h) * smoothstep(17e3, 5e3, h); }
    if (D > 1.0e5 || D < -2.6e6) return rags;
    float run = A * .5 + h * 1.5;   // prędkości to całe kafle na godzinę (36,409 m/s), bo zegar U.wind co godzinę wraca do zera; drobniejsze strzępy pędzą szybciej niż wielkie kłęby
    vec3 a = vec3(run - U.wind * 36.409 * 72., D, h * 1.1), a2 = vec3(run - U.wind * 36.409 * 84., a.yz), a3 = vec3(run - U.wind * 36.409 * 96., a.yz); float big = jshape(a, 131072., size), mid = jshape(a2.yzx, 32768., size), fine = size < 2500. ? jshape(a3.zxy, 8192., size) * (1. - smoothstep(1200., 2500., size)) : 0., grain = size < 500. ? jshape(a3, 2048., size) * (1. - smoothstep(250., 500., size)) : 0.;
    float edge = D + big * 95e3 + mid * 48e3 + fine * 18e3 + grain * 6e3 - max(h, 0.) * .12;
    float top = 36e3 + 38e3 * smoothstep(-50e3, -72e3, edge) + 36e3 * smoothstep(-185e3, -215e3, edge) + big * 46e3 + mid * 16e3; top = mix(top, 26e3 + big * 24e3, smoothstep(-9e5, -2.4e6, D));   // piętra jak w torcie weselnym (tak opisuje ją zespół Hubble'a), najwyższe w głębi; daleko za horyzontem opadają do zwykłego pokładu
    float body = smoothstep(3e3, -8e3, edge) * smoothstep(top + 2e3, top - 12e3 - 8e3 * abs(mid), h) * smoothstep(JLOW, JLOW + 6e3, h); if (body <= 0.) return rags; body *= clamp(.62 + mid * 1.6 + fine * 1.4, .06, 1.3);
    float pale = smoothstep(4e3, 46e3, h + mid * 60e3), wet = smoothstep(-26e3, -46e3, h); return rags + body * vec3(pale, max(1. - pale - wet, .0), wet) * vec3(1.5e-3, 1.5e-3, 2.4e-3);
}
// moat: gdzie nie ma zwykłego pokładu: w rowie i w samej ścianie (stałby w miejscu, gdy ona pędzi).
// Osłabianie światła przez każde piętro, 1/m. size: potrzebny szczegół.
vec3 joveDensity(vec3 q, float h, Site s, float size) {
    if (h > JWALL || h < JLOW) return vec3(0); vec3 wall = vec3(0); float moat = 0.; if (s.rim < 8e5 && s.rim > -2.8e6) wall = spotWall(q, h, s, size, moat); if (h > JTOP || moat > .985) return wall; vec3 w0 = vec3(jshape(q, 65536., size), jshape(q.zxy, 65536., size), jshape(q.yzx, 65536., size)); float wide = jshape(q + w0 * 2.6e4, 262144., size), far = jshape(q.yzx + 7e4 + w0 * 5e4, 524288., size), storm = smoothstep(.075, .16, far) * (1. - s.hot);
    vec3 loc = vec3(0); float x;
    { float top = 9e3 + wide * 42e3 + storm * 13e3, base = 1.2e3 + wide * 5e3; x = (h - base) / max(top - base, 2500.); if (x > 0. && x < 1.) loc.x = clamp(.30 + .62 * s.zone + wide * 1.5 - 1.2 * s.hot, 0., 1.) * smoothstep(0., .14, x) * (1. - smoothstep(.50, 1., x)); }
    { float lift = jshape(q.zxy, 262144., size), top = -13e3 + lift * 26e3, base = -25e3 + lift * 12e3; x = (h - base) / (top - base); if (x > 0. && x < 1.) loc.y = clamp(.66 - .16 * s.zone + lift * 2.1 - 1.1 * s.hot, 0., 1.) * smoothstep(0., .16, x) * (1. - smoothstep(.45, 1., x)); }
    { float top = -49e3 + wide * 30e3 + storm * 60e3, base = -67e3; x = (h - base) / (top - base); if (x > 0. && x < 1.) { float body = clamp(.42 + far * 2.6 + storm * .9 - .9 * s.hot, 0., 1.); loc.z = body * smoothstep(0., .06, x) * (1. - smoothstep(.72, 1., x)) * mix(1., smoothstep(.02, .10, far) * mix(.75, 1.15, smoothstep(.70, .95, x)), smoothstep(-46e3, -38e3, h)); } }
    if (ice == 1) loc.x *= .72; loc *= 1. - moat; if (loc.x + loc.y + loc.z < .03) return wall;
    float n = .54 + w0.x * .85 + jshape(q.yzx, 16384., size) * .42; if (size < 900.) n += jshape(q.zxy, 4096., size) * .20 * (1. - smoothstep(500., 900., size)); if (size < 220.) n += jshape(q, 1024., size) * .10 * (1. - smoothstep(110., 220., size));
    if (size < 2500.) n -= (textureLod(shapeT, (q + w0 * 3e3) / 8192., log2(max(size / 48., 1.))).g - .35) * .16 * (1. - smoothstep(1200., 2500., size));   // postrzępione brzegi
    vec3 d = clamp((n - (1. - loc * .88)) / vec3(.30, .26, .20), 0., 1.); return d * vec3(1.0e-3, .9e-3, 2.6e-3) + wall;
}
const vec3 BOLT = vec3(.72, .84, 1.12);
vec3 boltLight(vec3 p) { vec3 s = vec3(0); for (int i = 0; i < 3; i++) if (U.bolt[i].w > 0.) { vec3 r = p - U.bolt[i].xyz * GK; float d2 = dot(r, r); s += BOLT * U.bolt[i].w * exp(-sqrt(d2) / 34e3) / (1. + d2 / 6.4e7); } return s; }
float hgj(float c, float g) { return (1. - g * g) / (4. * PI * pow(1. + g * g - 2. * g * c, 1.5)); }
// Marsz przez piętra. Zwraca światło i prześwit; far: średnia odległość tego, co widać.
vec4 joveClouds(vec3 d, float jitter, float pix, out float far) {
    float aa, bb, a = (U.gas.z * GK), cc = (U.gas.x * GK * GK); joveRay(d, aa, bb); vec4 sum = vec4(0, 0, 0, 1); far = 1e6; float t0 = 0., t1 = 1.1e6;
    #define SHELL(H) (bb * bb - aa * (cc - (H) * (2. * a + (H))))
    Site s = joveSite(vec3(0)); float up = SHELL(s.rim < 2e6 && s.rim > -3.6e6 ? JWALL : JTOP); if (up <= 0.) return sum; up = sqrt(up); t0 = max((-bb - up) / aa, 0.); t1 = min(t1, (-bb + up) / aa); float lo = SHELL(JLOW); if (lo > 0.) { lo = sqrt(lo); float n0 = (-bb - lo) / aa, n1 = (-bb + lo) / aa; if (n0 > t0) t1 = min(t1, n0); else if (n1 > t0) t0 = n1; } if (t1 <= t0) return sum;
    float belt = ringed ? ringShade(vec3(0, 0, U.R + U.h), U.axis[2], U.sun, 2e5) : 1.; float t = t0, weight = 0., c = dot(d, U.sun), ph = mix(hgj(c, .70), hgj(c, -.2), .4); far = 0.; vec3 up0 = vec3(0, 0, GR + GH);
    for (int i = 0; i < 150 && t < t1; i++) {
        float ds = 170. + (t - t0) * .030 + t * .008; ds = min(ds, t1 - t); vec3 p = d * (t + ds * jitter); float tt = t + ds * jitter; t += ds; float h = (aa * tt * tt + 2. * bb * tt + cc) / (2. * a); if ((i & 3) == 0) s = joveSite(p);
        vec3 q = turn(p) + (U.drift * GK); float size = max(tt * pix, ds * .18); vec3 e = joveDensity(q, h, s, size); float ext = e.x + e.y + e.z; ext *= 1. - smoothstep(5e5, 1.05e6, tt); if (ext < 2e-6) continue;
        float mu0 = dot(normalize(p + up0), U.sun), tau = 0., st = 900., l = 0.; if (mu0 > -.05 && h > -70e3) for (int k = 0; k < 5; k++) { vec3 o = U.sun * (l + st * .5); vec3 f = joveDensity(q + turn(o), h + mu0 * (l + st * .5), s, max(size, st * .4)); tau += (f.x + f.y + f.z) * st; l += st; st *= 2.3; }
        float high = h + max(mu0, .1) * l; vec3 light = joveLight(h) * smoothstep(-.04, .10, mu0) * belt, sun = light / max(joveLight(h).g, 1e-9) * joveLight(min(high, 12e3)).g; float y = 0., b1 = 1., b2 = 1.; for (int k = 0; k < 3; k++) { y += b1 * mix(.08, ph, b2) * exp(-tau * b2); b1 *= .60; b2 *= .36; }
        float away = smoothstep(6e4, 5e5, tt); vec3 tint = joveTint(s.map) * 1.25; tint *= mix(vec3(1), vec3(1.16, .74, .56), .85 * smoothstep(1.2e5, -4e4, s.rim) * smoothstep(-6e6, -5e5, s.rim));   // z daleka barwy zlewają się z mapą, żeby bryły nie były białą wyspą na pokładzie
        vec3 alb = (ice > 0 ? e.x * mix(ice == 1 ? vec3(.70, .88, .92) : vec3(.80, .92, .98), tint, away) + e.y * mix(vec3(.46, .64, .66), tint * .85, away) + e.z * vec3(.52, .66, .74) : e.x * mix(mix(vec3(.90, .87, .80), tint * 1.1, .62), tint, away) + e.y * mix(vec3(.66, .40, .21), tint * .8, away) + e.z * vec3(.80, .84, .88)) / max(e.x + e.y + e.z, 1e-9);
        vec3 col = alb * (sun * y * 2.3 + light * .115 * (.55 + .45 * exp(-tau * .25)) + boltLight(p) * .20 + NIGHT * .02); float tr = exp(-ext * ds), k = sum.a * (1. - tr); sum.rgb += col * k; far += tt * k; weight += k; sum.a *= tr; if (sum.a < .006) { sum.a = 0.; break; }
    }
    far = weight > 1e-4 ? far / weight : 1e6; return sum;
}
