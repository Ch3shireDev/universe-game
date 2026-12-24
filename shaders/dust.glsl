// Pył na Marsie: burze regionalne i zmętnienie zależne od pory roku. Burze podaje src/dust.hpp, tu dochodzą kłęby. Dołączaj po clouds.glsl.
const float DUST_TOP = 60e3;
const vec3 DUST_KEEP = vec3(.165, .200, .240);     // zanik światła na jednostkę grubości optycznej: błękit ginie pierwszy, więc w głębi burzy zostaje rdzawy półmrok
const vec3 DUST_TINT = vec3(.265, .160, .090);    // barwa grubej chmury pyłu oglądanej od strony Słońca
// Jaka część światła padającego z góry dociera pod warstwę o grubości t.
vec3 dustDown(float t) { return exp(-DUST_KEEP * t) / (1. + .26 * t); }
// Grubość optyczna burz nad miejscem; x: ile metrów w głąb burzy (ujemne na zewnątrz). size: potrzebny szczegół w m.
float dustTone;   // świeży pył jest jaśniejszy: smugi widoczne z orbity
float dustIn;     // ile metrów w głąb burzy
float dustLump;   // o ile metrów kłęby podnoszą wierzch burzy w ostatnio sprawdzanym miejscu
float dustStorms(vec3 p, float size, out float x) {
    x = -1e9; dustLump = 0.; dustTone = 1.; vec3 d = normalize(planetDir(p)), q = turn(p) + U.drift; float t = 0., wide = 0., mid = 0., puff = 0.;
    for (int i = 0; i < int(U.dust.z); i++) {
        float r = U.dustIs[i].x; vec3 v = d - U.dustAt[i].xyz; float l = dot(v, U.dustGo[i].xyz), f = l * U.R / r, a = r - length(vec2(l / (f > 0. ? .85 : 1.7), length(v - U.dustGo[i].xyz * l) / .78)) * U.R; f = clamp(f * .5 + .5, 0., 1.); if (a < -.45 * r - 12e3) continue;
        vec3 w = (v - U.dustGo[i].xyz * l * .62) * U.R + float(i) * 91e3;   // wzór rozciągnięty wzdłuż wiatru
        { wide = textureLod(shapeT, w / 1048576., log2(max(size / 8192., 1.))).r - .54; mid = textureLod(shapeT, w.yzx / 262144., log2(max(size / 1024., 1.))).r - .54;
            wide = wide * .6 + (textureLod(shapeT, w.zxy / 524288., log2(max(size / 4096., 1.))).r - .54) * .7; mid = mid * .75 + (textureLod(shapeT, w / 65536., log2(max(size / 512., 1.))).r - .54) * .5;
            if (size < 6000.) puff = (textureLod(shapeT, q / 32768., log2(max(size / 256., 1.))).r - .54) * 14e3 * (1. - smoothstep(3e3, 6e3, size)); if (size < 1500.) puff += (textureLod(shapeT, q.zxy / 8192., log2(max(size / 64., 1.))).r - .54) * 5e3 * (1. - smoothstep(700., 1500., size)); if (size < 300.) puff += (textureLod(shapeT, q / 2048., log2(max(size / 16., 1.))).r - .54) * 1.4e3 * (1. - smoothstep(150., 300., size)); }
        // Sam dziób burzy jest równy: przed nim leży punkt widokowy z src/dust.hpp.
        float nose = smoothstep(.04, .45, length(v - U.dustGo[i].xyz * l) * U.R / r + 2. * max(.88 - f, 0.)); a += (wide * r * 1.5 + mid * min(r * .7, 260e3)) * nose + puff; x = max(x, a); t += U.dustIs[i].y * (.30 * f * f * smoothstep(0., 7e3, a) + (1. - .30 * f * f) * smoothstep(0., r * (.75 - .67 * f) + 6000., a)) * clamp(1. + mid * 5. + wide * 3., .15, 2.2); dustLump = mid * 26e3 + puff * .9; dustTone = clamp(1. + mid * 2.6 + wide * 1.6 + puff * 2.5e-5, .5, 1.5);
    }
    dustIn = x; return t;
}
float dustSeason(vec3 p) { return U.dust.x; }
// Pył nad punktem na wysokości h nad kulą odniesienia.
float dustAbove(vec3 p, float h, float size) { float x; return dustSeason(p) * exp(-max(h - 5000., 0.) / 11e3) + dustStorms(p, size, x) * exp(-max(h - 9000., 0.) / 10e3); }
// Światło otoczenia na gruncie względem pogodnego dnia: niebo gaśnie, ale to, co pył zabrał Słońcu, wraca częściowo z całego nieba.
vec3 dustAmbient(vec3 p) {
    vec3 v = p + vec3(0, 0, U.R + U.h); float r = length(v), h = max(r - U.R, 0.), mu = dot(v, U.sun) / r, t = dustAbove(p, h, max(length(p) * .01, 100.)); vec3 sky = skylight(h, mu), k = dustDown(t);
    return min(k + sunlight(h, mu) * max(mu, 0.) * k * (1. - exp(-t)) / max(sky, vec3(1e-5)), vec3(30.));
}
