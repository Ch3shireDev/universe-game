#pragma once
// Pierścień na orbicie geostacjonarnej: megastruktura widoczna gołym okiem z Warszawy.
// Krąży raz na dobę, więc nad każdym miejscem stoi nieruchomo i nie musi dźwigać własnego ciężaru.
#include "scenario.hpp"

struct RingScenario : Scenario {
    static constexpr double RADIUS = 42'164e3, HALF = 1500e3, THICK = 60e3, TILES = 253; // m od środka Ziemi, pół szerokości, grubość; wzór powtarza się 253 razy na obwodzie
    RingScenario() : Scenario("pierscien", "Pierścień wokół Ziemi") {}
    double zero() const override { return Sky::at(1'806'684'900).days; } // 2 kwietnia 2027, 16:55 UTC: zmierzch w Warszawie, a krótko po równonocy pierścień wchodzi nocą w cień Ziemi
    std::vector<Spot> spots() const override {
        return {{"Rynek, pierścień po zachodzie Słońca", 52.24995, 21.01215, 1.8, 178, 17, 0}, {"Mazowsze z 3 km", 52.05, 21.0, 3000, 170, 12, -5}, {"Północ: cień Ziemi na pierścieniu", 52.0, 21.2, 15e3, 175, 20, 335},
                {"Cień pierścienia na Ziemi", -16, -45, 5.2e6, 0, -58, -125}, {"300 km od ściany", 0, 60, 35'490e3, 60, 20, -465}, {"Nad krawędzią, Ziemia w dole", 3.1, 40, 36'100e3, 250, -28, -465}, {"Cały pierścień", 24, 60, 1.3e8, 0, -88, -265}, {"Pierścień widziany z Księżyca", 66, -75, 40, 115, 10, 0, &MOON}};
    }
    // Wysokość łuku nad południowym horyzontem, w stopniach.
    static double arc(double lat) { const double a = radians(lat), x = RADIUS * std::cos(a) - EARTH.radius, y = RADIUS * std::sin(a); return std::atan2(x, y) * 180 / std::numbers::pi; }
    bool draw(Data& d, const Uniforms&, const Flight& f, const Sky& sky) override {
        const Home e(f, sky); if (!e.near()) return false; const double rho = std::hypot(e.pos.x, e.pos.y), tile = 2 * std::numbers::pi * RADIUS / TILES, s = std::atan2(e.pos.y, e.pos.x) * RADIUS, out = RADIUS + THICK;
        d[0] = {float((rho - RADIUS) * (rho + RADIUS)), float((rho - out) * (rho + out)), float(RADIUS), float(HALF)};
        d[1] = {float(s - std::floor(s / tile) * tile), float(e.pos.z), float(tile), float(THICK)}; d[2] = {float(rho), float(std::floor(s / tile)), float(TILES), 0}; d[3] = e.dir({0, 0, 1}, 0); d[4] = e.centre(); return true;
    }
    std::vector<std::string> say(const Flight& f, const Sky& sky) override {
        if (HERE != &EARTH) return {}; const double rho = std::hypot(f.pos.x, f.pos.y), gap = RADIUS - rho, lat = std::abs(std::asin(f.up().z)) * 180 / std::numbers::pi, dec = std::asin(sky.sun().z) * 180 / std::numbers::pi;
        if (length(f.pos) > 2e7) return {std::abs(gap) < 2e7 ? std::string("Pierścień: ściana za ") + distanceText(std::abs(gap)) + ", szerokość 3000 km" : "Pierścień: 264 924 km obwodu, 3000 km szerokości"};
        return {fmt("Pierścień: %.0f° nad horyzontem, ", arc(lat)) + (std::abs(dec) < 13 ? "nocą przechodzi przez cień Ziemi, a w tropikach daje zaćmienia" : "o tej porze roku mija cień Ziemi i świeci całą noc")};
    }
    void test(const std::function<void(bool, const char*, double)>& check) override {
        check(std::abs(std::sqrt(398600.4418e9 / std::pow(RADIUS, 3)) * 86164.1 / (2 * std::numbers::pi) - 1) < .001, "pierścień krąży raz na dobę gwiazdową", std::sqrt(398600.4418e9 / std::pow(RADIUS, 3)) * 86164.1 / (2 * std::numbers::pi));
        check(std::abs(arc(52.25) - 30) < 1.5, "łuk pierścienia nad Warszawą, stopnie", arc(52.25));
    }
};
inline RingScenario ringScenario; inline const Scenarios::Join ringJoin(&ringScenario);
