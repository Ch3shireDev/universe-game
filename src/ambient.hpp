#pragma once
// Co dzieje się wokół kamery: ludzie i auta na ulicach, pył, nastrój pogody i to, co słychać. Wspólne dla gry, trybów bez okna i testów.
#include "options.hpp"
#include "sound.hpp"
#include "view.hpp"

static const char* FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
// Oko Japeta: 7,5 km na wschód od Monolitu, twarzą do niego. Saturn wisi tam zawsze nisko na zachodzie, więc trafia za Monolit.
static void aimMonolith() {
    if (const auto& d = iapetusData; d.sw >= 512 && d.sh >= 256) { iapetusIce.resize(512 * 256); for (int y = 0; y < 256; y++) for (int x = 0; x < 512; x++) iapetusIce[size_t(y * 512 + x)] = d.skin[(size_t(y * d.sh / 256) * size_t(d.sw) + size_t(x * d.sw / 512)) * 2 + 1]; }
    const dvec3 c = IAPETUS.point(EYE_LAT, EYE_LON); const Frame a(c); const dvec3 p = normalize(c + a.east * 7500 + a.north * 500); const Frame b(p); const dvec3 d = normalize(c) - p; for (auto& q : PLACEHOLDERS) if (q.planet == &IAPETUS && std::string_view(q.name).starts_with("Oko")) q.lat = std::asin(p.z) * 180 / std::numbers::pi, q.lon = std::atan2(p.y, p.x) * 180 / std::numbers::pi, q.look = std::atan2(dot(d, b.east), dot(d, b.north)) * 180 / std::numbers::pi; }
// Ile pyłu z burzy jest nad kamerą na Marsie (bez zwykłego zapylenia); measured: pomiar z karty, -1: z samej daty.
static double stormAt(const Flight& f, const Sky& sky, double measured) { if (HERE != &MARS) return 0; const MarsWeather w(sky.days); return measured < 0 ? w.storms(f.up()) : std::max(measured - w.haze * std::exp(-std::max(HERE->altitude(f.pos) - 5000, 0.) / 11000), 0.); }
// Ilu ludzi jest na placu: najwięcej w dzień, wieczorem mniej, w środku nocy pojedynczy.
static double mood = 1; // ilu ludzi pogoda zostawia na dworze
static void moodOf(const Conditions& c) { const Weather& w = c.now; mood = !c.any ? 1 : (.30 + .70 * MarsWeather::smooth(-2, 16, w.temp)) * (1 - .5 * std::min(w.rain / 2, 1.)); Crowd::chilly = c.any && (w.temp < 12 || w.rain > .5); }
static double folkShare(const Flight& f, const Sky& sky) { const double h = sunHeight(f, sky); return .06 + .94 * mood * std::clamp((h + 9) / 14, 0., 1.); }
static void showPlaces(Uniforms& u, Text& text, const Planet& p, int W, int H, const std::vector<const Placeholder*>& more = {}) { // lista spod klawisza Tab; more: przystanki włączonych scenariuszy
    const float px = 26.f * H / 1080; int y = H / 5; text.add(u, std::string(p.name) + ": cyfra to autopilot, Shift i cyfra to przeskok, Tab zmienia świat", W / 2, y, px, .95f, 1); y += int(px * 1.8f);
    int n = 0; const auto row = [&](const char* name) { text.add(u, std::to_string((n + 1) % 10) + "   " + name, W / 2, y, px, .95f, 1); n++; y += int(px * 1.45f); };
    for (int k; n < 10 && (k = spotOf(p, n)) >= 0;) row(PLACEHOLDERS[k].name);
    for (auto* q : more) if (n < 10) row(q->name);
    if (&p == &MARS) text.add(u, "0   najbliższa burza pyłowa", W / 2, y, px, .95f, 1);
}
// Auta i przechodnie wokół kamery, w mieście z mapy; wysoko nad ziemią nikogo z nich nie widać.
static void streetLife(Traffic& cars, Crowd& folk, const Flight& f, const Sky& sky, const Options& o, double dt) {
    const City* c = (*HERE).clearance(f.pos) < 260 ? cityAt(f.pos) : nullptr; double x = 0, y = 0; if (c && !c->place(f.pos, x, y)) c = nullptr; double dir = 0; if (c) { const dvec3 h = c->axes->local(f.heading); dir = std::atan2(h.y, h.x); }
    const double share = folkShare(f, sky); cars.low = (*HERE).clearance(f.pos) < 4; cars.step(c, x, y, dir, dt, std::min(1., .25 + share)); if (o.people) { folk.density = o.crowd; folk.wander((*HERE).clearance(f.pos) < 120 ? c : nullptr, x, y, dir, std::clamp(share, .04, 1.)); folk.step(dt); }
}
// Im bliżej środka Jowisza, tym ciszej: ciążenie znika, nic już nie opada ani nie wiruje.
static double hush(const Flight& f) { return HERE->giant() ? std::clamp(length(f.pos) / 1.2e7, .12, 1.) : 1; }
static double spotNear(const Flight& f, bool wind) { if (HERE != &JUPITER) return 0; const dvec3 u = f.up(); const double rim = spotRim(std::asin(std::clamp(u.z, -1., 1.)) * 180 / std::numbers::pi, std::atan2(u.y, u.x) * 180 / std::numbers::pi); return wind ? spotWind(rim) : spotMaw(rim, HERE->column(f.pos)); } // Wielka Czerwona Plama: wiatr m/s albo siła ryku
// Co słychać: z tego, co naprawdę jest wokół. Wysokość wycisza najpierw kroki i głosy, na końcu szum miasta.
static void listen(Sound& s, const Traffic& t, const Crowd& crowd, const Crowd& passers, const Flight& f, const Sky& sky, double walk, double dust = -1, const Weather* air = nullptr) { // air: pogoda na Ziemi; dust: pył nad kamerą zmierzony przez kartę, -1: z samej daty
    {   // Tło kosmosu. Przy Ziemi zaczyna się nad 100 km; między 1500 a 60 000 km słychać pasy radiacyjne, bo tam naprawdę są.
        const double up = std::log10(std::max(HERE->clearance(f.pos), 1.)); auto ramp = [](double x, double a, double b) { const double t = std::clamp((x - a) / (b - a), 0., 1.); return t * t * (3 - 2 * t); }; const double belts = HERE == &EARTH ? ramp(up, 5.9, 6.6) * (1 - ramp(up, 7.6, 8.1)) : 0, away = ramp(up, HERE == &EARTH ? 5. : 5.3, HERE == &EARTH ? 6.2 : 6.8);
        s.cosmos[0] = float(.42 * away * (1 - .8 * belts)); s.cosmos[1] = float(.30 * belts); s.cosmos[2] = float(HERE == &MOON ? .34 * (1 - away) : HERE == &JUPITER ? (.30 + .30 * joveSensors(HERE->column(f.pos))) * hush(f) : HERE->ashore() ? .26 : 0); if (HERE == &JUPITER) s.cosmos[0] = s.cosmos[1] = 0; // przy Jowiszu grają fale z Juno, tam nagrane
        s.cosmos[3] = float(HERE == &MARS ? .85 * (1 - ramp(up, 3.3, 4.8)) : 0);
    }
    s.maw = float(spotNear(f, false)); s.gale = s.sand = s.rain = s.muffle = 0; if (HERE == &MARS) { const MarsWeather w(sky.days); const dvec3 up = f.up(); const double h = HERE->altitude(f.pos), over = HERE->clearance(f.pos), storm = dust < 0 ? w.storms(up) : std::max(dust - w.haze * std::exp(-std::max(h - 5000, 0.) / 11000), 0.), v = w.wind(up, dot(up, sky.sun(MARS)), storm), low = std::exp(-over / 9000);
        s.cosmos[3] = float(s.cosmos[3] * std::min(.45 + v / 22, 1.4)); s.gale = float(std::clamp((v - 6) / 20, 0., 1.) * low); s.sand = float(std::clamp(storm / 5, 0., 1.) * std::exp(-over / 1200)); }
    if (HERE == &EARTH && air) { const double over = HERE->clearance(f.pos), low = std::exp(-over / 4000); // wicher słychać od ok. 25 km/h, śnieg pada bez dźwięku
        s.gale = float(std::clamp((air->wind - 6) / 22, 0., 1.) * low * std::sqrt(EARTH_AIR.density(HERE->altitude(f.pos)))); s.rain = float(air->temp > 1 ? std::clamp(std::sqrt(air->rain / 8), 0., 1.) * std::exp(-over / 2500) : 0); s.sand = float(air->blow * .7); s.muffle = float(air->snow); }
    if (HERE->star()) { // dźwięk Słońca jest umowny: w koronie cisza, przy powierzchni ryk konwekcji, głębiej spokój, w jądrze głuchy grzmot
        const double h = HERE->altitude(f.pos), part = length(f.pos) / HERE->radius; auto ramp = [](double x, double a, double b) { const double t = std::clamp((x - a) / (b - a), 0., 1.); return t * t * (3 - 2 * t); };
        const double boil = std::exp(-std::max(h, 0.) / 2.5e7) * ramp(part, .66, .76), heart = ramp(part, .30, .10); s.maw = float(std::max({boil * .9, .16, heart * .75}) * (h > 0 ? std::exp(-h / 4e7) : 1)); s.gale = float(boil * .8 * (h < 0 ? 1 : .6)); s.sand = float(.5 * std::exp(-std::pow((part - .706) / .02, 2)) + .10 * heart); }
    if (HERE->giant()) { const GasPoint g = gasAt(*HERE, HERE->column(f.pos)); const double inner = gasSensors(*HERE, HERE->column(f.pos)), heart = std::clamp(length(f.pos) / 1.5e7, 0., 1.); s.gale = float(std::clamp(std::log10(g.density / .004) / 2.2, 0., 1.) * (1 - .75 * inner) * (1 - inner + inner * heart)); // w cieczy nie ma wichru, zostaje pomruk, a w środku cisza
        const bool wet = HERE->altitude(f.pos) < -57e3 * (HERE == &SATURN ? 2 : 1); (wet ? s.rain : s.sand) = float(std::clamp(dust, 0., 1.) * (wet ? .8 : .45)); } // im głębiej, tym gęstszy i niższy wicher
    if (HERE != &EARTH) { s.town = s.crowd = s.birds = s.leaves = s.night = s.feet = 0; for (auto& g : s.gain) g = 0; return; } // na Marsie słychać tylko wiatr, na Księżycu nic
    const double h = (*HERE).clearance(f.pos), day = std::clamp((sunHeight(f, sky) + 6) / 10, 0., 1.); const City* c = cityAt(f.pos); double x = 0, y = 0; if (c && !c->place(f.pos, x, y)) c = nullptr;
    const glsl::Spot sp = Terrain::spot(normalize(f.pos)), m = glsl::toLevel(sp, glsl::MAP_G); const uint32_t v = glsl::coverData ? glsl::coverData[size_t(m.face) * glsl::SIDE * glsl::SIDE + size_t(m.y + 1) * glsl::SIDE + size_t(m.x + 1)] : 0; const double built = (v >> 16 & 15) / 15., wood = (v & 15) / 15.;
    double green = 0; if (c) for (int k = 0; k < 8; k++) green += (c->edge(x + 30 * std::cos(k * .785), y + 30 * std::sin(k * .785), 2) > 0) / 8.; const double low = std::exp(-h / 60), town = (c ? .55 + .45 * built : built * .6) * std::exp(-h / 700) * (.45 + .55 * day);
    double folk = 0; for (const Crowd* q : {&crowd, &passers}) if (q->c && c == q->c) for (auto& a : q->all) { const double d = std::hypot(a.x - x, a.y - y); if (d < 45) folk += 1 / (1 + d * d / 60); }
    // Ptaki śpiewają za dnia, w cieple i przy słabym wietrze; nocą, w mrozie, ulewie i wichurze milczą całkiem.
    const double calm = std::clamp((sunHeight(f, sky) + 5) / 8, 0., 1.) * (air ? std::clamp((air->temp + 3) / 8, 0., 1.) * std::clamp((14 - air->wind) / 7, 0., 1.) * (1 - std::min(air->rain / 2.5, 1.)) * (1 - std::min(air->blow * 4, 1.)) : 1);
    const double mild = air ? std::clamp((air->temp - 2) / 9, 0., 1.) * (1 - .8 * std::min(air->rain / 2, 1.)) : 1, leafy = air ? .15 + .85 * air->leaf : 1; // zimą i w deszczu ptaki milkną, gołe gałęzie nie szumią
    double quiet = 1; if (c) for (auto& q : c->clear) if (const double d = std::hypot(x - q[0], y - q[1]); d < 420) quiet = std::min(quiet, .22 + .78 * std::clamp((d - 120) / 300, 0., 1.)); // Starówka jest dla pieszych: ulica tylko w oddali
    s.town = float(town * quiet); s.crowd = float(std::min(1., folk / 9) * std::exp(-h / 35)); s.birds = float(std::min(1., c ? .25 + green : .15 + wood * 1.1) * low * mild * calm); s.leaves = float(leafy * std::min(1., c ? green * .6 : .15 + wood) * std::exp(-h / 90)); s.night = float((1 - day) * mild); s.feet = float(h < 3 && walk > .3 && walk < 14 ? std::min(walk, 5.) : 0);
    std::array<std::pair<double, const Traffic::Car*>, Sound::PASS> best; best.fill({1e9, nullptr}); if (c && t.c == c) for (auto& q : t.cars) { const double d = std::hypot(std::hypot(q.x - x, q.y - y), h); if (d < best.back().first) { best.back() = {d, &q}; std::sort(best.begin(), best.end(), [](auto& a, auto& b) { return a.first < b.first; }); } }
    const dvec3 r = c ? c->axes->local(f.right()) : dvec3{}; for (int k = 0; k < Sound::PASS; k++) { const auto& [d, q] = best[size_t(k)]; if (!q || d > 140) { s.gain[k] = 0; continue; } s.gain[k] = float(1 / (1 + d * d / 90)); s.pan[k] = float(((q->x - x) * r.x + (q->y - y) * r.y) / std::max(d, 1.)); s.pace[k] = float(q->speed); }
}
