// Ślad powietrza na Io i Europie. Prawdziwe ciśnienie to miliardowe części ziemskiego (Io) i jeszcze sto razy mniej (Europa), więc samo powietrze nie rozprasza światła.
// Widać to, co naprawdę świeci albo unosi się nad gruntem: zorzę na krawędzi tarczy oraz opary i pył nad czynnymi kalderami. Opary są celowo gęstsze niż w naturze: bez nich 200 km wygląda jak 200 m.
// Zorza: ile gazu o wysokości zaniku H mija promień. c: cosinus kąta od zenitu.
float glowPath(float c, float H, bool hit) {
    float D = U.R + U.h, zt = c < 0. && !hit ? D * sqrt(max(1. - c * c, 0.)) - U.R : U.h, limb = sqrt(6.2832 * U.R * H), n = exp(-max(zt, 0.) / H);
    if (c < 0. && !hit) return n * limb * (U.h > H * 3. ? 1. : mix(1., .5, exp(-U.h / H)));
    return hit ? H * (1. - exp(-U.h / H)) / max(-c, .12) : n * min(H / max(c, 1e-3), limb * .5);
}
vec3 airglow(vec3 d, bool hit) {
    float dark = mix(3., 1., U.sunSeen.x); if (U.world == 7) return vec3(0);
    if (U.world == 6) {   // Ganimedes ma własne pole magnetyczne, więc tlen świeci w dwóch owalach wokół biegunów, jak na Ziemi
        float D = U.R + U.h, top = U.R + 9e4, b = D * d.z, disc = top * top - D * D * (1. - d.z * d.z); if (disc <= 0.) return vec3(0); float t = hit ? max(-b - sqrt(max(U.R * U.R - D * D * (1. - d.z * d.z), 0.)), 0.) : U.h > 9e4 ? max(-b - sqrt(disc), 0.) : -b + sqrt(disc); vec3 w = normalize(d * t + vec3(0, 0, D)); float la = degrees(asin(clamp(dot(w, U.axis[2]), -1., 1.))), lo = atan(dot(w, U.axis[1]), dot(w, U.axis[0]));
        float ring2 = exp(-pow((abs(la) - 47. - 9. * cos(lo) * sign(la)) / 6.5, 2.)), rays = .55 + .45 * sin(lo * 46. + 3. * sin(lo * 7. + U.wind * .05)) * sin(lo * 17. - U.wind * .08); return (vec3(1., .20, .12) * glowPath(d.z, 7e4, hit) + vec3(.16, .75, .30) * glowPath(d.z, 3e4, hit) * .8) * (.05 + 2.2 * ring2 * rays) * 5.5e-10 * dark; }
    if (U.world == 5) return vec3(1., .16, .08) * glowPath(d.z, 60e3, hit) * 2.6e-10 * dark;   // Europa: czerwona linia tlenu
    return (vec3(.12, .30, 1.) * glowPath(d.z, 38e3, hit) * 9e-10 + vec3(.25, 1., .30) * glowPath(d.z, 70e3, hit) * 2.4e-10 + vec3(1., .16, .07) * glowPath(d.z, 150e3, hit) * 2.4e-10) * dark;   // Io: dwutlenek siarki nisko, sód, tlen najwyżej
}
// Opary: rgb światło, a: ile widać zza nich.
vec4 vapour(vec3 d, float most, float jitter) {
    bool io = U.world == 4; float top = io ? 26e3 : 30e3, D = U.R + U.h, b = D * d.z, rt = U.R + top, disc = rt * rt - D * D * (1. - d.z * d.z); if (disc <= 0.) return vec4(0, 0, 0, 1); disc = sqrt(disc);
    float t0 = max(-b - disc, 0.), t1 = min(min(-b + disc, most), t0 + 420e3); if (t1 <= t0) return vec4(0, 0, 0, 1); vec3 sum = vec3(0); float T = 1., c = dot(d, U.sun), ph = .034 + .15 * pow(max(.5 + .5 * c, 0.), 5.), prev = 0.; const int N = 18;
    for (int i = 0; i < N; i++) {
        float x = float(i + 1) / float(N); x *= mix(1., x, .8); float ds = (t1 - t0) * (x - prev), t = t0 + (t1 - t0) * (prev + (x - prev) * jitter); prev = x; vec3 p = d * t, up = normalize(p + vec3(0, 0, D)); float h = length(p + vec3(0, 0, D)) - U.R - (io ? 3.0e3 : 1.9e3); h = max(h, 0.);
        float n = (io ? 6e-7 : U.world == 5 ? 8e-7 : 3.5e-7) * exp(-h / 9e3), hot = 0.; vec3 w = vec3(dot(up, U.axis[0]), dot(up, U.axis[1]), dot(up, U.axis[2]));
        if (io && h < 16e3) { vec2 uv = vec2(atan(w.y, w.x) / (2. * PI) + .5, .5 - asin(clamp(w.z, -1., 1.)) / PI); hot = textureLod(bodies[4], uv, 3.2).a; if (hot > .01) { vec3 q = w * U.R; float s = textureLod(shapeT, (q + vec3(U.wind * 9., U.wind * 5., -U.wind * 4.)) / 46e3, 0.).r * .65 + textureLod(shapeT, (q - vec3(U.wind * 6.)) / 11e3, 0.).r * .35; n += hot * smoothstep(.30, .85, s) * 1.7e-5 * exp(-h / 2.0e3); } }
        float day = smoothstep(-.10, .12, dot(up, U.sun)), st = exp(-n * ds); vec3 light = (io ? vec3(.96, .88, .72) : vec3(.80, .90, 1.)) * U.sunSeen * ph * day + vec3(1., .27, .055) * hot * .0065 * exp(-h / 2.2e3) + vec3(.00003); sum += T * light * (1. - st); T *= st;
    }
    return vec4(sum, T);
}
