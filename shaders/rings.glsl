// Pierścienie Saturna. Przezroczystość co 8 km z zakrycia gwiazdy (Cassini), bodies[10]: barwa i krycie patrząc prostopadle. Drobniejsze rowki i bryły lodu są wymyślone; bryły mają prawdziwe rozmiary.
// Dołączaj po clouds.glsl (shapeT) i po bodies[]. Odległości w metrach.
// Uran (18): 13 wąskich, czarnych pierścieni z zakryć gwiazd; Neptun (19): prawie niewidoczne pasma pyłu. ringOf wybiera planetę: zakres tekstury, promień i spłaszczenie.
float RIN, RSPAN, SQ, RBALL; int ringId = -1;
void ringOf(int id) { if (id == ringId) return; ringId = id; if (id == 18) { RIN = 37e6; RSPAN = 15e6; SQ = 1.02347; RBALL = 25559e3; } else if (id == 19) { RIN = 41e6; RSPAN = 23e6; SQ = 1.01738; RBALL = 24764e3; } else { RIN = 74e6; RSPAN = 67e6; SQ = 1.10860; RBALL = 60268e3; } }
vec4 ringAt(float r, float lod) { float x = (r - RIN) / RSPAN; if (x <= 0. || x >= 1.) return vec4(0); if (ringId == 18) return textureLod(bodies[21], vec2(x, .5), lod); if (ringId == 19) return textureLod(bodies[22], vec2(x, .5), lod); return textureLod(bodies[10], vec2(x, .5), lod); }
float ringTau(float a) { return -log(max(1. - a, .0009)); }
// Cień planety na pierścieniach. v: punkt od środka planety, A: oś obrotu.
float globeShade(vec3 v, vec3 A, vec3 S, float px) {
    vec3 q = v + A * ((SQ - 1.) * dot(v, A)), s = S + A * ((SQ - 1.) * dot(S, A)); s = normalize(s); float b = dot(q, s); if (b > 0.) return 1.; float d = sqrt(max(dot(q, q) - b * b, 0.)), soft = max(-b * 4.7e-4 * U.sunSize * 10., px) + 3e4; return smoothstep(-soft, soft, d - RBALL);
}
// Cień pierścieni na planecie: ile światła przechodzi. v: punkt od środka planety.
float ringShade(vec3 v, vec3 A, vec3 S, float px) {
    float m = dot(S, A), z = dot(v, A); if (z * m >= 0. || abs(m) < 1e-4) return 1.; float t = -z / m; vec3 h = v + S * t; float r = length(h - A * dot(h, A)); vec4 k = ringAt(r, clamp(log2(max((t * 1e-3 + px) / abs(m) / (RSPAN / 8192.), 1.)), 1.5, 9.)); return mix(.10, 1., pow(max(1. - k.a, 1e-4), 1. / abs(m)));   // reszta to światło odbite od pierścieni i mgły
}
float grit1(int i) { uint n = uint(i) * 0x9E3779B1u; n ^= n >> 15; n *= 0x2C1B3C6Du; n ^= n >> 13; n *= 0x297A2D39u; n ^= n >> 15; return float(n >> 8) / 8388608. - 1.; }
// Płaszczyzna pierścieni wzdłuż promienia d. C: środek Saturna względem kamery, A: oś, self: kamera jest w układzie Saturna (dokładne położenie z U.ring). Zwraca światło i krycie, t: odległość.
vec4 rings(vec3 d, vec3 C, vec3 A, vec3 S, bool self, out float t) {
    float z0 = self ? U.ring.z : -dot(C, A), dn = dot(d, A); t = 1e30; if (z0 * dn >= 0.) return vec4(0); t = -z0 / dn; vec3 v = d * t - C; v -= A * dot(v, A); float r = length(v), mu = abs(dn), px = t * 2. * U.ty / float(U.res.y); if (r < RIN * .98 || r > (RIN + RSPAN) * 1.02) return vec4(0);
    vec3 R = v / r, F = d - A * dn; float e = dot(R, F) / max(length(F), 1e-4), foot = px * sqrt(e * e / max(mu * mu, 1e-5) + 1. - e * e); vec4 k = ringAt(r, max(log2(foot / (RSPAN / 8192.)) + .15, 0.)); if (k.a < .0006) return vec4(0); float tau = ringTau(k.a);
    if (self && foot < 6e3) {   // rowki drobniejsze niż pomiar: fale gęstości aż do kilkudziesięciu metrów
        vec3 c0 = -C - A * dot(-C, A); float rc = U.ring.x + U.ring.y; vec3 rd = normalize(c0); float x = dot(d, rd) * t, y = dot(d, cross(A, rd)) * t, dr = (2. * rc * x + x * x + y * y) / (rc + sqrt((rc + x) * (rc + x) + y * y)), s = 0.; int hi = int(U.ring.x / 65536.);
        for (int o = 0; o < 9; o++) { float L = 16384. / float(1 << o), w = 1. - smoothstep(.16, .45, foot / L); if (w <= 0.) break; float u = (U.ring.y + dr) / L, b = floor(u), f = u - b; f = f * f * (3. - 2. * f); int i = int(b) + hi * int(65536. / L) + o * 7919; s += w * mix(grit1(i), grit1(i + 1), f) * (o < 3 ? .34 : .24); }
        tau *= exp(clamp(s, -1.4, 1.2)); k.rgb *= 1. + .16 * clamp(s, -1., 1.); }
    float m0 = dot(S, A), mu0 = max(abs(m0), .012), side = -sign(dn) * sign(m0), g = acos(clamp(dot(-d, S), -1., 1.)), back = .10 + .90 * pow(max(.5 + .5 * cos(g), 0.), 1.6) + .30 * exp(-g / .035), lit;
    float a = 1. - exp(-tau / max(mu, .01));
    if (side > 0.) lit = mu0 / (mu0 + mu) * (1. - exp(-tau * (1. / mu + 1. / mu0))) * 1.5 + .10 * a * sqrt(mu0); else { float q = abs(mu0 - mu) < .004 ? tau / mu * exp(-tau / mu) : mu0 / (mu0 - mu) * (exp(-tau / mu0) - exp(-tau / mu)); lit = max(q, 0.) * .9 + .012 * a; }
    lit *= sqrt(max(mu0, .10) / mu0) * mix(1., 1.5, smoothstep(.25, .05, mu0));   // przy niskim Słońcu grube pierścienie i tak są jasne: bryły świecą na siebie nawzajem
    float shade = globeShade(v, A, S, px); vec3 col = k.rgb * (ringId == 18 ? .35 : 1.) * (lit * back * shade * 1.05 / PI + .0011 * a * smoothstep(RIN + RSPAN, RIN, r)); if (self) { float near = smoothstep(260., 900., t); a *= near; col *= near; } return vec4(col, a);
}
// Wnętrze pierścienia: warstwa grubości ok. 20 m z brył lodu od decymetrów do kilku metrów. Kamera krąży razem z nimi, położenie względem brył niesie U.walk.
const float SLAB = 14., CELL = 7.;   // cztery piętra kratek: bryła nigdy nie wystaje poza kratkę, więc nic jej nie ucina
vec3 lump(vec3 q, float lod) { return vec3(textureLod(shapeT, q, lod).r, textureLod(shapeT, q.yzx, lod).r, textureLod(shapeT, q.zxy, lod).r) - .54; }
vec4 boulders(vec3 d, vec3 S) {
    if (U.ring.w < .5 || abs(U.ring.z) > 900.) return vec4(0); vec3 A = U.axis[2], out2 = normalize(vec3(0, 0, 1) - A * A.z), al = cross(A, out2); vec3 w = vec3(dot(d, out2), dot(d, al), dot(d, A)), s = vec3(dot(S, out2), dot(S, al), dot(S, A)), o = vec3(U.walk.x, U.walk.y, U.ring.z);
    float t0 = 0., t1 = 620.; if (abs(w.z) < 1e-5) { if (abs(o.z) > SLAB) return vec4(0); } else { float a = (-SLAB - o.z) / w.z, b = (SLAB - o.z) / w.z; t0 = max(min(a, b), 0.); t1 = min(max(a, b), t1); } if (t1 <= t0) return vec4(0);
    float dens = clamp(ringTau(ringAt(U.ring.x + U.ring.y, 0.).a), 0., 2.6), dust = .0011 * dens, fill = clamp(.16 + .34 * dens, 0., .85); if (dens < .01) return vec4(0); vec3 sum = vec3(0);
    float shade = globeShade(vec3(0, 0, U.R + U.h), A, S, 1.), g = dot(d, S); vec3 sun = vec3(1.) * shade, p = o + w * (t0 + 1e-3); vec3 inv = 1. / (abs(w) + 1e-7), st = sign(w); ivec3 c = ivec3(floor(p / CELL)); vec3 next = (vec3(c) + .5 + .5 * st) * CELL; next = abs(next - o) * inv; float t = t0, hit = -1.; vec3 n = vec3(0), q2 = vec3(0); float tone = 1., pix = 2. * U.ty / float(U.res.y), soft = 0.;
    for (int i = 0; i < 190 && t < t1; i++) {
        ivec3 m = ivec3(c.x & 511, c.y & 511, c.z + 64); uint h = uint(m.x) * 0x9E3779B1u ^ uint(m.y) * 0x85EBCA77u ^ uint(m.z) * 0xC2B2AE3Du; h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15; float leave = min(next.x, min(next.y, next.z));
        for (int k = 0; k < 2; k++) { uint y = h * (k == 0 ? 1u : 0x9E3779B1u) + uint(k) * 77u; y ^= y >> 13; y *= 0x2C1B3C6Du; y ^= y >> 14; vec4 u = vec4(y & 255u, (y >> 8) & 255u, (y >> 16) & 255u, y >> 24) / 255.; if (u.w > (k == 0 ? fill : min(fill * 1.5, 1.))) continue; float r = k == 0 ? .55 + 2.5 * pow(u.w / fill, 5.) : .16 + .34 * u.w; vec3 b = (vec3(c) + mix(vec3(r / CELL * 1.05), vec3(1. - r / CELL * 1.05), u.xyz)) * CELL - o;
            vec3 sq = mix(vec3(.72), vec3(1.), u.yzx); vec3 wq = w / sq, bq = b / sq; float wl = length(wq), tm = dot(bq, wq) / (wl * wl), d2 = dot(bq, bq) - tm * tm * wl * wl; float rr = r * r; if (d2 < rr && tm > 0.) { float th = tm - sqrt(rr - d2) / wl; float far2 = tm + sqrt(rr - d2) / wl; bool ok = th > max(t0, .4); vec3 nn = normalize((w * th - b) / (sq * sq));
                if (ok && (hit < 0. || th < hit) && r > th * pix * 5.) {   // z bliska kula zamienia się w odłupany blok: kilka płaskich ścięć i wgłębienia
                    ok = false; float x = th; for (int j = 0; j < 14; j++) { vec3 v = (w * x - b) / sq, e = v / r; float big = textureLod(shapeT, (e + u.xyz * 9.) * .21, 1.).r - .54, cut = 0.; for (int m2 = 0; m2 < 4; m2++) { vec3 f = normalize(fract(u.xyz * vec3(7.3, 13.7, 5.1) * float(m2 + 1) + u.yzx * 3.1) - .5); cut = max(cut, dot(e, f) - .70); } float sd = max(length(e) - .97 + big * .9, cut) * r; if (sd < r * .012) { ok = true; break; } x += max(sd * .75, r * .02) / wl; if (x > far2) break; }
                    if (ok) { th = x; vec3 e = (w * x - b) / sq / r; vec3 best = e / length(e); float top = length(e) - .97, big = textureLod(shapeT, (e + u.xyz * 9.) * .21, 1.).r - .54; top += big * .9; for (int m2 = 0; m2 < 4; m2++) { vec3 f = normalize(fract(u.xyz * vec3(7.3, 13.7, 5.1) * float(m2 + 1) + u.yzx * 3.1) - .5); float y2 = dot(e, f) - .70; if (y2 > top) { top = y2; best = f; } } nn = best; } }
                if (ok && (hit < 0. || th < hit)) { hit = th; n = nn; q2 = (w * th - b) + u.xyz * 40.; tone = .82 + .30 * u.y; soft = r; } } }
        if (hit > 0. && hit < leave) break; t = leave; if (next.x < next.y && next.x < next.z) { next.x += CELL * inv.x; c.x += int(st.x); } else if (next.y < next.z) { next.y += CELL * inv.y; c.y += int(st.y); } else { next.z += CELL * inv.z; c.z += int(st.z); }
    }
    float end = hit > 0. ? min(hit, t1) : t1, len = end - t0; if (hit > t1) hit = -1.; float zed = o.z + w.z * (t0 + len * .5), deep = max((SLAB - zed * sign(s.z)) / SLAB * .5, 0.), beam = exp(-dens * deep * 1.1) * .85 + .15;   // im głębiej w warstwie, tym mniej słońca
    float haze = 1. - exp(-dust * len), fwd = .35 + 1.6 * pow(max(g, 0.), 6.) + .4 * pow(max(-g, 0.), 3.); vec3 mist = vec3(.96, .90, .80) * sun * beam * fwd * .16; float fade = 1. - smoothstep(260., 560., end);
    if (hit > 0.) {
        float lod = log2(max(hit * pix * 60., 1.)); vec3 b1 = lump(q2 / 6.1, max(lod - 1., 0.)), b2 = lump(q2 / 1.3, lod + 1.); float cav = clamp(1. + b1.x * 1.6 + b2.y * .9, .45, 1.35); n = normalize(n + b1 * 1.5 + b2 * 1.1);
        float zh = o.z + w.z * hit, sunk = exp(-dens * max((SLAB - zh * sign(s.z)) / SLAB * .5, 0.) * 1.1) * .88 + .12, nl = max(dot(n, s), 0.); vec3 ice = mix(vec3(.80, .71, .58), vec3(.92, .88, .82), clamp(tone - .4, 0., 1.)) * tone * cav; float rim = pow(1. - max(dot(n, -w), 0.), 3.) * max(g, 0.);
        vec3 c2 = ice * sun * sunk * (nl * .92 + .075 + .10 * (.5 + .5 * n.z * sign(s.z)) + .45 * rim) / PI; sum = c2 * (1. - haze) + mist * haze; return vec4(sum, 1.) * fade; }
    return vec4(mist * haze, haze) * fade;
}
