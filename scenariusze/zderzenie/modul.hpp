#pragma once
// Księżyc spada na Saharę, oglądany ze Starówki. Ktoś zatrzymuje go na orbicie 23 września 2027, a dalej liczy się już tylko ciążenie.
// Po 4,6 doby spadania uderza 2800 km na południe od Warszawy z prędkością ok. 10 km/s: tak blisko, że z Rynku widać go nad dachami.
#include "scenario.hpp"

struct ImpactScenario : Scenario {
    static constexpr double STOP = 10127.0915, MOON_R = 1'737'400, TOUCH = 6'371'008.8 + MOON_R, MU = 403503.2e9, SINK = 2600e3; // STOP: doby od 2000 roku; MU: G razy obie masy; SINK: jak głęboko Księżyc wbije się w Ziemię
    static inline double drop = 0, from = 0, hit = 0; static inline dvec3 toward; // odległość i kierunek w chwili zatrzymania, chwila zderzenia
    ImpactScenario() : Scenario("zderzenie", "Księżyc spada na Ziemię") { prepare(); }
    static void prepare() { const Sky s{STOP, {}, {}}; const dvec3 m = s.moonOrbitStars(); from = length(m); toward = normalize(m); drop = fall(TOUCH); hit = STOP + drop / 86400; }
    static double fall(double r) { const double x = std::clamp(r / from, 0., 1.); return std::sqrt(from * from * from / (2 * MU)) * (std::acos(std::sqrt(x)) + std::sqrt(x * (1 - x))); } // ile sekund trwa spadek z bezruchu do odległości r
    static double speed(double r) { return std::sqrt(2 * MU * std::max(1 / r - 1 / from, 0.)); }
    static double since(const Sky& s) { return (s.days - hit) * 86400; } // sekundy od zderzenia, przed nim ujemne
    static double apart(double days) { // odległość środków
        const double t = (days - STOP) * 86400; if (t >= drop) return TOUCH - SINK * (1 - std::exp(-(t - drop) * speed(TOUCH) / SINK)); double a = TOUCH, b = from; for (int i = 0; i < 60; i++) { const double m = (a + b) / 2; (fall(m) > t ? a : b) = m; } return (a + b) / 2; }
    static bool path(double days, dvec3& at) { if (days < STOP) return false; at = toward * apart(days); return true; }
    static dvec3 place() { return normalize(Sky{hit, {}, {}}.fromStars(toward)); } // miejsce uderzenia w osiach Ziemi
    static double distance(dvec3 p) { return std::acos(std::clamp(dot(normalize(p), place()), -1., 1.)) * EARTH.radius; }
    double zero() const override { return hit; }
    std::vector<Spot> spots() const override {
        const dvec3 k = place(); const double deg = 180 / std::numbers::pi, lat = std::asin(k.z) * deg, lon = std::atan2(k.y, k.x) * deg;
        const auto facing = [&](const char* n, double la, double lo, double high, dvec3 at, double min) { const dvec3 p = normalize(EARTH.point(la, lo)) * (EARTH.radius + high); const dvec3 v = Frame(p).local(normalize(at - p)); return Spot{n, la, lo, high, std::atan2(v.x, v.y) * deg, std::asin(v.z) * deg, min}; };
        return {{"Rynek, 3 minuty przed zderzeniem", 52.24995, 21.01205, 1.8, 183, 22, -3}, {"Rynek, godzina przed zderzeniem", 52.24995, 21.01205, 1.8, 180, 46, -60}, {"Warszawa z góry, chwila zderzenia", 52.27, 21.01, 700, 190, 14, -.5},
                facing("Sahara, pod spadającym Księżycem", lat - 2, lon + 9, 400, k * (TOUCH - .6 * MOON_R), -1.5), facing("Z orbity, 9 tys. km nad Ziemią", lat - 12, lon + 52, 9e6, k * (EARTH.radius * .55), -4)};
    }
    void enter() override { Sky::moonPath = path; }
    void leave() override { Sky::moonPath = nullptr; }
    static double ramp(double x, double a, double b) { const double t = std::clamp((x - a) / (b - a), 0., 1.); return t * t * (3 - 2 * t); }
    // Kiedy co dociera, s: fala sejsmiczna P przez wnętrze Ziemi, deszcz skał spadających z kosmosu, ściana ognia.
    static double quake(double d) { return d / 9000; } static double hail(double d) { return d / 7000; } static double wall(double d) { return std::max(d - 900e3, 0.) / 3900; }
    bool anchored(const Sky& sky) const override { return sky.days > hit - 1; } // w ostatniej dobie Księżyc jest tak blisko, że gra przeniosłaby gracza w jego układ
    bool draw(Data& d, const Uniforms& u, const Flight& f, const Sky& sky) override {
        const double t = since(sky); if (HERE != &EARTH || sky.days < STOP) return false; int m = -1; for (int i = 0; i < WORLD_COUNT - 1; i++) if (u.otherId[i] == MOON.id) m = i; if (m < 0) return false;
        const Frame c(f.pos); const dvec3 k = place(), at = k * EARTH.radius - f.pos; auto put = [](dvec3 v, double w) { const F3 q = f3(v); return std::array<float, 4>{q.x, q.y, q.z, float(w)}; }; const double r = apart(sky.days);
        const double part = std::clamp((r * r + EARTH.radius * EARTH.radius - MOON_R * MOON_R) / (2 * r * EARTH.radius), -1., 1.), ring = t < 0 ? 0 : std::acos(part) * EARTH.radius; // promień kręgu, w którym kule się przecinają, m wzdłuż powierzchni
        const double way = distance(f.pos), over = std::max(EARTH.altitude(f.pos), 0.);
        d[0] = put(c.local(sky.fromStars(toward * r) - f.pos), MOON_R); d[1] = put(c.local(k), t); for (int i = 0; i < 3; i++) d[2 + size_t(i)] = {u.otherAx[m * 3 + i].x, u.otherAx[m * 3 + i].y, u.otherAx[m * 3 + i].z, 0};
        d[5] = put(c.local(at), ring); d[2][3] = float(way); d[3][3] = float(over); d[4][3] = float(ramp(t, wall(way) - 25, wall(way) + 5) * std::exp(-over / 4e5)); // 4.w: tu już jest ogień
        d[6] = {float(900e3 + 3900 * std::max(t, 0.)), float(ramp(t, -2, 25) * (1 + .8 * std::exp(-std::max(t, 0.) / 20))), float(std::min(3.6 * std::max(t, 0.) * 1e3, 3.3e6)), 0}; return true; // zasięg ognia po powierzchni, siła blasku, wysokość wyrzuconej zasłony
    }
    void shake(Flight& eye, const Sky& sky, double t) override {
        const double s = since(sky), d = distance(eye.pos), low = std::exp(-std::max(EARTH.clearance(eye.pos), 0.) / 40); if (HERE != &EARTH) return;
        const double k = low * (.0022 * ramp(s, -900, 0) * (s < 0) + .030 * ramp(s, quake(d), quake(d) + 12) * (.55 + .45 * std::sin(t * 1.7)) + .035 * ramp(s, quake(d) * 1.8, quake(d) * 1.8 + 10)); if (k < 1e-5) return; // przypływ trzęsie gruntem jeszcze przed uderzeniem
        auto buzz = [&](double a) { return .5 * std::sin(t * 23 + a) + .3 * std::sin(t * 37.3 + a * 2) + .4 * std::sin(t * 9.1 + a * 5); }; eye.roll += k * .5 * buzz(1); eye.pitch = std::clamp(eye.pitch + k * .7 * buzz(4), -Flight::MAX_PITCH, Flight::MAX_PITCH); const double y = k * .6 * buzz(7); eye.heading = eye.heading * std::cos(y) + cross(eye.heading, eye.up()) * std::sin(y);
    }
    void listen(Sound& s, const Flight& f, const Sky& sky) override { // huk przyleciałby powietrzem dopiero po dwóch godzinach; wcześniej słychać tylko grunt
        if (HERE != &EARTH) return; const double t = since(sky), d = distance(f.pos), low = std::exp(-std::max(EARTH.clearance(f.pos), 0.) / 300), q = low * ramp(t, quake(d), quake(d) + 15), w = ramp(t, wall(d) - 40, wall(d)); s.maw = float(std::max(q * .8, w)); s.sand = float(std::max(q * .35, w * .8)); s.gale = float(std::max(double(s.gale), w)); if (t > 0) s.birds = 0; if (t > quake(d)) s.crowd = 0; if (w > 0) { s.town = float(s.town * (1 - w)); s.leaves = 0; }
    }
    std::vector<std::string> say(const Flight& f, const Sky& sky) override {
        const double t = since(sky), r = apart(sky.days), d = distance(f.pos); if (sky.days < STOP) return {"Księżyc jeszcze krąży. Zatrzyma się 23 września 2027"}; if (HERE != &EARTH) return {};
        auto clock = [](double s) { s = std::floor(std::abs(s)); char b[40]; if (s < 3600) std::snprintf(b, sizeof b, "%d:%02d", int(s) / 60, int(s) % 60); else if (s < 172800) std::snprintf(b, sizeof b, "%d h %02d min", int(s) / 3600, int(s) / 60 % 60); else std::snprintf(b, sizeof b, "%.1f doby", s / 86400); return std::string(b); };
        if (t < 0) return {"Zderzenie za " + clock(t) + "   Księżyc " + distanceText(r - TOUCH) + fmt(" nad Saharą, spada %.1f km/s", speed(r) / 1000), t < -40 ? "Przecinek i kropka: wolniej i szybciej" : ""};
        const char* now = f.pos.x * f.pos.x + f.pos.y * f.pos.y + f.pos.z * f.pos.z > 4.6e13 ? "Pod spodem topi się skorupa planety" : t > wall(d) ? "Tu kończy się to miejsce. J wraca do początku, [ cofa czas" : t > hail(d) ? "Skały wracają z kosmosu i rozżarzają niebo" : t > quake(d) ? "Grunt faluje: dotarła fala sejsmiczna" : "Światło jest już tutaj, huk leci dopiero przez Afrykę";
        return {"Zderzenie +" + clock(t) + (t < quake(d) ? "   wstrząs za " + clock(quake(d) - t) : t < wall(d) ? "   ściana ognia za " + clock(wall(d) - t) : ""), now};
    }
    void test(const std::function<void(bool, const char*, double)>& check) override {
        const dvec3 w = normalize(EARTH.point(52.2497, 21.0122)); const Sky s{hit, {}, {}}; const double far = distance(w) / 1000, e = (TOUCH * std::cos(far * 1000 / EARTH.radius) - EARTH.radius), top = std::atan2(e, TOUCH * std::sin(far * 1000 / EARTH.radius)) * 180 / std::numbers::pi;
        check(std::abs(speed(TOUCH) - 9870) < 150, "Księżyc uderza z prędkością, m/s", speed(TOUCH)); check(std::abs(drop / 86400 - 4.6) < .1, "spada tyle dób", drop / 86400); check(far > 2500 && far < 3000, "miejsce uderzenia od Warszawy, km", far); check(top > 12, "środek Księżyca nad horyzontem Warszawy przy zderzeniu, stopnie", top);
        check(std::abs(length(s.moonStars()) - TOUCH) < 10, "przy zderzeniu kule się stykają, m", length(s.moonStars()) - TOUCH); const Sky b{STOP - 1e-6, {}, {}}, a{STOP + 1e-6, {}, {}}; check(length(b.moonStars() - a.moonStars()) < 1000, "tor bez skoku w chwili zatrzymania, m", length(b.moonStars() - a.moonStars()));
        const dvec3 sun = s.sun(); check(std::abs(std::asin(dot(sun, w)) * 57.3) < 6, "Słońce nisko nad Warszawą, stopnie", std::asin(dot(sun, w)) * 57.3);
    }
};
inline ImpactScenario impactScenario; inline const Scenarios::Join impactJoin(&impactScenario);
