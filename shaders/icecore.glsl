// Uran i Neptun poniżej światła, obraz z czujników. Dołączaj po jovecore.glsl (soft, sheet, swell, SEA, CK). Jednostka: 1/71,5 promienia planety.
// Układ według modelu Militzera (PNAS 2024): wodór, ocean gorącej wody (przewodzi i miesza się, więc pole jest bezładne, bez porządnych biegunów), niżej ciecz bogata w węgiel, ułożona w spokojne warstwy, i małe skalne jądro.
// Białe iskry w warstwie węglowej to deszcz diamentów: hipoteza. Barwy są umowne.
const float CARBON = 33.6;
vec3 iceSense(vec3 view, float jitter, out float far) {
    vec3 d = axesOf(view), P = U.core * CK, sum = vec3(0); float r0 = length(P), time = U.wind, thru = 1., dist = 0., weight = 1e-4, last = 0., ROCK = ice == 1 ? 7.2 : 9.0, L = mix(5., 26., smoothstep(1.5, 14., RJ - r0)), prev[2]; const int N = 76;
    for (int k = 0; k < 2; k++) prev[k] = r0 - SEA + float(k) * 1.4 - swell(P / max(r0, 1e-3), time, float(k)) * .7;
    for (int i = 0; i < N && thru > .02; i++) {
        float x = (float(i) + jitter) / float(N), t = L * pow(x, 1.6) + .002, ds = t - last; vec3 p = P + d * t; float r = length(p); vec3 up = p / max(r, 1e-3), glow = vec3(0); float fog = 1.15 / L, clear = smoothstep(.1, 1.4, t);
        if (abs(r - SEA + .7) < 2.6 + ds) for (int k = 0; k < 2; k++) { float now = r - SEA + float(k) * 1.4 - swell(up, time, float(k)) * .7; if (now * prev[k] < 0.) {   // powierzchnia oceanu
            float hit = mix(last, t, prev[k] / (prev[k] - now)); vec3 q = P + d * hit, u = normalize(q), a = normalize(cross(u, vec3(.31, .2, .93))), b = cross(u, a); float h = .004 + hit * .0016, c0 = swell(u, time, float(k)); vec3 n = normalize(u - (a * (swell(normalize(u + a * h), time, float(k)) - c0) + b * (swell(normalize(u + b * h), time, float(k)) - c0)) * .7 / (h * SEA) * 1.5); if (dot(n, d) > 0.) n = -n;
            float F = .10 + .90 * pow(1. - abs(dot(n, d)), 3.), cover = (k == 0 ? .55 : .35) * smoothstep(.0, .25, hit), sky = dot(reflect(d, n), u); sum += thru * cover * (F * mix(vec3(.03, .16, .24), vec3(.62, .86, .80), smoothstep(-.1, .9, sky)) + vec3(.004, .045, .070)); thru *= 1. - cover; dist += hit * cover; weight += cover; }
            prev[k] = now; }
        float gas2 = smoothstep(SEA - .4, SEA + .8, r), water = (1. - smoothstep(SEA - 1.6, SEA - .4, r)) * smoothstep(CARBON - .5, CARBON + 1.5, r), carbon = (1. - smoothstep(CARBON - 1., CARBON + .5, r)) * smoothstep(ROCK - .3, ROCK + .8, r), rock = 1. - smoothstep(ROCK - .8, ROCK + .3, r);
        if (gas2 > 0.) { vec3 q = p - up * (r - 62.) * .62; float v = soft(q, 6., ds) + .42 * soft(q.yzx + time * .002, 1.5, ds) + .12 * soft(q.zxy, .4, ds), b = ds * .035;   // ciepłe prądy w górę, chłodne w dół
            glow += gas2 * (vec3(.95, .72, .36) * (sheet(v - .100, .011, b) * 1.0 + smoothstep(.12, .28, v) * .10) + vec3(.08, .48, .80) * (sheet(v + .055, .010, b) * 1.9 + smoothstep(.12, .28, -v) * .05)); fog += gas2 * smoothstep(.09, .2, abs(v)) * 1.2 / L; }
        if (water > 0.) {   // linie pola to miejsca, gdzie dwa szumy naraz przechodzą przez zero: splątane pętle zamiast łuków od bieguna do bieguna
            float a = soft(p + time * .004, 34., 0.) + .20 * soft(p.zxy, 13., 0.), b2 = soft(p.yzx + 11., 34., 0.) + .20 * soft(p.xzy + 5., 13., 0.), da = a * 21., db = b2 * 21., w = .055 + ds * .40, tube = exp(-(da * da + db * db) / (w * w)) * .003 / (w * w), beat = .4 + 2. * pow(.5 + .5 * sin(dot(p, vec3(.9, .7, 1.1)) - time * .9), 6.);
            glow += water * vec3(.16, .92, 1.) * tube * beat * clear * 95.; float v = soft(p - up * r * .3, 11., ds) + .4 * soft(p.zxy, 3., ds); glow += water * (vec3(.05, .22, .42) * smoothstep(.04, .26, v) * .16 + vec3(.20, .62, .95) * sheet(v - .10, .008, ds * .025) * .34); }
        if (carbon > 0.) {   // warstwy leżą spokojnie jedna na drugiej
            float bend = soft(up * 30., 21., 0.) * 1.6, z = (r + bend) / 1.7, f = abs(fract(z) - .5) * 1.7, b = ds * .5; glow += carbon * mix(vec3(.55, .30, .12), vec3(.30, .22, .46), smoothstep(.2, .8, fract(sin(floor(z + .5) * 12.9898) * 43758.5))) * (sheet(f, .05, b) * .9 + .018);
            vec3 q = p + up * (time * .22), c = floor(q / .55), k = fract(q / .55) - .5; uvec3 g = uvec3(ivec3(c) + 4096); uint n = g.x * 0x9E3779B1u ^ g.y * 0x85EBCA77u ^ g.z * 0xC2B2AE3Du; n ^= n >> 15; n *= 0x2C1B3C6Du; n ^= n >> 13; if ((n & 15u) == 0u) { vec3 o = (vec3(n >> 8 & 255u, n >> 16 & 255u, n >> 24) / 255. - .5) * .6; vec3 e = (k - o) * .55; float along = dot(e, d); e -= d * along; e -= up * dot(e, up) * .72; float l = length(e), w = .0045 + t * .0014, reach = w + ds * .6; glow += carbon * vec3(.86, .95, 1.) * exp(-l * l / (w * w) - along * along / (reach * reach)) * w / reach * .00016 / (w * w) * clear * smoothstep(12., 5., t) * 60.; } }
        if (rock > 0.) { float v = soft(p, 6., ds) + .5 * soft(p.yzx, 1.6, ds); glow += rock * vec3(1., .42, .14) * (.05 + smoothstep(.05, .30, v) * .22 + sheet(v - .10, .010, ds * .03) * .5); fog += rock * .8 / L; }
        float st = exp(-fog * ds); sum += thru * glow * (1. - st) / fog * (3.2 / L); dist += t * thru * (1. - st); weight += thru * (1. - st); thru *= st; last = t;
    }
    far = dist / weight * 1e6; sum *= .36; float top = max(sum.r, max(sum.g, sum.b)); return sum * (.12 + top / (top + .10)) + vec3(.0006, .0016, .0028);
}
