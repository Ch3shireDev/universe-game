// Pióropusze: parasole pyłu i gazu wyrzucone lotem balistycznym. Szerokość, długość wschodnia, wysokość km, promień km, gęstość.
// Io: kształty i miejsca wybuchów widzianych przez Voyagery, Galileo i New Horizons (w grze czynne wszystkie naraz). Europa: jeden, przy Pwyll, niepotwierdzony.
const int PLUMES = 8;
const vec3 PL[PLUMES] = vec3[](vec3(-18.71, 104.72, 1.), vec3(17.5, 55., .6), vec3(-1.52, 205.4, 1.1), vec3(62.76, 236.47, .9), vec3(25.0, 244.8, .9), vec3(-27.5, 150., .9), vec3(39.2, 226.9, .8), vec3(-16.4, 84.3, .8));
const vec2 PSIZE[PLUMES] = vec2[](vec2(300., 560.), vec2(150., 190.), vec2(90., 125.), vec2(350., 520.), vec2(95., 110.), vec2(100., 115.), vec2(110., 130.), vec2(160., 70.));
// d: kierunek patrzenia; C: środek księżyca; X, Y, Z: jego osie; most: odległość do gruntu. a: ile światła zza pióropusza przechodzi.
vec4 plumes(vec3 d, int world, vec3 C, float R, vec3 X, vec3 Y, vec3 Z, float most) {
    vec4 sum = vec4(0, 0, 0, 1); int from = world == 5 ? 7 : 0, to = world == 5 ? 8 : 7;
    { float b = dot(C, d), q = dot(C, C) - b * b, top = R + 4e5; if (q > top * top) return sum; float in2 = R * R - q; if (dot(C, C) > R * R * 1.0001 && b > 0. && in2 > 0.) most = min(most, b - sqrt(in2)); }
    for (int i = from; i < to; i++) {
        float la = radians(PL[i].x), lo = radians(PL[i].y), H = PSIZE[i].x * 1e3, W = PSIZE[i].y * 1e3; vec3 u = X * (cos(la) * cos(lo)) + Y * (cos(la) * sin(lo)) + Z * sin(la), B = C + u * R, m = B + u * H * .35; float rad = length(vec2(W, H * .5)) * 1.12;
        float b = dot(m, d), disc = rad * rad - dot(m, m) + b * b; if (disc <= 0.) continue; disc = sqrt(disc); float t0 = max(b - disc, 0.), t1 = min(b + disc, most); if (t1 <= t0) continue;
        const int N = 28; float ds = (t1 - t0) / float(N), tau = 0., lit = 0., c = dot(d, U.sun); vec3 side = normalize(cross(u, abs(u.z) > .9 ? vec3(1, 0, 0) : vec3(0, 0, 1))), other = cross(u, side);
        for (int k = 0; k < N; k++) {
            vec3 p = d * (t0 + (float(k) + .5) * ds), r3 = p - B; float z = length(p - C) - R; vec3 fl = r3 - u * dot(r3, u); float r = length(fl) / W, y = z / H; if (y < 0. || r > 1.15) continue;
            float an = atan(dot(fl, side), dot(fl, other)), rib = 1. + .16 * sin(an * 11. + float(i) * 2.) * sin(an * 4. + 1.) + .10 * sin(an * 27. + r * 9.) * sin(an * 5.), dome = sqrt(max(1. - r * r, 0.)), jet = exp(-pow(r / (.045 + .16 * y), 2.)) * exp(-y * 1.7) * 2.6;
            float shell = exp(-pow((y - dome) / .10, 2.)) * (.35 + .9 * r) * rib, veil = step(y, dome) * .13 * rib, n = (jet + shell + veil) * smoothstep(1.12, .9, r) * smoothstep(0., .015, y) * PL[i].z;
            vec3 o = p - C; float along = dot(o, U.sun), sh = along > 0. ? 1. : smoothstep(-2.5e4, 2.5e4, length(o - U.sun * along) - R); tau += n * ds; lit += n * ds * sh;
        }
        float K = .085 / H, a = exp(-tau * K); if (world == 5) K *= .8; vec3 hue = world == 5 ? vec3(.86, .94, 1.) : i == 0 || i == 3 ? vec3(.95, .80, .66) : vec3(.72, .84, 1.); float ph = .055 + .30 * pow(max(.5 + .5 * c, 0.), 6.);   // drobny pył świeci najmocniej pod Słońce
        vec3 add = hue * ph * U.sunSeen * (lit / max(tau, 1e-3)) * (1. - a); sum.rgb += sum.a * add; sum.a *= a;
    }
    return sum;
}
// Enceladus: kurtyny lodowego pyłu z czterech szczelin przy biegunie południowym (tygrysie pasy). Środki szczelin i ich kierunek na płaszczyźnie bieguna jak w tools/fetch_planets.py, w metrach. Gęstość podkręcona, wysokość prawdziwa: widać je na setki km.
const vec2 STRIPE[4] = vec2[](vec2(11320., 39820.), vec2(-8640., 10495.), vec2(-33280., -15885.), vec2(-46670., -42670.)); const vec2 SALONG = vec2(.808, -.589);
vec4 curtains(vec3 d, vec3 C, float R, vec3 X, vec3 Y, vec3 Z, float most) {
    vec3 B = C - Z * (R + 60e3); const float RAD = 330e3; float b = dot(B, d), disc = RAD * RAD - dot(B, B) + b * b; if (disc <= 0.) return vec4(0, 0, 0, 1); disc = sqrt(disc); float t0 = max(b - disc, 0.), t1 = min(b + disc, most); { float q = dot(C, C) - dot(C, d) * dot(C, d), c = dot(C, d); if (q < R * R && c > 0. && dot(C, C) > R * R) t1 = min(t1, c - sqrt(R * R - q)); } if (t1 <= t0) return vec4(0, 0, 0, 1);
    vec3 sum = vec3(0); float T = 1., c = dot(d, U.sun), ph = .03 + .50 * pow(max(.5 + .5 * c, 0.), 9.) + .05 * pow(max(.5 + .5 * c, 0.), 2.), t = t0; const int N = 72;
    for (int i = 0; i < N; i++) {   // blisko gruntu krótsze kroki: kurtyna ma tam ledwie kilometr
        float x = (float(i) + .5) / float(N), ds; { float mid = clamp(b, t0, t1), y = x * 2. - 1., k = y * y * y; t = y < 0. ? mid + k * (mid - t0) : mid + k * (t1 - mid); ds = 6. * y * y / float(N) * (y < 0. ? mid - t0 : t1 - mid) + 1.; }
        vec3 p = d * t - C; float z = length(p) - R; if (z < 0. || dot(p, Z) > 0.) continue; vec2 q = vec2(dot(p, X), dot(p, Y)) * (R / (R + z)); float n = 0.;
        for (int k = 0; k < 4; k++) { vec2 v = q - STRIPE[k]; float u = dot(v, SALONG), w = dot(v, vec2(-SALONG.y, SALONG.x)), wide = 900. + z * .16; w += 2600. * sin(u / 17e3 + float(k) * 2.); float jets = .25 + 1.5 * pow(.5 + .5 * sin(u / 5.2e3 + 2.3 * sin(u / 13e3 + float(k) * 4.) + .15 * sin(U.wind * .4 + float(k))), 5.) * (.4 + .6 * sin(u / 31e3 + float(k) * 3.) * sin(u / 31e3 + float(k) * 3.));
            n += exp(-w * w / (wide * wide)) * smoothstep(82e3, 52e3, abs(u)) * jets * 900. / wide * (.55 + .9 * pow(.5 + .5 * sin(u / 1.35e3 + 3. * sin(u / 4.7e3)), 3.) * exp(-z / 30e3)); }
        n *= exp(-z / 75e3); vec3 o = p; float along = dot(o, U.sun), sun = along > 0. ? 1. : smoothstep(-4e3, 9e3, length(o - U.sun * along) - R), st = exp(-n * ds * 1.1e-4); sum += T * (1. - st) * sun * ph * vec3(.88, .95, 1.); T *= st; }
    return vec4(sum * U.sunSeen, T);
}
// Tryton: ciemne słupy pyłu i azotu, które widział Voyager 2. Wąskie, pionowe, na wysokości 8 km łamie je wiatr i niesie ponad 100 km. Miejsca, wysokość i długość prawdziwe, gęstość podkręcona. Liczone wprost, bez marszu: słup jest cieńszy niż krok.
const vec3 GEYSER[4] = vec3[](vec3(-57., 35., 1.), vec3(-50.5, 359.5, 1.), vec3(-46., 12., .55), vec3(-60., 338., .5));
vec4 geysers(vec3 d, vec3 C, float R, vec3 X, vec3 Y, vec3 Z, float most) {
    float T = 1., lit = 0.; const float TOP = 8e3;
    for (int i = 0; i < 4; i++) {
        float la = radians(GEYSER[i].x), lo = radians(GEYSER[i].y); vec3 u = X * (cos(la) * cos(lo)) + Y * (cos(la) * sin(lo)) + Z * sin(la), B = C + u * R, e = normalize(cross(Z, u)), wind = normalize(e + cross(u, e) * .35), side = cross(u, wind); if (dot(B, B) > 6.4e11) continue; float tau = 0.;
        {   // słup: najbliższe spotkanie promienia z pionową osią
            float du = dot(d, u), s2 = max(1. - du * du, 1e-4), t = dot(B, d - u * du) / s2; if (t > 0. && t < most) { vec3 q = d * t - B; float z = dot(q, u), sway = 500. * sin(z / 2600. + float(i) + U.wind * .05) * smoothstep(0., 5e3, z), w = 260. + max(z, 0.) * .075, a = length(q - u * z - wind * (sway + 1500. * pow(max(z, 0.) / TOP, 4.)));
                float side2 = dot(q, side) / w, puff = 1. + .22 * sin(z / 900. - U.wind * .3 + 2.5 * side2 + 2. * sin(z / 2100. + float(i))) + .14 * sin(z / 390. - U.wind * .45 - 3. * side2); tau += 1.9 * exp(-a * a / (w * w)) * puff * sqrt(260. / w) / sqrt(s2) * smoothstep(-60., 60., z) * smoothstep(TOP + 700., TOP - 300., z); } }
        // chmura z wiatrem: płaska warstwa na szczycie słupa
        float b = dot(C, d), rt = R + TOP, disc = rt * rt - dot(C, C) + b * b; if (disc > 0.) { disc = sqrt(disc); for (int k = 0; k < 2; k++) { float t = k == 0 ? b - disc : b + disc; if (t <= 0. || t > most) continue; vec3 q = d * t - B; float x = dot(q, wind), y = dot(q, side); if (x < -4e3 || x > 1.7e5 || dot(q, u) < -4e4) continue; float w = 1100. + max(x, 0.) * .055, thin = max(abs(dot(d, normalize(d * t - C))), .06);
            y += 900. * sin(x / 9e3 + float(i)) * smoothstep(0., 2e4, x); float rough = .75 + .35 * sin(x / 3.1e3 - U.wind * .02 + 1.7 * sin(y / 1.9e3)) + .2 * sin(y / 700. + x / 5e3); tau += .55 * exp(-y * y / (w * w)) * smoothstep(-2e3, 3e3, x) * exp(-max(x, 0.) / 6.5e4) * min(sqrt(1100. / w) / thin * .5, 2.5) * max(rough, .1); } }
        tau *= GEYSER[i].z; float a = exp(-tau); lit += T * (1. - a) * smoothstep(-.03, .06, dot(u, U.sun)); T *= a;
    }
    float c = dot(d, U.sun); return vec4(vec3(.30, .25, .21) * (.16 + .8 * pow(max(.5 + .5 * c, 0.), 7.)) * lit * U.sunSeen / PI, T);
}
