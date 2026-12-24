#pragma once
// Słońce od korony po środek. Wnętrze według standardowego modelu Słońca (wartości przybliżone, zgodne z BP2000/BS2005 do ok. 10%), atmosfera według modeli VAL/FAL w zaokrągleniu.
// Wszystkie wysokości w metrach nad fotosferą, ujemne w głębi.
#include "jupiter.hpp"
inline constexpr double SUN_R = 695'700e3;
struct SunRow { double r, bar, kelvin, density; }; // r: ułamek promienia; bar; K; kg/m3
inline constexpr std::array<SunRow, 25> SUN_IN{{{0, 2.34e11, 1.57e7, 1.53e5}, {.05, 2.07e11, 1.49e7, 1.27e5}, {.1, 1.35e11, 1.31e7, 8.8e4}, {.15, 7.9e10, 1.12e7, 5.8e4}, {.2, 4.4e10, 9.4e6, 3.55e4}, {.25, 2.3e10, 8.0e6, 2.02e4}, {.3, 1.11e10, 6.8e6, 1.2e4}, {.4, 2.7e9, 5.1e6, 3.9e3}, {.5, 7e8, 3.9e6, 1.32e3}, {.6, 2.1e8, 3.1e6, 500}, {.713, 5.6e7, 2.2e6, 187},
    {.8, 1.75e7, 1.38e6, 93}, {.85, 8.2e6, 9.7e5, 57}, {.9, 2.3e6, 6.1e5, 27}, {.95, 3.6e5, 2.9e5, 8.9}, {.98, 3.2e4, 1.13e5, 2.05}, {.99, 5.4e3, 5.6e4, .66}, {.995, 760, 3.2e4, .19}, {.998, 60, 1.9e4, .026}, {.999, 9.5, 1.4e4, 6e-3}, {.9995, 1.7, 1.15e4, 1.4e-3}, {.9998, .35, 9200, 4.4e-4}, {.99995, .17, 7000, 2.9e-4}, {1, .12, 5772, 2e-4}, {1.0007, .0011, 4400, 4e-6}}};
struct SunHigh { double h, kelvin, density; };
inline constexpr std::array<SunHigh, 7> SUN_OUT{{{5e5, 4400, 4e-6}, {1.2e6, 6700, 5e-8}, {2.1e6, 1.2e4, 2e-10}, {2.4e6, 4e5, 6e-12}, {1e7, 1.1e6, 1.5e-12}, {1.5e8, 1.6e6, 2e-13}, {7e9, 6e5, 2e-17}}};
inline GasPoint sunAt(double h) {
    if (h > 5e5) { size_t i = 1; while (i + 1 < SUN_OUT.size() && SUN_OUT[i].h < h) i++; const auto &a = SUN_OUT[i - 1], &b = SUN_OUT[i]; const double t = std::clamp(std::log(h / a.h) / std::log(b.h / a.h), 0., 1.), k = std::exp(std::log(a.kelvin) * (1 - t) + std::log(b.kelvin) * t), d = std::exp(std::log(a.density) * (1 - t) + std::log(b.density) * t); return {-h / 1e3, d * k * 1.376e4 / 1e5, k, d}; }
    const double r = std::clamp(1 + h / SUN_R, 0., 1.0007); size_t i = 1; while (i + 1 < SUN_IN.size() && SUN_IN[i].r < r) i++; const auto &a = SUN_IN[i - 1], &b = SUN_IN[i]; const double t = (r - a.r) / (b.r - a.r); auto mix = [&](double x, double y) { return std::exp(std::log(x) * (1 - t) + std::log(y) * t); }; return {-h / 1e3, mix(a.bar, b.bar), mix(a.kelvin, b.kelvin), mix(a.density, b.density)};
}
// Ciążenie jako krotność powierzchniowego: masa pod nogami z tej samej tabeli. Najsilniejsze jest w ok. 1/5 promienia, w środku znika.
inline double sunGravity(double r) {
    static const std::array<double, 257> mass = [] { std::array<double, 257> m{}; const int K = 16; double s = 0; for (int i = 1; i <= 256; i++) { for (int k = 0; k < K; k++) { const double x = (i - 1 + (k + .5) / K) / 256; s += x * x * sunAt((x - 1) * SUN_R).density; } m[size_t(i)] = s; } for (auto& v : m) v /= s; return m; }();
    if (r >= 1) return 1 / (r * r); if (r < .02) return r * sunAt(-SUN_R).density / 1410.; const double x = r * 256; const size_t i = std::min(size_t(x), size_t(255)); return (mass[i] + (mass[i + 1] - mass[i]) * (x - double(i))) / (r * r);
}
// Zejście. Plazmy nie da się minąć żadnym kadłubem, więc statek chroni pole, a tempo jest umowne: do środka ok. 6 minut. Licznik pokazuje prędkość statku, resztę robi przyspieszony czas.
inline double sunShield(double h) { const double t = std::clamp((9e6 - h) / 5e6, 0., 1.); return t * t * (3 - 2 * t); }
inline double sunPace(double h) { const double d = std::max(-h, 0.) / 1e6, r = std::max(SUN_R + h, 0.); if (h > 0) return .06e6 + .06 * h; return std::min(std::min(.06 + .03 * d, .5 + .012 * d) * 1e6, std::max(r / 7, .5)); } // m/s na zegarze gracza
inline double sunFall(double h) { return std::min(sunPace(h), h > 0 ? 6e5 : 3e5); }
inline double sunHaste(double h) { return h > 0 ? 1. : sunPace(h) / sunFall(h); }
inline double sunProfile(double h) { return sunAt(h).density / 1.225; }
// Plamy: szerokość, długość (stopnie), promień cienia w tysiącach km. Ta sama lista co SPOTS w sun.glsl; największa grupa jest wielkości rekordowej grupy z 1947 roku.
struct SunSpot { double lat, lon, size; };
inline constexpr std::array<SunSpot, 9> SUN_SPOTS{{{14, 20, 24}, {12, 27.5, 13}, {-19, -38, 15}, {-17, -33, 8}, {23, 78, 10}, {-11, 118, 17}, {17, 171, 12}, {-24, -128, 14}, {9, -84, 9}}};
