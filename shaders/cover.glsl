// Pokrycie terenu z mapy i układanie go w płaty. Wspólne dla koloru gruntu i sadzenia drzew.
float roll(uint face, uint k, uint x, uint y, uint salt) { return node(face, k + salt * 40u, x, y) * .5 + .5; }

// a: las, krzewy, trawa, uprawy; b: zabudowa, woda, lodowiec, mokradła i tundra. Reszta do jedności to goły grunt.
void coverAt(Spot s, out vec4 a, out vec4 b) {
    Spot c = toLevel(s, MAP_G); a = b = vec4(0);
    for (int i = 0; i < 4; i++) {
        ivec2 o = ivec2(i & 1, i >> 1); float w = (o.x == 1 ? c.fx : 1. - c.fx) * (o.y == 1 ? c.fy : 1. - c.fy);
        uint v = cover[int(c.face) * 4099 * 4099 + clamp(int(c.y) + o.y + 1, 0, 4098) * 4099 + clamp(int(c.x) + o.x + 1, 0, 4098)];
        a += w / 15. * vec4(v & 15u, (v >> 4) & 15u, (v >> 8) & 15u, (v >> 12) & 15u); b += w / 15. * vec4((v >> 16) & 15u, (v >> 20) & 15u, (v >> 24) & 15u, v >> 28);
    }
}
struct Land { vec4 ca, cb; float bareF, lake, forest, crop, town, shrub, bare, way, skirt, wild; };   // way: metry od osi głównej drogi; skirt: jak głęboko w zabudowie (0 na jej skraju, ujemne za nim); wild: gęstość drzew, rośnie stopniowo od skraju lasu
// Rzeki i arterie wokół miast z tools/fetch_around.py, dopisane za mapą pokrycia. x: metry w głąb wody, y: metry od osi drogi. false: poza mapą.
const uint AROUND = 6u * 4099u * 4099u;
bool around(Spot s, out vec2 r) {
    r = vec2(-999, 999); uint n = cover[AROUND], at = AROUND + 1u; if (n == 0u) return false; Spot c = toLevel(s, 20u);
    for (uint i = 0u; i < n; i++) {
        uint face = cover[at], N = cover[at + 3u]; float x = float(int(c.x - cover[at + 1u])) + c.fx - .5, y = float(int(c.y - cover[at + 2u])) + c.fy - .5; at += 4u;
        if (face == c.face && x >= 0. && y >= 0. && x < float(N - 1u) && y < float(N - 1u)) {
            uint X = uint(x), Y = uint(y); vec2 f = fract(vec2(x, y)), sum = vec2(0);
            for (uint k = 0u; k < 4u; k++) { uint j = (Y + (k >> 1)) * N + X + (k & 1u), v = cover[at + (j >> 1)] >> ((j & 1u) * 16u); sum += vec2(v & 255u, (v >> 8) & 255u) * ((k & 1u) == 1u ? f.x : 1. - f.x) * ((k >> 1) == 1u ? f.y : 1. - f.y); }
            r = vec2((sum.x - 128.) * 2., sum.y); return true;
        }
        at += N * N / 2u;
    }
    return false;
}
Land landAt(Spot s, float px, float h) {
    // Pokrycie z mapy. Granice wygina szum, bo sama mapa ma oczka po 2,4 km.
    vec4 ca, cb; Spot moved = s; float mix01 = .5, other = .5, sharp = 1. - smoothstep(60., 350., px);
    if (h > -400.) {
        vec2 off = vec2(0); float amp = .30, sum = 0., sum2 = 0., a2 = .5;
        for (uint k = 13u; k <= 19u; k++, amp *= .55, a2 *= .72) {
            float w = 1. - smoothstep(.25, .6, px / (FACE_M / float(1u << k))); if (w <= 0.) break;
            vec3 r = noise(toLevel(s, k)); off += r.yz * amp * w; if (k < 18u) sum += r.x * a2 * w; if (k < 17u) sum2 += r.y * a2 * w * .5;
        }
        // Bez najdrobniejszych skal w podziale na płaty: skrawek lasu mniejszy niż rozstaw drzew byłby samą ciemną ściółką.
        moved.fx += off.x * exp2(float(int(s.g) - 12)); moved.fy += off.y * exp2(float(int(s.g) - 12));
        // Suma szumów ma rozkład dzwonowy; dystrybuanta wyrównuje ją do 0..1, dzięki czemu płaty zajmują tyle miejsca, ile każe mapa.
        mix01 = 1. / (1. + exp(-1.7 * sum / 0.324)); other = 1. / (1. + exp(-1.7 * sum2 / 0.299));
    }
    coverAt(moved, ca, cb);
    vec2 near2; bool known = around(s, near2); if (known) { cb.y = clamp(near2.x / max(px, 6.) + .5, 0., 1.); }   // tu woda jest z prawdziwej mapy
    #define PATCH(f, n) mix(f, smoothstep(-.07, .07, (f) * 1.1 - .05 - (n)), sharp)
    float bareF = clamp(1. - dot(ca, vec4(1)) - dot(cb, vec4(1)), 0., 1.), lake = smoothstep(.44, .56, cb.y);
    // Miasto idzie pierwsze: na mapie jest go mało, a jest najłatwiejsze do rozpoznania.
    float town = PATCH(cb.x, other), skirt = cb.x * 1.1 - .05 - other, inner = ca.x / max(1. - cb.x, .05), deep = inner * 1.1 - .05 - mix01, forest = mix(inner, smoothstep(-.05, .15, deep), sharp) * (1. - town), wild = mix(inner, smoothstep(-.14, .20, deep), sharp) * mix(1., mix(.30, 1., smoothstep(.0, .16, -skirt)), sharp), crop = PATCH(ca.w, 1. - mix01) * (1. - forest) * (1. - town), shrub = PATCH(ca.y, 1. - other), bare = PATCH(bareF, other);
    if (known) { float dry = smoothstep(2., -14., near2.x); forest *= dry; wild *= dry; town *= dry; crop *= dry; }
    return Land(ca, cb, bareF, lake, forest, crop, town, shrub, bare, near2.y, skirt, wild);
}

#include "cityground.glsl"
// Mapa miasta z OpenStreetMap. m: odległość w metrach w głąb jezdni, wody, zieleni i budynku (ujemna na zewnątrz).
bool cityMap(vec3 p, float px, out vec4 m) {
    for (int i = 0; i < U.cities; i++) {
        vec3 q = p - U.city[i].pos; vec2 c = vec2(dot(q, U.city[i].ax), dot(q, U.city[i].ay)) / U.city[i].extent; if (max(abs(c.x), abs(c.y)) > .997 || dot(q, U.city[i].az) < -9e4) continue;
        vec2 uv = c * .5 + .5; float l = max(log2(px * .5), 0.);
        if (px < .6 && l == 0.) { m = cityPlan(i, uv); return max(m.x, max(m.z, m.w)) > -12.74; }
        m = i == 0 ? textureLod(cityT[0], uv, l) : i == 1 ? textureLod(cityT[1], uv, l) : i == 2 ? textureLod(cityT[2], uv, l) : textureLod(cityT[3], uv, l); m = (m * 255. - 128.) / 10.; if (max(m.x, max(m.z, m.w)) > -12.74) return true; m = vec4(-12); return false;   // zera: miejsce oddane przedmieściom przez City::fray
    }
    m = vec4(-12); return false;
}

// Zabudowa wymyślona, tam gdzie mapa pokazuje miasto, a nie mamy obrysów. Działka to kratka 19 m, kwartał 76 m (gęsto)
// albo 152 m (rzadko). Ten sam podział widzą domy, ulice na gruncie i drzewa.
struct Lot { uint type; float dense; Spot cell; ivec2 in4; ivec2 in8; };   // type: 0 podwórze lub ogród, 1 ulica, 2 dom
// Gęstość zabudowy, jedna na kwartał 152 m: ciasne śródmieście tylko w głębi miasta, ku skrajom i w spokojnych dzielnicach domy z ogrodami.
float denseAt(Spot s) {
    Spot c = toLevel(s, 16u); c.fx = c.fy = .5; vec4 a, b; coverAt(c, a, b); float sum = 0., k2 = .5; for (uint k = 13u; k <= 15u; k++, k2 *= .72) sum += noise(toLevel(c, k)).y * k2 * .5;
    float skirt = b.x * 1.1 - .05 - 1. / (1. + exp(-1.7 * sum / .299)), calm = noise(toLevel(c, 14u)).x * .6 + noise(toLevel(c, 15u)).x * .4; float d = b.x * smoothstep(-.10, .32, skirt + .30 * b.x * b.x) * mix(1., .30 + .70 * smoothstep(-.28, .46, calm), 1. - smoothstep(.82, .97, b.x));
    return d + .15 * node(c.face, 93u, c.x, c.y) * smoothstep(.12, .30, d) * (1. - smoothstep(.45, .70, d));   // na styku kwartały mieszają się: blok wśród domków, ogrody wśród bloków
}
Lot lotAt(Spot s) {
    Lot l; l.cell = toLevel(s, 19u); l.dense = denseAt(l.cell);
    l.in4 = ivec2(l.cell.x & 3u, l.cell.y & 3u); l.in8 = ivec2(l.cell.x & 7u, l.cell.y & 7u); bool city = l.dense > .34; ivec2 k = city ? l.in4 : l.in8;
    if (k.x == 0 || k.y == 0) l.type = 1u;
    else if (city) l.type = k == ivec2(2) ? 0u : 2u;
    else l.type = (k.x == 1 || k.x == 7 || k.y == 1 || k.y == 7) && node(s.face, 70u, l.cell.x, l.cell.y) < .25 ? 2u : 0u;
    return l;
}
// Pusta działka: im bliżej skraju, tym ich więcej, więc miasto rzednie, zamiast się urywać.
bool vacant(Lot l, float skirt) { return node(l.cell.face, 92u, l.cell.x, l.cell.y) * .5 + .5 > mix(.10, .97, smoothstep(-.01, l.dense > .34 ? .10 : .24, skirt)) - (l.dense > .34 ? .42 * (1. - smoothstep(.36, .56, l.dense)) : 0.); }
float streetDepth(Lot l) {   // metry w głąb jezdni, ujemne poza nią
    ivec2 k = l.dense > .34 ? l.in4 : l.in8; float d = -9.; float w = l.dense > .34 ? 3.9 : 2.7;
    if (k.x == 0) d = max(d, w - abs(l.cell.fx - .5) * 19.09); if (k.y == 0) d = max(d, w - abs(l.cell.fy - .5) * 19.09); return d;
}
// Barwa trawy bez ziarna: soczysta wśród lasów, płowa na sawannie i stepie, w płatach. Używa jej grunt i kępki.
vec3 meadow(Spot s, Land l, float lat, float px) {
    float dry = clamp(l.bareF * 1.4 + l.ca.y * .9 - l.ca.x * 1.3 - l.cb.w * .6 + .30 * smoothstep(38., 22., lat) * smoothstep(4., 12., lat), 0., 1.); vec3 c = mix(vec3(.080, .120, .034), vec3(.30, .235, .11), dry); c = mix(c, vec3(.115, .105, .055), clamp(l.cb.w * 1.2, 0., 1.));
    float a = noise(toLevel(s, 16u)).x * (1. - smoothstep(60., 150., px)), b = noise(toLevel(s, 19u)).x * (1. - smoothstep(8., 20., px)), d = noise(toLevel(s, 22u)).x * (1. - smoothstep(1., 2.5, px));
    c *= 1. + .30 * a + .28 * b + .22 * d; return mix(c, vec3(.19, .165, .080), clamp(.18 + .45 * b + .40 * a + .25 * d, 0., .55));
}
// Gdzie spod trawy wychodzi ziemia: wydeptane i łyse miejsca. Tam nie rosną kępki.
float bald(Spot s, float px) { return smoothstep(.10, .55, noise(toLevel(s, 21u)).x * .45 + noise(toLevel(s, 23u)).x * .40 * (1. - smoothstep(.4, 1., px)) + noise(toLevel(s, 24u)).x * .30 * (1. - smoothstep(.2, .5, px))); }
