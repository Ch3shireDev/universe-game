// Wszechświat: planeta 1:1 z powietrzem, prawdziwe niebo, swobodny lot, atrapy. Opcje i klawisze w README.
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb/stb_image_write.h"
#include <chrono>
#include <filesystem>
#include <unistd.h>
#include "perf.hpp"
#include "view.hpp"
#include "mouse.hpp"
#include "track.hpp"
#include "sound.hpp"

static const char* FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
static int failures = 0;
static void listen(Sound& s, const Traffic& t, const Crowd& crowd, const Crowd& passers, const Flight& f, const Sky& sky, double walk, double dust = -1, const Weather* air = nullptr);
static void check(bool ok, const char* what, double value) {
    std::printf("%s %s (%.6g)\n", ok ? "ok  " : "BŁĄD", what, value);
    failures += !ok;
}

using P2 = oldtown::P2;
// Oko Japeta: 7,5 km na wschód od Monolitu, twarzą do niego. Saturn wisi tam zawsze nisko na zachodzie, więc trafia za Monolit.
static void aimMonolith() {
    if (const auto& d = iapetusData; d.sw >= 512 && d.sh >= 256) { iapetusIce.resize(512 * 256); for (int y = 0; y < 256; y++) for (int x = 0; x < 512; x++) iapetusIce[size_t(y * 512 + x)] = d.skin[(size_t(y * d.sh / 256) * size_t(d.sw) + size_t(x * d.sw / 512)) * 2 + 1]; }
    const dvec3 c = IAPETUS.point(EYE_LAT, EYE_LON); const Frame a(c); const dvec3 p = normalize(c + a.east * 7500 + a.north * 500); const Frame b(p); const dvec3 d = normalize(c) - p; for (auto& q : PLACEHOLDERS) if (q.planet == &IAPETUS && std::string_view(q.name).starts_with("Oko")) q.lat = std::asin(p.z) * 180 / std::numbers::pi, q.lon = std::atan2(p.y, p.x) * 180 / std::numbers::pi, q.look = std::atan2(dot(d, b.east), dot(d, b.north)) * 180 / std::numbers::pi; }
static int selftest() {
    const Planet& earth = EARTH;
    const double dt = 1.0 / 60;
    auto city = [&](int i) { return earth.point(PLACEHOLDERS[i].lat, PLACEHOLDERS[i].lon); };

    double arc = std::acos(dot(normalize(city(0)), normalize(city(2)))) * earth.radius / 1000;
    check(std::abs(arc - 6850) < 20, "Warszawa - Nowy Jork, km", arc);

    Flight f;
    f.place(earth, 52.2497, 21.0122, 400'000);
    f.pitch = -Flight::MAX_PITCH;
    double t = 0;
    for (; earth.altitude(f.pos) > Flight::EYE + 0.01 && t < 120; t += dt) f.step(earth, {.forward = 1}, dt);
    check(t > 5 && t < 30, "zejście z 400 km na ulicę, s", t);
    check(std::abs(earth.altitude(f.pos) - Flight::EYE) < 1e-6, "wysokość oczu po lądowaniu, m", earth.altitude(f.pos));

    f.place(earth, 0, 0, 1'000'000);
    f.heading = {0, 1, 0};
    double worst = 0;
    for (int i = 0; i < 3600; i++) { f.step(earth, {.forward = 1}, dt); worst = std::max(worst, std::abs(dot(f.heading, f.up()))); }
    check(worst < 1e-9, "horyzont poziomo przez minutę lotu, odchyłka", worst);

    f.place(earth, 52.2497, 21.0122, 100);
    dvec3 before = f.pos;
    f.pos = f.pos + f.right() * 0.001;
    double shift = length(f.pos - before);
    check(std::abs(shift - 0.001) < 1e-6, "ruch o 1 mm nie ginie w zaokrągleniach, m", shift);

    {   // Mars: zbliżenie z 27 sierpnia 2003 (0,37272 au), pora roku i pora dnia przy lądowaniu Curiosity 6 sierpnia 2012 o 5:17 UTC (Ls 150,6, około 15:00)
        const Sky near = Sky::at(1'061'977'860); check(std::abs(length(near.marsStars()) / 149'597'870'700. - .37272) < .0004, "Mars w sierpniu 2003, au (wzorzec 0,37272)", length(near.marsStars()) / 149'597'870'700.);
        const Sky msl = Sky::at(1'344'230'260); const dvec3 sun = msl.sun(MARS); const double lat = std::asin(sun.z) * 180 / std::numbers::pi, hour = 12 + std::remainder(137.44 - std::atan2(sun.y, sun.x) * 180 / std::numbers::pi, 360.) / 15; check(std::abs(lat - 12.06) < .3, "Słońce nad równikiem Marsa, stopni (wzorzec 12,1)", lat); check(std::abs(hour - 15) < .9, "pora dnia w kraterze Gale przy lądowaniu, h (ok. 15)", hour);
        const Sky s = Sky::at(Sky::START); const dvec3 p{3e8, 1e8, 5e7}; check(length(s.carry(s.carry(p, MARS, EARTH), EARTH, MARS) - p) < .01, "przejście Mars - Ziemia - Mars, błąd m", length(s.carry(s.carry(p, MARS, EARTH), EARTH, MARS) - p));
    }
    {   // Księżyc na niebie: przykład 47.a z książki Meeusa, zaćmienie 12 sierpnia 2026 i ta sama strona zwrócona ku Ziemi
        double l, b, r; Sky::moonOrbit(2448724.5 - 2451545, l, b, r); l = std::fmod(l * 180 / std::numbers::pi, 360); if (l < 0) l += 360; b *= 180 / std::numbers::pi; check(std::abs(l - 133.1627) < .02 && std::abs(b + 3.2291) < .01, "Księżyc 12 kwietnia 1992, długość (wzorzec 133,163)", l); check(std::abs(r / 1000 - 368409.7) < 60, "jego odległość, km (wzorzec 368 410)", r / 1000);
        const Sky eclipse = Sky::at(1'786'556'760); check(std::acos(dot(normalize(eclipse.moonStars()), normalize(eclipse.sunStars()))) * 180 / std::numbers::pi < 1.1, "zaćmienie 12.08.2026, Księżyc od Słońca, stopni", std::acos(dot(normalize(eclipse.moonStars()), normalize(eclipse.sunStars()))) * 180 / std::numbers::pi);
        double lat = 0, lon = 0; for (int i = 0; i < 400; i++) { const Sky s = Sky::at(Sky::START + i * 86400 * 3); const dvec3 e = normalize(s.other(MOON, EARTH)); lat = std::max(lat, std::abs(std::asin(e.z)) * 180 / std::numbers::pi); lon = std::max(lon, std::abs(std::atan2(e.y, e.x)) * 180 / std::numbers::pi); } check(lat > 6 && lat < 7.2 && lon > 6.5 && lon < 8.4, "libracja: Ziemia od środka tarczy, stopni w szerokości (do 6,9)", lat); check(lon > 6.5 && lon < 8.4, "i w długości (do 8,1)", lon);
        const Sky s = Sky::at(Sky::START); const dvec3 p{3e8, 1e8, 5e7}; check(length(s.carry(s.carry(p, EARTH, MOON), MOON, EARTH) - p) < 1e-3, "przejście Ziemia - Księżyc - Ziemia, błąd m", length(s.carry(s.carry(p, EARTH, MOON), MOON, EARTH) - p));
    }
    const Planet moon{"Księżyc", 1'737'400}; // lot nie może zakładać Ziemi
    f.place(moon, 10, 20, 50'000);
    f.pitch = -Flight::MAX_PITCH;
    for (t = 0; t < 60; t += dt) f.step(moon, {.forward = 1}, dt);
    check(std::abs(moon.altitude(f.pos) - Flight::EYE) < 1e-6, "lądowanie na innej planecie, m", moon.altitude(f.pos));

    // Lot z masą: ciąg, opór i ciążenie.
    auto climb = [&](bool burn, double goal) { Ride r; f.place(earth, 52.2497, 21.0122, 1.8); f.pitch = 0; double s = 0; for (; earth.altitude(f.pos) < goal && s < 900; s += dt) r.step(f, earth, {.up = 1}, dt, 1, burn); return s; };
    double up = climb(false, 100e3); check(up > 90 && up < 240, "z ulicy do granicy kosmosu, s", up);
    up = climb(false, 400e3); check(up > 150 && up < 360, "z ulicy na 400 km, s", up);
    up = climb(true, 100e3); check(up > 60 && up < 150, "to samo z dopalaczem do 100 km, s", up);
    auto level = [&](double height, bool burn, double seconds) { Ride r; r.hover = true; f.place(earth, 0, -30, height); for (double s = 0; s < seconds; s += dt) r.step(f, earth, {.forward = 1}, dt, 1, burn); return r; };
    { const Ride low = level(200, false, 60), hot = level(200, true, 60), high = level(14e3, true, 90); check(low.mach > .7 && low.mach < .95, "minuta pełnego ciągu nad morzem, Mach", low.mach); check(hot.mach > low.mach && hot.mach < 1, "z dopalaczem nad morzem bariera trzyma, Mach", hot.mach); check(high.mach > 1.05, "na 14 km z dopalaczem da się ją przebić, Mach", high.mach); }
    { Ride r; f.place(earth, 0, -30, 3000); double s = 0; for (; s < 1; s += dt) r.step(f, earth, {}, dt, 1, false); check(std::abs(length(r.vel) - 9.75) < .2, "prędkość po sekundzie spadania, m/s", length(r.vel)); for (; s < 25; s += dt) r.step(f, earth, {}, dt, 1, false); check(std::abs(length(r.vel) - 59) < 5, "prędkość graniczna spadania na ok. 1,5 km, m/s", length(r.vel)); double hit = 0; for (; s < 90 && !r.grounded; s += dt) { r.step(f, earth, {}, dt, 1, false); hit = std::max(hit, r.hit); } check(hit > 45 && hit < 65, "uderzenie w ziemię, m/s", hit); }
    { Ride r; f.place(earth, 0, -30, 39e3); double best = 0; for (double s = 0; s < 120; s += dt) { r.step(f, earth, {}, dt, 1, false); best = std::max(best, r.mach); } check(best > 1 && best < 1.6, "skok z 39 km, jak Baumgartner (Mach 1,25)", best); }
    { Ride r; f.place(earth, 0, -30, 400e3); double s = 0, best = 0, hot = 0, hit = 0; for (; s < 1200 && !r.grounded; s += dt) { r.step(f, earth, {}, dt, 1, false); best = std::max(best, length(r.vel)); hot = std::max(hot, r.heat); hit = std::max(hit, r.hit); } check(best > 2300 && best < 2800 && hit < 65, "swobodny spadek z 400 km: największa prędkość, m/s", best); check(s > 400 && s < 900, "czas tego spadania, s", s); }
    { Ride r; f.place(moon, 10, 20, 100); Planet small = moon; small.gravity = 1.62; for (double s = 0; s < 5; s += dt) r.step(f, small, {}, dt, 1, false); check(std::abs(length(r.vel) - 8.1) < .1, "pięć sekund spadania na Księżycu, m/s", length(r.vel)); }
    { Ride r; f.place(earth, 52.2497, 21.0122, 1.8); f.pitch = 1.2; for (double s = 0; s < 3; s += dt) r.step(f, earth, {.forward = 1}, dt, 1, false); check(length(r.vel) > 4 && length(r.vel) < 7 && earth.clearance(f.pos) < 2, "chodzenie po ulicy z głową w górze, m/s", length(r.vel)); }
    { Ride r; r.hover = true; f.place(earth, 52.2497, 21.0122, 300); for (double s = 0; s < 20; s += dt) r.step(f, earth, {}, dt, 1, false); check(std::abs(earth.clearance(f.pos) - 300) < 1, "zawis przez 20 s, m", earth.clearance(f.pos)); }
    for (auto [from, to] : {std::pair{0, 1}, {1, 2}, {2, 4}}) {
        Pilot p; Ride r; f.visit(PLACEHOLDERS[from]); p.start(earth, f, PLACEHOLDERS[to], {}); const double plan = p.total; double s = 0, over = 0, least = 1e9, jump = 0, last = 0; for (; p.on && s < 3000; s += dt) { p.step(f, r, earth, {}, dt, 1); const double v = length(r.vel); if (p.on) { over = std::max(over, r.air > .16 ? r.mach : 0); if (s > 5) jump = std::max(jump, std::abs(v - last) / dt / (12 + v / 20)); } last = v; if (s > 20 && s < plan - 20) least = std::min(least, earth.clearance(f.pos)); }
        char what[200]; std::snprintf(what, sizeof what, "autopilot %s - %s, s (błąd %.2f m, Mach w gęstym powietrzu do %.2f, najniżej %.0f m, szarpnięcie %.1f)", PLACEHOLDERS[from].name, PLACEHOLDERS[to].name, length(f.pos - p.goal.pos), over, least, jump); check(length(f.pos - p.goal.pos) < 1 && over < 1 && least > 20 && jump < 3, what, s);
    }

    remodel = oldtown::build; if (EARTH.terrain == nullptr) { static Terrain relief2; const std::string dir = std::filesystem::weakly_canonical("/proc/self/exe").parent_path().parent_path().string() + "/assets/earth"; if (relief2.load(dir + "/relief.bin")) { EARTH.terrain = &relief2; loadCities(dir); } body::lib = body::load(dir + "/../people/ludzie.bin"); }
    if (EARTH.terrain) { // zamieć w Himalajach obejmuje też doliny, latem i na nizinach jej nie ma; ptaki milczą nocą i w niepogodę
        const auto at = [&](double lat, double lon, double days, double sea) { const dvec3 p = normalize(EARTH.point(lat, lon)); const float m[4]{float(sea), 0, float(sea), 0}; return weatherAt(EARTH, p * (EARTH.radius + EARTH.ground(p) + 2), days, m, .3f); };
        const double winter = (1'798'000'000. - 946'728'000.) / 86400, summer = (1'782'041'400. - 946'728'000.) / 86400; const Weather deep = at(27.581, 86.934, winter, 14), warm = at(27.581, 86.934, summer, 27), flat = at(52, 20, winter, 0);
        check(deep.blow > .7 && deep.wind > 18 && deep.temp < -5, "zamieć w himalajskiej dolinie na ok. 3500 m zimą, wiatr m/s", deep.wind); check(warm.blow < .05 && warm.chill < 1 && flat.chill == 0, "latem i na nizinie burzy górskiej nie ma, wychłodzenie", warm.chill);
        Sound a, b; Traffic none; Crowd nobody; Flight g; g.place(EARTH, 52.2, 20.4, 1.8); Weather fine; fine.temp = 18; fine.wind = 2; Sky noon = Sky::at(Sky::START), dark = noon; dark.days += .5; listen(a, none, nobody, nobody, g, noon, 0, -1, &fine); listen(b, none, nobody, nobody, g, dark, 0, -1, &fine); const float day = a.birds, night = b.birds; listen(a, none, nobody, nobody, g, noon, 0, -1, &deep); check(day > .1 && night == 0 && a.birds == 0, "ptaki śpiewają w pogodny dzień, a nocą i w zamieci milczą", day); }
    if (moonData.load(std::filesystem::weakly_canonical("/proc/self/exe").parent_path().parent_path().string() + "/assets/moon", MOON, 1)) { // Księżyc z map NASA
        struct { const char* name; double lat, lon, h; } spots[] = {{"Apollo 11", .67416, 23.47314, -1926}, {"Apollo 12", -3.0128, 336.5781, -1422}, {"Apollo 14", -3.64589, 342.52806, -1062}, {"Apollo 15", 26.13239, 3.63330, -1931}, {"Apollo 16", -8.9734, 15.5011, 8}, {"Apollo 17", 20.1911, 30.7723, -2626}, {"Surveyor 7", -40.9812, 348.4873, 81}, {"Łunochod 1", 38.3150, 324.9919, -2471}, {"Łuna 24", 12.7142, 62.2129, -3670}};
        double worst = 0; for (auto& q : spots) { const double h = MOON.ground(MOON.point(q.lat, q.lon)) - MOON.datum; worst = std::max(worst, std::abs(h - q.h)); std::printf("     %s: w grze %.0f m, według NASA %.0f m\n", q.name, h, q.h); } check(worst < 40, "wysokości lądowisk wobec tabeli LROC, największa różnica m", worst);
        const auto high = [](double la, double lo) { return MOON.ground(MOON.point(la, lo)); }; double rim = 0; for (int k = 0; k < 24; k++) rim += high(-43.31 + 1.42 * std::cos(k * .2618), -11.36 + 1.42 * std::sin(k * .2618) / std::cos(radians(43.31))) / 24; double floor2 = 0; for (int k = 0; k < 8; k++) floor2 += high(-43.31 + .55 * std::cos(k * .785), -11.36 + .55 * std::sin(k * .785) / .727) / 8; check(rim - floor2 > 3800 && rim - floor2 < 5200, "krater Tycho, głębokość m (naprawdę ok. 4700)", rim - floor2);
        for (int back = 0; back < 2; back++) { HERE = back ? &MOON : &EARTH; Flight g; Ride r2; Sky s = Sky::at(Sky::START); g.visit(PLACEHOLDERS[back ? 5 : 0]); const Placeholder& to = PLACEHOLDERS[back ? 0 : 5]; Voyage v; v.start(*to.planet, g, to, s); double least = 1e9, turn = 0, n2 = 0; dvec3 was = s.toStars(g.forward(), *HERE); for (; v.on && n2 < 200000; n2++) { v.step(g, r2, s, {}, 1 / 60., 1); s.days += 1 / 60. / 86400; if (v.t > 5 && v.t < v.total - 5) least = std::min(least, HERE->clearance(g.pos)); const dvec3 now = s.toStars(g.forward(), *HERE); turn = std::max(turn, std::acos(std::clamp(dot(was, now), -1., 1.)) * 180 / std::numbers::pi * 60); was = now; }
            std::printf("     %s: %.0f s, najszybszy obrót wzroku %.0f stopni/s\n", back ? "Księżyc - Ziemia" : "Ziemia - Księżyc", v.total, turn); check(HERE == to.planet && length(g.pos - v.goal.pos) < 1, "podróż kończy się u celu, błąd m", length(g.pos - v.goal.pos)); check(least > 2, "najniżej po drodze, m", least); check(turn < 120, "wzrok nie skacze przy zmianie świata, stopni na sekundę", turn); }
        HERE = &EARTH;
    }
    if (marsData.load(std::filesystem::weakly_canonical("/proc/self/exe").parent_path().parent_path().string() + "/assets/mars", MARS, 2)) { // Mars: wysokości według NASA i podróże w obie strony
        struct { const char* name; double lat, lon, h; } spots[] = {{"Viking 1", 22.269, 312.049, -3637}, {"InSight", 4.5024, 135.6234, -2613}, {"Opportunity", -1.9462, 354.4734, -1385}, {"Spirit", -14.5692, 175.4729, -1940}}; double worst = 0;
        for (auto& q : spots) { const double h = MARS.ground(MARS.point(q.lat, q.lon)) - MARS.datum; worst = std::max(worst, std::abs(h - q.h)); std::printf("     %s: w grze %.0f m, według NASA ok. %.0f m\n", q.name, h, q.h); } check(worst < 110, "wysokości lądowników na Marsie, największa różnica m", worst);
        { std::ifstream f(std::filesystem::weakly_canonical("/proc/self/exe").parent_path().parent_path().string() + "/assets/mars/laziki.txt"); std::string n; double la, lo, yaw, sol, h; while (f >> n >> la >> lo >> yaw >> sol >> h) { const double g = MARS.ground(MARS.point(la, lo)) - MARS.datum; std::printf("     %s, sol %.0f: w grze %.0f m, NASA %.0f m\n", n.c_str(), sol, g, h); check(std::abs(g - h) < 25, "łazik na właściwej wysokości, różnica m", g - h); } }
        for (int way = 0; way < 3; way++) { const int from[]{0, 11, 5}, to[]{11, 0, 12}; const Placeholder &p = PLACEHOLDERS[from[way]], &q = PLACEHOLDERS[to[way]]; if (!p.planet->terrain) continue; HERE = p.planet; Flight g; Ride r2; Sky s = Sky::at(Sky::START); g.visit(p); Voyage v; v.start(*q.planet, g, q, s); double least = 1e9, turn = 0, top = 0; dvec3 was = s.toStars(g.forward(), *HERE); for (int i = 0; v.on && i < 300000; i++) { v.step(g, r2, s, {}, 1 / 60., 1); s.days += 1 / 60. / 86400; top = std::max(top, length(r2.vel)); if (v.t > 5 && v.t < v.total - 5) least = std::min(least, HERE->clearance(g.pos)); const dvec3 now = s.toStars(g.forward(), *HERE); turn = std::max(turn, std::acos(std::clamp(dot(was, now), -1., 1.)) * 180 / std::numbers::pi * 60); was = now; }
            std::printf("     %s - %s: %.0f s, odległość %.0f mln km, najwięcej %.0f prędkości światła\n", p.name, q.name, v.total, v.dist / 1e9, top / 299792458.); check(HERE == q.planet && length(g.pos - v.goal.pos) < 1 && least > 2, "podróż międzyplanetarna kończy się u celu, najniżej po drodze m", least); check(turn < 120, "wzrok nie skacze, stopni na sekundę", turn); }
        {   // pogoda na Marsie przez cały marsjański rok
            double calm = 0, dusty = 0, nc = 0, nd = 0, windy = 0, bad = 0, looks = 0; for (int i = 0; i < 690; i++) { Sky k = Sky::at(Sky::START); k.days += i; const MarsWeather w(k.days); (w.season > 200 && w.season < 330 ? dusty : w.season < 150 ? calm : bad) += w.season > 200 && w.season < 330 ? w.n : w.season < 150 ? w.n : 0; nd += w.season > 200 && w.season < 330; nc += w.season < 150;
                for (int j = 0; j < w.n; j++) windy = std::max(windy, w.wind(w.storm[j].at, 1)); Placeholder p = DUST_SPOT; if (w.n && w.lookout(k, {}, p)) { looks++; bad += w.inside(normalize(MARS.point(p.lat, p.lon))) > -5e3; } }
            check(std::abs(MarsWeather::ls((1'790'812'800 - 946'728'000) / 86400.)) < 2 || MarsWeather::ls((1'790'812'800 - 946'728'000) / 86400.) > 358, "Mars, równonoc 1 października 2026, Ls", MarsWeather::ls((1'790'812'800 - 946'728'000) / 86400.)); check(dusty / nd > 2 * calm / nc, "burz naraz w sezonie pyłowym", dusty / nd); check(windy > 15 && windy < 32, "najsilniejszy wiatr na Marsie, m/s", windy); check(bad == 0 && looks > 100, "punkt widokowy leży przed burzą, dni z burzą", looks);
            Sound a, b; Traffic none; Crowd nobody; Sky k = Sky::at(Sky::START); HERE = &MARS; Flight g; g.visit(PLACEHOLDERS[11]); listen(a, none, nobody, nobody, g, k, 0); const MarsWeather w(k.days); const dvec3 c = w.storm[0].at; g.place(MARS, std::asin(c.z) * 180 / std::numbers::pi, std::atan2(c.y, c.x) * 180 / std::numbers::pi, 1.8); listen(b, none, nobody, nobody, g, k, 0); check(a.sand < .05f && b.sand > .2f && b.gale > a.gale + .2f, "burzę słychać, a poza nią jest spokój, piasek", b.sand); HERE = &EARTH;
        }
        {   // Jowisz: opozycja 10 stycznia 2026 (4,23 au), kształt, podróż i spadanie
            const Sky op = Sky::at(1'768'039'200); const dvec3 j = op.jupiterStars(), n = op.sunStars(); check(std::abs(length(j) / 149'597'870'700. - 4.23) < .01 && dot(normalize(j), normalize(n)) < -.9998, "Jowisz w opozycji 10 stycznia 2026, odległość au", length(j) / 149'597'870'700.);
            check(std::abs(JUPITER.level({0, 0, 1}) - 66'854e3) < 1 && std::abs(JUPITER.altitude(JUPITER.point(0, 30, 5e4)) - 5e4) < 1, "Jowisz spłaszczony, promień biegunowy km", JUPITER.level({0, 0, 1}) / 1e3); const GasPoint g = joveAt(-132e3); check(std::abs(g.bar - 22) < .1 && std::abs(g.kelvin - 425) < 1, "132 km pod chmurami, jak z sondy Galileo, bary", g.bar);
            int spot = 0; while (PLACEHOLDERS[spot].planet != &JUPITER) spot++; const Placeholder& to = PLACEHOLDERS[spot + 1]; for (int back = 0; back < 2; back++) { const Placeholder &p = back ? to : PLACEHOLDERS[0], &q = back ? PLACEHOLDERS[0] : to; HERE = p.planet; Flight f; Ride r; Sky s = Sky::at(Sky::START); f.visit(p); Voyage v; v.start(*q.planet, f, q, s); double turn = 0; dvec3 was = s.toStars(f.forward(), *HERE); for (int i = 0; v.on && i < 400000; i++) { const Sky e = s; s.days += 1 / 60. / 86400; Drift(f.pos, e, s).carry(f, &r.vel, false); v.step(f, r, s, {}, 1 / 60., 1); const dvec3 now = s.toStars(f.forward(), *HERE); turn = std::max(turn, std::acos(std::clamp(dot(was, now), -1., 1.)) * 180 / std::numbers::pi * 60); was = now; }
                std::printf("     %s - %s: %.0f s, odległość %.0f mln km\n", p.name, q.name, v.total, v.dist / 1e9); check(HERE == q.planet && length(f.pos - v.goal.pos) < 1 && turn < 130, "podróż na Jowisza i z powrotem kończy się u celu, obrót wzroku", turn); }
            {   // punkt nad Plamą leży nad Plamą, zawis trzyma tam miejsce, a film poklatkowy nie rusza oświetlenia
                check(std::abs(spotRim(-24.9245, -44.2098) - 7.5e4) < 4e3 && spotRim(-20.2, -49.1) < -4e6 && spotRim(20, 100) > 5e6, "ściana Czerwonej Plamy, odległość od punktu widokowego km", spotRim(-24.9245, -44.2098) / 1e3); check(spotWind(-2e5) > 118 && spotWind(-7e6) < 12 && spotMaw(0, 0) > .99 && spotMaw(3e6, 0) < .01, "wiatr Plamy: najsilniejszy za ścianą, w środku cisza, m/s", spotWind(-7e6));
                HERE = &JUPITER; Flight f; Ride r; Sky s = Sky::at(Sky::START); f.visit(to); r.hover = true; const dvec3 spot = JUPITER.point(-20.2, -49), sun = s.sun(JUPITER); auto off = [&] { return std::acos(std::clamp(dot(f.up(), normalize(spot)), -1., 1.)) * JUPITER.radius / 1e3; }; const double at0 = off(); for (int i = 0; i < 600 * 60; i++) { const Sky e = s; s.days += 1 / 60. / 86400; Drift(f.pos, e, s).carry(f, &r.vel); r.step(f, JUPITER, {}, 1 / 60., 1, false); }
                check(at0 < 50 && off() < 300, "zawis nad Czerwoną Plamą, po 10 minutach km od środka", off()); Sky q = Sky::at(Sky::START); const double c0 = q.days + q.ahead; for (int i = 0; i < 1200; i++) q.jump(.5 / 60); check(std::abs(q.days + q.ahead - c0 - 10) < 1e-6 && std::abs(dot(q.sun(JUPITER), sun) - 1) < 1e-3, "film poklatkowy: 10 dni chmur, Słońce stoi, cosinus", dot(q.sun(JUPITER), sun)); }
            { Conditions c; Uniforms u{}; Flight w; w.place(JUPITER, 0, 0, 0); auto at = [&](double h) { w.pos = normalize(w.pos) * (JUPITER.level(w.pos) + h); }; at(-5e4); int lit = 0, peals = 0; double loud = 0, late = 1e9, seen = -1, near1 = 0; bool sane = true;
              for (int i = 0; i < 60 * 300; i++) { c.jove(u, JUPITER, w, {}, .5, 1 / 60.); bool on = false; for (auto& b : u.bolt) { on |= b[3] > .3f; sane &= std::isfinite(b[0]) && std::isfinite(b[3]); } if (on && seen < 0) { seen = i / 60.; for (auto& r : c.rumble) near1 = r[0]; } lit += on; if (c.thunder > 0) { peals++; loud = std::max(loud, c.thunder); late = std::min(late, i / 60.); } }
              check(sane && lit > 200 && lit < 9000 && peals > 40 && loud > .3 && loud <= 1, "burze Jowisza: gromy w 5 minut", peals); check(late > 20 && near1 > 20, "grom przychodzi po błysku, pierwszy po s", late);
              auto frost = [&](double h) { Conditions q; Uniforms v{}; at(h); q.jove(v, JUPITER, w, {}, 0, -1); q.visor(v, JUPITER, w, {}, 0, -1); return double(v.visor[2]); }; check(frost(-1e4) > .4 && frost(-7e4) == 0 && frost(4e5) < .02, "szron na wizjerze w górnych chmurach Jowisza, niżej topnieje", frost(-1e4)); }
            { Flight q; Ride d; HERE = &JUPITER; q.place(JUPITER, 0, 0, -1.5e5); double t = 0, red = 0; for (; t < 1200 && JUPITER.altitude(q.pos) > -1.498e6; t += 1 / 60.) { d.step(q, JUPITER, {}, 1 / 60., 1, false); if (!red && JUPITER.altitude(q.pos) < -5.7e5) red = t; }
              check(red > 90 && red < 260 && t > 250 && t < 480, "zejście od ciemności do 1000 barów i dalej na 1500 km, s", t); double up = 0; for (; up < 1500 && JUPITER.altitude(q.pos) < 0; up += 1 / 60.) d.step(q, JUPITER, {.up = 1}, 1 / 60., 1, true); check(JUPITER.altitude(q.pos) >= 0, "z 1500 km da się wrócić nad chmury z dopalaczem, s", up);
              double worst = 0; for (double h = 190; h < 1500; h += 10) worst = std::max(worst, std::abs(537 * std::pow(h / 187, .73) / joveAt(-h * 1e3).kelvin - 1)); check(worst < .06, "wzór temperatury w shaderze zgadza się z tabelą, największy błąd", worst);
              Conditions c; Uniforms u{}; const auto glass = [&](double h) { q.pos = normalize(q.pos) * (JUPITER.level(q.pos) + h); c.jove(u, JUPITER, q, {}, 0, -1); return double(u.crush); }; const double thin = glass(-1e5), mid = glass(-5.7e5), deep = glass(-1.4e6); check(thin == 0 && mid > .25 && mid < .6 && deep > .9 && u.ember > .9, "szyba pęka od ok. 200 barów, przy 1000 barach", mid); }
            HERE = &JUPITER; Flight f; Ride r; f.place(JUPITER, 0, 0, 2e4); for (int i = 0; i < 60 * 60; i++) r.step(f, JUPITER, {.up = 1}, 1 / 60., 1, false); const double sink = JUPITER.altitude(f.pos); r.stop(); f.place(JUPITER, 0, 0, 2e4); for (int i = 0; i < 60 * 60; i++) r.step(f, JUPITER, {.up = 1}, 1 / 60., 1, true); check(sink < 2e4 - 500 && JUPITER.altitude(f.pos) > 2e4 + 500, "na Jowiszu bez dopalacza się spada, m po minucie", sink - 2e4);
            {   // droga do środka: ciążenie rośnie, a potem znika, statek zawisa w środku i da się stamtąd wrócić
                double top = 0, mass = 0; for (int i = 1; i <= 7149; i++) { const double x = i * 1e4; mass += 4 * std::numbers::pi * x * x * joveAt(x - 71492e3).density * 1e4; top = std::max(top, JUPITER.pull(x)); } check(std::abs(mass / 1.898e27 - 1) < .06 && top > 32 && top < 37 && JUPITER.pull(1) < .01 && std::abs(JUPITER.pull(71492e3) - 24.79) < .01, "tabela wnętrza Jowisza waży tyle, co planeta, w masach Jowisza", mass / 1.898e27);
                Sky k = Sky::at(Sky::START); r.stop(); f.place(JUPITER, 0, 0, -1.4e6); double t = 0, turn = 0; f.pitch = .3; const auto go = [&](const FlightInput& in, bool burn) { const dvec3 a = f.forward(); Drift(f.pos, k, k).carry(f, &r.vel); r.step(f, JUPITER, in, 1 / 60., 1, burn); t += 1 / 60.; turn = std::max(turn, std::acos(std::clamp(dot(a, f.forward()), -1., 1.))); };
                while (t < 1500 && length(f.pos) > 3e4) go({}, false); const double fall = t; for (int i = 0; i < 60 * 180; i++) go({}, false); check(fall > 300 && fall < 700 && length(f.pos) < 5e3 && length(r.vel) < 50, "spadanie z 1400 km do środka Jowisza, s", fall); check(turn < .05 && std::isfinite(length(f.pos)), "wzrok nie skacze w środku planety, radianów na klatkę", turn);
                const dvec3 out = f.up(); f.pose(out, normalize(cross(out, dvec3{.1, .2, 1}))); t = 0; while (t < 2000 && JUPITER.altitude(f.pos) < 0) { const dvec3 u = f.up(); f.pose(u, normalize(cross(u, dvec3{.1, .2, 1}))); go({.forward = 1}, true); } check(JUPITER.altitude(f.pos) >= 0, "powrót ze środka nad chmury z dopalaczem, s", t); HERE = &EARTH; }
        }
        {   // Słońce: model wnętrza, położenie, spadanie do środka i podróże
            double mass = 0, top = 0, where2 = 0; for (int i = 0; i < 6957; i++) { const double r = (i + .5) * 1e5; mass += 4 * std::numbers::pi * r * r * sunAt(r - SUN_R).density * 1e5; } for (int i = 1; i <= 1000; i++) if (SUN.pull(i * SUN_R / 1000) > top) top = SUN.pull(i * SUN_R / 1000), where2 = i / 1000.;
            check(std::abs(mass / 1.989e30 - 1) < .08, "tabela wnętrza Słońca waży tyle, co Słońce, w masach Słońca", mass / 1.989e30); check(top > 2000 && top < 2700 && where2 > .12 && where2 < .24 && SUN.pull(1) < 1 && std::abs(SUN.pull(SUN_R) - 274) < 1, "ciążenie w Słońcu najsilniejsze w ok. 1/5 promienia, m/s2", top); check(std::abs(sunAt(-SUN_R).kelvin / 1.57e7 - 1) < .01 && std::abs(sunAt(0).kelvin - 5772) < 5 && sunAt(1e7).kelvin > 9e5, "temperatura: środek, powierzchnia, korona, mln K w środku", sunAt(-SUN_R).kelvin / 1e6);
            Sky s = Sky::at(Sky::START); const double far = length(s.other(EARTH, SUN)); check(std::abs(2 * std::asin(SUN_R / far) * 180 / std::numbers::pi - .5247) < .002 && std::abs(dot(normalize(s.other(EARTH, SUN)), s.sun(EARTH)) - 1) < 1e-9, "tarcza Słońca z Ziemi w czerwcu, stopni", 2 * std::asin(SUN_R / far) * 180 / std::numbers::pi);
            HERE = &SUN; Flight f; Ride r; f.place(SUN, 2, -10, 2.5e6); double t = 0, conv = 0, rad = 0; for (; t < 1500 && length(f.pos) > 4e5; t += 1 / 60.) { r.step(f, SUN, {}, 1 / 60., 1, false); if (!conv && length(f.pos) < .713 * SUN_R) conv = t; if (!rad && length(f.pos) < .25 * SUN_R) rad = t; }
            std::printf("     spadanie: strefa konwekcji %.0f s, brzeg jądra po %.0f s, środek po %.0f s\n", conv, rad, t); check(t > 200 && t < 600, "spadanie z chromosfery do środka Słońca, s", t);
            r.stop(); r.hover = true; f.place(SUN, 2, -10, 3.2e6); const dvec3 p0 = f.pos; for (int i = 0; i < 60 * 60; i++) { const Sky e = s; s.days += 1 / 60. / 86400; Drift(f.pos, e, s).carry(f, &r.vel); r.step(f, SUN, {}, 1 / 60., 1, false); settle(f, &r.vel, s); } check(HERE == &SUN && length(f.pos - p0) < 2e4, "zawis nad granulami, po minucie m", length(f.pos - p0));
            auto find = [](const Planet& p) { int i = 0; while (PLACEHOLDERS[i].planet != &p) i++; return i; }; const int su = find(SUN), ju = find(JUPITER); for (auto [from, to] : {std::pair{0, su}, {su + 3, 0}, {ju, su + 1}}) { const Placeholder &p = PLACEHOLDERS[from], &q = PLACEHOLDERS[to]; HERE = p.planet; Flight g; Ride d; Sky k = Sky::at(Sky::START); g.visit(p); Voyage v; v.start(*q.planet, g, q, k); double worst = 1e30; for (int i = 0; v.on && i < 400000; i++) { const Sky e = k; k.days += 1 / 60. / 86400; Drift(g.pos, e, k).carry(g, &d.vel, false); v.step(g, d, k, {}, 1 / 60., 1); if (v.t > 5 && v.t < v.total - 5) worst = std::min(worst, HERE->star() ? length(g.pos) - SUN_R : HERE->clearance(g.pos)); }
                std::printf("     %s - %s: %.0f s\n", p.name, q.name, v.total); check(HERE == q.planet && length(g.pos - v.goal.pos) < 1 && worst > 1, "podróż do Słońca i z powrotem kończy się u celu, najniżej m", worst); }
            for (int i = su + 4; i < su + 9; i++) { HERE = &SUN; Flight g; Ride d; g.visit(PLACEHOLDERS[su + 3]); Pilot v; v.start(SUN, g, PLACEHOLDERS[i], {}); const double all = v.total; for (int j = 0; v.on && j < 200000; j++) v.step(g, d, SUN, {}, 1 / 60., 1); if (i == su + 4 || i == su + 8) check(length(g.pos - v.goal.pos) < 1 && all < 900, "autopilot w głąb Słońca dolatuje, s", all); } HERE = &EARTH;
        }
        {   // Saturn i Japet: położenia z JPL Horizons, masa z tabeli, pierścienie, spadanie, podróże, Monolit
            const std::string dir = std::filesystem::weakly_canonical("/proc/self/exe").parent_path().parent_path().string() + "/assets"; double mass = 0, top = 0; for (int i = 0; i < 6026; i++) { const double r = (i + .5) * 1e4; mass += 4 * std::numbers::pi * r * r * saturnAt(r - SATURN_R).density * 1e4; top = std::max(top, SATURN.pull(r)); }
            check(std::abs(mass / 5.683e26 - 1) < .05 && SATURN.pull(1) < .01 && std::abs(SATURN.pull(SATURN_R) - 10.44) < .02, "tabela wnętrza Saturna waży tyle, co planeta, w masach Saturna", mass / 5.683e26);
            struct Eph { double jd; dvec3 sat, jap; }; const Eph E[]{{2461399, {1.372199889466420E+12, 1.945898788636436E+11, 1.877595582867755E+10}, {1.373521369162784E+12, 1.914174773836991E+11, 1.792506627106279E+10}}, {2461437, {1.453352497808608E+12, 2.555910410457944E+11, 4.505466222690583E+10}, {1.452077338225039E+12, 2.588186665778047E+11, 4.590673130987600E+10}}}; double off = 0, near2 = 0;
            for (auto& e : E) { Sky k; k.days = e.jd - 2451545; const dvec3 real = k.ofDate(e.sat); off = std::max(off, std::acos(std::min(dot(normalize(k.saturnStars()), normalize(real)), 1.)) * 180 / std::numbers::pi); near2 = std::max(near2, length((k.iapetusStars() - k.saturnStars()) - k.ofDate(e.jap - e.sat)) / 1e3); }
            check(off < .15, "Saturn na niebie wobec efemeryd JPL, błąd w stopniach (elementy orbity z tablicy JPL mają dokładność ok. 0,15)", off); check(near2 < 8000, "Japet względem Saturna wobec efemeryd JPL, błąd km (orbita 3,56 mln)", near2);
            { const Sky k = Sky::at(1798113600); const dvec3 s = k.sun(SATURN); std::printf("     Słońce świeci na pierścienie od %s, %.1f stopnia\n", s.z < 0 ? "południa" : "północy", std::abs(std::asin(s.z)) * 180 / std::numbers::pi); check(s.z < 0 && std::asin(-s.z) * 180 / std::numbers::pi > 4 && std::asin(-s.z) * 180 / std::numbers::pi < 12, "po równonocy z 2025 r. oświetlona jest południowa strona pierścieni, stopni", -std::asin(s.z) * 180 / std::numbers::pi); }
            {   // w pierścieniach statek krąży z bryłami i nic nie waży
                HERE = &SATURN; Flight f; Ride r; f.place(SATURN, 0, -30, 6.75e7); Sky k = Sky::at(Sky::START); const double r0 = length(f.pos), z0 = f.pos.z; const dvec3 a0 = k.toStars(normalize(f.pos), SATURN); for (int i = 0; i < 600 * 60; i++) { const Sky e = k; k.days += 1 / 60. / 86400; Drift(f.pos, e, k).carry(f, &r.vel); r.step(f, SATURN, {}, 1 / 60., 1, false); }
                const double turned = std::acos(std::clamp(dot(a0, k.toStars(normalize(f.pos), SATURN)), -1., 1.)) / 600 * r0 / 1e3; check(std::abs(length(f.pos) - r0) < 100 && std::abs(f.pos.z - z0) < 5 && std::abs(turned - 17.2) < .3, "statek krąży razem z pierścieniem A, km/s", turned); }
            {   HERE = &SATURN; Flight f; Ride r; f.place(SATURN, -24, -30, -3e5); double t = 0, red = 0; while (t < 1800 && length(f.pos) > 3e4) { Drift(f.pos, Sky::at(0), Sky::at(0)).carry(f, &r.vel); r.step(f, SATURN, {}, 1 / 60., 1, false); t += 1 / 60.; if (!red && SATURN.column(f.pos) < -9.5e5) red = t; }
                std::printf("     1000 barów po %.0f s, środek po %.0f s\n", red, t); check(t > 400 && t < 1100, "spadanie spod chmur do środka Saturna, s", t); }
            if (iapetusData.load(dir + "/iapetus", IAPETUS, 10)) {
                aimMonolith(); const Monolith& m = MONOLITHS[0]; double lo2 = 1e9, hi2 = -1e9, ridge = 0, plain = 0; for (int i = 0; i < 40; i++) { const double h = IAPETUS.ground(IAPETUS.point(m.lat + .02 * std::cos(i * .157), m.lon + .02 * std::sin(i * .157))); lo2 = std::min(lo2, h); hi2 = std::max(hi2, h); }
                check(hi2 - lo2 < 500, "Monolit na Japecie stoi na równym, różnica gruntu m (fundament 600 m)", hi2 - lo2); for (int i = 0; i < 60; i++) { double best = 0; for (int j = -10; j <= 10; j++) best = std::max(best, IAPETUS.ground(IAPETUS.point(j * .05, -160 + i))); ridge += best / 60; plain += IAPETUS.ground(IAPETUS.point(3.5, -160 + i)) / 60; } check(ridge - plain > 5000 && ridge - plain < 16000, "grań równikowa ponad okolicą, średnio m (NASA: do 13 km)", ridge - plain);
                auto find = [](const Planet& p) { int i = 0; while (PLACEHOLDERS[i].planet != &p) i++; return i; }; const int sa = find(SATURN), ja = find(IAPETUS), ju = find(JUPITER); for (auto [from, to] : {std::pair{0, sa}, {sa + 1, ja + 4}, {ja + 1, 0}, {ju, ja}, {ja, sa + 2}}) { const Placeholder &p = PLACEHOLDERS[from], &q = PLACEHOLDERS[to]; HERE = p.planet; Flight g; Ride d; Sky k = Sky::at(Sky::START); g.visit(p); Voyage v; v.start(*q.planet, g, q, k); double worst = 1e30; for (int i = 0; v.on && i < 400000; i++) { const Sky e = k; k.days += 1 / 60. / 86400; Drift(g.pos, e, k).carry(g, &d.vel, false); v.step(g, d, k, {}, 1 / 60., 1); if (v.t > 5 && v.t < v.total - 5) worst = std::min(worst, HERE->clearance(g.pos)); }
                    std::printf("     %s - %s: %.0f s\n", p.name, q.name, v.total); check(HERE == q.planet && length(g.pos - v.goal.pos) < 1 && worst > 1, "podróż do Saturna albo Japeta kończy się u celu, najniżej m", worst); }
                HERE = &SATURN; Flight g; Ride d; g.visit(PLACEHOLDERS[sa]); Pilot v; v.start(SATURN, g, PLACEHOLDERS[sa + 2], {}); for (int j = 0; v.on && j < 300000; j++) v.step(g, d, SATURN, {}, 1 / 60., 1); check(length(g.pos - v.goal.pos) < 1 && std::abs(std::abs(g.roll) - std::numbers::pi / 2) < .3, "autopilot wlatuje w pierścień, przechył kadru rad", g.roll); }
            else check(false, "dane Japeta", 0); HERE = &EARTH;
        }
        {   // Pluton i Charon: JPL Horizons, prawdziwe wysokości, podróże
            const std::string dir = std::filesystem::weakly_canonical("/proc/self/exe").parent_path().parent_path().string() + "/assets"; struct Eph { double jd; dvec3 plu, cha; }; const Eph E[]{{2461399, {3.026331288292711E+12, -3.992589634709942E+12, -2.172280235586538E+12}, {3.026343125460168E+12, -3.992580486073887E+12, -2.172292889678657E+12}}, {2461437, {3.132258629053545E+12, -3.952124154520947E+12, -2.160246891959461E+12}, {3.132272437600426E+12, -3.952112378967015E+12, -2.160254279114815E+12}}}; double off = 0, near2 = 0;
            for (auto& e : E) { Sky k; k.days = e.jd - 2451545; off = std::max(off, std::acos(std::min(dot(normalize(k.plutoStars()), normalize(k.ofDate(e.plu))), 1.)) * 180 / std::numbers::pi); near2 = std::max(near2, length((k.charonStars() - k.plutoStars()) - k.ofDate(e.cha - e.plu)) / 1e3); }
            check(off < .06, "Pluton na niebie wobec efemeryd JPL, błąd w stopniach", off); check(near2 < 150, "Charon względem Plutona wobec efemeryd JPL, błąd km (orbita 19 596)", near2);
            { const Sky k = Sky::at(1798113600); check(std::abs(std::asin(k.sun(PLUTO).z) * 180 / std::numbers::pi - 60.1) < .3, "wysokość Słońca nad równikiem Plutona w grudniu 2026, stopni (JPL: 60,1)", std::asin(k.sun(PLUTO).z) * 180 / std::numbers::pi); const dvec3 c = normalize(k.other(PLUTO, CHARON)), q = normalize(k.other(CHARON, PLUTO)); check(c.x > .999 && q.x > .999, "Pluton i Charon patrzą na siebie środkami półkul, cosinus", std::min(c.x, q.x)); }
            if (plutoData.load(dir + "/pluto", PLUTO, 11) && charonData.load(dir + "/charon", CHARON, 12)) {
                const auto mean = [](const Planet& w, double la, double lo) { double m = 0; for (int i = -5; i <= 5; i++) for (int j = -5; j <= 5; j++) m += w.ground(w.point(la + i * .1, lo + j * .1)) / 121; return m - w.datum; }; const double heart = mean(PLUTO, 20, 178), west = mean(PLUTO, 20, 140), east = mean(PLUTO, 8.5, 232); std::printf("     Sputnik Planitia %.0f m, Viking Terra %.0f m, Tartarus Dorsa %.0f m\n", heart, west, east); check(heart > -1350 && heart < -850 && west > heart + 800 && east > heart + 1500, "lodowe serce leży niżej niż okolica, m (pomiar New Horizons: -1119)", heart);
                double low = 1e9, high = -1e9; for (int i = 0; i < 200; i++) { const double h = PLUTO.ground(PLUTO.point(22 + i * 2e-4, 178)); low = std::min(low, h); high = std::max(high, h); } check(high - low < 120, "lód azotowy jest gładki, bez kraterów, różnica m na 830 m", high - low); check(mean(CHARON, 15.6, -16.9) < 500, "dno kanionu na Charonie, m", mean(CHARON, 15.6, -16.9));
                auto find = [](const Planet& p) { int i = 0; while (PLACEHOLDERS[i].planet != &p) i++; return i; }; const int pl = find(PLUTO), ch = find(CHARON); for (auto [from, to] : {std::pair{0, pl}, {pl + 1, ch + 2}, {ch, pl + 6}, {ch + 1, 0}}) { const Placeholder &p = PLACEHOLDERS[from], &q = PLACEHOLDERS[to]; HERE = p.planet; Flight g; Ride d; Sky k = Sky::at(Sky::START); g.visit(p); Voyage v; v.start(*q.planet, g, q, k); double worst = 1e30; for (int i = 0; v.on && i < 400000; i++) { const Sky e = k; k.days += 1 / 60. / 86400; Drift(g.pos, e, k).carry(g, &d.vel, false); v.step(g, d, k, {}, 1 / 60., 1); if (v.t > 5 && v.t < v.total - 5) worst = std::min(worst, HERE->clearance(g.pos)); }
                    std::printf("     %s - %s: %.0f s\n", p.name, q.name, v.total); check(HERE == q.planet && length(g.pos - v.goal.pos) < 1 && worst > 1, "podróż do Plutona albo Charona kończy się u celu, najniżej m", worst); } }
            else check(false, "dane Plutona i Charona", 0); HERE = &EARTH;
        }
        {   // Księżyce Galileusza: położenie według przykładu 44 z książki Meeusa (16 grudnia 1992), mapa i podróże
            const std::string dir = std::filesystem::weakly_canonical("/proc/self/exe").parent_path().parent_path().string() + "/assets"; Sky m; m.days = (724464000. - 946728000.) / 86400; m.days -= length(m.jupiterStars()) / 299792458. / 86400; const dvec3 D = normalize(m.jupiterStars()); dvec3 ax[3]; m.axes(JUPITER, ax); const dvec3 west = normalize(cross(D, ax[2]));
            const double x1 = dot(m.place(IO) - m.jupiterStars(), west) / JUPITER.radius, x2 = dot(m.place(EUROPA) - m.jupiterStars(), west) / JUPITER.radius; std::printf("     Io %.2f promienia Jowisza na zachód (Meeus -3,44), Europa %.2f (Meeus 7,44)\n", x1, x2); check(std::abs(x1 + 3.44) < .08 && std::abs(x2 - 7.44) < .08, "położenie Io i Europy wobec Meeusa, największy błąd w promieniach", std::max(std::abs(x1 + 3.44), std::abs(x2 - 7.44)));
            const double x3 = dot(m.place(GANYMEDE) - m.jupiterStars(), west) / JUPITER.radius, x4 = dot(m.place(CALLISTO) - m.jupiterStars(), west) / JUPITER.radius; std::printf("     Ganimedes %.2f (Meeus 1,24), Kallisto %.2f (Meeus 7,08)\n", x3, x4); check(std::abs(x3 - 1.24) < .08 && std::abs(x4 - 7.08) < .08, "położenie Ganimedesa i Kallisto wobec Meeusa, największy błąd w promieniach", std::max(std::abs(x3 - 1.24), std::abs(x4 - 7.08)));
            const bool far2 = ganymedeData.load(dir + "/ganymede", GANYMEDE, 6) && callistoData.load(dir + "/callisto", CALLISTO, 7);
            if (far2) {
                const double floor2 = GANYMEDE.ground(GANYMEDE.point(-38, -166.3)), rim = GANYMEDE.ground(GANYMEDE.point(-39.15, -166.3)); check(rim - floor2 > 200 && rim - floor2 < 3000, "Osiris na Ganimedesie jest kraterem, brzeg nad dnem m", rim - floor2);
                double tall = 0; for (int i = 0; i < 120; i++) for (int j = 0; j < 120; j++) { const double la = 25 + i * 2e-3, lo = -130.4 + j * 2e-3; tall = std::max(tall, CALLISTO.ground(CALLISTO.point(la, lo)) - CALLISTO.ground(CALLISTO.point(la + 3e-3, lo))); } check(tall > 40 && tall < 160, "iglice na Kallisto, największa różnica na 125 m", tall);
            }
            if (ioData.load(dir + "/io", IO, 4) && europaData.load(dir + "/europa", EUROPA, 5)) {
                double top = 0; for (int i = -40; i <= 40; i++) for (int j = -40; j <= 40; j++) top = std::max(top, IO.ground(IO.point(-3.75 + i * .08, 90.9 + j * .08)) - IO.datum); check(top > 14000 && top < 21000, "góry Boösaule na Io, najwyższy szczyt m", top); const double lake = IO.ground(IO.point(12.2, 50)) - IO.datum, rim = IO.ground(IO.point(8.5, 48)) - IO.datum; check(rim - lake > 500, "Loki leży w kalderze, głębokość m", rim - lake);
                auto find = [](const Planet& p) { int i = 0; while (PLACEHOLDERS[i].planet != &p) i++; return i; }; const int io = find(IO) + 1, eu = find(EUROPA) + 1, jo = find(JUPITER) + 1, ga = find(GANYMEDE) + 1, ka = find(CALLISTO) + 1; std::vector<std::array<int, 2>> legs{{0, io}, {io, eu}, {jo, io}, {eu, 0}}; if (far2) for (auto l : {std::array{0, ga}, {eu, ga}, {ga, ka}, {ka, jo}}) legs.push_back(l);
                for (auto& l : legs) { const Placeholder &p = PLACEHOLDERS[l[0]], &q = PLACEHOLDERS[l[1]]; HERE = p.planet; Flight f; Ride r; Sky s = Sky::at(Sky::START); f.visit(p); Voyage v; v.start(*q.planet, f, q, s); double turn = 0, near1 = 1e30, least = 1e30; dvec3 was = s.toStars(f.forward(), *HERE);
                    for (int i = 0; v.on && i < 400000; i++) { const Sky e = s; s.days += 1 / 60. / 86400; Drift(f.pos, e, s).carry(f, &r.vel, false); v.step(f, r, s, {}, 1 / 60., 1); if (p.planet != &JUPITER && i % 4 == 0) near1 = std::min(near1, length(HERE == &JUPITER ? f.pos : f.pos - s.other(*HERE, JUPITER)) / JUPITER.radius); if (v.t > 5 && v.t < v.total - 5) least = std::min(least, HERE->clearance(f.pos)); const dvec3 now = s.toStars(f.forward(), *HERE); turn = std::max(turn, std::acos(std::clamp(dot(was, now), -1., 1.)) * 180 / std::numbers::pi * 60); was = now; }
                    std::printf("     %s - %s: %.0f s, najbliżej środka Jowisza %.1f promienia, obrót wzroku %.0f stopni/s\n", p.name, q.name, v.total, near1, turn); check(HERE == q.planet && length(f.pos - v.goal.pos) < 1 && near1 > 1.2 && least > 1 && turn < 130, "podróż przez układ Jowisza kończy się u celu, najniżej m", least); }
                HERE = &IO; Flight f; Ride r; Sky s = Sky::at(Sky::START); f.place(IO, 5, 22, 5e4); r.hover = true; const dvec3 p0 = f.pos; for (int i = 0; i < 60 * 300; i++) { const Sky e = s; s.days += 1 / 60. / 86400; Drift(f.pos, e, s).carry(f, &r.vel); r.step(f, *HERE, {}, 1 / 60., 1, false); settle(f, &r.vel, s); } check(HERE == &IO && length(f.pos - p0) < 5e3, "zawis nad Io: 5 minut bez porwania przez Jowisza, przesunięcie m", length(f.pos - p0));
                // Mapa źle rozciągnięta na biegunie daje gwiazdę: wysokość skacze wokół bieguna, a wzdłuż promienia jest gładka.
                for (const Planet* w : {&IO, &EUROPA, &GANYMEDE, &CALLISTO}) if (w->terrain) for (int side : {-1, 1}) { double round = 0, out = 0; for (int i = 0; i < 720; i++) for (double r : {.6, 1.0, 1.6, 2.4}) { const double lo = i * .5, step = .12, h = w->ground(w->point(side * (90 - r), lo)); round += std::abs(w->ground(w->point(side * (90 - r), lo + step / std::sin(r * std::numbers::pi / 180))) - h); out += std::abs(w->ground(w->point(side * (90 - r - step), lo)) - h); }
                    check(round / out < 1.8, "biegun księżyca bez gwiazdy, zmiany wokół do zmian wzdłuż", round / out); }
                if (far2) for (const Planet* w : {&GANYMEDE, &CALLISTO}) { HERE = &JUPITER; f.pos = s.other(JUPITER, *w) + dvec3{0, 0, 1e7}; settle(f, nullptr, s); check(HERE == w, "wlot w zasięg księżyca od strony Jowisza", length(f.pos)); }
                HERE = &JUPITER; f.pos = s.other(JUPITER, IO) + dvec3{0, 0, 1e7}; settle(f, nullptr, s); check(HERE == &IO, "wlot w zasięg Io od strony Jowisza", length(f.pos)); HERE = &EARTH;
            }
        }
        for (int k = 0; k < 4; k++) { // lot ręczny: wycelować, trzymać gaz i niczego nie poprawiać. k = 2: autopilot przerwany w połowie drogi, k = 3: powrót z Marsa
            const Planet &to = k == 1 ? MOON : k == 3 ? EARTH : MARS, &out = k == 3 ? MARS : EARTH; if (!to.terrain || !out.terrain) continue; HERE = &out; Flight g; Ride r2; Sky s = Sky::at(Sky::START); g.visit(PLACEHOLDERS[0]); if (k == 2) { Voyage v; v.start(MARS, g, PLACEHOLDERS[11], s); while (v.t < v.half - 60) { const Sky e = s; s.days += 1 / 60. / 86400; Drift(g.pos, e, s).carry(g, &r2.vel); v.step(g, r2, s, {}, 1 / 60., 1); } }
            else g.pos = normalize(s.other(out, to)) * 3e7; const dvec3 aim = normalize(s.other(*HERE, to) - g.pos); g.pose(aim, normalize(cross(aim, dvec3{0, 0, 1})));
            double miss = 1e30, near = to.radius * (&to == &MARS ? 3.5 : 2); int i = 0; for (; i < 60 * 600 && miss > near; i++) {
                const Sky e = s; s.days += 1 / 60. / 86400; Drift(g.pos, e, s).carry(g, &r2.vel); const dvec3 c = s.other(*HERE, to) - g.pos; r2.beyond = HERE == &to ? 1e30 : std::max(length(c) - to.radius, 0.); r2.step(g, *HERE, {.forward = 1}, 1 / 60., 1, true); settle(g, &r2.vel, s); miss = std::min(miss, length(s.other(*HERE, to) - g.pos)); }
            std::printf("     ręcznie na %s%s: %.0f s, prędkość na miejscu %.0f km/s\n", to.name, k == 2 ? " po przerwanym autopilocie" : k == 3 ? " z Marsa" : "", i / 60., length(r2.vel) / 1e3); check(HERE == &to && miss <= near, "lot ręczny dolatuje nad samą planetę bez poprawek, km od środka", miss / 1e3);
            if (HERE == &to) { r2.stop(); r2.hover = true; const dvec3 p0 = s.toStars(g.pos, to); for (int j = 0; j < 600; j++) { const Sky e = s; s.days += 60. / 86400; Drift(g.pos, e, s).carry(g, &r2.vel); r2.step(g, *HERE, {}, 1 / 60., 1, false); settle(g, &r2.vel, s); } check(HERE == &to && length(s.toStars(g.pos, to) - p0) < length(p0) * .02, "zawis przy planecie: 10 godzin bez uciekania, przesunięcie km", length(s.toStars(g.pos, *HERE) - p0) / 1e3); }
        }
        HERE = &EARTH;
    }
    {   // klimat wobec średnich z wielolecia: styczeń i lipiec
        struct Place { const char* name; double lat, land, h, jan, jul; }; double worst = 0; for (const Place& m : {Place{"Warszawa", 52.2, .67, 110, -1.5, 19.5}, {"Moskwa", 55.7, .75, 150, -6.5, 19.5}, {"Jakuck", 62, 1, 100, -38, 19.5}, {"Nowy Jork", 40.7, .9, 10, .5, 25}, {"Londyn", 51.5, .1, 20, 5.5, 18.5}, {"Everest", 28, 1, 8849, -36, -18}, {"Wostok i biegun", -90, .6, 2835, -28, -60}, {"Amazonia", -3, .6, 50, 27, 27}}) {
            const double a = glsl::seaLevelT(float(m.lat), -1, float(m.land)) - glsl::LAPSE * m.h, b = glsl::seaLevelT(float(m.lat), 1, float(m.land)) - glsl::LAPSE * m.h; std::printf("     %s: styczeń %.0f °C (naprawdę %.0f), lipiec %.0f °C (naprawdę %.0f)\n", m.name, a, m.jan, b, m.jul); worst = std::max({worst, std::abs(a - m.jan), std::abs(b - m.jul)}); }
        check(worst < 8, "klimat, największa różnica od średnich, °C", worst); const double w0 = glsl::freeWind(28, -1, 8800), w1 = glsl::freeWind(28, 1, 8800); check(w0 > 35 && w1 < 15, "zimowy wicher na Evereście, m/s", w0); check(glsl::bestMonth(-90, 2835) < 0 && glsl::bestMonth(52, 100) > 15 && glsl::bestMonth(28, 5500) < 9, "drzewa: rosną w Polsce, nie na biegunie ani pod Everestem", glsl::bestMonth(52, 100));
        const float map[4]{-1, 1.5f, -4, 0}; const Weather w = weatherAt(EARTH, EARTH.point(52.23, 21.01, 0), 0, map, .9f); check(w.freezing() && w.snow > .7 && w.leaf < .01, "zimą pada śnieg, leży i nie ma liści", w.snow);
        {   // szybka kamery: woda, piach, szron, rysy
            Uniforms u{}; Conditions c; Flight at; auto wait = [&](const Planet& e, double seconds, double storm, double speed) { for (int i = 0; i < seconds * 60; i++) c.visor(u, e, at, dvec3{speed, 0, 0}, storm, 1 / 60.); }; at.place(EARTH, 52, 20, 1.8); c.any = true;
            c.now.temp = 9; u.sky1[1] = 4; wait(EARTH, 10, 0, 0); const double wet = c.glass[0]; u.sky1[1] = 0; wait(EARTH, 30, 0, 0); check(wet > .7 && c.glass[0] < .02, "zacieki w deszczu, potem szyba wysycha", wet);
            c.now.temp = -30; wait(EARTH, 90, 0, 0); const double ice = c.glass[2]; wait(EARTH, 60, 0, 300); const double hot = c.glass[2]; wait(EARTH, 90, 0, 0); at.pos = at.up() * (EARTH.radius + 4e5); wait(EARTH, 60, 0, 0); check(ice > .7 && hot < .05 && c.glass[2] < .02, "szron na mrozie; topi go pęd powietrza, a w próżni go nie ma", ice);
            at.place(MARS, 0, 0, 1.8); wait(MARS, 90, 6, 0); const double sand = c.glass[1], cut = c.glass[3]; wait(MARS, 40, 0, 0); check(sand > .8 && cut > .8 && c.glass[1] + c.glass[3] < .02, "piach i rysy w burzy, potem znikają", cut);
        }
        Sound a, b; Traffic none; Crowd nobody; Sky k = Sky::at(Sky::START); Flight g; g.place(EARTH, 52, 20, 1.8); Weather wet = w; wet.temp = 8; wet.rain = 4; wet.wind = 15; listen(a, none, nobody, nobody, g, k, 0, -1, &w); listen(b, none, nobody, nobody, g, k, 0, -1, &wet); check(a.rain == 0 && b.rain > .5f && b.gale > .2f, "deszcz i wicher słychać, śnieg pada cicho", b.rain);
    }
    for (auto& c : cities) { const int n = c.support(false); check(n == 0, "budynki wiszące w powietrzu", n); }
    for (auto& c : cities) if (!c.clear.empty()) { // ludzie na Rynku: minuta spaceru bez wchodzenia w ściany, cokół i ogródki
        for (const City& t : cities) { // ruch uliczny i przechodnie: minuta w środku miasta
            Traffic cars; Crowd folk; const bool pl = t.name == "miasto-warszawa"; const double x0 = pl ? -300 : 400, y0 = pl ? -700 : 200; double off = 0, n = 0, moving = 0, crash = 0, walk = 0, wn = 0; for (int i = 0; i < 3600; i++) { cars.step(&t, x0, y0, 0, 1 / 60., 1); folk.wander(&t, x0, y0, 0, 1); folk.step(1 / 60.); if (i < 600 || i % 20) continue;
                for (size_t k = 0; k < cars.cars.size(); k++) { const auto& q = cars.cars[k]; n++; off += t.edge(q.x, q.y, 0) < .6; moving += q.speed > 2; for (size_t m = 0; m < k; m++) crash += std::hypot(q.x - cars.cars[m].x, q.y - cars.cars[m].y) < 2.2; } for (auto& q : folk.all) { wn++; walk += t.edge(q.x, q.y, 0) > .3; } }
            check(cars.cars.size() > 40, "auta w ruchu, sztuk", double(cars.cars.size())); check(off / n < .04, "auta poza jezdnią, część", off / n); check(moving / n > .5, "auta jadące, część", moving / n); check(crash / n < .02, "auta w stłuczce, część", crash / n); check(folk.all.size() > 60, "przechodnie, osób", double(folk.all.size())); check(walk / wn < .06, "przechodnie na jezdni, część", walk / wn);
        }
        Crowd crowd; crowd.start(c); std::vector<P2> from; for (auto& p : crowd.all) from.push_back({p.x, p.y}); double deepest = -99, fastest = 0; for (int i = 0; i < 3600; i++) { auto was = crowd.all; crowd.step(1 / 60.); for (size_t k = 0; k < was.size(); k++) if (was[k].pose == Crowd::WALK) { fastest = std::max(fastest, std::hypot(crowd.all[k].x - was[k].x, crowd.all[k].y - was[k].y) * 60); if (i > 60) deepest = std::max(deepest, double(c.edge(crowd.all[k].x, crowd.all[k].y, 3))); } }
        int walkers = 0, moved = 0; for (size_t k = 0; k < from.size(); k++) if (crowd.all[k].pose == Crowd::WALK) { walkers++; moved += std::hypot(crowd.all[k].x - from[k][0], crowd.all[k].y - from[k][1]) > 6; }
        {   // koszt procesora przy tłumie wielkości tego z Hitmana: 1200 osób
            Crowd many; many.density = 4; many.start(c); if (many.all.size() > 1200) many.all.resize(1200); Uniforms u{}; Flight f; f.visit(PLACEHOLDERS[0]); const Sky sky = Sky::at(Sky::START); u = makeView(EARTH, nullptr, sky, f, 3840, 1080, 1); for (auto& a : many.all) if (a.lead >= int(many.all.size())) a.lead = -1;
            const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 240; i++) many.step(1 / 60.); const auto t1 = std::chrono::steady_clock::now(); for (int i = 0; i < 60; i++) many.collect(u, f, 1); const auto t2 = std::chrono::steady_clock::now(); const double a = std::chrono::duration<double>(t1 - t0).count() / 240 * 1e3, b = std::chrono::duration<double>(t2 - t1).count() / 60 * 1e3;
            std::printf("     tłum %zu osób, w kadrze lub blisko %zu: zachowanie %.2f ms, pozy %.2f ms na klatkę\n", many.all.size(), many.out.size(), a, b); check(a + b < 4, "tłum, czas procesora, ms", a + b); }
        check(crowd.all.size() > 250, "ludzie na Starówce, osób", double(crowd.all.size())); check(moved > walkers * 6 / 10, "spacerowicze, którzy przez minutę dokądś doszli, część", double(moved) / walkers); check(deepest < .1, "najgłębiej w ścianie, m", deepest); check(fastest < 3.2, "najszybszy krok, m/s", fastest);
        check(std::abs(c.height(oldtown::MIDDLE[0] + 20, oldtown::MIDDLE[1]) - c.height(oldtown::MIDDLE[0] - 20, oldtown::MIDDLE[1])) < .1, "Rynek jest równy, różnica na 40 m", c.height(oldtown::MIDDLE[0] + 20, oldtown::MIDDLE[1]) - c.height(oldtown::MIDDLE[0] - 20, oldtown::MIDDLE[1]));
    }

    const Atmosphere& a = EARTH_AIR; // wartości z tablic US Standard Atmosphere 1976, kg/m3
    check(std::abs(a.density(5000) * a.seaDensity - .7364) < .002, "gęstość powietrza na 5 km", a.density(5000) * a.seaDensity);
    check(std::abs(a.density(11'000) * a.seaDensity - .3648) < .002, "gęstość powietrza na 11 km", a.density(11'000) * a.seaDensity);
    check(std::abs(a.density(30'000) * a.seaDensity - .01841) < .0002, "gęstość powietrza na 30 km", a.density(30'000) * a.seaDensity);
    check(a.density(120'000) == 0, "próżnia na 120 km", a.density(120'000));
    const AirTables air(earth.radius, a);
    Rgb noon = air.sun(0, 1), dusk = air.sun(0, .02);
    check(noon.g > .75 && noon.g < .9 && noon.r > noon.b, "światło Słońca w zenicie, zielony", noon.g);
    check(dusk.r > 5 * dusk.b, "zachód jest czerwony, czerwony/niebieski", dusk.r / dusk.b);

    if (static Terrain relief; relief.load(std::filesystem::weakly_canonical("/proc/self/exe").parent_path().parent_path().string() + "/assets/earth/relief.bin")) {
        auto height = [&](double la, double lo) { return relief.height(normalize(earth.point(la, lo))); };
        check(std::abs(height(52.2497, 21.0122) - 105) < 45, "Warszawa, m n.p.m.", height(52.2497, 21.0122));
        check(height(27.9881, 86.9250) > 7000, "okolice Everestu, m n.p.m.", height(27.9881, 86.9250));
        check(height(11.35, 142.4) < -9000, "Rów Mariański, m", height(11.35, 142.4));
        double gap = 0; // krawędzie sześcianu: po obu stronach ta sama wysokość
        for (int i = 1; i < 400; i++) { double t = i / 400.; dvec3 a = Terrain::direction(1, 1, t); gap = std::max(gap, std::abs(relief.height(normalize(a + dvec3{1e-9, 0, 0})) - relief.height(normalize(a - dvec3{1e-9, 0, 0})))); }
        check(gap < 3, "szew między ścianami sześcianu, m", gap);
    } else std::puts("--   pominięte testy terenu: brak assets/earth/relief.bin");

    const Sky sky = Sky::at(Sky::START); // przesilenie letnie: Słońce góruje na 90 - szerokość + 23,44
    double best = -90;
    for (int m = -60; m < 60; m++) { f.place(earth, 52.2497, 21.0122, 0); best = std::max(best, sunHeight(f, Sky::at(Sky::START + m * 60))); }
    check(std::abs(best - 61.19) < .1, "Słońce w południe nad Warszawą, stopnie", best);
    f.place(earth, 52.2497, 21.0122, 0);
    double polaris = std::asin(dot(f.up(), sky.fromStars({std::cos(radians(89.26)) * std::cos(radians(37.95)), std::cos(radians(89.26)) * std::sin(radians(37.95)), std::sin(radians(89.26))}))) * 180 / std::numbers::pi;
    check(std::abs(polaris - 52.25) < 1, "Gwiazda Polarna nad Warszawą, stopnie", polaris);
    return failures ? 1 : 0;
}

// Trasa pomiarowa: Rynek, orbita, Nowy Jork. u od 0 do 1.
static Flight route(double u) {
    const Placeholder &a = PLACEHOLDERS[0], &b = PLACEHOLDERS[2];
    dvec3 p = normalize(EARTH.point(a.lat, a.lon)), q = normalize(EARTH.point(b.lat - 0.01, b.lon));
    double s = std::pow(std::sin(std::numbers::pi * u), 2), k = std::clamp((u - .3) / .4, 0., 1.); k = k * k * (3 - 2 * k);
    double w = std::acos(dot(p, q));
    dvec3 n = p * (std::sin((1 - k) * w) / std::sin(w)) + q * (std::sin(k * w) / std::sin(w));
    Flight f;
    f.pos = normalize(n) * (EARTH.radius + EARTH.ground(n) + 1.8 * std::exp(s * std::log(8e6 / 1.8)));
    dvec3 side = normalize(cross(p, q));
    f.heading = normalize(cross(side, f.up()));
    f.pitch = -1.2 * s + .05;
    return f;
}

// Ilu ludzi jest na placu: najwięcej w dzień, wieczorem mniej, w środku nocy pojedynczy.
// Ile pyłu z burzy jest nad kamerą na Marsie (bez zwykłego zapylenia); measured: pomiar z karty, -1: z samej daty.
static double stormAt(const Flight& f, const Sky& sky, double measured) { if (HERE != &MARS) return 0; const MarsWeather w(sky.days); return measured < 0 ? w.storms(f.up()) : std::max(measured - w.haze * std::exp(-std::max(HERE->altitude(f.pos) - 5000, 0.) / 11000), 0.); }
static double mood = 1; // ilu ludzi pogoda zostawia na dworze
static void moodOf(const Conditions& c) { const Weather& w = c.now; mood = !c.any ? 1 : (.30 + .70 * MarsWeather::smooth(-2, 16, w.temp)) * (1 - .5 * std::min(w.rain / 2, 1.)); Crowd::chilly = c.any && (w.temp < 12 || w.rain > .5); }
static double folkShare(const Flight& f, const Sky& sky) { const double h = sunHeight(f, sky); return .06 + .94 * mood * std::clamp((h + 9) / 14, 0., 1.); }

struct Options { int W = 0, H = 0; double rain = -1, gust = -1; bool flash = false; bool moon = false, mars = false, jupiter = false, io = false, europa = false, ganymede = false, callisto = false, saturn = false, iapetus = false, pluto = false, charon = false, star = false, list = false, window = false, bench = false, help = false, clouds = true, trees = true, houses = true, automatic = false; float scale = 0; double demo = 0; std::string shots, replay; double every = 1, tail = 0, span = 4; bool still = false, pure = false; float mist = 1, wet = .7f, grime = 1; bool rays = true; bool taa = true, labels = true, sound = true, launch = false, people = true; double crowd = 1; int lineup = -1; int pilot = 0; int look = -1; std::array<float, 3> rush{}; std::string wav; std::string root; std::vector<std::array<double, 7>> poses; };
// Które z kolei miejsce danego świata: numer w PLACEHOLDERS albo -1.
static int spotOf(const Planet& p, int nth) { for (size_t i = 0; i < std::size(PLACEHOLDERS); i++) if (PLACEHOLDERS[i].planet == &p && nth-- == 0) return int(i); return -1; }
static void showPlaces(Uniforms& u, Text& text, const Planet& p, int W, int H) { // lista spod klawisza Tab
    const float px = 26.f * H / 1080; int y = H / 5; text.add(u, std::string(p.name) + ": cyfra to autopilot, Shift i cyfra to przeskok, Tab zmienia świat", W / 2, y, px, .95f, 1); y += int(px * 1.8f);
    for (int i = 0, k; i < 10 && (k = spotOf(p, i)) >= 0; i++, y += int(px * 1.45f)) text.add(u, std::to_string((i + 1) % 10) + "   " + PLACEHOLDERS[k].name, W / 2, y, px, .95f, 1);
    if (&p == &MARS) text.add(u, "0   najbliższa burza pyłowa", W / 2, y, px, .95f, 1);
}
// Auta i przechodnie wokół kamery, w mieście z mapy; wysoko nad ziemią nikogo z nich nie widać.
static void streetLife(Traffic& cars, Crowd& folk, const Flight& f, const Sky& sky, const Options& o, double dt) {
    const City* c = (*HERE).clearance(f.pos) < 260 ? cityAt(f.pos) : nullptr; double x = 0, y = 0; if (c && !c->place(f.pos, x, y)) c = nullptr; double dir = 0; if (c) { const dvec3 h = c->axes->local(f.heading); dir = std::atan2(h.y, h.x); }
    const double share = folkShare(f, sky); cars.low = (*HERE).clearance(f.pos) < 4; cars.step(c, x, y, dir, dt, std::min(1., .25 + share)); if (o.people) { folk.density = o.crowd; folk.wander((*HERE).clearance(f.pos) < 120 ? c : nullptr, x, y, dir, std::clamp(share, .04, 1.)); folk.step(dt); }
}
// Im bliżej środka Jowisza, tym ciszej: ciążenie znika, nic już nie opada ani nie wiruje.
static double hush(const Flight& f) { return HERE == &JUPITER || HERE == &SATURN ? std::clamp(length(f.pos) / 1.2e7, .12, 1.) : 1; }
static double spotNear(const Flight& f, bool wind) { if (HERE != &JUPITER) return 0; const dvec3 u = f.up(); const double rim = spotRim(std::asin(std::clamp(u.z, -1., 1.)) * 180 / std::numbers::pi, std::atan2(u.y, u.x) * 180 / std::numbers::pi); return wind ? spotWind(rim) : spotMaw(rim, HERE->column(f.pos)); } // Wielka Czerwona Plama: wiatr m/s albo siła ryku
static int saveWav(const std::string& path, const std::vector<int16_t>& pcm) {
    std::ofstream w(path, std::ios::binary); const uint32_t bytes = uint32_t(pcm.size() * 2); auto put = [&](uint32_t v, int n) { w.write(reinterpret_cast<const char*>(&v), n); };
    w << "RIFF"; put(36 + bytes, 4); w << "WAVEfmt "; put(16, 4); put(1, 2); put(2, 2); put(48000, 4); put(192000, 4); put(4, 2); put(16, 2); w << "data"; put(bytes, 4); w.write(reinterpret_cast<const char*>(pcm.data()), bytes); return w ? 0 : 1;
}
// Co słychać: z tego, co naprawdę jest wokół. Wysokość wycisza najpierw kroki i głosy, na końcu szum miasta.
static void listen(Sound& s, const Traffic& t, const Crowd& crowd, const Crowd& passers, const Flight& f, const Sky& sky, double walk, double dust, const Weather* air) { // air: pogoda na Ziemi; dust: pył nad kamerą zmierzony przez kartę, -1: z samej daty
    {   // Tło kosmosu. Przy Ziemi zaczyna się nad 100 km; między 1500 a 60 000 km słychać pasy radiacyjne, bo tam naprawdę są.
        const double up = std::log10(std::max(HERE->clearance(f.pos), 1.)); auto ramp = [](double x, double a, double b) { const double t = std::clamp((x - a) / (b - a), 0., 1.); return t * t * (3 - 2 * t); }; const double belts = HERE == &EARTH ? ramp(up, 5.9, 6.6) * (1 - ramp(up, 7.6, 8.1)) : 0, away = ramp(up, HERE == &EARTH ? 5. : 5.3, HERE == &EARTH ? 6.2 : 6.8);
        s.cosmos[0] = float(.42 * away * (1 - .8 * belts)); s.cosmos[1] = float(.30 * belts); s.cosmos[2] = float(HERE == &MOON ? .34 * (1 - away) : HERE == &JUPITER ? (.30 + .30 * joveSensors(HERE->column(f.pos))) * hush(f) : HERE->moonlet() ? .26 : 0); if (HERE == &JUPITER) s.cosmos[0] = s.cosmos[1] = 0; // przy Jowiszu grają fale z Juno, tam nagrane
        s.cosmos[3] = float(HERE == &MARS ? .85 * (1 - ramp(up, 3.3, 4.8)) : 0);
    }
    s.maw = float(spotNear(f, false)); s.gale = s.sand = s.rain = s.muffle = 0; if (HERE == &MARS) { const MarsWeather w(sky.days); const dvec3 up = f.up(); const double h = HERE->altitude(f.pos), over = HERE->clearance(f.pos), storm = dust < 0 ? w.storms(up) : std::max(dust - w.haze * std::exp(-std::max(h - 5000, 0.) / 11000), 0.), v = w.wind(up, dot(up, sky.sun(MARS)), storm), low = std::exp(-over / 9000);
        s.cosmos[3] = float(s.cosmos[3] * std::min(.45 + v / 22, 1.4)); s.gale = float(std::clamp((v - 6) / 20, 0., 1.) * low); s.sand = float(std::clamp(storm / 5, 0., 1.) * std::exp(-over / 1200)); }
    if (HERE == &EARTH && air) { const double over = HERE->clearance(f.pos), low = std::exp(-over / 4000); // wicher słychać od ok. 25 km/h, śnieg pada bez dźwięku
        s.gale = float(std::clamp((air->wind - 6) / 22, 0., 1.) * low * std::sqrt(EARTH_AIR.density(HERE->altitude(f.pos)))); s.rain = float(air->temp > 1 ? std::clamp(std::sqrt(air->rain / 8), 0., 1.) * std::exp(-over / 2500) : 0); s.sand = float(air->blow * .7); s.muffle = float(air->snow); }
    if (HERE->star()) { // dźwięk Słońca jest umowny: w koronie cisza, przy powierzchni ryk konwekcji, głębiej spokój, w jądrze głuchy grzmot
        const double h = HERE->altitude(f.pos), part = length(f.pos) / HERE->radius; auto ramp = [](double x, double a, double b) { const double t = std::clamp((x - a) / (b - a), 0., 1.); return t * t * (3 - 2 * t); };
        const double boil = std::exp(-std::max(h, 0.) / 2.5e7) * ramp(part, .66, .76), heart = ramp(part, .30, .10); s.maw = float(std::max({boil * .9, .16, heart * .75}) * (h > 0 ? std::exp(-h / 4e7) : 1)); s.gale = float(boil * .8 * (h < 0 ? 1 : .6)); s.sand = float(.5 * std::exp(-std::pow((part - .706) / .02, 2)) + .10 * heart); }
    if (HERE == &JUPITER || HERE == &SATURN) { const GasPoint g = gasAt(*HERE, HERE->column(f.pos)); const double inner = gasSensors(*HERE, HERE->column(f.pos)), heart = std::clamp(length(f.pos) / 1.5e7, 0., 1.); s.gale = float(std::clamp(std::log10(g.density / .004) / 2.2, 0., 1.) * (1 - .75 * inner) * (1 - inner + inner * heart)); // w cieczy nie ma wichru, zostaje pomruk, a w środku cisza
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

static int offscreen(Renderer& r, const AirTables& air, Text& text, const Options& o) {
    PatchPicker picker; Crowd crowd, passers; for (auto& c : cities) if (!c.clear.empty()) { crowd.density = o.crowd; crowd.start(c); if (o.lineup >= 0) crowd.lineup(oldtown::MIDDLE[0] + 9, oldtown::MIDDLE[1] - 9, -2.2, o.lineup); } double dt = -1; float wind = 0; double stretch = 1; const Ride* shown = nullptr; // oko od razu przyzwyczajone
    Conditions air2; air2.forceRain = o.rain; air2.forceWind = o.gust; air2.showBolt = o.flash; LastView last; r.look = std::max(o.look, 0); // pomiary na zwykłej kamerze, żeby wyniki dało się porównywać
    r.taa = o.taa; r.mist = o.mist; r.wet = o.wet; r.grime = o.grime; r.raysOn = o.rays; r.cloudsOn = o.clouds; r.treesOn = o.trees; r.housesOn = o.houses;
    Sky sky = Sky::at(Sky::START);
    auto frame = [&](const Flight& f, bool read) {
        Uniforms u = makeView((*HERE), HERE->id == 2 ? r.marsTables : &air, sky, f, r.W, r.H, r.look, stretch); r.wetness = air2.apply(u, r.climate, r.coverNow, *HERE, f, sky, shown ? shown->vel : dvec3{}, dt < 0 ? -1 : dt); moodOf(air2); air2.jove(u, *HERE, f, shown ? shown->vel : dvec3{}, r.dustNow, dt < 0 ? -1 : dt); air2.visor(u, *HERE, f, shown ? shown->vel : dvec3{}, stormAt(f, sky, r.dustNow), dt < 0 ? -1 : dt);
        text.begin(); if (o.list) showPlaces(u, text, *HERE, r.W, r.H); addCredit(u, text, f, r.W, r.H); if (o.labels && !o.list) { addLabels(u, text, (*HERE), f, r.W, r.H); addStatus(u, text, (*HERE), sky, f, shown ? length(shown->vel) : HERE->gas() ? 0. : f.speed((*HERE)), "", r.H, &air2); }
        u.streak = o.rush[0]; u.heat = o.rush[1]; u.burst = o.rush[2]; u.rushDir = u.fwd; if (shown) addRush(u, f, *shown);
        const auto& patches = pickPatches(picker, (*HERE), f, u); r.eyeAt = f.pos;
        u.wind = wind; last.fill(u, f, sky); if (o.people) { crowd.step(dt < 0 ? 0 : dt); crowd.collect(u, f, folkShare(f, sky)); } streetLife(r.traffic, passers, f, sky, o, dt < 0 ? 0 : dt); if (o.people) { passers.collect(u, f, 1); crowd.append(passers); r.crowd(crowd); }
        if (read && dt < 0) for (int i = 0; i < 25; i++) { // także rozgrzewka: po zapisie pliku karta ma zwolniony zegar
            r.upload(u, text, patches); r.offscreen(false); r.adapt(dt); last.fill(u, f, sky, true); r.wetness = air2.apply(u, r.climate, r.coverNow, *HERE, f, sky, {}, -1); moodOf(air2); air2.jove(u, *HERE, f, {}, r.dustNow, -1); air2.visor(u, *HERE, f, {}, stormAt(f, sky, r.dustNow), -1); if (i == 1 && o.people) crowd.collect(u, f, folkShare(f, sky)), passers.collect(u, f, 1), crowd.append(passers), r.crowd(crowd); }
        r.upload(u, text, patches);
        const uint8_t* px = r.offscreen(read); r.adapt(dt < 0 ? 0 : dt);
        return px;
    };
    if (!o.replay.empty()) {
        const auto track = Recorder::load(o.replay, o.root + "/logs"); if (track.empty()) { std::fprintf(stderr, "Brak nagrania %s\n", o.replay.c_str()); return 1; }
        auto where = [&](const Sample& s) { // gotowy argument dla --pose
            const Frame fr(s.pos); const double deg = 180 / std::numbers::pi, lat = std::asin(std::clamp(fr.up.z, -1., 1.)) * deg, lon = std::atan2(fr.up.y, fr.up.x) * deg;
            char b[200]; std::snprintf(b, sizeof b, "%.6f,%.6f,%.1f,%.1f,%.1f,%.2f", lat, lon, (*HERE).altitude(s.pos), std::atan2(dot(s.heading, fr.east), dot(s.heading, fr.north)) * deg, s.pitch * deg, (s.days - Sky::at(Sky::START).days) * 1440);
            return std::string(b);
        };
        std::printf("Czas %.0f s. Zaznaczone błędy:\n", track.back().t); int marks = 0;
        for (auto& s : track) if (s.has(Sample::MARK)) { std::printf("  %2d. w %.1f s: --pose %s\n", ++marks, s.t, where(s).c_str()); }
        std::vector<size_t> slow; double late = 0; for (size_t i = 60; i < track.size(); i++) if (track[i].frameMs > 25) { late++; if (slow.empty() || track[i].t - track[slow.back()].t > 2) slow.push_back(i); }
        std::printf("Zgubione klatki podczas gry: %.0f. Miejsca:\n", late); for (size_t i = 0; i < std::min<size_t>(slow.size(), 12); i++) std::printf("  %.1f s, %.0f ms, GPU %.1f ms, skala %.0f%%: --pose %s\n", track[slow[i]].t, track[slow[i]].frameMs, track[slow[i]].gpuMs, track[slow[i]].scale * 100, where(track[slow[i]]).c_str());
        auto set = [&](const Sample& s) { HERE = s.planet(); sky = s.sky(); r.cloudsOn = s.has(Sample::CLOUDS) && o.clouds; r.treesOn = s.has(Sample::TREES) && o.trees; return s.flight(); };
        if (o.tail > 0 && o.pure) { // błąd wobec wzorca: każda klatka lotu porównana z tą samą klatką uśrednioną w bezruchu. Zostaje samo migotanie, bez ruchu obrazu
            std::filesystem::create_directories(o.shots); size_t from = 0; while (from + 1 < track.size() && track[from].t < track.back().t - o.tail) from++; const size_t N = std::min<size_t>(14, track.size() - from), warm = 24, n4 = size_t(r.W) * r.H; r.look = o.look < 0 ? 3 : o.look; const size_t start = from > warm ? from - warm : 0; std::vector<std::vector<uint8_t>> live, truth; dt = -1;
            for (size_t i = start; i < from + N; i++) { wind = float(track[from].t); r.scale = o.scale > 0 ? o.scale : track[from].scale; const uint8_t* px = frame(set(track[i]), true); dt = 1 / 60.; if (i >= from) { live.emplace_back(n4); for (size_t q = 0; q < n4; q++) live.back()[q] = px[q * 4 + 1]; if (o.every < 1) stbi_write_png((o.shots + "/s" + std::to_string(i - from) + ".png").c_str(), r.W, r.H, 4, px, r.W * 4); if (i == from + N / 2) stbi_write_png((o.shots + "/kadr.png").c_str(), r.W, r.H, 4, px, r.W * 4); } }
            for (size_t i = from; i < from + N; i++) { dt = -1; const uint8_t* px = nullptr; for (int k = 0; k < 48; k++) { px = frame(set(track[i]), k == 47); dt = 1e-6; } if (i == from + N / 2) stbi_write_png((o.shots + "/wzor.png").c_str(), r.W, r.H, 4, px, r.W * 4); truth.emplace_back(n4); for (size_t q = 0; q < n4; q++) truth.back()[q] = px[q * 4 + 1]; }
            std::vector<uint8_t> map(n4), blur(n4); double sum = 0, bad = 0, off = 0; for (size_t q = 0; q < n4; q++) { float s = 0, e = 0; for (size_t i = 0; i < N; i++) { const int a = int(live[i][q]) - truth[i][q]; e += float(std::abs(a)); if (i > 1) { const int b = int(live[i - 1][q]) - truth[i - 1][q], c = int(live[i - 2][q]) - truth[i - 2][q]; if ((b > a) == (b > c)) s += float(std::min(std::abs(b - a), std::abs(b - c))); } } s /= float(N - 2); e /= float(N); sum += s; off += e; bad += s > 3; map[q] = uint8_t(std::min(255.f, s * 25)); blur[q] = uint8_t(std::min(255.f, e * 8)); }
            stbi_write_png((o.shots + "/migot.png").c_str(), r.W, r.H, 1, map.data(), r.W); stbi_write_png((o.shots + "/blad.png").c_str(), r.W, r.H, 1, blur.data(), r.W); std::printf("Czyste migotanie: średnio %.3f/255, wyraźnie %.3f%%, błąd wobec wzorca %.2f/255\n", sum / double(n4), 100 * bad / double(n4), off / double(n4)); return 0;
        }
        if (o.tail > 0 && !o.shots.empty()) { // końcówka lotu klatka po klatce, jak w grze, i mapa miejsc, które na przemian jaśnieją i ciemnieją
            std::filesystem::create_directories(o.shots); size_t from = 0; while (from + 1 < track.size() && track[from].t < track.back().t - o.tail) from++; const size_t to = std::min(track.size(), from + size_t(o.span * 60)); r.look = o.look < 0 ? 1 : o.look; dt = -1; frame(set(track[from]), true); std::vector<float> b[3], heat(size_t(r.W) * r.H); double sum = 0, bad = 0, n = 0;
            for (size_t i = from; i < to; i++) { dt = i ? std::clamp(track[i].t - track[i - 1].t, .004, .05) : 1 / 60.; wind = float(track[i].t); r.scale = o.scale > 0 ? o.scale : track[i].scale; const uint8_t* px = frame(set(track[o.still ? from : i]), true); auto& c = b[i % 3]; c.resize(heat.size()); for (size_t q = 0; q < c.size(); q++) c[q] = px[q * 4 + 1];
                if (i >= from + 20) for (size_t q = 0; q < c.size(); q++) { const float x = b[(i + 1) % 3][q], y = b[(i + 2) % 3][q], z = c[q], d = (y > x) == (y > z) ? std::min(std::abs(y - x), std::abs(z - y)) : 0; heat[q] += d; sum += d; bad += d > 6; n++; }
                if ((i - from) % 60 == 30) stbi_write_png((o.shots + "/k" + std::to_string((i - from) / 60) + ".png").c_str(), r.W, r.H, 4, px, r.W * 4); }
            std::vector<uint8_t> g(heat.size()); const float k = 255.f / (float(to - from) * 2.5f); for (size_t q = 0; q < g.size(); q++) g[q] = uint8_t(std::min(255.f, heat[q] * k)); stbi_write_png((o.shots + "/mapa.png").c_str(), r.W, r.H, 1, g.data(), r.W); std::printf("Migotanie %.1f-%.1f s: średnio %.3f/255, wyraźnie %.3f%%; od %s do %s\n", track[from].t, track[to - 1].t, sum / n, 100 * bad / n, where(track[from]).c_str(), where(track[to - 1]).c_str()); return 0;
        }
        if (o.bench) { // co czwarta klatka lotu, żeby długie nagranie nie trwało wieki
            std::vector<float> ms; dt = 1 / 15.; size_t worst = 0, step = std::max<size_t>(4, track.size() / 3000); for (size_t i = 0; i < track.size(); i += step) { frame(set(track[i]), false); ms.push_back(r.gpuMs); if (r.gpuMs > ms[worst]) worst = ms.size() - 1; }
            auto sorted = ms; std::sort(sorted.begin(), sorted.end()); std::printf("GPU na trasie gracza, %dx%d: mediana %.1f ms, 95%% klatek poniżej %.1f ms, najwięcej %.1f ms: --pose %s\n", r.W, r.H, sorted[sorted.size() / 2], sorted[sorted.size() * 95 / 100], sorted.back(), where(track[worst * step]).c_str());
        }
        if (!o.shots.empty()) {
            std::filesystem::create_directories(o.shots); dt = -1; double nextT = 0; int n = 0;
            for (auto& s : track) if (s.t >= nextT || s.has(Sample::MARK)) {
                const uint8_t* px = frame(set(s), true); char b[64]; std::snprintf(b, sizeof b, "/lot%04d-%07.2fs%s.png", n++, s.t, s.has(Sample::MARK) ? "-BLAD" : ""); stbi_write_png((o.shots + b).c_str(), r.W, r.H, 4, px, r.W * 4); if (s.t >= nextT) nextT = s.t + o.every;
            }
            std::printf("Zapisane klatki: %d\n", n);
        }
        return 0;
    }
    if (o.pilot > 0) { // lot autopilota z Rynku do podanego miejsca; rysowana co 1/30 trasy
        r.look = o.look < 0 ? 1 : o.look; const Placeholder& to = PLACEHOLDERS[o.pilot - 1]; Ride ride; Pilot p; Flight f; f.visit(PLACEHOLDERS[0]);
        if (to.planet != HERE) { Voyage v; v.start(*to.planet, f, to, sky); std::printf("Kurs: %s, %.0f s\n", v.name, v.total); std::filesystem::create_directories(o.shots.empty() ? "." : o.shots); int n = 0; for (int i = 0; v.on; i++) { v.step(f, ride, sky, {}, 1 / 60., 1); sky.days += 1 / 60. / 86400; if (v.on && v.t < v.total * n / 15.02) continue; dt = -1; const uint8_t* px = frame(f, true); stbi_write_png((o.shots + "/kurs" + (n < 10 ? "0" : "") + std::to_string(n) + ".png").c_str(), r.W, r.H, 4, px, r.W * 4); std::printf("%2d  %5.0f s  %s  %12.3f km  %10.3f km/s\n", n++, v.t, HERE->name, HERE->clearance(f.pos) / 1000, length(ride.vel) / 1000); } return 0; }
        p.start((*HERE), f, to, {}); std::filesystem::create_directories(o.shots.empty() ? "." : o.shots); int n = 0; double t = 0;
        std::printf("Autopilot: %s, %.0f s\n", p.name, p.total); for (int i = 0; p.on; i++, t += 1 / 60.) {
            p.step(f, ride, (*HERE), {}, 1 / 60., 1); wind = float(t); if (t < p.total * n / 11.02) continue;
            Flight eye = f; stretch = feelRide(eye, ride, t); shown = &ride; dt = -1; const uint8_t* px = frame(eye, true); char b[64]; std::snprintf(b, sizeof b, "/auto%02d.png", n++); if (!o.shots.empty()) stbi_write_png((o.shots + b).c_str(), r.W, r.H, 4, px, r.W * 4);
        }
        return 0;
    }
    if (o.launch) { // start z Rynku na orbitę i powrót, z fizyką gry; co czwarta klatka jest rysowana
        r.look = o.look < 0 ? 1 : o.look; Ride ride; Flight f; f.visit(PLACEHOLDERS[0]); f.heading = f.heading * .3 + f.right() * -1; f.heading = normalize(f.heading); dt = -1; frame(f, true); dt = 1 / 15.; double t = 0, next = 0, down = 0; std::vector<float> ms; int n = 0; if (!o.shots.empty()) std::filesystem::create_directories(o.shots);
        for (int i = 0; t < 900; i++, t += 1 / 60.) {
            const bool back = down > 0; if (!back && (*HERE).altitude(f.pos) > 400e3) { down = t; std::printf("400 km po %.0f s, koniec ciągu, spadam\n", t); }
            if (back && (*HERE).clearance(f.pos) < 3) break;
            f.pitch += ((back ? -1.1 : t < 6 ? .15 : 1.25) - f.pitch) * .012; const bool rise = t < 8; ride.step(f, (*HERE), {.forward = back || rise ? 0. : 1., .up = rise ? 1. : 0.}, 1 / 60., 1, true); sky.advance(1 / 60. / 86400, f.pos); wind = float(t);
            if (i % (t < 60 ? 4 : 12)) continue;
            Flight eye = f; stretch = feelRide(eye, ride, t); shown = &ride; const bool keep = t >= next && !o.shots.empty(); const uint8_t* px = frame(eye, keep); ms.push_back(r.gpuMs);
            if (keep) { char b[64]; std::snprintf(b, sizeof b, "/start%03.0fs.png", t); stbi_write_png((o.shots + b).c_str(), r.W, r.H, 4, px, r.W * 4); next = t + o.every; n++;
                std::printf("%4.0f s  %8.1f km  %7.2f km/s  Mach %4.1f  napór %.2f  bariera %.2f  żar %.2f\n", t, (*HERE).altitude(f.pos) / 1000, length(ride.vel) / 1000, ride.mach, ride.press, ride.buffet, ride.heat); }
        }
        std::sort(ms.begin(), ms.end()); std::printf("Cały lot %.0f s. GPU: mediana %.1f ms, 95%% klatek poniżej %.1f ms\n", t, ms[ms.size() / 2], ms[ms.size() * 95 / 100]); return 0;
    }
    if (o.bench) {
        for (int i = 0; i < 30; i++) frame(route(0), false); // rozgrzewka zegarów karty
        float sum = 0, top = 0, land = 0, sky2 = 0; const int N = 600; size_t most = 0; dt = 1 / 60.;
        for (int i = 0; i < N; i++) { frame(route(double(i) / N), false); sum += r.gpuMs; land += r.groundMs; sky2 += r.cloudMs; if (o.automatic) r.autoRes.add(r.gpuMs, 1000 / 60.f, r.scale); top = std::max(top, r.gpuMs); most = std::max(most, picker.out.size()); }
        std::printf("GPU %dx%d: średnio %.2f ms, najwięcej %.2f ms (budżet 14,7 ms), z tego teren średnio %.2f ms, chmury %.2f ms; skala na końcu %.0f%%\n", r.W, r.H, sum / N, top, land / N, sky2 / N, r.scale * 100);
        r.scale = Renderer::SCALE;
        std::printf("teren: najwięcej %zu kawałków po 8192 trójkąty\n", most);
        dt = -1;
        for (auto [la, lo] : {std::pair{52.2497, 21.0122}, {27.9, 86.9}, {40.0, -105.6}}) { // grunt narysowany musi być tam, gdzie grunt z kolizji
            Flight f; f.place((*HERE), la, lo, 1.8); f.pitch = -Flight::MAX_PITCH; frame(f, true);
            std::printf("zgodność gruntu %.1f %.1f: oczy na 1.80 m, na obrazie %.2f m\n", la, lo, r.below * std::sin(Flight::MAX_PITCH));
        }
        // Drżenie: kamera przesunięta o 0,01 mm musi dać prawie ten sam obraz.
        struct { const char* name; double lat, lon, h; } spots[] = {
            {"Rynek, 1,8 m", 52.2497, 21.0122, 1.8}, {"przy linii 50N 20E, 1,8 m", 49.99999, 20.00001, 1.8}, {"Rynek, 1 km", 52.2497, 21.0122, 1000}, {"orbita 400 km", 52.2497, 21.0122, 4e5}};
        for (auto& p : spots) {
            Flight f; f.place((*HERE), p.lat, p.lon, p.h); f.pitch = -.3;
            const uint8_t* px = frame(f, true); std::vector<uint8_t> a(px, px + size_t(r.W) * r.H * 4);
            f.pos = f.pos + f.right() * 1e-5; px = frame(f, true);
            int worst = 0; size_t changed = 0;
            for (size_t i = 0; i < a.size(); i++) { int d = std::abs(int(a[i]) - px[i]); worst = std::max(worst, d); changed += d > 8; }
            std::printf("drżenie, %s: największa różnica %d/255, wyraźnie zmienionych %.4f%%\n", p.name, worst, 100. * double(changed) / double(a.size()));
        }
        // Pulsowanie w locie: jasność kwadratów 16x16 ma się zmieniać równo, a nie skakać tam i z powrotem między klatkami.
        struct { const char* name; double lat, lon, h, dir, pitch; int min; } flights[] = {{"miasto pod Słońce", 52.2320, 21.0165, 170, 262, -.1, 330}, {"las", 52.33, 20.62, 130, 40, -.17, 340}, {"Himalaje", 27.70, 86.70, 4500, 60, -.12, 60}};
        for (auto& p : flights) {
            sky = Sky::at(Sky::START + p.min * 60); Flight f; f.place((*HERE), p.lat, p.lon, 0); f.pos = f.up() * ((*HERE).level(f.pos) + p.h); double a = radians(p.dir); f.heading = f.heading * std::cos(a) + f.right() * std::sin(a); f.pitch = p.pitch; dt = -1; frame(f, true); dt = 1 / 60.;
            const int bw = r.W / 16, bh = r.H / 16; std::vector<float> b[3]; double sum = 0, top2 = 0; size_t n = 0;
            for (int k = 0; k < 24; k++) {
                f.pos = f.pos + f.forward() * .5; const uint8_t* px = frame(f, true); auto& c = b[k % 3]; c.assign(size_t(bw) * bh, 0);
                for (int y = 0; y < bh * 16; y += 2) for (int x = 0; x < bw * 16; x += 2) c[size_t(y / 16) * bw + x / 16] += px[(size_t(y) * r.W + x) * 4 + 1] / 64.f;
                if (k >= 2) for (size_t q = 0; q < c.size(); q++) { double d = std::abs(b[(k - 2) % 3][q] - 2 * b[(k - 1) % 3][q] + c[q]); sum += d; top2 = std::max(top2, d); n++; }
            }
            std::printf("pulsowanie w locie 30 m/s, %s: średnio %.3f/255, najwięcej %.1f/255\n", p.name, sum / n, top2);
        }
        // Migotanie liści. Wolny krok: pojedyncze piksele, które na przemian jaśnieją i ciemnieją. Marsz 1,2 m/s: to samo dla kwadratów 4x4,
        // bo przy takim ruchu listki i tak przesuwają się przez piksele. Z --shots zapisuje też mapę migoczących miejsc.
        struct { const char* name; double lat, lon, h, dir, pitch; int min; } walks[] = {{"w lesie", 52.33, 20.62, 0, 40, .1, 60}, {"skraj lasu", 52.33, 20.62, 80, 40, -.17, 240}, {"drzewa w parku", 52.2465, 21.0130, 135, 0, -.2, 240}, {"Rynek", 52.24975, 21.01226, 0, -41, .1, 0}, {"Starówka z góry", 52.2490, 21.0132, 165, -35, -.5, 0}, {"Starówka z 1 km", 52.2440, 21.0150, 700, -20, -.7, 0}};
        for (auto& p : walks) for (int side : {1, 4}) {
            sky = Sky::at(Sky::START + p.min * 60); Flight f; f.place((*HERE), p.lat, p.lon, 0); f.pos = f.up() * ((*HERE).radius + std::max(p.h, (*HERE).ground(f.pos) + Flight::EYE)); double a = radians(p.dir); f.heading = f.heading * std::cos(a) + f.right() * std::sin(a); f.pitch = p.pitch; dt = -1; frame(f, true); dt = 1 / 60.;
            const int bw = r.W / side, bh = r.H / side; const size_t N2 = size_t(bw) * bh; std::vector<float> b[3]; double sum = 0; size_t n = 0, bad = 0; std::vector<uint8_t> heat(N2); const float limit = side == 1 ? 12 : 5;
            for (int k = 0; k < 14; k++) {
                f.pos = f.pos + f.right() * (side == 1 ? .003 : .02); wind = k / 60.f; const uint8_t* px = frame(f, true); auto& c = b[k % 3]; c.assign(N2, 0);
                for (int y = 0; y < bh * side; y++) for (int x = 0; x < bw * side; x++) c[size_t(y / side) * bw + x / side] += px[(size_t(y) * r.W + x) * 4 + 1] / float(side * side);
                if (k >= 4) for (size_t q = 0; q < N2; q++) { float x = b[(k - 2) % 3][q], y = b[(k - 1) % 3][q], z = c[q], d = std::min(std::abs(y - x), std::abs(z - y)); if ((y > x) == (y > z) && y != x && y != z) { sum += d; bad += d > limit; heat[q] = uint8_t(std::min(255.f, heat[q] + d)); } n++; }
            }
            if (!o.shots.empty()) { std::filesystem::create_directories(o.shots); stbi_write_png((o.shots + "/migotanie-" + std::to_string(int(&p - walks)) + "-" + std::to_string(side) + ".png").c_str(), bw, bh, 1, heat.data(), bw); }
            std::printf("migotanie, %s, %s: średnio %.3f/255, wyraźnie migocze %.3f%%\n", p.name, side == 1 ? "wolny krok, piksele" : "marsz, kwadraty 4x4", sum / n, 100. * bad / n);
        }
    }
    if (!o.shots.empty()) {
        std::filesystem::create_directories(o.shots); dt = -1;
        auto save = [&](const Flight& f, const std::string& name) {
            const uint8_t* px = frame(f, true);
            stbi_write_png((o.shots + "/" + name + ".png").c_str(), r.W, r.H, 4, px, r.W * 4);
            std::printf("%s: %.1f m, GPU %.2f ms (teren z cieniem %.1f, sam cień %.1f, sadzenie %.1f, chmury %.1f, powietrze %.1f, promienie %.1f, obiektyw %.1f)\n", name.c_str(), (*HERE).altitude(f.pos), r.gpuMs, r.groundMs, r.shadeMs, r.plantMs, r.cloudMs, r.airMs, r.rayMs, r.lensMs);
        };
        int i = 1; Flight f;
        for (auto& p : o.poses) { // kolejne ujęcia z wiersza poleceń zamiast stałego zestawu
            f.place((*HERE), p[0], p[1], 0); sky = Sky::at(Sky::START); sky.advance(p[5] / 1440, f.pos); f.pos = f.up() * (HERE->level(f.pos) + std::max(p[2] + HERE->datum, HERE->ground(f.pos) + Flight::EYE));
            double a = radians(p[3]); f.heading = f.heading * std::cos(a) + f.right() * std::sin(a); f.pitch = radians(p[4]); f.roll = radians(p[6]); save(f, "poza" + std::to_string(i++));
        }
        if (!o.poses.empty()) return 0;
        for (const Placeholder& p : PLACEHOLDERS) { if (p.planet != HERE) continue; f.visit(p); save(f, "atrapa" + std::to_string(i++)); }
        for (double h : {300., 10e3, 400e3, 20e6, 400e6}) {
            f.place((*HERE), 52.2497, 21.0122, h);
            f.pitch = h < 1e6 ? -.35 : -Flight::MAX_PITCH;
            save(f, "wys" + std::to_string(long(h)));
        }
        f.place((*HERE), 90, 0, 2e6); f.pitch = -1.2; save(f, "biegun");
        // Bieguny z góry, każdy w swoje lato: granice śniegu i lodu nie mogą być okręgami.
        for (int side : {1, -1}) { sky = Sky::at(Sky::START + (side < 0 ? 15'811'200 : 0)); f.place((*HERE), 89.9 * side, 0, 9e6); f.pitch = -Flight::MAX_PITCH; save(f, side > 0 ? "polnoc" : "poludnie"); }
        sky = Sky::at(Sky::START);
        f.place((*HERE), 0, 179.99, 5000); f.pitch = -.4; save(f, "linia-dat");
        // Powietrze na kolejnych wysokościach, ten sam kierunek: Pałac Kultury z Rynku i dalej w górę.
        for (double h : {1.8, 3e3, 12e3, 35e3, 80e3, 200e3}) { f.place((*HERE), 52.2497, 21.0122, h); f.pitch = .05 - std::acos((*HERE).radius / ((*HERE).radius + h)); save(f, "powietrze" + std::to_string(long(h))); }
        // Góry i cienie: Himalaje, Alpy i Tatry przy niskim Słońcu.
        struct { const char* name; double lat, lon, h, dir, pitch; int min; } hills[] = {{"himalaje", 27.70, 86.70, 1500, 60, -.12, 60}, {"alpy", 45.75, 7.60, 1800, 200, -.2, 370}, {"alpy-poludnie", 45.75, 7.60, 1800, 200, -.2, 0},
            {"tatry", 49.35, 20.05, 1200, 180, -.12, 360}, {"kanion", 36.0, -112.2, 1500, 20, -.25, 180}, {"gory-z-gory", 46.2, 8.0, 60e3, 90, -1.0, 390}, {"stopa-gory", 45.75, 7.60, 1.8, 200, .12, 370}};
        for (auto& p : hills) { sky = Sky::at(Sky::START + p.min * 60); f.place((*HERE), p.lat, p.lon, p.h); double a = radians(p.dir); f.heading = f.heading * std::cos(a) + f.right() * std::sin(a); f.pitch = p.pitch; save(f, p.name); }
        // Zmierzch i noc; o 23 UTC widać Drogę Mleczną.
        for (int m : {465, 495, 525, 690}) { sky = Sky::at(Sky::START + m * 60); f.place((*HERE), 52.2497, 21.0122, 300); dvec3 s = sky.sun(), up = f.up(); f.heading = normalize(s - up * dot(s, up)); f.pitch = m > 600 ? .6 : .15; save(f, "zmierzch" + std::to_string(m)); }
        // Orion z kosmosu: kontrola położenia i odbicia lustrzanego gwiazd (rektascensja 5h35m, deklinacja 0).
        sky = Sky::at(Sky::START); { dvec3 d = sky.fromStars({std::cos(radians(83.8)), std::sin(radians(83.8)), 0}); f.pos = d * 2e7; f.heading = {0, 0, 1}; f.pitch = Flight::MAX_PITCH; save(f, "orion"); }
        { dvec3 d = sky.sun(); f.pos = normalize(d * -1 + dvec3{0, 0, .45}) * 2e7; dvec3 up = f.up(), to = normalize(f.pos * -1); f.heading = normalize(d - up * dot(d, up)); f.pitch = -Flight::MAX_PITCH + .25; (void)to; save(f, "nocna-strona"); }
    }
    return 0;
}

static int play(Renderer& r, const AirTables& air, Text& text, Display* dpy, int scr, bool full, const Options& o, const std::string& root) {
    const double demo = o.demo; r.look = o.look < 0 ? 1 : o.look; // w grze domyślnie kamera nasobna
    r.taa = o.taa; r.mist = o.mist; r.wet = o.wet; r.grime = o.grime; r.raysOn = o.rays; r.cloudsOn = o.clouds; r.treesOn = o.trees; r.housesOn = o.houses; if (o.scale > 0) { r.scale = o.scale; r.autoRes.on = false; }
    LastView last2;
    ::Window win = XCreateSimpleWindow(dpy, RootWindow(dpy, scr), 0, 0, r.W, r.H, 0, 0, 0);
    XStoreName(dpy, win, "Wszechświat");
    XSelectInput(dpy, win, KeyPressMask | KeyReleaseMask | ButtonPressMask | StructureNotifyMask | FocusChangeMask | PointerMotionMask);
    Atom del = XInternAtom(dpy, "WM_DELETE_WINDOW", 0), state = XInternAtom(dpy, "_NET_WM_STATE", 0), fs = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", 0);
    XSetWMProtocols(dpy, win, &del, 1);
    if (full) XChangeProperty(dpy, win, state, 4, 32, PropModeReplace, reinterpret_cast<unsigned char*>(&fs), 1);
    const long direct = 1; // pełny ekran bez pośrednictwa menedżera okien
    if (full) XChangeProperty(dpy, win, XInternAtom(dpy, "_NET_WM_BYPASS_COMPOSITOR", 0), 6, 32, PropModeReplace, reinterpret_cast<const unsigned char*>(&direct), 1);
    XMapWindow(dpy, win); XkbSetDetectableAutoRepeat(dpy, 1, nullptr); XFlush(dpy);
    char none[8]{}; Pixmap pm = XCreateBitmapFromData(dpy, win, none, 8, 8); XColor black{};
    Cursor blank = XCreatePixmapCursor(dpy, pm, pm, &black, &black, 0, 0);

    VkXlibSurfaceCreateInfoKHR xs{VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR}; xs.dpy = dpy; xs.window = win;
    VkSurfaceKHR surf; VKC(vkCreateXlibSurfaceKHR(r.g.inst, &xs, 0, &surf));
    VkBool32 can = 0; vkGetPhysicalDeviceSurfaceSupportKHR(r.g.pd, r.g.qf, surf, &can);
    if (!can) { std::fprintf(stderr, "Karta nie obsługuje tego okna\n"); return 1; }
    VkSwapchainKHR sw = 0; std::vector<VkImage> images; std::vector<VkSemaphore> done; VkExtent2D ext{};
    VkSemaphoreCreateInfo sc{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO}; VkSemaphore acq[2]; for (auto& q : acq) VKC(vkCreateSemaphore(r.g.d, &sc, 0, &q)); size_t turn = 0; // dwa na zmianę: poprzednia klatka może jeszcze czekać na swój
    auto makeSwap = [&] {
        vkDeviceWaitIdle(r.g.d);
        VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(r.g.pd, surf, &c));
        ext = c.currentExtent; if (!ext.width || !ext.height) return false;
        uint32_t n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(r.g.pd, surf, &n, 0);
        std::vector<VkSurfaceFormatKHR> f(n); vkGetPhysicalDeviceSurfaceFormatsKHR(r.g.pd, surf, &n, f.data());
        VkSurfaceFormatKHR k = f[0]; for (auto& x : f) if (x.format == VK_FORMAT_B8G8R8A8_UNORM || x.format == VK_FORMAT_R8G8B8A8_UNORM) { k = x; break; }
        VkSwapchainCreateInfoKHR s{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
        s.surface = surf; s.minImageCount = std::max(3u, c.minImageCount); if (c.maxImageCount) s.minImageCount = std::min(s.minImageCount, c.maxImageCount);
        s.imageFormat = k.format; s.imageColorSpace = k.colorSpace; s.imageExtent = ext; s.imageArrayLayers = 1; s.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        s.preTransform = c.currentTransform; s.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; s.presentMode = VK_PRESENT_MODE_FIFO_KHR; s.clipped = 1; s.oldSwapchain = sw;
        VkSwapchainKHR old = sw; VKC(vkCreateSwapchainKHR(r.g.d, &s, 0, &sw)); if (old) vkDestroySwapchainKHR(r.g.d, old, 0);
        vkGetSwapchainImagesKHR(r.g.d, sw, &n, 0); images.resize(n); vkGetSwapchainImagesKHR(r.g.d, sw, &n, images.data());
        while (done.size() < n) { VkSemaphore x; VKC(vkCreateSemaphore(r.g.d, &sc, 0, &x)); done.push_back(x); }
        if (int(ext.width) != r.W || int(ext.height) != r.H) r.resize(int(ext.width), int(ext.height));
        return true;
    };
    makeSwap();

    Crowd crowd, passers; for (auto& c : cities) if (!c.clear.empty() && o.people) crowd.density = o.crowd, crowd.start(c);
    PatchPicker picker; Flight f; f.visit(PLACEHOLDERS[0]); Ride ride; Pilot pilot; Voyage trip; Conditions conditions; conditions.forceRain = o.rain; conditions.forceWind = o.gust; double thump = 0; bool heavy = true, loud = true; Sound sound; double heavyShow = 0, loudShow = 0, noteShow = 0; std::string note; double lastAlt = (*HERE).altitude(f.pos), lastMach = 0; Sky sky = Sky::at(Sky::START);
    if (demo == 0 && o.replay.empty()) { const std::time_t today = std::time(nullptr); sky = Sky::at(today - today % 86400 + 41400); } // dzisiejsza data, ale południe: pora roku ma być prawdziwa, a po ciemku nic nie widać. Klawisz N daje prawdziwą godzinę
    Mouse mouse; if (!mouse.init(dpy)) std::fprintf(stderr, "Brak XInput2, rozglądanie się nie zadziała\n");
    bool key[256]{}, grabbed = false, run = true, showFps = true;
    auto down = [&](KeySym s) { return key[XKeysymToKeycode(dpy, s) & 255]; };
    auto grab = [&](bool on) {
        if (on == grabbed) return;
        grabbed = on; mouse.stop();
        if (on) {
            XGrabPointer(dpy, win, 1, PointerMotionMask | ButtonPressMask, GrabModeAsync, GrabModeAsync, win, blank, CurrentTime); // win: kursor nie wyjdzie z okna
            XWarpPointer(dpy, 0, win, 0, 0, 0, 0, r.W / 2, r.H / 2); // kursor stoi w oknie, a ruch przychodzi osobno
        } else XUngrabPointer(dpy, CurrentTime);
    };
    const std::string cfg = root + "/ustawienia.cfg"; double sens = 1, sensShow = 0;
    { std::ifstream c(cfg); std::string k; double v; while (c >> k >> v) if (k == "czulosc_myszy") sens = std::clamp(v, .1, 10.); else if (k == "lot" && demo == 0) heavy = v > .5; else if (k == "dzwiek") loud = v > .5; else if (k == "mgla" && demo == 0 && o.mist == 1) r.mist = std::clamp(float(v), 0.f, 4.f); else if (k == "wilgoc" && demo == 0 && o.wet == .7f) r.wet = std::clamp(float(v), 0.f, 1.f); }
    if (std::ifstream c(cfg); demo == 0 && o.look < 0) { std::string k; double v; while (c >> k >> v) if (k == "kamera") r.look = std::clamp(int(v), 0, 3); }
    const Planet* menu = HERE; double menuShow = 0; double wetShow = 0, mistShow = 0, lookShow = 0; bool labels = o.labels; double step = 0, lean = 0; auto keep = [&] { std::ofstream(cfg) << "czulosc_myszy " << sens << "\nmgla " << r.mist << "\nwilgoc " << r.wet << "\nkamera " << r.look << "\nlot " << heavy << "\ndzwiek " << loud << "\n"; };
    dvec3 axis; // wygładzone wejście: x naprzód, y w prawo, z w górę
    FrameStats stats; FpsLog log; log.open(root + "/logs");
    const std::vector<Sample> track = o.replay.empty() ? std::vector<Sample>{} : Recorder::load(o.replay, root + "/logs"); size_t at = 0; if (!o.replay.empty() && track.empty()) { std::fprintf(stderr, "Brak nagrania\n"); return 1; }
    Recorder rec; if (track.empty() && demo == 0) rec.open(root + "/logs"); bool mark = false; double markShow = 0;
    using Clock = std::chrono::steady_clock; auto start = Clock::now(), last = start; double nextLog = 1, smooth = 1 / 60., pace = 1, wheel = 1;
    sound.load(root + "/assets/sound/tlo.bin"); if (o.sound && demo == 0 && track.empty() && !soundStart(sound)) std::fprintf(stderr, "Brak dźwięku: nie udało się otworzyć karty dźwiękowej\n");
    if (demo > 0 && o.pilot) { const Placeholder& p = PLACEHOLDERS[o.pilot - 1]; if (p.planet == HERE) pilot.start(*HERE, f, p, {}); else trip.start(*p.planet, f, p, sky); } // próba autopilota w prawdziwym oknie, przyspieszona
    std::vector<float> all; double hint = 12;
    while (run) {
        // Najpierw czekanie na wolny obraz, dopiero potem mysz i klawisze: inaczej ruch byłby o klatkę spóźniony.
        uint32_t ix; VkResult a = sw ? vkAcquireNextImageKHR(r.g.d, sw, UINT64_MAX, acq[turn], 0, &ix) : VK_ERROR_OUT_OF_DATE_KHR;
        if (a == VK_ERROR_OUT_OF_DATE_KHR) { if (!makeSwap()) usleep(50'000); continue; }
        VKC(a);
        auto now = Clock::now(); double raw = std::chrono::duration<double>(now - last).count(), t = std::chrono::duration<double>(now - start).count(); last = now;
        // Ekran odświeża się równo, a zegar procesora drży o ułamek milisekundy: ruch liczymy z czasu uśrednionego.
        smooth = std::abs(raw - smooth) < .003 ? smooth + (raw - smooth) * .08 : raw;
        const double dt = std::min(smooth, 0.05);
        stats.add(float(raw * 1000), r.gpuMs); if (t > 1.5) all.push_back(float(raw * 1000));

        while (XPending(dpy)) {
            XEvent e; XNextEvent(dpy, &e);
            if (mouse.event(dpy, e, grabbed)) continue;
            if (e.type == ClientMessage && Atom(e.xclient.data.l[0]) == del) run = false;
            else if (e.type == KeyPress) {
                key[e.xkey.keycode & 255] = true; KeySym s = XLookupKeysym(&e.xkey, 0);
                if (s == XK_Tab) { // lista miejsc: pierwszy raz dla świata, na którym jesteś, potem kolejne światy
                    if (menuShow <= 0) menu = HERE; else do menu = WORLDS[size_t(menu->id + 1) % std::size(WORLDS)]; while (!menu->open()); menuShow = 12; continue; }
                const bool chase = menuShow > 0 && menu == &MARS && s == XK_0 && MARS.terrain; if (chase && !MarsWeather(sky.days).lookout(sky, HERE == &MARS ? f.up() : dvec3{}, DUST_SPOT)) { note = "Na Marsie jest teraz spokojnie, żadnej burzy"; noteShow = 4; continue; }
                if (const int spot = chase ? 0 : menuShow > 0 && s == XK_0 ? spotOf(*menu, 9) : menuShow > 0 && s >= XK_1 && s <= XK_9 ? spotOf(*menu, int(s - XK_1)) : s >= XK_1 && s <= XK_9 ? int(s - XK_1) : s >= XK_F5 && s <= XK_F9 ? int(s - XK_F5) + 11 : -1; spot >= 0 && (chase || PLACEHOLDERS[spot].planet == &EARTH || PLACEHOLDERS[spot].planet->open())) { // F5-F9: Mars 
                    if (!chase && PLACEHOLDERS[spot].planet == &SATURN && PLACEHOLDERS[spot].width > 0) { Sky then = sky; if (!down(XK_Shift_L)) then.days += (HERE == &SATURN ? 300 : 1500) / 86400.; const dvec3 day = then.sun(SATURN); PLACEHOLDERS[spot].lon = std::atan2(day.y, day.x) * 180 / std::numbers::pi - 25; } // cień planety kładzie się na pierścieniach po drugiej stronie
                    if (!chase && PLACEHOLDERS[spot].planet == &JUPITER && (std::string_view(PLACEHOLDERS[spot].name).starts_with("Jowisz") || std::string_view(PLACEHOLDERS[spot].name).starts_with("Równik"))) { // dzień trwa tam 5 godzin, więc punkt widokowy wybieramy po dziennej stronie w chwili przylotu
                        Sky then = sky; if (!down(XK_Shift_L)) then.days += (HERE == &JUPITER ? 300 : 1340) / 86400.; const dvec3 day = then.sun(JUPITER); PLACEHOLDERS[spot].lon = std::atan2(day.y, day.x) * 180 / std::numbers::pi - 25; }
                    if (!chase && PLACEHOLDERS[spot].width < 0 && HERE->gas() && PLACEHOLDERS[spot].planet == HERE) { const dvec3 u = f.up(); PLACEHOLDERS[spot].lat = std::asin(std::clamp(u.z, -1., 1.)) * 180 / std::numbers::pi; PLACEHOLDERS[spot].lon = std::atan2(u.y, u.x) * 180 / std::numbers::pi; } // w głąb leci się prosto w dół, z miejsca, w którym się jest
                    if (!chase && PLACEHOLDERS[spot].planet->moonlet() && std::string_view(PLACEHOLDERS[spot].name).ends_with("cała tarcza")) { const dvec3 day = sky.sun(*PLACEHOLDERS[spot].planet); PLACEHOLDERS[spot].lon = std::atan2(day.y, day.x) * 180 / std::numbers::pi - 25; }
                    const bool night = !chase && std::string_view(PLACEHOLDERS[spot].name).starts_with("Zorza") || (!chase && std::string_view(PLACEHOLDERS[spot].name).starts_with("Mgła")); if (night) { const dvec3 day = sky.sun(*PLACEHOLDERS[spot].planet); PLACEHOLDERS[spot].lon = std::atan2(-day.y, -day.x) * 180 / std::numbers::pi; } // zorzę widać po nocnej stronie
                    // Pod Jowiszem poranek byłby zaćmieniem (Słońce wschodzi tuż za planetą), więc tam bierzemy popołudnie, gdy Jowisz jest prawie w pełni.
                    // Przeskok na księżyc Jowisza trafia w poranek: doba trwa tam od 42 godzin do 17 dni, a rzeźbę i wielkość pokazują dopiero długie cienie.
                    if (!chase && !night && (PLACEHOLDERS[spot].planet->moonlet() || std::string_view(PLACEHOLDERS[spot].name).starts_with("Ściana")) && down(XK_Shift_L) && !std::string_view(PLACEHOLDERS[spot].name).ends_with("cała tarcza")) { Placeholder& q = PLACEHOLDERS[spot]; const dvec3 u = normalize(q.planet->point(q.lat, q.lon)); Sky k = sky; double top = -90, when = 0; bool found = false; const bool dusk = std::string_view(q.name).ends_with("Jowisz nad horyzontem"); double was = dusk ? -90 : 90; for (int i = 0; i < 5200 * (q.planet->id == 10 ? 6 : 1); i++, k.days += 1 / 288.) { const double h = std::asin(std::clamp(dot(k.sun(*q.planet), u), -1., 1.)) * 180 / std::numbers::pi; if (h > top) top = h, when = k.days; if (h > 13 && h < 20 && (dusk ? was > h : was < h) && i) { found = true; sky.days = k.days; note = dusk ? "Przeskok do najbliższego popołudnia" : "Przeskok do najbliższego poranka"; noteShow = 4; break; } was = h; } if (!found && top < 13) { sky.days = when; note = top > 0 ? "Zima: Słońce nie wzniesie się tu wyżej" : "Noc polarna: Słońca tu teraz nie ma"; noteShow = 4; }
                        if (std::string_view(q.name).starts_with("Loki")) { const dvec3 d = sky.sun(*q.planet); const Frame fr(u); q.look = std::atan2(dot(d, fr.east), dot(d, fr.north)) * 180 / std::numbers::pi - 9; } }
                    const Placeholder& p = chase ? DUST_SPOT : PLACEHOLDERS[spot]; menuShow = 0;
                    if (heavy && !down(XK_Shift_L)) { if ((pilot.on && pilot.name == p.name) || (trip.on && trip.name == p.name)) { pilot.on = trip.on = false; note = "Autopilot wyłączony"; noteShow = 3; } else if (p.planet == HERE) { trip.on = false; pilot.start(*HERE, f, p, ride.vel); } else { pilot.on = false; trip.start(*p.planet, f, p, sky); note = std::string("Kurs: ") + p.name; noteShow = 5; } }
                    else { HERE = p.planet; f.visit(p); axis = {}; pilot.on = trip.on = false; ride.stop(); r.fresh = true; ride.hover = (*HERE).clearance(f.pos) > 3; lastAlt = 1e30; } // Shift: przeskok do testów
                }
                else if (s == XK_f && heavy) { ride.hover = !ride.hover; note = ride.hover ? "Zawis: silnik trzyma Cię w powietrzu" : "Zawis wyłączony: spadasz"; noteShow = 3; }
                else if (s == XK_g) { heavy = !heavy; ride.stop(); wheel = 1; heavyShow = 2.5; keep(); }
                else if (s == XK_v) { loud = !loud; loudShow = 2; keep(); }
                else if (s == XK_p) { mark = true; markShow = 2.5; }
                else if (s == XK_m) { r.mist = r.mist == 0 ? 1.f : r.mist < 2 ? 2.2f : 0.f; r.fresh = true; mistShow = 2; keep(); }
                else if (s == XK_o) { r.wet = r.wet == 0 ? .7f : r.wet < .9f ? 1.f : 0.f; wetShow = 2; keep(); }
                else if (s == XK_r) { r.raysOn = !r.raysOn; note = r.raysOn ? "Światło z promieni" : "Światło przybliżone"; noteShow = 2; }
                else if (s == XK_k) { r.look = (r.look + 1) % int(std::size(LOOKS)); r.fresh = true; lookShow = 2; keep(); }
                else if (s == XK_l) r.peopleOn = !r.peopleOn;
                else if (s == XK_h) labels = !labels;
                else if (s == XK_b) r.housesOn = !r.housesOn;
                else if (s == XK_t) r.treesOn = !r.treesOn;
                else if (s == XK_c) { r.cloudsOn = !r.cloudsOn; r.fresh = true; r.weatherDay = -1e9; }
                else if (s == XK_n) sky = Sky::at(std::time(nullptr));
                else if (s == XK_minus || s == XK_KP_Subtract || s == XK_equal || s == XK_KP_Add) {
                    sens = std::clamp(sens * (s == XK_minus || s == XK_KP_Subtract ? 1 / 1.15 : 1.15), .1, 10.); sensShow = 2;
                    keep();
                }
                else if (s == XK_F3) showFps = !showFps;
                else if (s == XK_Escape) { if (grabbed) grab(false); else run = false; }
            } else if (e.type == KeyRelease) key[e.xkey.keycode & 255] = false;
            else if (e.type == ButtonPress) {
                unsigned b = e.xbutton.button;
                if (b == 4) wheel = std::min(wheel * 1.25, heavy ? 1. : 64.); else if (b == 5) wheel = std::max(wheel / 1.25, heavy ? .05 : 1 / 64.); else grab(true);
                if (std::abs(wheel - 1) < .01) wheel = 1;
            } else if (e.type == FocusOut) { std::memset(key, 0, sizeof key); grab(false); }
        }
        FlightInput in;
        if (grabbed) {
            double dx, dy; mouse.take(dt, dx, dy); in.yaw = dx * .0019 * sens; in.pitch = -dy * .0019 * sens;
        }
        dvec3 want{double(down(XK_w)) - down(XK_s), double(down(XK_d)) - down(XK_a), double(down(XK_space)) - down(XK_Control_L)};
        axis = axis + (want - axis) * (1 - std::exp(-dt * 10));
        if (length(axis) < 1e-4) axis = {};
        in.forward = axis.x; in.right = axis.y; in.up = axis.z;
        const Sky earlier = sky; const double hurry = double(down(XK_bracketright)) - down(XK_bracketleft); const bool film = HERE == &JUPITER && hurry != 0 && JUPITER.altitude(f.pos) < 2.5 * JUPITER.radius, lit = sunHeight(f, sky) > 25; // nad Jowiszem: najpierw do dnia, potem klatka na obrót
        if (film && lit) { sky.jump(hurry * .5 * dt); sky.days += dt / 86400; note = "Film poklatkowy: jedna klatka na obrót planety, sekunda to pół doby"; noteShow = 1; } else sky.advance(dt / 86400 * (1 + 3600 * hurry), f.pos); // przytrzymanie: godzina na sekundę
        if (track.empty() && (demo == 0 || o.pilot) && !pilot.on && !film) Drift(f.pos, earlier, sky).carry(f, &ride.vel, !trip.on); else f.free = 0;
        dvec3 before = f.pos;
        if ((pilot.on || trip.on) && (!heavy || length(want) > 0)) { if (trip.on) ride.hover = HERE->clearance(f.pos) < 1e6; pilot.on = trip.on = false; note = "Autopilot wyłączony, lecisz sam"; noteShow = 3; }
        ride.beyond = 1e30; for (const Planet* p : WORLDS) if (p != HERE) ride.beyond = std::min(ride.beyond, std::max(length(f.pos - sky.other(*HERE, *p)) - p->radius, 0.));
        if (trip.on) { f.boost = 1; if (trip.step(f, ride, sky, in, dt, demo > 0 ? trip.total / demo : down(XK_Shift_L) ? 4 : 1)) { before = f.pos - ride.vel * dt; lastAlt = 1e30; } if (!trip.on) { ride.hover = !ride.grounded; note = trip.name; noteShow = 5; } }
        else if (pilot.on) { f.boost = 1; pilot.step(f, ride, (*HERE), in, dt, demo > 0 ? pilot.total / demo : down(XK_Shift_L) ? 4 : 1); if (!pilot.on) { ride.hover = !ride.grounded; note = std::string(pilot.name) + (ride.hover ? ". Zawis trzyma Cię w miejscu, F go puszcza" : ""); noteShow = 5; } }
        else if (heavy) { f.boost = 1; ride.step(f, (*HERE), in, dt, wheel, down(XK_Shift_L)); }
        else { pace *= std::pow(wheel * (down(XK_Shift_L) ? 4 : 1) / pace, 1 - std::exp(-dt * 9)); f.boost = pace; f.step((*HERE), in, dt); f.boost = wheel; } // Shift i kółko rozpędzają płynnie
        if (!trip.on && track.empty() && (demo == 0 || o.pilot) && settle(f, &ride.vel, sky)) { before = f.pos - ride.vel * dt; lastAlt = 1e30; note = HERE->id ? std::string("Teraz przyciąga Cię ") + HERE->name : "Wracasz pod władzę Ziemi"; noteShow = 5; }
        double speed = dt > 0 ? length(f.pos - before) / dt : 0;
        {   // porównania z wysokością i dźwięk
            const double alt = (*HERE).altitude(f.pos); if (lastAlt < 1e29 && track.empty() && demo == 0 && HERE == &EARTH) for (auto& m : MILESTONES) if (lastAlt < m.h && alt >= m.h) { note = m.text; noteShow = 5; } lastAlt = alt;
            if (heavy && lastMach < 1 && ride.mach >= 1 && ride.air > .05) { sound.booms++; note = "Bariera dźwięku za Tobą"; noteShow = 4; } lastMach = ride.mach;
            if (HERE->star() && heavy) ride.buffet = std::max(ride.buffet, .30 * std::exp(-std::max(HERE->altitude(f.pos), 0.) / 6e6) * std::clamp((length(f.pos) / SUN_R - .68) / .06, 0., 1.)); // konwekcja kołysze statkiem
            if ((HERE == &JUPITER || HERE == &SATURN) && heavy) ride.buffet = std::max({ride.buffet, .42 * spotNear(f, false), std::min(conditions.cloud * .22, .5), .22 * conditions.crush * std::clamp(length(f.pos) / 1.5e7, 0., 1.)}); // prądy w chmurze trzęsą statkiem
            sound.press = float(ride.press); sound.thrust = float(ride.push); sound.air = float(ride.air); sound.heat = float(ride.heat); sound.speed = float(speed / 20); sound.buffet = float(ride.buffet);
            if (ride.hit > 3) { thump = std::min(ride.hit / 60, 1.); sound.blow = float(std::min(ride.hit / 40, 1.5)); sound.thuds++; if (ride.hit > 12) { note = fmt("Uderzenie w ziemię: %.0f km/h", ride.hit * 3.6); noteShow = 4; } } thump *= std::exp(-dt * 5); sound.volume = loud ? .7f : 0;
        }
        if (demo > 0) { if (!o.pilot) f = route(std::min(1., t / demo)); if (t > demo) run = false; }

        if (!track.empty()) { // odtwarzanie: kamera i czas z nagrania
            while (at + 1 < track.size() && track[at].t - track[0].t < t) at++;
            f = track[at].flight(); HERE = track[at].planet(); sky = track[at].sky(); if (at + 1 == track.size()) run = false;
        }
        rec.add({t, f.pos, f.heading, f.pitch, sky.days, sky.blown, sky.blown2, r.exposure, r.scale, r.gpuMs, raw * 1000, (r.cloudsOn ? Sample::CLOUDS : 0) + (r.treesOn ? Sample::TREES : 0) + (mark ? Sample::MARK : 0) + (HERE->id == 1 ? Sample::ON_MOON : HERE->id == 2 ? Sample::ON_MARS : HERE->id == 3 ? Sample::ON_JUPITER : HERE->id == 4 ? Sample::ON_IO : HERE->id == 5 ? Sample::ON_EUROPA : HERE->id == 6 ? Sample::ON_GANYMEDE : HERE->id == 7 ? Sample::ON_CALLISTO : HERE->id == 9 ? Sample::ON_SATURN : HERE->id == 11 ? Sample::ON_PLUTO : HERE->id == 12 ? Sample::ON_CHARON : HERE->id == 10 ? Sample::ON_IAPETUS : HERE->id == 8 ? Sample::ON_SUN : 0) + std::clamp(f.roll / (2 * std::numbers::pi) - std::floor(f.roll / (2 * std::numbers::pi)), 0., .9999)}); mark = false;
        // Kamera przypięta do piersi: oddech, kroki i przechył przy skręcie. Rusza się tylko obraz, tor lotu i nagranie zostają czyste.
        Flight eye = f;
        if (r.look == 1 && track.empty()) {
            const double low = 1 / (1 + (*HERE).clearance(f.pos) / 60), walk = std::clamp(speed / 5, 0., 1.) * low; step += dt * (4 + 5 * walk); lean += (std::clamp(-in.yaw / std::max(dt, .001) * .035, -.07, .07) - lean) * (1 - std::exp(-dt * 5));
            auto drift = [&](double a, double b) { return .6 * std::sin(t * a + b) + .4 * std::sin(t * a * 2.37 + b * 3); }; const double calm = .35 + .65 * low;
            if (f.free > 0) eye.turn(calm * .005 * drift(.9, 2), calm * .0045 * drift(1.3, 0)); else { eye.pitch = std::clamp(f.pitch + calm * .0045 * drift(1.3, 0) + walk * .006 * std::sin(step * 2), -Flight::MAX_PITCH, Flight::MAX_PITCH); const double side = calm * .005 * drift(.9, 2) + walk * .005 * std::sin(step);
            eye.heading = f.heading * std::cos(side) + cross(f.heading, f.up()) * std::sin(side); } eye.roll += calm * .008 * drift(.7, 5) + walk * .010 * std::sin(step + .6) + lean; eye.pos = f.pos + f.up() * (walk * .035 * (1 + std::cos(step * 2)));
        }
        const bool felt = heavy && r.look != 3 && track.empty() && (demo == 0 || o.pilot); const double stretch = felt ? feelRide(eye, ride, t) : 1; if (felt && thump > .001) { eye.pitch = std::clamp(eye.pitch - thump * .16 * (1 + .5 * std::sin(t * 41)), -Flight::MAX_PITCH, Flight::MAX_PITCH); eye.roll += thump * .05 * std::sin(t * 37); }
        Uniforms u = makeView((*HERE), HERE->id == 2 ? r.marsTables : &air, sky, eye, r.W, r.H, r.look, stretch); r.wetness = conditions.apply(u, r.climate, r.coverNow, *HERE, f, sky, dt > 0 ? (f.pos - before) * (1 / dt) : dvec3{}, dt); moodOf(conditions); conditions.jove(u, *HERE, f, dt > 0 ? (f.pos - before) * (1 / dt) : dvec3{}, r.dustNow, dt); sound.crush = float(conditions.crush * hush(f)); sound.snaps = conditions.cracks; if (conditions.thunder > 0) { sound.roll = float(conditions.thunder); sound.rolls++; } conditions.visor(u, *HERE, f, dt > 0 ? (f.pos - before) * (1 / dt) : dvec3{}, stormAt(f, sky, r.dustNow), dt); if (HERE->id == 2 && r.dustNow >= 0) u.dust[1] = r.dustNow; if (felt) addRush(u, eye, ride);
        text.begin(); if ((menuShow -= dt) > 0) { // rysowana pierwsza, bo miejsc na napisy jest ograniczona liczba
            showPlaces(u, text, *menu, r.W, r.H); }
        if (labels && menuShow <= 0) addLabels(u, text, (*HERE), eye, r.W, r.H); addCredit(u, text, f, r.W, r.H);
        if ((markShow -= dt) > 0) text.add(u, "Zaznaczone. Opisz Claude'owi, co tu było nie tak", r.W / 2, r.H / 4, 28.f * r.H / 1080, .95f, 1);
        float mean = FrameStats::mean(stats.ft);
        if (labels) { Flight shown = f; shown.boost = wheel;
            if (trip.on) { const double left = trip.total - trip.t; text.add(u, std::string("Kurs: ") + trip.name + "   zostało " + (left > 90 ? fmt("%.0f min", std::ceil(left / 60)) : fmt("%.0f s", left)) + "   Shift przyspiesza, WASD przerywa", r.W / 2, r.H / 12, 24.f * r.H / 1080, .95f, 1); }
            else if (pilot.on) { const double left = pilot.total - pilot.t; text.add(u, std::string("Autopilot: ") + pilot.name + "   zostało " + (left > 90 ? fmt("%.0f min", std::ceil(left / 60)) : fmt("%.0f s", left)) + "   Shift przyspiesza, WASD przerywa", r.W / 2, r.H / 12, 24.f * r.H / 1080, .95f, 1); }
            else if (const double sink = -dot(ride.vel, f.up()); heavy && std::abs(sink) > 3) text.add(u, (sink > 0 ? "w dół " : "w górę ") + (std::abs(sink) < 1000 ? fmt("%.0f m/s", std::abs(sink)) : fmt("%.1f km/s", std::abs(sink) / 1000)), r.W / 2, r.H / 12, 24.f * r.H / 1080, .8f, 1);
            addStatus(u, text, (*HERE), sky, shown, speed / (HERE->gas() ? ride.haste : 1), showFps ? fmt("%.0f kl/s", 1000 / std::max(mean, .01f)) + fmt("   GPU %.1f ms", r.gpuMs) + fmt("   obraz %.0f%%", r.scale * 100) : "", r.H, &conditions, HERE->gas() ? ride.haste : 1); }
        if ((sensShow -= dt) > 0) text.add(u, fmt("Czułość myszy %.0f%%", sens * 100), r.W / 2, r.H / 6, 28.f * r.H / 1080, .95f, 1);
        if ((wetShow -= dt) > 0) text.add(u, r.wet == 0 ? "Grunt: suchy" : r.wet < .9f ? "Grunt: po deszczu" : "Grunt: po ulewie", r.W / 2, r.H / 6 + 40 * r.H / 1080, 28.f * r.H / 1080, .95f, 1);
        if ((mistShow -= dt) > 0) text.add(u, r.mist == 0 ? "Mgła i rozmycie dali: wyłączone" : r.mist < 2 ? "Mgła i rozmycie dali: zwykłe" : "Mgła i rozmycie dali: mocne", r.W / 2, r.H / 6, 28.f * r.H / 1080, .95f, 1);
        if ((noteShow -= dt) > 0 && labels) text.add(u, note, r.W / 2, r.H * 4 / 5, 30.f * r.H / 1080, float(std::min(noteShow, 1.)) * .95f, 1);
        if ((heavyShow -= dt) > 0) text.add(u, heavy ? "Lot z masą: ciąg, opór i ciążenie" : "Szybki podgląd: prędkość od razu, zależna od wysokości", r.W / 2, r.H / 6, 28.f * r.H / 1080, .95f, 1);
        if ((loudShow -= dt) > 0) text.add(u, loud ? "Dźwięk włączony" : "Dźwięk wyłączony", r.W / 2, r.H / 6, 28.f * r.H / 1080, .95f, 1);
        if ((lookShow -= dt) > 0) text.add(u, std::string("Obiektyw: ") + LOOKS[r.look].name, r.W / 2, r.H / 6, 28.f * r.H / 1080, .95f, 1);
        if ((hint -= dt) > 0 || (!grabbed && demo == 0))
            { const float px = 24.f * r.H / 1080; text.add(u, grabbed ? "WASD lot   Spacja start   Shift dopalacz   F zawis   kółko: przepustnica   G szybki podgląd   V dźwięk   1–5 autopilot   6–9 Księżyc   F5–F9 Mars" : "Kliknij, żeby się rozglądać   Esc kończy", r.W / 2, r.H - r.H / 8, px, .95f, 1);
              if (grabbed) text.add(u, "Tab lista miejsc   [ ] czas   N teraz   C chmury   M mgła   K obiektyw   H napisy   T drzewa   B budynki   L ludzie   P zaznacz błąd   - = czułość myszy   Esc oddaje mysz", r.W / 2, r.H - r.H / 8 + int(px * 1.5f), px, .95f, 1); }
        u.wind = float(std::fmod(t, 3600)); last2.fill(u, eye, sky);
        listen(sound, r.traffic, crowd, passers, f, sky, heavy && !pilot.on ? speed : 0, r.dustNow, conditions.any ? &conditions.now : nullptr);
        crowd.step(dt); crowd.collect(u, eye, folkShare(eye, sky)); streetLife(r.traffic, passers, eye, sky, o, dt); passers.collect(u, eye, 1); crowd.append(passers); const auto& patches = pickPatches(picker, (*HERE), eye, u);
        // Dopiero teraz czekamy na poprzednią klatkę: cała praca procesora powyżej szła równolegle z kartą. Niżej są zapisy do pamięci, którą karta czyta.
        r.wait(); r.adapt(dt); r.autoRes.add(r.gpuMs, float(raw * 1000), r.scale); r.crowd(crowd); r.eyeAt = eye.pos; r.upload(u, text, patches);
        if (t > nextLog) { log.row(t, true, r.W, r.H, r.rw, r.rh, r.scale, 1000 / std::max(mean, .01f), FrameStats::low(stats.ft), r.gpuMs); nextLog = t + 1; }

        r.begin();
        Gpu::barrier(r.cb, images[ix], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageBlit bl{}; bl.srcSubresource = bl.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        bl.srcOffsets[1] = {r.W, r.H, 1}; bl.dstOffsets[1] = {int(ext.width), int(ext.height), 1};
        vkCmdBlitImage(r.cb, r.out.i, VK_IMAGE_LAYOUT_GENERAL, images[ix], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, VK_FILTER_NEAREST);
        Gpu::barrier(r.cb, images[ix], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
        r.submit(acq[turn], done[ix]); turn ^= 1;
        VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR}; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &done[ix]; pi.swapchainCount = 1; pi.pSwapchains = &sw; pi.pImageIndices = &ix;
        VkResult p = vkQueuePresentKHR(r.g.q, &pi);
        if (p == VK_ERROR_OUT_OF_DATE_KHR || p == VK_SUBOPTIMAL_KHR) makeSwap(); else VKC(p);
    }
    soundStop(); r.wait(); vkDeviceWaitIdle(r.g.d); grab(false);
    if (demo > 0 && !all.empty())
        std::printf("Okno %dx%d: średnio %.1f kl/s, najsłabszy 1%% %.1f kl/s\n", r.W, r.H, 1000 / FrameStats::mean(all), FrameStats::low(all));
    return 0;
}

int main(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i]; auto next = [&] { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--selftest") return selftest();
        else if (a == "--bench") o.bench = true;
        else if (a == "--shots") o.shots = next();
        else if (a == "--pose") { std::array<double, 7> p{}; if (std::sscanf(next(), "%lf,%lf,%lf,%lf,%lf,%lf,%lf", &p[0], &p[1], &p[2], &p[3], &p[4], &p[5], &p[6]) < 3) { std::fprintf(stderr, "--pose szer,dł,m n.p.m.[,kierunek,pochylenie,minuty od 11:30,przechył]\n"); return 1; } o.poses.push_back(p); }
        else if (a == "--look") o.look = std::clamp(std::atoi(next()), 0, 3);
        else if (a == "--rush") std::sscanf(next(), "%f,%f,%f", &o.rush[0], &o.rush[1], &o.rush[2]);
        else if (a == "--rain") o.rain = std::atof(next());
        else if (a == "--gust") o.gust = std::atof(next());
        else if (a == "--moon") o.moon = true;
        else if (a == "--jupiter") o.jupiter = true;
        else if (a == "--io") o.io = true;
        else if (a == "--europa") o.europa = true;
        else if (a == "--ganymede") o.ganymede = true;
        else if (a == "--callisto") o.callisto = true;
        else if (a == "--sun") o.star = true;
        else if (a == "--saturn") o.saturn = true;
        else if (a == "--iapetus") o.iapetus = true;
        else if (a == "--pluto") o.pluto = true;
        else if (a == "--charon") o.charon = true;
        else if (a == "--flash") o.flash = true;
        else if (a == "--list") o.list = true;
        else if (a == "--mars") o.mars = true;
        else if (a == "--pilot") o.pilot = std::clamp(std::atoi(next()), 1, int(std::size(PLACEHOLDERS)));
        else if (a == "--lineup") o.lineup = std::atoi(next());
        else if (a == "--crowd") o.crowd = std::clamp(std::atof(next()), 0., 8.);
        else if (a == "--no-people") o.people = false;
        else if (a == "--launch") o.launch = true;
        else if (a == "--no-sound") o.sound = false;
        else if (a == "--sound") o.wav = next();
        else if (a == "--no-labels") o.labels = false;
        else if (a == "--no-taa") o.taa = false;
        else if (a == "--mist") o.mist = std::clamp(float(std::atof(next())), 0.f, 4.f);
        else if (a == "--no-rt") o.rays = false;
        else if (a == "--wet") o.wet = std::clamp(float(std::atof(next())), 0.f, 1.f);
        else if (a == "--grime") o.grime = std::clamp(float(std::atof(next())), 0.f, 2.f);
        else if (a == "--no-clouds") o.clouds = false;
        else if (a == "--no-trees") o.trees = false;
        else if (a == "--replay") o.replay = next();
        else if (a == "--tail") o.tail = std::atof(next());
        else if (a == "--pure") o.pure = true;
        else if (a == "--still") o.still = true;
        else if (a == "--span") o.span = std::atof(next());
        else if (a == "--every") o.every = std::max(.02, std::atof(next()));
        else if (a == "--no-houses") o.houses = false;
        else if (a == "--auto") o.automatic = true;
        else if (a == "--scale") o.scale = std::clamp(float(std::atof(next())), .5f, 1.f);
        else if (a == "--window") o.window = true;
        else if (a == "--demo") o.demo = std::max(1., std::atof(next()));
        else if (a == "--size") { if (std::sscanf(next(), "%dx%d", &o.W, &o.H) != 2 || o.W < 64 || o.H < 64) { std::fprintf(stderr, "--size SZERxWYS\n"); return 1; } }
        else {
            std::puts("Użycie: wszechswiat [opcje]\n  --window           okno 1920x1080 zamiast pełnego ekranu\n  --size 2560x720    okno albo obraz o podanym rozmiarze\n"
                      "  --demo 25          automatyczny przelot trasą pomiarową (sekundy), na końcu wynik FPS\n  --bench            czasy GPU bez okna\n  --shots KATALOG    klatki kontrolne bez okna\n  --pose sz,dł,m,k,p,min  własne ujęcie dla --shots (można powtarzać)\n  --moon, --mars, --jupiter, --io, --europa, --ganymede, --callisto, --sun, --saturn, --iapetus, --pluto, --charon  ujęcia --pose są na tym świecie\n  --flash            błyskawice na ujęciach z Jowisza\n  --rain 4 --gust 15 wymuszony opad (mm/h) i wiatr (m/s) do prób\n  --list             na zdjęciach lista miejsc spod klawisza Tab\n  --mist 1           mgła i rozmycie dali: 0 brak, 1 zwykłe, 2.2 mocne (w grze: klawisz M)\n  --wet 0.7          kałuże i wilgoć: 0 sucho, 1 po ulewie (w grze: klawisz O)\n  --grime 1          brud, błoto i sadza: 0 brak, 2 dużo\n  --look 0           obiektyw: 0 zwykła kamera, 1 nasobna (domyślna w grze), 2 zdjęcie makiety, 3 bez obiektywu (w grze: klawisz K)\n  --launch           bez okna: start na 400 km i swobodny spadek; z --shots i --every zapisuje klatki\n  --pilot 3          bez okna: lot autopilota z Rynku do miejsca 1-5; z --shots zapisuje 12 klatek, z --demo leci w oknie w podanym czasie\n  --lineup 5         zamiast tłumu rząd wszystkich sylwetek: 0 chód, 1 stoją, 2 siedzą, 3 zdjęcie, 4 rozmowa, 5 mieszane\n  --crowd 1          gęstość tłumu na Starówce, 0-8\n  --no-people        bez ludzi (w grze: klawisz L)\n  --no-sound         bez dźwięku (w grze: klawisz V)\n  --sound PLIK.wav   zapisuje dźwięk startu z ulicy na orbitę, a razem z --pose 40 s odgłosów tego miejsca\n  --rush 1,0,0       wymusza na zdjęciach smugi, żar i obłok przy barierze dźwięku (0-1)\n  --no-labels        bez napisów (w grze: klawisz H)\n  --no-taa           bez uśredniania klatek (do porównań)\n  --no-clouds        bez chmur (w grze: klawisz C)\n  --no-trees         bez drzew (w grze: klawisz T)\n  --no-houses        bez budynków (w grze: klawisz B)\n  --scale 0.75       stała rozdzielczość wewnętrzna zamiast automatycznej\n  --auto             automat rozdzielczości także w --bench\n  --replay PLIK      odtwarza nagrany lot (ostatni = najnowszy); z --bench mierzy, z --shots zapisuje klatki\n  --every 1          co ile sekund klatka z --replay --shots\n  --selftest         testy bez GPU");
            return a == "--help" ? 0 : 1;
        }
    }
    const std::string root = std::filesystem::weakly_canonical("/proc/self/exe").parent_path().parent_path();
    o.root = root;
    if (!o.wav.empty() && o.poses.empty()) { // start z ulicy na orbitę, samo brzmienie
        Sound s; Ride r; Flight f; f.place(EARTH, 52.2497, 21.0122, 1.8); f.pitch = Flight::MAX_PITCH; s.volume = .7f; std::vector<int16_t> pcm; float block[1600]; double mach = 0;
        for (int i = 0; i < 60 * 110; i++) { r.step(f, EARTH, {.up = i > 180 && i < 60 * 95 ? 1. : 0.}, 1 / 60., 1, false); if (mach < 1 && r.mach >= 1) s.booms++; mach = r.mach;
            s.press = float(r.press); s.thrust = float(r.push); s.air = float(r.air); s.heat = float(r.heat); s.speed = float(length(r.vel) / 20); s.buffet = float(r.buffet); s.render(block, 800); for (float x : block) pcm.push_back(int16_t(std::clamp(x, -1.f, 1.f) * 32767)); }
        return saveWav(o.wav, pcm);
    }
    Terrain terrain;
    if (!terrain.load(root + "/assets/earth/relief.bin")) { std::fprintf(stderr, "Brak mapy wysokości. Pobierz ją: python3 -P tools/fetch_relief.py\n"); return 1; }
    EARTH.terrain = &terrain;
    std::vector<uint32_t> cover(terrain.map.size());
    if (std::ifstream f(root + "/assets/earth/cover.bin", std::ios::binary); !f.read(reinterpret_cast<char*>(cover.data()), std::streamsize(cover.size() * 4))) { std::fprintf(stderr, "Brak mapy pokrycia terenu. Pobierz ją: python3 -P tools/fetch_cover.py\n"); return 1; }
    const bool lunar = moonData.load(root + "/assets/moon", MOON, 1), martian = marsData.load(root + "/assets/mars", MARS, 2); loadJupiter(root + "/assets/jupiter"); ioData.load(root + "/assets/io", IO, 4); europaData.load(root + "/assets/europa", EUROPA, 5); ganymedeData.load(root + "/assets/ganymede", GANYMEDE, 6); callistoData.load(root + "/assets/callisto", CALLISTO, 7); loadSaturn(root + "/assets/saturn"); if (iapetusData.load(root + "/assets/iapetus", IAPETUS, 10)) aimMonolith(); plutoData.load(root + "/assets/pluto", PLUTO, 11); charonData.load(root + "/assets/charon", CHARON, 12); EARTH.terrain->use();
    glsl::coverData = cover.data(); remodel = oldtown::build; loadCities(root + "/assets/earth"); suburbs(cover, cities); surroundings(cover, cities, root + "/assets/earth"); glsl::coverData = cover.data();   // miasta biorą wysokości gruntu, więc po mapie pokrycia
    if (!o.wav.empty()) { // --sound z --pose: 40 sekund stania w tym miejscu
        const auto& p = o.poses[0]; Sound s; s.volume = .7f; s.load(root + "/assets/sound/tlo.bin"); Traffic cars; Crowd crowd, folk; for (auto& c : cities) if (!c.clear.empty()) crowd.start(c); if (o.moon && lunar) HERE = &MOON; if (o.mars && martian) HERE = &MARS; if (o.jupiter) HERE = &JUPITER; if (o.star) HERE = &SUN; if (o.io && IO.terrain) HERE = &IO; if (o.europa && EUROPA.terrain) HERE = &EUROPA; if (o.ganymede && GANYMEDE.terrain) HERE = &GANYMEDE; if (o.callisto && CALLISTO.terrain) HERE = &CALLISTO; if (o.saturn) HERE = &SATURN; if (o.iapetus && IAPETUS.terrain) HERE = &IAPETUS; if (o.pluto && PLUTO.terrain) HERE = &PLUTO; if (o.charon && CHARON.terrain) HERE = &CHARON; Flight f; f.place(*HERE, p[0], p[1], 0); f.pos = normalize(f.pos) * (HERE->gas() ? HERE->level(f.pos) + p[2] : length(f.pos) - HERE->clearance(f.pos) + std::max(p[2], 1.8)); Sky sky = Sky::at(Sky::START); sky.days += p[5] / 1440; std::vector<int16_t> pcm; float block[1600];
        const float t0 = glsl::seaLevelT(float(p[0]), float(lateSeason(sky.days)), .6f), map[4]{t0, float(std::max(o.rain, 0.)), t0, 0}; Weather here = weatherAt(EARTH, f.pos, sky.days, map, .3f); if (o.gust >= 0) here.wind = o.gust; Conditions air2; Uniforms u{}; const double thick = HERE == &JUPITER && o.rain > 0 ? o.rain : 0;
        for (int i = 0; i < 60 * 40; i++) { streetLife(cars, folk, f, sky, o, 1 / 60.); crowd.step(1 / 60.); listen(s, cars, crowd, folk, f, sky, 0, HERE == &JUPITER ? thick : -1, HERE == &EARTH ? &here : nullptr); air2.jove(u, *HERE, f, {}, thick, 1 / 60.); if (air2.thunder > 0) { s.roll = float(air2.thunder); s.rolls++; } s.crush = float(air2.crush * hush(f)); s.snaps = air2.cracks + (i % 540 == 539 && air2.crush > 0 ? 1 : 0); s.air = float(HERE->air ? HERE->air->density(HERE->altitude(f.pos)) : 0); s.render(block, 800); for (float x : block) pcm.push_back(int16_t(std::clamp(x, -1.f, 1.f) * 32767)); }
        std::printf("Mars: wicher %.2f, piasek %.2f\n", s.gale.load(), s.sand.load()); std::printf("Kosmos: przestrzeń %.2f, pasy %.2f, Księżyc %.2f, Mars %.2f\n", s.cosmos[0].load(), s.cosmos[1].load(), s.cosmos[2].load(), s.cosmos[3].load()); std::printf("Słychać: miasto %.2f, tłum %.2f, ptaki %.2f, liście %.2f, noc %.2f, najbliższe auto %.2f\n", s.town.load(), s.crowd.load(), s.birds.load(), s.leaves.load(), s.night.load(), s.gain[0].load()); return saveWav(o.wav, pcm);
    }
    const AirTables air(EARTH.radius, EARTH_AIR); Text text(FONT); Renderer r; const AirTables red(MARS.radius, MARS_AIR); if (martian) r.marsTables = &red;
    if (o.moon && lunar) HERE = &MOON; if (o.mars && martian) HERE = &MARS; if (o.jupiter) HERE = &JUPITER; if (o.star) HERE = &SUN; if (o.io && IO.terrain) HERE = &IO; if (o.europa && EUROPA.terrain) HERE = &EUROPA; if (o.ganymede && GANYMEDE.terrain) HERE = &GANYMEDE; if (o.callisto && CALLISTO.terrain) HERE = &CALLISTO; if (o.saturn) HERE = &SATURN; if (o.iapetus && IAPETUS.terrain) HERE = &IAPETUS; if (o.pluto && PLUTO.terrain) HERE = &PLUTO; if (o.charon && CHARON.terrain) HERE = &CHARON;
    if (o.bench || o.launch || (o.pilot && o.demo == 0) || !o.shots.empty()) { // bez okna
        r.init(false, o.W ? o.W : 1920, o.H ? o.H : 1080, root, &air, terrain, cover);
        return offscreen(r, air, text, o);
    }
    Display* dpy = XOpenDisplay(nullptr);
    if (!dpy) { std::fprintf(stderr, "Brak serwera X (DISPLAY)\n"); return 1; }
    int scr = DefaultScreen(dpy); bool full = !o.window && !o.W;
    if (full) { o.W = DisplayWidth(dpy, scr); o.H = DisplayHeight(dpy, scr); }
    r.init(true, o.W ? o.W : 1920, o.H ? o.H : 1080, root, &air, terrain, cover);
    return play(r, air, text, dpy, scr, full, o, root);
}
