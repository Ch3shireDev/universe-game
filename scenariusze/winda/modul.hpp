#pragma once
// Winda kosmiczna: lina z oceanu przy ujściu Amazonki przez orbitę geostacjonarną do przeciwwagi 100 tys. km nad Ziemią.
// Stoi pionowo, bo środek masy leży nad orbitą geostacjonarną i cała konstrukcja obraca się razem z Ziemią.
#include "scenario.hpp"

struct LiftScenario : Scenario {
    static constexpr double LAT = 0, LON = -47.5, GEO = 42'164e3 - 6'371'008.8, TOP = 1e8, GAP = 40e3, PACE = 200; // m nad poziomem morza; GAP, PACE: odstęp i prędkość zwykłych wagonów
    static constexpr double SEAT = 27, STOPS[] = {100, GEO - 700, TOP - 3200}; // SEAT: jak daleko od osi liny wisi kabina gracza
    static constexpr double MU = 398600.4418e9, TURN = 2 * std::numbers::pi / 86164.1;
    bool riding = false; double z = 0, v = 0; int way = 1;
    LiftScenario() : Scenario("winda", "Winda kosmiczna") {}
    double zero() const override { return Sky::at(1'782'073'800 + 12 * 86400).days; } // 3 lipca 2026, 20:30 UTC: późne popołudnie przy ujściu Amazonki
    static dvec3 axis() { return normalize(EARTH.point(LAT, LON)); }
    std::vector<Spot> spots() const override {
        const auto from = [](const char* n, double away, double high, double look, double pitch, double min = 0) { // z odległości away od liny, twarzą do niej
            const double k = away / (EARTH.radius + high) * 180 / std::numbers::pi, o = radians(look); return Spot{n, LAT - k * std::cos(o), LON - k * std::sin(o), high, look, pitch, min}; };
        return {from("Baza na oceanie", 2300, 45, 70, 14), from("U podnóża liny", 380, 100, 60, 52), from("Wagony nad chmurami", 700, 7000, 80, 4, 25), from("100 km, granica kosmosu", 140, 1e5, 70, -24), from("Stacja geostacjonarna", 6500, GEO + 900, 20, -8), from("Przeciwwaga, 100 tys. km", 9000, TOP + 1500, 20, 2)};
    }
    static double feels(double h) { const double r = EARTH.radius + h; return MU / (r * r) - TURN * TURN * r; } // ciążenie w kabinie, m/s²; powyżej orbity geostacjonarnej ujemne
    static double limit(double h) { return h < 2e4 ? 120 + h * .009 : std::min(300 + (h - 2e4) * .02, 25e3); } // w gęstym powietrzu wolno, potem coraz szybciej
    void enter() override { riding = false; }
    void leave() override { riding = false; }
    bool key(KeySym s, Flight& f, Ride& r, std::string& note) override {
        if (s != XK_e || HERE != &EARTH) return false; const double h = dot(f.pos, axis()) - EARTH.radius, away = length(f.pos - axis() * dot(f.pos, axis()));
        if (riding) { riding = false; r.stop(); r.hover = true; note = "Wysiadasz z kabiny. Zawis trzyma Cię w miejscu, F go puszcza"; return true; }
        if (away > 60e3 || h > TOP + 3e4) { note = "Do windy trzeba podlecieć bliżej niż 60 km (najprościej klawiszem J)"; return true; }
        riding = true; z = std::clamp(h, STOPS[0], STOPS[2]); v = 0; way = 1; r.stop(); note = "Kabina rusza w górę. S w dół, W w górę, Shift ×4, kropka przyspiesza czas, E wysiada"; return true;
    }
    static dvec3 seat(double z) { const Frame a(axis()); return a.up * (EARTH.radius + z) - a.north * SEAT; }
    void advance(double dt) { // bez skoku także przy przyspieszonym czasie: krok nie dłuższy niż 0,1 s
        for (double left = dt; left > 0; left -= .1) { const double t = std::min(left, .1); double room = 1e30; for (double s : STOPS) if ((s - z) * way > .5) room = std::min(room, (s - z) * way);
            const double most = room > 1e29 ? 0 : std::min(limit(z), std::sqrt(2 * 9 * std::max(room - .4, 0.)) + .1); v += std::clamp(most * way - v, -12 * t, 12 * t); if (v * way > most) v = most * way; z = std::clamp(z + v * t, STOPS[0], STOPS[2]); if (room < .6) v = 0; }
    }
    bool drive(Flight& f, Ride& r, const FlightInput& in, double dt) override {
        if (!riding) return false; if (HERE != &EARTH) { riding = false; return false; }
        if (in.forward > .5) way = 1; else if (in.forward < -.5) way = -1; advance(dt); f.free = 0; f.roll *= .9; f.pos = seat(z); f.step(EARTH, {.yaw = in.yaw, .pitch = in.pitch}, 0); f.pos = seat(z);
        r.vel = axis() * v; r.mach = r.press = r.push = r.heat = r.buffet = r.hit = 0; r.air = EARTH_AIR.density(z); r.grounded = false; return true;
    }
    bool draw(Data& d, const Uniforms&, const Flight& f, const Sky& sky) override {
        if (HERE != &EARTH) return false; const Frame a(axis()), c(f.pos); const dvec3 q = a.local(f.pos); const double h = q.z - EARTH.radius; const double now = std::fmod(sky.days, 1.) * 86400;
        auto dir = [&](dvec3 v, double w) { const F3 k = f3(c.local(v)); return std::array<float, 4>{k.x, k.y, k.z, float(w)}; };
        d[0] = dir(a.east, q.x); d[1] = dir(a.north, q.y); d[2] = dir(a.up, h); // osie liny i położenie kamery względem niej
        const double up = std::fmod(now * PACE, GAP), down = GAP - up; auto next = [&](double phase) { return float(std::remainder(phase - h, GAP)); }; // najbliższy wagon w górę i w dół
        d[3] = {float(h - std::floor(h / 1024) * 1024), next(up), next(down + GAP / 2), float(GAP)}; d[4] = {float(-h), float(GEO - h), float(TOP - h), riding ? float(z - h) : 1e30f}; return true;
    }
    std::vector<std::string> say(const Flight& f, const Sky&) override {
        if (HERE != &EARTH) return {}; const double h = riding ? z : dot(f.pos, axis()) - EARTH.radius; if (!riding) return {length(f.pos - axis() * dot(f.pos, axis())) < 60e3 && h < TOP + 3e4 ? "Winda kosmiczna: E wsiada do kabiny" : "Winda kosmiczna: 0° N, 47,5° W, przy ujściu Amazonki"};
        const double g = feels(h); double room = 1e30; for (double s : STOPS) if ((s - z) * way > 1) room = std::min(room, (s - z) * way);
        return {std::string("Kabina ") + (std::abs(v) < .05 ? "stoi" : (v > 0 ? "w górę " : "w dół ") + (std::abs(v) < 1000 ? fmt("%.0f km/h", std::abs(v) * 3.6) : fmt("%.1f km/s", std::abs(v) / 1000))) + (std::abs(g) < .02 ? "   nieważkość" : g > 0 ? fmt("   ważysz %.0f%% tego co na ziemi", g / .0980665) : fmt("   ciągnie Cię od Ziemi: %.1f%% ciężaru", -g / .0980665)) + (room < 1e29 ? "   do przystanku " + distanceText(room) : ""),
                h > GEO - 2000 && h < GEO + 2000 ? "Stacja geostacjonarna: stąd rzeczy same nie spadają" : h > 1e8 - 1e4 ? "Przeciwwaga: puszczony stąd statek odlatuje od Ziemi na zawsze" : ""};
    }
    void shake(Flight& eye, const Sky&, double t) override { if (riding) { const double k = std::min(std::abs(v) / 300, 1.) * std::exp(-z / 9000); eye.roll += k * .0016 * std::sin(t * 23) + .0005 * std::sin(t * 1.3); eye.pitch += k * .0012 * std::sin(t * 31); } }
    void listen(Sound& s, const Flight&, const Sky&) override { if (riding) { s.thrust = float(.10 + .25 * std::min(std::abs(v) / 3000, 1.)); s.gale = float(std::min(std::abs(v) / 250, 1.) * std::exp(-z / 9000) * .7); s.feet = 0; } }
    void test(const std::function<void(bool, const char*, double)>& check) override {
        check(std::abs(feels(GEO)) < .002, "winda: na orbicie geostacjonarnej ciężar znika, m/s²", feels(GEO)); check(feels(TOP) < -.3, "przeciwwaga napina linę, m/s²", feels(TOP));
        riding = true; z = STOPS[0]; v = 0; way = 1; double t = 0; while (z < 1e5 && t < 1e4) advance(1 / 60.), t += 1 / 60.; check(t > 200 && t < 600, "kabina do granicy kosmosu, s", t); while (z < STOPS[1] - 1 && t < 2e4) advance(1 / 15.), t += 1 / 15.; check(t < 5400 && std::abs(z - STOPS[1]) < 2 && std::abs(v) < 6, "kabina do stacji geostacjonarnej, min", t / 60); riding = false;
    }
};
inline LiftScenario liftScenario; inline const Scenarios::Join liftJoin(&liftScenario);
