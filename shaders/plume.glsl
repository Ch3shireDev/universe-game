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
