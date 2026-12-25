// Wspólne dla scenariuszy (scenariusze/*/obraz.comp). Przebieg dostaje gotową klatkę ze scene.comp i coś na niej dorysowuje, przed taa.comp.
#include "common.glsl"
#include "air.glsl"
layout(local_size_x=8, local_size_y=8) in;
layout(set=0, binding=24, rgba16f) uniform image2D hdrI;
layout(set=0, binding=6, scalar) buffer Eye { uint bins[64]; uint total; float below, dust; vec4 local; float cover; } E;
layout(push_constant, scalar) uniform Data { vec4 v[16]; } S;   // Scenario::Data

float hash1(ivec3 q) { uvec3 v = uvec3(q) * uvec3(1597334677u, 3812015801u, 2798796415u); uint n = (v.x ^ v.y ^ v.z) * 1597334677u; n ^= n >> 15; n *= 2246822519u; return float(n >> 8) / 16777216.; }
float hash1(vec2 q) { return hash1(ivec3(floor(q), 7)); }
float value3(vec3 p) { ivec3 i = ivec3(floor(p)); vec3 f = fract(p); f = f * f * (3. - 2. * f); vec4 a, b; for (int k = 0; k < 4; k++) { ivec3 o = ivec3(k & 1, k >> 1, 0); a[k] = hash1(i + o); b[k] = hash1(i + o + ivec3(0, 0, 1)); } a = mix(a, b, f.z); a.xy = mix(a.xz, a.yw, f.x); return mix(a.x, a.y, f.y); }
float fbm3(vec3 p, int n) { float s = 0., w = .5; for (int i = 0; i < n; i++) { s += w * value3(p); p = p * 2.03 + 17.1; w *= .5; } return s / (1. - w * 2.); }

vec2 solidAt(ivec2 p) { vec2 g = texelFetch(tex[T_DIST], p, 0).xy; return vec2(g.y > 0. ? g.x / g.y : 1e30, g.y); }   // odległość tego, co już stoi w pikselu, i pokrycie
// Ile zasłoniętej rzeczy widać w pikselu: na krawędzi dachu tylko część.
float openTo(ivec2 p, float t) { vec2 s = solidAt(p); return s.x < t ? 1. - s.y : 1.; }
// Balans bieli i ekspozycja z końca scene.comp: dorysowany piksel musi przejść to samo.
vec3 finish(vec3 c) {
    c *= mix(vec3(.95, 1., 1.06), vec3(.985, 1., 1.035), exp(-max(U.h, 0.) / 15e3)); c.g += .16 * max(c.b - max(c.r, c.g * .9), 0.) * exp(-max(U.h, 0.) / 40e3); return min(max(c, 0.) * U.exposure, vec3(80));
}
// Chmury z połowy rozdzielczości, z pominięciem próbek zza innej krawędzi (jak w scene.comp); inaczej wokół dachów świeci obwódka.
vec4 cloudAt(ivec2 p, out float far) {
    far = 1e30; if (U.clouds == 0) return vec4(0, 0, 0, 1); int now = (U.frame & 1u) == 0u ? T_HIST0 : T_HIST1; ivec2 n = (U.res + 1) / 2; vec2 f = vec2(p & 1) * .5; vec2 me = solidAt(p); float a = me.y > .5 ? 1. / me.x : 0., w = 0., fw = 1e-9, sum = 0.; vec4 cl = vec4(0);
    for (int i = 0; i < 4; i++) { ivec2 o = ivec2(i & 1, i >> 1), q = min((p >> 1) + o, n - 1); vec2 b = mix(1. - f, f, vec2(o)), z = solidAt(min(q * 2, U.res - 1)); float e = z.y > .5 ? 1. / z.x : 0., k = (b.x * b.y + 1e-3) / (.01 + abs(a - e) / max(max(a, e), 1e-9)); vec4 v = texelFetch(tex[now], q, 0); cl += v * k; w += k; float a1 = k * (1. - v.a); sum += min(texelFetch(tex[T_FAR], q, 0).r, 1e9) * a1; fw += a1; }
    if (me.y < .5) {   // cloudmix.comp uśrednia sąsiadów, więc tuż nad dachem chmura jest przetarta: bierzemy ją z nieba kawałek dalej
        bool near = false; for (int i = 0; i < 8 && !near; i++) near = solidAt(clamp(p + (ivec2[](ivec2(1, 0), ivec2(-1, 0), ivec2(0, 1), ivec2(0, -1), ivec2(1), ivec2(-1), ivec2(1, -1), ivec2(-1, 1))[i]) * 7, ivec2(0), U.res - 1)).y > .3;
        if (near) { vec4 c2 = vec4(0); float w2 = 0., s2 = 0., f2 = 1e-9; for (int i = 0; i < 12; i++) { float r = i < 6 ? 11. : 19., g = float(i) * 1.0472 + (i < 6 ? 0. : .52); ivec2 q = clamp((p >> 1) + ivec2(round(vec2(cos(g), sin(g)) * r)), ivec2(0), n - 1); if (solidAt(min(q * 2, U.res - 1)).y > .01 || solidAt(min(q * 2 + ivec2(0, 8), U.res - 1)).y > .01) continue; vec4 v = texelFetch(tex[now], q, 0); float k = 1. / r, a1 = k * (1. - v.a); c2 += v * k; w2 += k; s2 += min(texelFetch(tex[T_FAR], q, 0).r, 1e9) * a1; f2 += a1; } if (w2 > 0.) { far = s2 / f2; return c2 / w2; } }
    }
    far = sum / fw; return cl / w;
}
// Co zostaje z barwy O z odległości t po przejściu przez powietrze, mgłę i chmury. T: ile światła dociera.
// air: droga w powietrzu, krótsza od t, gdy rzecz ma być widoczna mimo mgiełki; chmury liczą się z prawdziwej odległości.
vec3 through(ivec2 p, vec3 d, float t, float air, vec3 O, out float T1) {
    vec3 T, c = atmosphere(d, U.h < 2e5 && t > 3e6 ? -1. : air, t < 15e3 ? 12 : 40, T); c += O * T; T1 = dot(T, vec3(.2126, .7152, .0722)); vec2 at = (vec2(p) + .5) / vec2(U.res); bool misty = airStrength() > 0.;
    if (misty) { vec4 f = airAt(at, min(air, airReach())); c = haze(c, f, 1.); T1 *= f.a; }
    float far; vec4 cl = cloudAt(p, far); if (far < t && cl.a < .999) { if (misty) cl.rgb = haze(cl.rgb, airAt(at, min(far, airReach())), 1. - cl.a); c = c * cl.a + cl.rgb; T1 *= cl.a; }
    float a = acos(clamp(dot(d, U.sun), -1., 1.)); return c + (T1 > .02 ? U.sunSeen * (.25 * exp(-a * 45.) + .012 * exp(-a * 9.)) : vec3(0));
}
vec3 through(ivec2 p, vec3 d, float t, vec3 O, out float T1) { return through(p, d, t, t, O, T1); }
// Zapis piksela razem z poprawką histogramu, z którego oko bierze jasność.
void put(ivec2 p, vec3 was, vec3 c, float alpha) {
    if ((p.x & 3) == 0 && (p.y & 3) == 0) { float a = log2(max(dot(was, vec3(.2126, .7152, .0722)) / U.exposure, 1e-9)), b = log2(max(dot(c, vec3(.2126, .7152, .0722)) / U.exposure, 1e-9)); int i = clamp(int((a + 24.) * 2.), 0, 63), j = clamp(int((b + 24.) * 2.), 0, 63); if (i != j) { atomicAdd(E.bins[i], 0xffffffffu); atomicAdd(E.bins[j], 1u); } }
    imageStore(hdrI, p, vec4(c, alpha));
}
// Moduł stoi przy Ziemi, a kamera bywa w układzie innego ciała (Scenario::Home). home: środek Ziemi względem kamery, w = 1 z obcego układu.
const float HOME_R = 6371008.8;
vec3 sunAt(vec3 P);
vec3 sunHome(vec4 home, vec3 P) { if (home.w < .5) return sunAt(P); vec3 q = P - home.xyz; float m = dot(q, U.sun); if (m > 0.) return vec3(1); float side = length(q - U.sun * m); return vec3(smoothstep(-.0047, .0047, (side - HOME_R) / -m)); }
float homeHit(vec4 home, vec3 d) { float b = dot(home.xyz, d), side = length(home.xyz - d * b); return b > 0. && side < HOME_R ? b - sqrt(HOME_R * HOME_R - side * side) : 1e30; }   // odległość tarczy Ziemi, której w solidAt nie ma
// Słońce na wysokości h nad Ziemią; mu: cosinus kąta od pionu w tym miejscu. Poza atmosferą liczy się tylko cień planety.
vec3 sunAt(vec3 P) { vec3 q = P + vec3(0, 0, U.R + U.h); float r = length(q), mu = dot(q, U.sun) / r, h = r - U.R; if (h < U.top) return sunlight(max(h, 0.), mu); float side = sqrt(max(r * r - (r * mu) * (r * mu), 0.)); return vec3(mu > 0. ? 1. : smoothstep(-.0047, .0047, (side - U.R) / (r * -mu))); }
