#pragma once
// Wnętrze Jowisza: ciśnienie, temperatura i gęstość na każdej głębokości. Do 22 barów według sondy Galileo, głębiej równowaga hydrostatyczna z JOWISZ.md, a od 10 tys. km politropa n = 1 aż do środka.
#include <algorithm>
#include <array>
#include <cmath>
struct GasPoint { double depth, bar, kelvin, density; };        // km pod poziomem 1 bara, bar, K, kg/m3
inline constexpr std::array<GasPoint, 25> JOVE{{{-320, 1e-7, 900, 3e-9}, {-160, 1e-3, 160, 1.7e-4}, {-50, .1, 110, .025}, {0, 1, 166, .167}, {20, 2, 206, .27}, {50, 5, 270, .52}, {90, 10, 340, .84}, {132, 22, 425, 1.44}, {187, 50, 537, 2.55}, {246, 100, 654, 4.13}, {319, 200, 795, 6.63}, {444, 500, 1029, 12.1}, {570, 1e3, 1251, 18.6}, {858, 3e3, 1678, 35.6}, {1375, 1e4, 2308, 68.2}, {3660, 1e5, 3724, 220}, {7000, 4.7e5, 4950, 466}, {10100, 1.05e6, 6000, 694}, {14000, 2.16e6, 7575, 997}, {20000, 4.79e6, 9855, 1485}, {28000, 1.01e7, 12590, 2152}, {38000, 1.89e7, 15500, 2950}, {50000, 3.04e7, 18140, 3742}, {62000, 3.9e7, 19690, 4237}, {71492, 4.13e7, 20070, 4362}}};
// Między wierszami tabeli wszystko rośnie wykładniczo. height: m nad poziomem 1 bara, ujemna w głębi.
template <size_t N> GasPoint gasRow(const std::array<GasPoint, N>& T, double height) {
    const double d = std::clamp(-height / 1000, T.front().depth, T.back().depth); size_t i = 1; while (i + 1 < N && T[i].depth < d) i++; const GasPoint &a = T[i - 1], &b = T[i]; const double t = (d - a.depth) / (b.depth - a.depth);
    auto mix = [&](double x, double y) { return std::exp(std::log(x) * (1 - t) + std::log(y) * t); }; return {d, mix(a.bar, b.bar), mix(a.kelvin, b.kelvin), mix(a.density, b.density)};
}
inline GasPoint joveAt(double height) { return gasRow(JOVE, height); }
// Wielka Czerwona Plama: metry od ściany wiru, ujemne w środku. lat, lon w stopniach; półosie i środek jak SPOT w gas.glsl.
inline double spotRim(double lat, double lon) { const double x = std::remainder(lon + 49, 360.) * std::cos(20.2 * 3.14159265358979 / 180) / 8.9, y = (lat + 20.2) / 5.4, r = std::max(std::hypot(x, y), .02); return (r - 1) * 1.245e6 / std::max(std::hypot(x / 8.9, y / 5.4) / r, .02); }
// Wiatr wokół Plamy, m/s: najsilniejszy tuż za ścianą (ok. 430 km/h), w samym środku prawie cisza. maw: siła ryku 0-1, h: wysokość nad 1 barem.
inline double spotWind(double rim) { return 120 * (rim < -2e5 ? std::exp((rim + 2e5) / 2.6e6) : std::exp(-std::pow((rim + 2e5) / 5.5e5, 2))); }
inline double spotMaw(double rim, double h) { return std::exp(-std::abs(rim) / (rim > 0 ? 2.6e5 : 9e5)) * std::exp(-std::max(h - 8e4, 0.) / 5e4) * std::exp(-std::max(-h - 4e5, 0.) / 1.5e5); }
// Kierunek wiatru wokół Plamy (wschód, północ), przeciwnie do ruchu wskazówek zegara.
inline void spotFlow(double lat, double lon, double& east, double& north) { const double x = std::remainder(lon + 49, 360.) * std::cos(20.2 * 3.14159265358979 / 180) / 8.9, y = (lat + 20.2) / 5.4, u = -y / 5.4, v = x / 8.9, l = std::max(std::hypot(u, v), 1e-9); east = u / l; north = v / l; }
// Tempo zejścia: droga, na której ciśnienie rośnie e razy, w pół minuty. W gęstym gazie zwykły statek opadałby 60 m/s i do żaru leciałby kilka godzin,
// więc poniżej chmur pole ochronne rozsuwa gaz. To umowność gry; kilometry i ciśnienia na liczniku są prawdziwe.
inline double joveShield(double h) { const double t = std::clamp((-h - 60e3) / 90e3, 0., 1.); return t * t * (3 - 2 * t); }
inline double joveFall(double h) { const double a = std::max(-h, 1e3), way = a * .9 / std::log(joveAt(-a * 1.45).bar / joveAt(-a * .55).bar) / 30, r = std::max(71492e3 + h, 0.); return std::min(way, std::max(r / 20, .5)); } // przy samym środku pole wyhamowuje, żeby statek w nim zawisł
// Ciążenie wewnątrz: masa pod nogami dla politropy n = 1. Rośnie do ok. 34 m/s2, a w środku planety znika. r: ułamek promienia; wynik jako krotność ciążenia przy 1 barze.
inline double joveGravity(double r) { if (r >= 1) return 1 / (r * r); const double a = 3.14159265358979 * r; return r < 1e-3 ? 3.28987 * r : (std::sin(a) - a * std::cos(a)) / 3.14159265358979 / (r * r); }
// Do środka jest 71 tys. km: przy uczciwej fizyce spada się ponad pół godziny. Od 1400 km w głąb zegar statku przyspiesza (napis „czas x12”), a blisko środka zwalnia. up: lot w górę, przyspieszony już od 60 km.
inline double joveHaste(double h, bool up) { const auto ramp = [](double x, double a, double b) { const double t = std::clamp((x - a) / (b - a), 0., 1.); return t * t * (3 - 2 * t); }; const double d = -h / 1e3; return 1 + 11 * ramp(d, 1400, 6000) * ramp(71492 - d, up ? 50 : 1500, up ? 2000 : 14000) + (up ? 5 * ramp(d, 60, 150) * (1 - ramp(d, 1400, 6000)) : 0); }
// Od 1500 do 1900 km wizjer przechodzi z oka na czujniki: 0 oko, 1 pomiar.
inline double joveSensors(double h) { const double t = std::clamp((-h - 1.5e6) / 4e5, 0., 1.); return t * t * (3 - 2 * t); }
inline double joveProfile(double h) { return joveAt(h).density / 1.225; } // jak u innych planet: wielokrotność gęstości powietrza przy ziemskim morzu
