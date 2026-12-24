#pragma once
// Powietrze: gęstość na każdej wysokości i wynikające z niej rozpraszanie światła. Wszystko w metrach, kolory RGB.
#include "solar.hpp"
#include "saturn.hpp"
#include "ice.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <thread>
#include <vector>

struct Rgb { double r = 0, g = 0, b = 0; };
inline Rgb operator+(Rgb a, Rgb b) { return {a.r + b.r, a.g + b.g, a.b + b.b}; }
inline Rgb operator*(Rgb a, Rgb b) { return {a.r * b.r, a.g * b.g, a.b * b.b}; }
inline Rgb operator*(Rgb a, double s) { return {a.r * s, a.g * s, a.b * s}; }
inline Rgb operator/(Rgb a, Rgb b) { return {a.r / b.r, a.g / b.g, a.b / b.b}; }
inline Rgb exp(Rgb a) { return {std::exp(a.r), std::exp(a.g), std::exp(a.b)}; }

struct Atmosphere {
    double top;                // powyżej uznajemy próżnię
    double seaDensity;         // kg/m3
    double (*profile)(double); // gęstość względem poziomu morza
    Rgb rayleigh;              // rozpraszanie na cząsteczkach powietrza przy powierzchni, 1/m
    double haze, hazeAlbedo, hazeHeight; // pył i wilgoć: osłabianie 1/m, część rozpraszana, wysokość zaniku
    Rgb ozone; double ozoneHeight, ozoneWidth; bool deep = false; // deep: gaz sięga pod umowne zero

    double density(double h) const { return h >= top ? 0 : profile(deep ? h : std::max(h, 0.)); }
    double hazeAt(double h) const { return h >= top ? 0 : haze * std::exp(-std::max(h, 0.) / hazeHeight); }
    double ozoneAt(double h) const { return std::max(0., 1 - std::abs(h - ozoneHeight) / ozoneWidth); }
    Rgb scatter(double h) const { double m = hazeAt(h) * hazeAlbedo; return rayleigh * density(h) + Rgb{m, m, m}; }
    Rgb extinction(double h) const { double m = hazeAt(h); return rayleigh * density(h) + Rgb{m, m, m} + ozone * ozoneAt(h); }
    // Odległość, z której czarny przedmiot ginie w poświacie (kontrast 2%, wzór Koschmiedera).
    double visibility(double h) const { return 3.912 / std::max(extinction(h).g, 1e-12); }
};

// US Standard Atmosphere 1976: siedem warstw o stałym gradiencie temperatury do 86 km, wyżej zanik wykładniczy.
inline double usStandard1976(double z) {
    constexpr double G = 0.0341632, R0 = 6'356'766; // g*M/R w K/m
    constexpr std::array<double, 8> H{0, 11e3, 20e3, 32e3, 47e3, 51e3, 71e3, 84'852};
    constexpr std::array<double, 7> L{-.0065, 0, .001, .0028, 0, -.0028, -.002};
    const double zc = std::min(z, 86e3), h = R0 * zc / (R0 + zc);
    double T = 288.15, p = 1;
    for (size_t i = 0; i < L.size(); i++) {
        double d = std::min(h, H[i + 1]) - H[i];
        if (d <= 0) break;
        double T2 = T + L[i] * d;
        p *= L[i] == 0 ? std::exp(-G * d / T) : std::pow(T / T2, G / L[i]);
        T = T2;
    }
    return p * 288.15 / T * std::exp(-(z - zc) / 5500);
}
inline constexpr Atmosphere EARTH_AIR{100e3, 1.225, usStandard1976, {5.802e-6, 13.558e-6, 33.1e-6}, 6e-5, .93, 1200, {.650e-6, 1.881e-6, .085e-6}, 25e3, 15e3};

// Mars: 0,6% ziemskiego ciśnienia, a niebo robi pył. Drobiny pochłaniają błękit i rozpraszają czerwień na boki, więc w dzień niebo jest karmelowe,
// a zachód Słońca niebieski. Tę barwność niesie wyraz „rayleigh", szary pył wyraz „haze"; grubość optyczna przy gruncie razem ok. 0,3, jak w najczystsze dni według łazików, żeby było widać góry.
inline double marsProfile(double z) { return std::exp(-z / 11'100); }
inline constexpr Atmosphere MARS_AIR{99e3, .045, marsProfile, {19e-6, 10.8e-6, 4.6e-6}, 1.5e-5, .92, 11'100, {.1e-6, 1.1e-6, 3.0e-6}, 12e3, 14e3}; // wartości dla kuli odniesienia 9 km pod umownym zerem, stąd 2,25 raza większe

// Wenus: 65 kg/m3 przy gruncie, 53 razy więcej niż na Ziemi. Tytan: 5,3 kg/m3, a ciążenie jest siedem razy słabsze. Barwami zajmuje się veil.glsl; wysokości od kuli odniesienia.
inline double venusProfile(double z) { return 53 * std::exp(-std::max(z - 4000, 0.) / 15'900); }
inline double titanProfile(double z) { return 4.4 * std::exp(-std::max(z - 2500, 0.) / 20'000); }
inline constexpr Atmosphere VENUS_AIR{190e3, 65, venusProfile, {}, 0, .97, 24e3, {}, 1, 1};
inline constexpr Atmosphere TITAN_AIR{420e3, 5.3, titanProfile, {}, 0, .97, 24e3, {}, 1, 1};
inline constexpr Atmosphere URANUS_AIR{5e5, .418, uranusProfile, {}, 0, .97, 24e3, {}, 1, 1, true};
inline constexpr Atmosphere NEPTUNE_AIR{4e5, .441, neptuneProfile, {}, 0, .97, 24e3, {}, 1, 1, true};
inline constexpr Atmosphere SATURN_AIR{6e5, .1, saturnProfile, {}, 0, .97, 24e3, {}, 1, 1, true};
inline constexpr Atmosphere SUN_AIR{3e6, .1, sunProfile, {}, 0, .97, 24e3, {}, 1, 1, true};
inline constexpr Atmosphere JUPITER_AIR{300e3, .167, joveProfile, {2.1e-6, 4.3e-6, 10e-6}, 8e-6, .97, 24e3, {}, 1, 1, true};

// Tablice dla shadera, liczone raz na planetę (Bruneton 2008, wielokrotne rozpraszanie: Hillaire 2020).
struct AirTables {
    static constexpr int DN = 1024, TW = 256, TH = 64, MW = 64, MH = 32, EN = 128;
    using Pixels = std::vector<float>; // RGBA
    Pixels density, transmit, multi, sky;
    double R, Rt; const Atmosphere& air;

    AirTables(double radius, const Atmosphere& a) : R(radius), Rt(radius + a.top), air(a) {
        density.resize(DN * 4); transmit.resize(TW * TH * 4); multi.resize(MW * MH * 4); sky.resize(EN * 4);
        for (int i = 0; i < DN; i++) { // x = sqrt(h / top): gęściej przy ziemi
            double x = double(i) / (DN - 1), h = x * x * air.top * .9999999;
            put(density, i, {air.density(h), air.hazeAt(h) / air.haze, air.ozoneAt(h)});
        }
        const double H = std::sqrt(Rt * Rt - R * R);
        rows(TH, [&](int y) {
            double rho = H * y / (TH - 1), r = std::sqrt(rho * rho + R * R), lo = Rt - r, hi = rho + H;
            for (int x = 0; x < TW; x++) {
                double d = lo + (hi - lo) * x / (TW - 1), mu = d > 0 ? std::clamp((H * H - rho * rho - d * d) / (2 * r * d), -1., 1.) : 1;
                Rgb od; const int N = 200;
                for (int k = 0; k < N; k++) { double t = d * (k + .5) / N; od = od + air.extinction(std::sqrt(r * r + t * t + 2 * r * mu * t) - R) * (d / N); }
                put(transmit, y * TW + x, exp(od * -1));
            }
        });
        rows(MH, [&](int y) { for (int x = 0; x < MW; x++) put(multi, y * MW + x, multiple((y + .0) / (MH - 1) * air.top, 2. * x / (MW - 1) - 1)); });
        rows(EN, [&](int i) { put(sky, i, irradiance(2. * i / (EN - 1) - 1)); });
    }
    // Ile światła zostaje w drodze z wysokości h poza atmosferę; zero, gdy Słońce zasłania planeta.
    Rgb sun(double h, double mu) const {
        double r = R + h;
        if (h > air.top) { // z kosmosu: przejdź do górnej granicy powietrza
            double disc = Rt * Rt - r * r * (1 - mu * mu);
            if (mu >= 0 || disc <= 0) return {1, 1, 1};
            double t = -r * mu - std::sqrt(disc);
            mu = (r * mu + t) / Rt; r = Rt; h = air.top;
            double c = -std::sqrt(1 - R * R / (r * r));
            if (mu < c) return {};
            Rgb down = sun(0, 0); // promień styczny przechodzi całą drogę w dół i w górę
            double k = std::clamp((mu - c) / -c, 0., 1.);
            return Rgb{1, 1, 1} * k + down * down * (1 - k);
        }
        double c = -std::sqrt(std::max(0., 1 - R * R / (r * r))), vis = std::clamp((mu - c) / .01 + .5, 0., 1.);
        return vis > 0 ? lookup(h, std::max(mu, c)) * (vis * vis * (3 - 2 * vis)) : Rgb{};
    }

private:
    static void put(Pixels& p, int i, Rgb c) { p[i * 4] = float(c.r); p[i * 4 + 1] = float(c.g); p[i * 4 + 2] = float(c.b); p[i * 4 + 3] = 1; }
    template <class F> static void rows(int n, F f) {
        std::vector<std::thread> th; const int T = int(std::clamp(std::thread::hardware_concurrency() / 2, 1u, 12u));
        for (int t = 0; t < T; t++) th.emplace_back([=] { for (int i = t; i < n; i += T) f(i); });
        for (auto& t : th) t.join();
    }
    Rgb lookup(double h, double mu) const {
        const double r = R + h, H = std::sqrt(Rt * Rt - R * R), rho = std::sqrt(std::max(0., h * (h + 2 * R)));
        double d = -r * mu + std::sqrt(std::max(0., r * r * (mu * mu - 1) + Rt * Rt)), lo = Rt - r, hi = rho + H;
        double x = std::clamp((d - lo) / (hi - lo), 0., 1.) * (TW - 1), y = std::clamp(rho / H, 0., 1.) * (TH - 1);
        int i = std::min(int(x), TW - 2), j = std::min(int(y), TH - 2); double fx = x - i, fy = y - j;
        auto at = [&](int a, int b) { const float* p = &transmit[size_t(b * TW + a) * 4]; return Rgb{p[0], p[1], p[2]}; };
        return (at(i, j) * (1 - fx) + at(i + 1, j) * fx) * (1 - fy) + (at(i, j + 1) * (1 - fx) + at(i + 1, j + 1) * fx) * fy;
    }
    // Przejście wzdłuż promienia: visit(odcinek, przepuszczalność przed nim, wysokość, cosinus Słońca).
    struct Hit { bool ground; Rgb T; double mu; };
    template <class F> Hit march(double h, double x, double z, double sx, double sz, int N, F visit) const { // Słońce i promień; oś z w górę
        double r = R + h, b = r * z, dg = b * b - h * (h + 2 * R), len; bool ground = z < 0 && dg > 0;
        len = ground ? -b - std::sqrt(dg) : -b + std::sqrt(std::max(0., b * b - r * r + Rt * Rt));
        Rgb T{1, 1, 1}; double mu = 0;
        for (int k = 0; k < N; k++) {
            double a = double(k) / N, c = double(k + 1) / N, t0 = len * a * a, t1 = len * c * c, t = (t0 + t1) / 2, ds = t1 - t0;
            double px = x * t, pz = r + z * t, q = std::sqrt(r * r + t * t + 2 * b * t); mu = (px * sx + pz * sz) / q;
            double hp = std::max(0., q - R); Rgb e = air.extinction(hp), step = exp(e * -ds);
            visit(T * ((Rgb{1, 1, 1} + step * -1) / (e + Rgb{1e-12, 1e-12, 1e-12})), hp, mu);
            T = T * step;
        }
        return {ground, T, mu};
    }
    Rgb multiple(double h, double mus) const {
        Rgb L, F; const int A = 8, B = 8; double ss = std::sqrt(1 - mus * mus);
        for (int i = 0; i < A; i++) for (int j = 0; j < B; j++) {
            double z = 1 - 2 * (i + .5) / A, s = std::sqrt(1 - z * z), ph = std::numbers::pi * (j + .5) / B;
            auto hit = march(h, s, z, ss * std::cos(ph), mus, 24, [&](Rgb w, double hp, double mu) {
                Rgb sc = air.scatter(hp) * w; L = L + sc * sun(hp, mu) * (1 / (4 * std::numbers::pi)); F = F + sc; });
            if (hit.ground) L = L + hit.T * sun(0, hit.mu) * (std::max(hit.mu, 0.) * .3 / std::numbers::pi);
        }
        const double n = 1. / (A * B); L = L * n; F = F * n;
        return L / (Rgb{1, 1, 1} + F * -1);
    }
    Rgb irradiance(double mus) const { // światło całego nieba padające na poziomą ziemię
        Rgb E; const int A = 16, B = 16; double ss = std::sqrt(1 - mus * mus), g = .8;
        for (int i = 0; i < A; i++) for (int j = 0; j < B; j++) {
            double z = (i + .5) / A, s = std::sqrt(1 - z * z), ph = std::numbers::pi * (j + .5) / B, sx = ss * std::cos(ph), c = s * sx + z * mus;
            double pr = 3 / (16 * std::numbers::pi) * (1 + c * c), pm = 3 / (8 * std::numbers::pi) * (1 - g * g) * (1 + c * c) / ((2 + g * g) * std::pow(1 + g * g - 2 * g * c, 1.5));
            march(0, s, z, sx, mus, 32, [&](Rgb w, double hp, double mu) {
                double m = air.hazeAt(hp) * air.hazeAlbedo; Rgb ray = air.rayleigh * air.density(hp);
                double mx = std::clamp((mu + 1) / 2, 0., 1.) * (MW - 1), my = std::min(hp / air.top, 1.) * (MH - 1); const float* p = &multi[size_t(int(my + .5) * MW + int(mx + .5)) * 4];
                E = E + w * ((ray * pr + Rgb{m, m, m} * pm) * sun(hp, mu) + (ray + Rgb{m, m, m}) * Rgb{p[0], p[1], p[2]}) * (z * 2 * std::numbers::pi / (A * B)); });
        }
        return E;
    }
};
