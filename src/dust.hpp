#pragma once
// Pogoda na Marsie. Wynika z samej daty, jak cyklony na Ziemi: ta sama chwila daje zawsze te same burze w tych samych miejscach.
#include "sky.hpp"

// Środek w osiach Marsa (wektor jednostkowy), promień w m, grubość optyczna w środku; go: dokąd sunie, bo burza ma ostre czoło i rozmyty ogon.
struct DustStorm {
    dvec3 at; double radius, tau; dvec3 go;
    // Ile metrów w głąb burzy i na ile to strona czoła (0 ogon, 1 czoło). Ten sam rachunek co w dust.glsl, bez kłębów.
    double depth(dvec3 up, double& front) const { const dvec3 v = up - at; const double l = dot(v, go), a = length(v - go * l), s = l / (radius / MARS.radius); front = std::clamp(s * .5 + .5, 0., 1.); return radius - std::hypot(l / (s > 0 ? .85 : 1.7), a / .78) * MARS.radius; }
    double share(dvec3 up) const { double f; const double x = depth(up, f), t = std::clamp(x / (radius * (.75 - .67 * f) + 6000), 0., 1.); const double q = std::clamp(x / 7e3, 0., 1.); return tau * (.3 * f * f * q * q * (3 - 2 * q) + (1 - .3 * f * f) * t * t * (3 - 2 * t)); }
};
struct MarsWeather {
    static constexpr int MOST = 8, SLOTS = 12; static constexpr double SEED = 1251; // ziarno dobrane tak, żeby w dniu startu gry na dziennej stronie szalała duża burza
    double season = 0, haze = 0; int n = 0; DustStorm storm[MOST];   // season: długość Słońca Ls w stopniach (0 wiosna na północy); haze: pył poza burzami

    static double ls(double days) { const double M = radians(std::fmod(19.3871 + .52402073 * days, 360)), a = 270.3871 + .524038496 * days, v = std::fmod(a + (10.691 + 3e-7 * days) * std::sin(M) + .623 * std::sin(2 * M) + .05 * std::sin(3 * M), 360); return v < 0 ? v + 360 : v; } // Allison i McEwen 2000
    static double bump(double x, double at, double wide) { x = std::remainder(x - at, 360.) / wide; return std::exp(-x * x); }
    // Sezon pyłowy to południowa wiosna i lato, z dwoma szczytami i przerwą około przesilenia (Ls 270).
    explicit MarsWeather(double days) : season(ls(days)), haze(.04 + .24 * bump(season, 232, 36) + .14 * bump(season, 325, 20)) {
        // Miejsca, w których burze naprawdę wstają: brzeg Hellas, Argyre, Solis, Noachis i północne szlaki przez Acidalię, Utopię, Arkadię.
        static constexpr double FROM[][2]{{-42, 70}, {-48, -45}, {-24, -88}, {-38, 20}, {42, -32}, {38, 115}, {40, -160}, {-30, 100}, {12, 85}, {-55, 160}};
        const double chance = .08 + .34 * std::clamp((season - 175) / 30, 0., 1.) * std::clamp((348 - season) / 25, 0., 1.);
        for (int i = 0; i < SLOTS && n < MOST; i++) {
            const double life = 12 + 1.7 * i, a = days / life + i * .618034, k = std::floor(a), age = a - k; auto rnd = [&](int q) { double x = std::sin(k * 12.9898 + i * 78.233 + q * 37.719 + SEED) * 43758.5453; return x - std::floor(x); };
            if (rnd(0) > chance) continue; const auto& f = FROM[size_t(rnd(1) * std::size(FROM)) % std::size(FROM)]; const double side = f[0] > 0 ? -1 : 1, strong = rnd(2), swell = std::pow(std::sin(std::numbers::pi * age), .6);
            const double lat = radians(f[0] + 10 * (rnd(3) - .5) + side * 16 * age), lon = radians(f[1] + 24 * (rnd(4) - .5) + (rnd(5) - .35) * 40 * age); // suną ku równikowi
            storm[n++] = {{std::cos(lat) * std::cos(lon), std::cos(lat) * std::sin(lon), std::sin(lat)}, (220e3 + 780e3 * strong * strong) * (.35 + .65 * swell), (2.5 + 5.5 * rnd(6)) * swell, {}}; DustStorm& q = storm[n - 1]; const double turn = 1.1 * (rnd(7) - .5), sl = std::sin(lat), cl = std::cos(lat); const dvec3 east{-std::sin(lon), std::cos(lon), 0}, north{-sl * std::cos(lon), -sl * std::sin(lon), cl}; q.go = north * (side * std::cos(turn)) + east * std::sin(turn);
        }
    }
    static double smooth(double a, double b, double x) { x = std::clamp((x - a) / (b - a), 0., 1.); return x * x * (3 - 2 * x); }
    // Ile metrów w głąb najbliższej burzy; ujemne: tyle do jej brzegu.
    double inside(dvec3 up, int* which = nullptr) const { double best = -1e9; for (int i = 0; i < n; i++) if (double f, x = storm[i].depth(up, f); x > best) { best = x; if (which) *which = i; } return best; }
    double storms(dvec3 up) const { double t = 0; for (int i = 0; i < n; i++) t += storm[i].share(up); return t; }
    // Pył nad punktem na wysokości h (od kuli odniesienia, która leży 9 km pod umownym zerem).
    double above(dvec3 up, double h) const { return haze * std::exp(-std::max(h - 5000, 0.) / 11000) + storms(up) * std::exp(-std::max(h - 9000, 0.) / 10000); }
    // Wiatr przy ziemi, m/s. W burzy do ok. 28, najmocniej tuż za jej czołem; więcej na Marsie nie zmierzono.
    double wind(dvec3 up, double sunSine, double seen = -1) const { const double x = inside(up), t = std::min((seen < 0 ? storms(up) : seen) / 4, 1.); return 3 + 4 * std::clamp(sunSine, 0., 1.) + t * (11 + 10 * std::exp(-x * x / 6.4e9)); }
    // Z tylu metrów widać jeszcze czarny przedmiot.
    double visibility(dvec3 up, double h, double seen = -1) const { const double t = seen < 0 ? storms(up) : seen; return 3.912 / (haze * std::exp(-std::max(h - 5000, 0.) / 11000) / 11000 + 7e-5 + t / 10000 * std::exp(-std::max(h - 9000, 0.) / 10000) + .0011 * std::min(t / 5, 1.)); }
    // Punkt widokowy przed czołem najbliższej burzy, najchętniej po dziennej stronie. Zwraca false, gdy nigdzie nie wieje.
    bool lookout(const Sky& sky, dvec3 from, Placeholder& p) const {
        const dvec3 sun = sky.sun(MARS); double best = -1e9; dvec3 at, to; for (int i = 0; i < n; i++) {
            const DustStorm& s = storm[i]; const dvec3 go = s.go; double a = 0, f; while (a < 1.2 && s.depth(normalize(s.at * std::cos(a) + go * std::sin(a)), f) > -13e3) a += .0005;
            const dvec3 q = normalize(s.at * std::cos(a) + go * std::sin(a)); if (inside(q) > -9e3) continue; const double high = dot(q, sun); const double v = s.tau * .5 + s.radius / 4e5 + 3 * std::clamp(high * 3, -1., 1.) + 2 * dot(q, from) - (high < .25 ? 6 : 0) + 1.2 * dot(normalize(sun - q * high), go); if (v > best) best = v, at = q, to = s.at; }
        if (best < -1e8) return false; const Frame a(at); const dvec3 d = a.local(to - at); p.lat = std::asin(at.z) * 180 / std::numbers::pi; p.lon = std::atan2(at.y, at.x) * 180 / std::numbers::pi; p.look = std::atan2(d.x, d.y) * 180 / std::numbers::pi; return true;
    }
};
inline Placeholder DUST_SPOT{&MARS, "Czoło burzy pyłowej", 0, 0, 0, 0, 1, {}, 1, 0}; // przestawiane przy każdym wyborze z listy
