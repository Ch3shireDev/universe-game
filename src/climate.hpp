#pragma once
// Pogoda w miejscu kamery: to, co mierzy karta (mapa klimatu z weather.comp), uzupełnione wiatrem. Wzory są wspólne z shaderami.
#include "sky.hpp"
#include "terrain.hpp"
namespace glsl {
#define NUMS(...) {__VA_ARGS__}
#include "../shaders/climate.glsl"
#undef NUMS
}
// Pora roku z miesięcznym opóźnieniem: 1 około 20 lipca, -1 około 20 stycznia. falling: 1, gdy na północy robi się coraz chłodniej.
inline double lateSeason(double days, double* falling = nullptr) { const double a = 2 * std::numbers::pi * (days - 201.5) / 365.2422; if (falling) *falling = std::sin(a); return std::cos(a); }
struct Weather {
    double temp = 15, wind = 3, rain = 0, snow = 0, cover = .3, fog = 0, leaf = 1, blow = 0; // °C przy gruncie; m/s; mm/h wody; 0-1: śnieg na ziemi, zachmurzenie, mgła, liście, zamieć
    double chill = 0; // o ile stopni burza górska wychłodziła okolicę
    bool freezing() const { return temp < .8; }
    // Kurtyny opadu gęstnieją i rzedną, a wiatr przychodzi w porywach; t: sekundy.
    static double pulse(double t, double a) { return .6 * std::sin(t * a) + .4 * std::sin(t * a * 2.31 + 1.7); }
};
// Burza w wysokich górach: 0..1. Zimą prąd strumieniowy schodzi na szczyty, a zamieć obejmuje całe pasmo razem z dolinami, nie tylko granie. Liczy się najwyższy szczyt w promieniu ok. 40 km.
inline double mountainStorm(const Planet& e, dvec3 up, double days, double lat, double season) {
    const double jet = std::clamp((double(glsl::freeWind(float(lat), float(season), 8000.f)) - 20) / 16, 0., 1.); if (e.id || jet <= 0) return 0;
    static thread_local dvec3 at; static thread_local double top = 0; if (length(at - up) > 1.5e-4) { // co ok. kilometr drogi: szukanie szczytów w każdej klatce byłoby marnotrawstwem
        at = up; top = e.ground(up * e.radius); const Frame fr(up); for (int k = 0; k < 24; k++) { const double a = k * .7854 + (k / 8) * .26, r = k < 8 ? .0018 : k < 16 ? .0036 : .0062; top = std::max(top, e.ground(normalize(up + fr.east * (std::cos(a) * r) + fr.north * (std::sin(a) * r)) * e.radius)); } }
    const double high = std::clamp((top - 4200) / 1800, 0., 1.); return high * jet * (.86 + .14 * std::sin(days * 5.3) * std::sin(days * 1.9 + 1));
}
// map: temperatura przy morzu, opad, śnieg (temperatura z ostatnich dni), mgła; prosto z karty.
inline Weather weatherAt(const Planet& e, dvec3 pos, double days, const float (&map)[4], float cover) {
    Weather w; const dvec3 up = normalize(pos); const double lat = std::asin(std::clamp(up.z, -1., 1.)) * 180 / std::numbers::pi, ground = std::max(e.ground(pos), 0.), h = std::max(e.altitude(pos), 0.), season = lateSeason(days);
    w.temp = map[0] - glsl::LAPSE * std::min(h, 11000.); w.rain = std::max(map[1], 0.f); w.cover = cover; w.fog = map[3]; w.leaf = glsl::leafing(float(map[2] - glsl::LAPSE * ground)); w.snow = 1 - glsl::ramp1(float(map[2] - glsl::LAPSE * ground), -3.f, 1.2f);
    // Przy gruncie tarcie hamuje wiatr, na graniach i w powietrzu nie. Z Antarktydy zimne powietrze spływa ku brzegom.
    const double free = glsl::freeWind(float(lat), float(season), float(h)), over = h - ground, high = std::clamp(ground / 5000, 0., 1.); w.wind = free * (std::clamp(over / 1500, 0., 1.) * .5 + .28 + .42 * high) + 2.2 * std::sqrt(w.rain) + 3 * w.cover;
    if (lat < -62) w.wind += (4 + 14 * std::exp(-std::pow((lat + 68) / 5, 2))) * std::exp(-over / 600);
    w.blow = w.snow * std::clamp((w.wind - 9) / 14, 0., 1.) * std::exp(-over / 250) * (w.temp < -1 ? 1 : 0);
    if (const double storm = mountainStorm(e, up, days, lat, season); storm > 0 && ground > 1500) { // chłód, wichura i gęsty śnieg także w dolinach; nad granią i wysoko w powietrzu burza rzednie
        const double here = storm * std::clamp((ground - 1500) / 900, 0., 1.) * std::exp(-std::max(h - 9500, 0.) / 900); w.temp -= 7 * here; w.chill = 9 * here; w.wind = std::max(w.wind, 24 * here) + 5 * here; w.cover = std::max(w.cover, here); w.leaf *= 1 - here;
        if (w.temp < 1) { w.rain = std::max(w.rain, 3.2 * here); w.snow = std::max(w.snow, here); w.blow = std::max(w.blow, here * std::exp(-over / 900)); } }
    return w;
}
