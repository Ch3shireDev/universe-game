// Jowisz poniżej 1500 km: uczciwy widok to biała mgła, a potem nic, więc wizjer pokazuje pomiary. Barwy są umowne, kształty z tego, co mówią modele:
// bursztyn i błękit to gorące i chłodne prądy; rtęciowe lustro to wodór przechodzący w metal; złote smugi to deszcz helu; seledyn to linie pola magnetycznego; złoty pył to rozmyte jądro.
// Jednostka: 1000 km. U.core: położenie statku od środka planety w jej osiach.
const float RJ = 71.492; bool ringed2 = U.world == 9; float SEA = ice > 0 ? 55.4 : ringed2 ? 45.4 : 61.6, CK = ice == 1 ? 71.492 / 25.559 : ice == 2 ? 71.492 / 24.764 : ringed2 ? 71.492 / 60.268 : 1.;   // Saturn: ta sama skala promienia, ale wodór staje się metalem dużo głębiej, a jądro jest rozmyte dalej (model z danych o falach w pierścieniu C)
float soft(vec3 q, float tile, float ds) { return textureLod(shapeT, q / tile, max(log2(ds * 90. / tile), 0.)).r - .54; }
float sheet(float v, float w, float blur) { float W = w + blur; return exp(-v * v / (W * W)) * w / W; }   // cienka błona; gdy krok jest grubszy od niej, blednie zamiast migotać
vec3 axesOf(vec3 v) { return vec3(dot(v, U.axis[0]), dot(v, U.axis[1]), dot(v, U.axis[2])); }
// Powierzchnia metalu faluje na setki kilometrów; granica jest naprawdę rozmyta, więc luster jest kilka, jedno pod drugim.
float swell(vec3 up, float t, float k) { vec3 q = up * SEA + vec3(k * 3.7, t * .010, 0.); return (textureLod(shapeT, q / 9., 0.).r - .54) * .85 + (textureLod(shapeT, q.yzx / 2.6 + t * .003, 0.).r - .54) * .30 + (textureLod(shapeT, q.zxy / .7, 0.).r - .54) * .055; }
// Światło znad i spod lustra: u góry bursztynowe prądy, w dole chłodna stal.
vec3 aroundMetal(float up2) { return mix(vec3(.035, .060, .095), vec3(.80, .40, .13), smoothstep(-.15, .85, up2)) + vec3(1., .86, .62) * pow(max(up2, 0.), 14.) * .9; }
vec3 joveSense(vec3 view, float jitter, out float far) {
    vec3 d = axesOf(view), P = U.core * CK, m = normalize(vec3(.176, .04, .984)), sum = vec3(0); float r0 = length(P), time = U.wind, thru = 1., dist = 0., weight = 1e-4;   // m: oś magnetyczna, pochylona o ok. 10 stopni
    vec3 e1 = normalize(cross(m, vec3(0, 1, 0))), e2 = cross(m, e1); float L = mix(2.4, 26., smoothstep(1.5, 16., RJ - r0)), prev[3], last = 0.; const int N = 72; for (int k = 0; k < 3; k++) prev[k] = r0 - SEA + float(k) * .9 - swell(P / max(r0, 1e-3), time, float(k)) * .5;
    for (int i = 0; i < N && thru > .02; i++) {
        float x = (float(i) + jitter) / float(N), t = L * pow(x, 1.6) + .002, ds = t - last; vec3 p = P + d * t; float r = length(p), f = r / RJ; vec3 up = p / max(r, 1e-3), glow = vec3(0); float fog = 1.15 / L;
        // Lustra: przejście promienia przez falującą powierzchnię między dwoma krokami.
        if (abs(r - SEA + .9) < 3. + ds) for (int k = 0; k < 3; k++) { float now = r - SEA + float(k) * .9 - swell(up, time, float(k)) * .5; if (now * prev[k] < 0.) {
            float hit = mix(last, t, prev[k] / (prev[k] - now)); vec3 q = P + d * hit, u = normalize(q), a = normalize(cross(u, vec3(.31, .2, .93))), b = cross(u, a); float h = .004 + hit * .0016, c0 = swell(u, time, float(k)); vec3 n = normalize(u - (a * (swell(normalize(u + a * h), time, float(k)) - c0) + b * (swell(normalize(u + b * h), time, float(k)) - c0)) * .5 / (h * SEA) * 1.5); if (dot(n, d) > 0.) n = -n;
            vec3 v = reflect(d, n); float F = .55 + .45 * pow(1. - abs(dot(n, d)), 4.), cover = (k == 0 ? .82 : .60) * smoothstep(.0, .25, hit); sum += thru * cover * F * aroundMetal(dot(v, u)); thru *= 1. - cover; dist += hit * cover; weight += cover; }
            prev[k] = now; }
        float sat = ringed2 ? .227 : 0., hot = smoothstep(.850 - sat, .885 - sat, f), metal = (1. - smoothstep(.835 - sat, .865 - sat, f)), rain = smoothstep(.62 - sat, .72 - sat, f) * metal, core = 1. - smoothstep(.34 - sat * .5, .60 - sat * .3, f);
        if (hot > 0.) {   // różnice temperatury: gorące słupy w górę, chłodne smugi w dół
            vec3 q = p - up * (r - 66.) * .62; float v = soft(q, 3.6, ds) + .42 * soft(q.yzx + time * .002, .9, ds) + .12 * soft(q.zxy, .24, ds), b = ds * .045;
            glow += hot * (vec3(1., .50, .14) * (sheet(v - .100, .011, b) * 1.5 + smoothstep(.12, .28, v) * .16) + vec3(.10, .34, 1.) * (sheet(v + .055, .010, b) * 2.8 + smoothstep(.12, .28, -v) * .05)); fog += hot * smoothstep(.09, .2, abs(v)) * 1.4 / L; }
        if (metal > 0.) {
            // Przewodzący płyn płynie walcami wzdłuż osi obrotu, bo planeta wiruje raz na dziesięć godzin.
            vec3 q = vec3(p.xy, p.z * .11); float v = soft(q, 13., ds) + .40 * soft(q.yxz + 3., 3.4, ds), b = ds * .020, out2 = metal * (1. - .75 * core); glow += out2 * (vec3(.10, .20, .42) * smoothstep(.06, .24, v) * .10 + vec3(.30, .50, 1.) * sheet(v - .09, .007, b) * .30);
            if (rain > 0.) { vec3 s = vec3(up.xy * r * 1.5, dot(up, vec3(0, 0, 1)) * r * 1.5) - up * (r * 1.44 - time * .16); float w = soft(s, 1.7, ds) + .5 * soft(s.zxy, .55, ds); glow += rain * vec3(1., .74, .34) * smoothstep(.15, .32, w) * 1.1; }   // hel nie miesza się z metalem i opada
            // Linie pola: rurki wzdłuż łuków dipola, a bliżej osi proste, bo wewnątrz dynama pole biegnie wzdłuż niej. Wygięcie jest gładkie i ogromne: prawdziwe pole Jowisza też nie jest równym dipolem.
            float ct = dot(up, m), s2 = max(1. - ct * ct, .015), bow = .55 * sin(p.z * .055 + 1.) + .35 * sin(p.x * .07 - p.y * .05), shell = log2(r / s2) * 3.4 + .5 * bow, az = atan(dot(p, e2), dot(p, e1)) / 6.2831853 * 18. + bow; vec2 g = vec2(fract(shell) - .5, fract(az) - .5); ivec2 id = ivec2(floor(shell), floor(az));
            float side = sqrt(s2), rho = r * side, dl = g.x / 3.4 * .693 * rho / sqrt(1. + 3. * ct * ct), da = g.y / 18. * 6.2831853 * rho, w = .045 + ds * .40, tube = exp(-(dl * dl + da * da) / (w * w)) * .002 / (w * w), clear = smoothstep(.15, 1.6, t), wide = smoothstep(8., 14., rho);
            float beat = .35 + 2.2 * pow(.5 + .5 * sin(ct * 8. - time * .8 + float(id.x * 7 + id.y * 3)), 8.); glow += vec3(.14, 1., .72) * tube * beat * metal * wide * clear * 95.;
            if (wide < 1.) { vec2 c = vec2(dot(p, e1), dot(p, e2)) / 1.9 + .18 * vec2(sin(p.z * .16), cos(p.z * .13)), k = fract(c) - .5; float w2 = .030 + ds * .36, z = dot(p, m), t2 = exp(-dot(k, k) * 3.61 / (w2 * w2)) * .0009 / (w2 * w2); glow += mix(vec3(.16, 1., .74), vec3(.50, 1., .86), core) * t2 * (.75 + .9 * pow(.5 + .5 * sin(z * .32 - time * .8 + floor(c.x) * 2.1 + floor(c.y) * 3.7), 3.)) * metal * (1. - wide) * clear * 80.; }
        }
        if (core > 0.) { float v = soft(p, 7., ds) + .5 * soft(p.yzx, 1.6, ds); glow += core * (vec3(1., .62, .26) * (smoothstep(.12, .34, v) * .07 + sheet(v - .11, .008, ds * .03) * .42)); }
        float st = exp(-fog * ds); sum += thru * glow * (1. - st) / fog * (3.2 / L); dist += t * thru * (1. - st); weight += thru * (1. - st); thru *= st; last = t;
    }
    far = dist / weight * 1e6; sum *= .32; float top = max(sum.r, max(sum.g, sum.b)); return sum * (.12 + top / (top + .10)) + vec3(.0008, .0014, .0025);   // ciemne tło, świecące kształty
}
