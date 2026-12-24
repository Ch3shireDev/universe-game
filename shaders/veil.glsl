// Światy, których gruntu nie widać z kosmosu: Wenus (16) i Tytan (17). Wysokości h liczymy od umownego zera. Dołączaj z common.glsl.
// Wenus: rozpraszanie na dwutlenku węgla z prawdziwą gęstością (przy gruncie 53 razy większą niż na Ziemi) i chmury kwasu siarkowego między 48 a 68 km. Ginie błękit, potem zieleń, więc przy gruncie jest pomarańczowo i dociera ok. 2,5% światła.
// Tytan: brunatna mgła węglowodorów na kilkaset kilometrów, przy gruncie przejrzystsza.
bool veiled() { return U.world == 16 || U.world == 17; }
float veilZero() { return U.world == 16 ? 4000. : 2500.; }   // jak Planet::datum
float veilTop() { return U.world == 16 ? 94e3 : 520e3; }
const vec3 VGAS = vec3(4.4e-4, 1.02e-3, 2.5e-3); const float VDEEP = 15.9e3;                 // Wenus, gaz przy gruncie, 1/m
const vec3 THAZE = vec3(3.6e-5, 6.4e-5, 1.15e-4); const float TDEEP = 58e3;                  // Tytan, mgła przy gruncie
// Osłabianie wzdłuż promienia, 1/m. Barwę światła liczymy z prawdziwej grubości (niżej), ale samo powietrze jest tu ok. 8 razy przejrzystsze niż w naturze: inaczej na Wenus widać by było kilka kilometrów pomarańczy i nic więcej.
vec3 veilPath(float h) { return vec3(.86, 1., 1.16) * (U.world == 16 ? 1.1e-4 * exp(-max(h, -3e3) / VDEEP) : 1.5e-5 * exp(-max(h, 0.) / TDEEP) + 4.2e-5 * smoothstep(30e3, 90e3, h) * exp(-max(h - 70e3, 0.) / 52e3)); }
// Grubość optyczna nad wysokością h, bez kłębów: x gaz albo mgła, y chmury.
vec3 veilAbove(float h) { return U.world == 16 ? VGAS * VDEEP * exp(-max(h, -3e3) / VDEEP) : THAZE * TDEEP * exp(-max(h, 0.) / TDEEP); }
float veilClouds(float h) { return U.world == 16 ? 24. * smoothstep(57.5e3, 47.5e3, h) + 9. * smoothstep(69e3, 56e3, h) + .5 * exp(-max(h - 69e3, 0.) / 4.5e3) : 0.; }
// Ile światła dziennego zostaje: rozproszenie wraca część w górę, a pochłanianie zjada błękit.
vec3 veilKeep(float h) { vec3 a = veilAbove(h); float c = veilClouds(h); return U.world == 16 ? 1. / (1. + .75 * a) / (1. + .19 * c) * exp(-c * vec3(.0006, .004, .020)) : 1. / (1. + .22 * a) * exp(-a * vec3(.06, .17, .30)); }
vec3 veilHue() { return U.world == 16 ? vec3(.86, .80, .66) : vec3(.66, .43, .17); }
float veilDay(float mu, float h) { float s = U.world == 16 ? .10 : .20; return max(mu + s, 0.) / (1. + s) * smoothstep(-s, s, mu); }   // gruba atmosfera niesie światło za linię dnia i nocy
vec3 veilDown(float h, float mu) { return 9e-5 * veilHue() + veilDay(mu, h) * veilKeep(h) * mix(veilHue(), vec3(1), U.world == 17 ? .65 : .35); }   // oświetlenie poziomego gruntu
vec3 veilGlow(float h, float mu, vec3 d) { return 3e-5 * veilHue() + veilDay(mu, h) * veilKeep(h) * veilHue() / PI * (.80 + .20 * d.z); }   // jasność samej mgły
