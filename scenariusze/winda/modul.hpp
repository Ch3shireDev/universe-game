#pragma once
// Winda kosmiczna: trzon gruby na kilka kilometrów, z Mazowsza, 36 km na wschód od warszawskiej Starówki, przez orbitę geostacjonarną do przeciwwagi 100 tys. km nad Ziemią.
// Stoi pionowo, bo środek masy leży nad orbitą geostacjonarną i cała konstrukcja obraca się razem z Ziemią.
#include "scenario.hpp"

struct LiftScenario : Scenario {
    static constexpr double LAT = 52.334, LON = 21.523, GROUND = 185, GEO = 42'164e3 - 6'371'008.8, TOP = 1e8, GAP = 60e3, PACE = 500; // m nad poziomem morza; GAP, PACE: odstęp i prędkość pociągów
    static constexpr double STOPS[] = {400, GEO - 1.6e5, TOP - 6e4};
    static constexpr double MU = 398600.4418e9, TURN = 2 * std::numbers::pi / 86164.1;
    bool riding = false; double z = 0, v = 0, slid = 0; int way = 1; // slid: droga w ostatniej klatce, także przy przyspieszonym czasie
    LiftScenario() : Scenario("winda", "Winda kosmiczna") {}
    double zero() const override { return Sky::at(1'782'061'200 + 14 * 86400).days; } // 5 lipca 2026, 17:00 UTC: pogodne późne popołudnie w Warszawie
    static double base() { return EARTH.radius + GROUND; } // zero wysokości windy, od środka Ziemi: tuż nad najwyższym gruntem pod płytą miasta
    static dvec3 axis() { return normalize(EARTH.point(LAT, LON)); }
    std::vector<Spot> spots() const override {
        const auto from = [](const char* n, double away, double high, double look, double pitch, double min = 0) { // z odległości away od osi, twarzą do niej; look: kierunek patrzenia
            const Frame a(axis()); const double k = away / (EARTH.radius + high), o = radians(look); const dvec3 p = a.up * std::cos(k) - (a.north * std::cos(o) + a.east * std::sin(o)) * std::sin(k); const Frame at(p);
            return Spot{n, std::asin(p.z) * 180 / std::numbers::pi, std::atan2(p.y, p.x) * 180 / std::numbers::pi, high, std::atan2(dot(a.up, at.east), dot(a.up, at.north)) * 180 / std::numbers::pi, pitch, min}; };
        return {Spot{"Stare Miasto, winda za Wisłą", 52.2495, 21.0095, 40, 75, 10, 60}, Spot{"Rynek, winda nad kamienicami", 52.24995, 21.01215, 6, 75, 24, 60}, from("Winda o zmierzchu, 17 km od osi", 17500, 300, 75, 36, 125), from("U podnóża, między filarami", 6200, 500, 60, 62, 0), from("Nad chmurami", 42e3, 11e3, 80, 14, 90), from("100 km, granica kosmosu", 160e3, 1e5, 70, -4, 0), from("Stacja geostacjonarna", 15e6, GEO + 3e6, 20, -10), from("Przeciwwaga, 100 tys. km", 6e5, TOP + 1e5, 20, -4),
                Spot{"Winda nad Warszawą", 52.232, 20.985, 250, 74, 16, 110}, Spot{"Cała winda ze 120 tys. km", 0, -46.9, 120e6, 35.7, -69, 0},
                Spot{"Winda widziana z Księżyca", 64, -45, 40, 140, 14, 4860, &MOON}};
    }
    // Autopilot kończy 17,5 km od osi po stronie Warszawy, twarzą do windy, a do kabiny (E) jest już blisko.
    const Placeholder* stop() const override { static const Placeholder p{&EARTH, "Winda kosmiczna", 52.2933, 21.2746, 300, -1, 1, {}, 30, 75}; return &p; }
    // Kształt trzonu, ten sam co w obraz.comp. Równo naprężona lina grubieje wykładniczo z potencjałem: 5 km przy ziemi, 300 km na orbicie geostacjonarnej.
    static double body(double h) { const auto deep = [](double r) { return -MU / r - .5 * TURN * TURN * r * r; }; const double g = deep(EARTH.radius); return 2500 * std::exp(4.1 * (deep(EARTH.radius + std::max(h, 0.)) - g) / (deep(EARTH.radius + GEO) - g)); }
    static double reach(double h) { const double f = std::exp(-std::max(h, 0.) / 4000); return body(h) * (1 + 2.6 * f + .19 * 1.1 * (1 + .7 * f)); } // od osi do zewnętrznej ściany kolumny
    static double feels(double h) { const double r = EARTH.radius + h; const double c = std::cos(radians(LAT)); return MU / (r * r) - TURN * TURN * r * c * c; } // ciążenie w kabinie, m/s²; w Polsce odśrodkowa jest słabsza niż na równiku, więc znika dopiero 52 tys. km nad ziemią
    static double limit(double h) { return h < 2e4 ? 120 + h * .009 : std::min(300 + (h - 2e4) * .02, 25e3); } // w gęstym powietrzu wolno, potem coraz szybciej
    void enter() override { riding = false; }
    void leave() override { riding = false; }
    bool key(KeySym s, Flight& f, Ride& r, std::string& note) override {
        if (s != XK_e || HERE != &EARTH) return false; const double h = dot(f.pos, axis()) - base(), away = length(f.pos - axis() * dot(f.pos, axis()));
        if (riding) { riding = false; r.stop(); r.hover = true; note = "Wysiadasz z kabiny. Zawis trzyma Cię w miejscu, F go puszcza"; return true; }
        if (away > reach(h) + 20e3 || h > TOP + 3e5) { note = "Do windy trzeba podlecieć bliżej niż 20 km od ściany (najprościej klawiszem J)"; return true; }
        riding = true; z = std::clamp(h, STOPS[0], STOPS[2]); v = 0; way = 1; r.stop(); note = "Kabina rusza w górę. S w dół, W w górę, Shift ×4, kropka przyspiesza czas, E wysiada"; return true;
    }
    static dvec3 seat(double z) { const Frame a(axis()); return a.up * (base() + z) - a.north * (reach(z) + 40 + .02 * body(z)); }
    void advance(double dt) { // bez skoku także przy przyspieszonym czasie: krok nie dłuższy niż 0,1 s
        for (double left = dt; left > 0; left -= .1) { const double t = std::min(left, .1); double room = 1e30; for (double s : STOPS) if ((s - z) * way > .5) room = std::min(room, (s - z) * way);
            const double most = room > 1e29 ? 0 : std::min(limit(z), std::sqrt(2 * 9 * std::max(room - .4, 0.)) + .1); v += std::clamp(most * way - v, -12 * t, 12 * t); if (v * way > most) v = most * way; z = std::clamp(z + v * t, STOPS[0], STOPS[2]); if (room < .6) v = 0; }
    }
    bool drive(Flight& f, Ride& r, const FlightInput& in, double dt) override {
        if (!riding) return false; if (HERE != &EARTH) { riding = false; return false; }
        if (in.forward > .5) way = 1; else if (in.forward < -.5) way = -1; const double from = z; advance(dt); slid = std::abs(z - from); f.free = 0; f.roll *= .9; f.pos = seat(z); f.step(EARTH, {.yaw = in.yaw, .pitch = in.pitch}, 0); f.pos = seat(z);
        r.vel = axis() * v; r.mach = r.press = r.push = r.heat = r.buffet = r.hit = 0; r.air = EARTH_AIR.density(z); r.grounded = false; return true;
    }
    bool draw(Data& d, const Uniforms&, const Flight& f, const Sky& sky) override {
        const Home e(f, sky); if (!e.near()) return false; const Frame a(axis()); const dvec3 q = a.local(e.pos); const double h = q.z - base(); const double now = std::fmod(sky.days, 1.) * 86400;
        d[0] = e.dir(a.east, q.x); d[1] = e.dir(a.north, q.y); d[2] = e.dir(a.up, h); // osie liny i położenie kamery względem niej
        const double up = std::fmod(now * PACE, GAP), down = GAP - up; auto next = [&](double phase) { return float(std::remainder(phase - h, GAP)); }; // najbliższy wagon w górę i w dół
        d[3] = {0, next(up), next(down + GAP / 2), float(GAP)}; d[4] = {float(-h), float(GEO - h), float(TOP - h), riding ? float(z - h) : 1e30f};
        d[5] = {float(std::fmod(std::max(h, 0.), 65536.)), float(std::fmod(std::max(h, 0.), 16777216.)), riding ? float(slid) : 0, 0}; d[6] = e.centre(); return true;
    }
    std::vector<std::string> say(const Flight& f, const Sky&) override {
        if (HERE != &EARTH) return {}; const double h = riding ? z : dot(f.pos, axis()) - base(); if (!riding) return {length(f.pos - axis() * dot(f.pos, axis())) < reach(h) + 20e3 && h < TOP + 3e5 ? "Winda kosmiczna: E wsiada do kabiny" : "Winda kosmiczna: pod Stanisławowem, 36 km na wschód od Starówki"};
        const double g = feels(h); double room = 1e30; for (double s : STOPS) if ((s - z) * way > 1) room = std::min(room, (s - z) * way);
        return {std::string("Kabina ") + (std::abs(v) < .05 ? "stoi" : (v > 0 ? "w górę " : "w dół ") + (std::abs(v) < 1000 ? fmt("%.0f km/h", std::abs(v) * 3.6) : fmt("%.1f km/s", std::abs(v) / 1000))) + (std::abs(g) < .02 ? "   nieważkość" : g > 0 ? fmt("   ważysz %.0f%% tego co na ziemi", g / .0980665) : fmt("   ciągnie Cię od Ziemi: %.1f%% ciężaru", -g / .0980665)) + (room < 1e29 ? "   do przystanku " + distanceText(room) : ""),
                h > GEO - 2e5 && h < GEO + 2e5 ? "Wysokość orbity geostacjonarnej: nad równikiem rzeczy by tu nie spadały, tu jeszcze trochę ważysz" : h > TOP - 2e5 ? "Przeciwwaga: puszczony stąd statek odlatuje od Ziemi na zawsze" : ""};
    }
    void shake(Flight& eye, const Sky&, double t) override { if (riding) { const double k = std::min(std::abs(v) / 300, 1.) * std::exp(-z / 9000); eye.roll += k * .0016 * std::sin(t * 23) + .0005 * std::sin(t * 1.3); eye.pitch += k * .0012 * std::sin(t * 31); } }
    void listen(Sound& s, const Flight&, const Sky&) override { if (riding) { s.thrust = float(.10 + .25 * std::min(std::abs(v) / 3000, 1.)); s.gale = float(std::min(std::abs(v) / 250, 1.) * std::exp(-z / 9000) * .7); s.feet = 0; } }
    void test(const std::function<void(bool, const char*, double)>& check) override {
        { double h = 1e6; while (feels(h) > 0) h += 1e4; check(h > 48e6 && h < 56e6, "winda: ciężar w kabinie znika na wysokości, tys. km", h / 1e6); } { double top = 0; const Frame a(axis()); for (int i = 0; i < 4000; i++) { const double g = i * 2.4, d = 15000 * std::sqrt(i / 4000.); top = std::max(top, EARTH.ground(normalize(axis() * EARTH.radius + a.east * (d * std::cos(g)) + a.north * (d * std::sin(g))) * EARTH.radius)); } check(top < GROUND + 25, "grunt pod płytą miasta nie wystaje, najwyższy m n.p.m.", top); } check(feels(TOP) < -.1, "przeciwwaga napina linę, m/s²", feels(TOP));
        check(std::abs(body(0) - 2500) < 1 && std::abs(body(GEO) - 2500 * std::exp(4.1)) < 100 && body(TOP) < body(GEO) / 3, "trzon najgrubszy na orbicie geostacjonarnej, promień km", body(GEO) / 1e3); { double low = 1e9; for (double q = 100; q < TOP; q *= 1.01) low = std::min(low, length(seat(q) - axis() * dot(seat(q), axis())) - reach(q)); check(low > 39, "kabina jedzie przed ścianą, m", low); }
        { Flight f; f.place(MOON, 64, -45, 40); const Sky sky{zero() + 4860 / 1440., {}, {}}; const Planet* was = HERE; HERE = &MOON; const Home e(f, sky); const double far = length(e.pos); check(e.near() && far > 3.4e8 && far < 4.1e8, "z Księżyca do środka Ziemi, tys. km", far / 1e6); const auto c = e.centre(); check(c[2] > 0 && std::abs(std::hypot(c[0], c[1], c[2]) / far - 1) < 1e-5, "Ziemia nad horyzontem w miejscu widokowym na Księżycu, stopnie", std::asin(c[2] / far) * 180 / std::numbers::pi); HERE = was; }
        { Flight f; f.place(EARTH, 52.24995, 21.01215, 6); Pilot p; p.start(EARTH, f, *stop(), {}); check(p.total > 60 && p.total < 600, "autopilot z Rynku do windy, min", p.total / 60);
          double low = 1e30; for (int i = 0; i <= Pilot::N; i++) { const dvec3 q = p.at(double(i) / Pilot::N, EARTH.radius); const double h = dot(q, axis()) - base(), r = length(q - axis() * dot(q, axis())); for (int k = 0; k < 9; k++) { const double R = 11500 * std::pow(2.3, k), gap = std::hypot(std::max(std::abs(r - R) - .07 * R, 0.), std::max(std::abs(h - 35793e3 * std::exp(k - 8.)) - .05 * R, 0.)); low = std::min(low, gap); } } check(low > 300, "autopilot omija obręcze windy, m", low);
          Ride r; double t = 0; while (p.on && t < 4000) p.step(f, r, EARTH, {}, .05, 1), t += .05; const double away = length(f.pos - axis() * dot(f.pos, axis())); check(!p.on && std::abs(away - 17500) < 50 && dot(f.forward(), axis() * dot(f.pos, axis()) - f.pos) > 0, "autopilot staje przy windzie, twarzą do niej, m", away); }
        riding = true; z = STOPS[0]; v = 0; way = 1; double t = 0; while (z < 1e5 && t < 1e4) advance(1 / 60.), t += 1 / 60.; check(t > 200 && t < 600, "kabina do granicy kosmosu, s", t); while (z < STOPS[1] - 1 && t < 2e4) advance(1 / 15.), t += 1 / 15.; check(t < 5400 && std::abs(z - STOPS[1]) < 2 && std::abs(v) < 6, "kabina do stacji geostacjonarnej, min", t / 60); riding = false;
    }
};
inline LiftScenario liftScenario; inline const Scenarios::Join liftJoin(&liftScenario);
