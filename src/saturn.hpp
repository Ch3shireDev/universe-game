#pragma once
// Saturn: wnętrze, pierścienie i tempo lotu. Tabela: górne warstwy z sond Voyager i Cassini, niżej przybliżenie modeli (metaliczny wodór od ok. połowy promienia, rozmyte jądro);
// masa z tabeli zgadza się z masą planety, pilnuje tego --selftest. Ciążenie jest tu 2,4 raza słabsze niż na Jowiszu, więc wszystkie warstwy są mniej więcej dwa razy grubsze:
// dlatego obraz bierze wzory Jowisza w połowie skali (GK w gas.glsl).
#include "jupiter.hpp"
inline constexpr double SATURN_R = 60'268e3, SATURN_GM = 3.7931207e16;
inline constexpr std::array<GasPoint, 22> SATURN_IN{{{-1000, 1e-9, 400, 5e-11}, {-300, 1.5e-3, 145, 2.6e-4}, {-110, .1, 84, .03}, {0, 1, 134, .19}, {150, 10, 268, .95}, {300, 45, 412, 2.7}, {430, 100, 520, 4.6}, {950, 1e3, 980, 21}, {2200, 1e4, 1850, 78}, {5500, 1e5, 3200, 235}, {9000, 2.9e5, 4100, 370}, {12000, 5.2e5, 4700, 470}, {16000, 9e5, 5350, 590}, {20000, 1.35e6, 5900, 710}, {24000, 1.9e6, 6350, 840}, {27000, 2.4e6, 6700, 960}, {33000, 3.6e6, 7600, 1320}, {38000, 4.9e6, 8400, 1780}, {42000, 6.2e6, 9000, 2250}, {50000, 9e6, 10200, 3900}, {56000, 1.1e7, 11200, 5300}, {60268, 1.2e7, 11700, 5900}}};
inline GasPoint saturnAt(double height) {
    const double d = std::clamp(-height / 1000, SATURN_IN.front().depth, SATURN_IN.back().depth); size_t i = 1; while (i + 1 < SATURN_IN.size() && SATURN_IN[i].depth < d) i++; const GasPoint &a = SATURN_IN[i - 1], &b = SATURN_IN[i]; const double t = (d - a.depth) / (b.depth - a.depth);
    auto mix = [&](double x, double y) { return std::exp(std::log(x) * (1 - t) + std::log(y) * t); }; return {d, mix(a.bar, b.bar), mix(a.kelvin, b.kelvin), mix(a.density, b.density)};
}
// Ciążenie w środku, jako krotność tego przy 1 barze: z masy pod nogami, policzonej raz z tabeli.
inline double saturnGravity(double r) {
    static const std::array<double, 241> G = [] { std::array<double, 241> g{}; double m = 0; constexpr int K = 25; for (int i = 1; i <= 240; i++) { for (int k = 0; k < K; k++) { const double x = (i - 1 + (k + .5) / K) / 240 * SATURN_R; m += 4 * 3.14159265358979 * x * x * saturnAt(x - SATURN_R).density * SATURN_R / 240 / K; } const double y = i / 240.; g[size_t(i)] = m / (y * y); } for (auto& v : g) v /= m; return g; }();
    if (r >= 1) return 1 / (r * r); const double x = std::max(r, 0.) * 240; const size_t i = std::min(size_t(x), size_t(239)); return G[i] + (G[i + 1] - G[i]) * (x - double(i)); }
inline double saturnShield(double h) { return joveShield(h * .5); }
inline double saturnFall(double h) { const double a = std::max(-h, 2e3), way = a * .9 / std::log(saturnAt(-a * 1.45).bar / saturnAt(-a * .55).bar) / 30, r = std::max(SATURN_R + h, 0.); return std::min(way, std::max(r / 20, .5)); }
inline double saturnHaste(double h, bool up) { return joveHaste(h * (71492. / 60268), up); }
inline double saturnSensors(double h) { const double t = std::clamp((-h - 3.0e6) / 8e5, 0., 1.); return t * t * (3 - 2 * t); }
inline double saturnProfile(double h) { return saturnAt(h).density / 1.225; }
// Pierścienie: na ile statek krąży razem z bryłami lodu (0-1). r: odległość od osi, z: od płaszczyzny pierścieni, m.
inline constexpr double RING_IN = 74.5e6, RING_OUT = 140.5e6;
inline double ringHold(double r, double z) { const auto ramp = [](double x, double a, double b) { const double t = std::clamp((x - a) / (b - a), 0., 1.); return t * t * (3 - 2 * t); }; return ramp(r, RING_IN - 3e6, RING_IN) * (1 - ramp(r, RING_OUT, RING_OUT + 3e6)) * (1 - ramp(std::abs(z), 2e6, 1.2e7)); }
inline double ringTurn(double r) { return std::sqrt(SATURN_GM / (r * r * r)); } // obieg po kołowej orbicie, rad/s
