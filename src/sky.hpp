#pragma once
// Kosmos widziany z planety: czas, położenie Słońca, obrót nieba i mapa gwiazd.
#include <ctime>
#include "world.hpp"

struct Sky {
    double days; // od 1 stycznia 2000, 12:00 UTC
    dvec3 blown, blown2; double ahead = 0; // ahead: o ile dni chmury Jowisza wyprzedzają zegar (film poklatkowy, patrz jump)
    // jak daleko wiatr zaniósł kłęby i większe układy od początku lotu

    // Upływ czasu. Wiatr wieje poziomo w miejscu kamery, z prędkością układów z weather.comp. Jeden stały kierunek dla całej
    // planety wiałby gdzieniegdzie pionowo i wzór chmur przewijałby się w miejscu, zamiast płynąć.
    void advance(double d, dvec3 pos) {
        days += d; const dvec3 up = normalize(pos); const dvec3 e = cross({0, 0, 1}, up); if (length(e) < 1e-6) return;
        const dvec3 east = normalize(e), north = cross(up, east); const double la = std::asin(std::clamp(up.z, -1., 1.)) * 180 / std::numbers::pi;
        auto bell = [](double x) { return std::exp(-x * x); };
        const double metres = (14 * bell((std::abs(la) - 45) / 16) - 7 * bell(la / 16)) * 111'195 * std::cos(radians(la)) * d;
        blown = blown - east * metres - north * (.5 * 86400 * d); blown2 = blown2 - east * (metres * .93) + north * (.3 * 86400 * d); // drobna różnica: kształty zmieniają się powoli
    }

    // Film poklatkowy znad Jowisza: zegar skacze o całe obroty planety, więc ona i oświetlenie stoją, a płyną tylko chmury. d: dni.
    static constexpr double JOVE_DAY = 360 / 870.536;
    void jump(double d) { ahead += d; while (ahead >= JOVE_DAY) ahead -= JOVE_DAY, days += JOVE_DAY; while (ahead <= -JOVE_DAY) ahead += JOVE_DAY, days -= JOVE_DAY; }
    static Sky at(std::time_t unix) { return {(double(unix) - 946'728'000.0) / 86400, {}, {}}; }
    static constexpr std::time_t START = 1'782'041'400; // 21 czerwca 2026, 11:30 UTC: dzień i w Warszawie, i w Nowym Jorku
    std::time_t unix() const { return std::time_t(std::llround(days * 86400 + 946'728'000.0)); }
    double angle() const { return radians(std::fmod(280.46062 + 360.98564737 * days, 360)); } // czas gwiazdowy w Greenwich
    // Układ nieba (oś x: punkt Barana, z: biegun północny) a układ obracającej się Ziemi.
    dvec3 toStars(dvec3 v) const { double c = std::cos(angle()), s = std::sin(angle()); return {v.x * c - v.y * s, v.x * s + v.y * c, v.z}; }
    dvec3 fromStars(dvec3 v) const { double c = std::cos(angle()), s = std::sin(angle()); return {v.x * c + v.y * s, -v.x * s + v.y * c, v.z}; }
    // Księżyc. Położenie: największe wyrazy teorii ELP2000 według Meeusa (rozdz. 47), błąd ok. 0,01 stopnia i kilkudziesięciu km.
    // Układ jak przy Słońcu: osie nieba, oś x ku punktowi Barana danej daty.
    static dvec3 tilt(double lon, double lat, double e) { const double x = std::cos(lat) * std::cos(lon), y = std::cos(lat) * std::sin(lon), z = std::sin(lat); return {x, y * std::cos(e) - z * std::sin(e), y * std::sin(e) + z * std::cos(e)}; }
    double slope() const { return radians(23.439 - 4e-7 * days); }
    static void moonOrbit(double days, double& lon, double& lat, double& dist) {
        struct L { signed char d, m, p, f; double l, r; }; struct B { signed char d, m, p, f; double b; };
        static constexpr L A[] = {{0, 0, 1, 0, 6288774, -20905355}, {2, 0, -1, 0, 1274027, -3699111}, {2, 0, 0, 0, 658314, -2955968}, {0, 0, 2, 0, 213618, -569925}, {0, 1, 0, 0, -185116, 48888}, {0, 0, 0, 2, -114332, -3149}, {2, 0, -2, 0, 58793, 246158}, {2, -1, -1, 0, 57066, -152138}, {2, 0, 1, 0, 53322, -170733}, {2, -1, 0, 0, 45758, -204586}, {0, 1, -1, 0, -40923, -129620}, {1, 0, 0, 0, -34720, 108743}, {0, 1, 1, 0, -30383, 104755}, {2, 0, 0, -2, 15327, 10321}, {0, 0, 1, 2, -12528, 0}, {0, 0, 1, -2, 10980, 79661}, {4, 0, -1, 0, 10675, -34782}, {0, 0, 3, 0, 10034, -23210}, {4, 0, -2, 0, 8548, -21636}, {2, 1, -1, 0, -7888, 24208}, {2, 1, 0, 0, -6766, 30824}, {1, 0, -1, 0, -5163, -8379}};
        static constexpr B C[] = {{0, 0, 0, 1, 5128122}, {0, 0, 1, 1, 280602}, {0, 0, 1, -1, 277693}, {2, 0, 0, -1, 173237}, {2, 0, -1, 1, 55413}, {2, 0, -1, -1, 46271}, {2, 0, 0, 1, 32573}, {0, 0, 2, 1, 17198}, {2, 0, 1, -1, 9266}, {0, 0, 2, -1, 8822}, {2, -1, 0, -1, 8216}, {2, 0, -2, -1, 4324}};
        const double T = days / 36525, W = radians(std::fmod(218.3164477 + 481267.88123421 * T, 360)), D = radians(std::fmod(297.8501921 + 445267.1114034 * T, 360)), M = radians(std::fmod(357.5291092 + 35999.0502909 * T, 360)), P = radians(std::fmod(134.9633964 + 477198.8675055 * T, 360)), F = radians(std::fmod(93.2720950 + 483202.0175233 * T, 360)), E = 1 - .002516 * T;
        double l = 0, r = 0, b = 0; for (auto& a : A) { const double x = a.d * D + a.m * M + a.p * P + a.f * F, k = a.m ? E : 1; l += a.l * k * std::sin(x); r += a.r * k * std::cos(x); } for (auto& a : C) b += a.b * (a.m ? E : 1) * std::sin(a.d * D + a.m * M + a.p * P + a.f * F);
        lon = W + radians(l * 1e-6); lat = radians(b * 1e-6); dist = 385'000'560 + r;
    }
    static inline bool (*moonPath)(double days, dvec3& at) = nullptr; // scenariusz może podmienić tor Księżyca; false: zwykła orbita
    dvec3 moonStars() const { if (dvec3 p; moonPath && moonPath(days, p)) return p; return moonOrbitStars(); }
    dvec3 moonOrbitStars() const { double l, b, r; moonOrbit(days, l, b, r); return tilt(l, b, slope()) * r; } // od środka Ziemi, m
    dvec3 sunStars() const { const double g = radians(357.528 + .9856003 * days), l = radians(280.460 + .9856474 * days) + radians(1.915) * std::sin(g) + radians(.020) * std::sin(2 * g); return tilt(l, 0, slope()) * (149'597'870'700. * (1.00014 - .01671 * std::cos(g) - .00014 * std::cos(2 * g))); }
    // Osie Księżyca (x: ku środkowi tarczy, z: biegun północny) w układzie nieba: wzory IAU 2009 z libracją, przeniesione z epoki 2000 na bieżącą.
    void moonAxes(dvec3 (&ax)[3]) const {
        const double d = days, T = d / 36525; auto E = [&](double a, double b) { return radians(std::fmod(a + b * d, 360)); };
        const double e1 = E(125.045, -.0529921), e2 = E(250.089, -.1059842), e3 = E(260.008, 13.0120009), e4 = E(176.625, 13.3407154), e5 = E(357.529, .9856003), e6 = E(311.589, 26.4057084), e7 = E(134.963, 13.0649930), e8 = E(276.617, .3287146), e9 = E(34.226, 1.7484877), e10 = E(15.134, -.1589763), e11 = E(119.743, .0036096), e12 = E(239.961, .1643573), e13 = E(25.053, 12.9590088);
        using std::sin; using std::cos;
        const double ra = radians(269.9949 + .0031 * T - 3.8787 * sin(e1) - .1204 * sin(e2) + .0700 * sin(e3) - .0172 * sin(e4) + .0072 * sin(e6) - .0052 * sin(e10) + .0043 * sin(e13)), de = radians(66.5392 + .0130 * T + 1.5419 * cos(e1) + .0239 * cos(e2) - .0278 * cos(e3) + .0068 * cos(e4) - .0029 * cos(e6) + .0009 * cos(e7) + .0008 * cos(e10) - .0009 * cos(e13));
        const double w = radians(std::fmod(38.3213 + 13.17635815 * d - 1.4e-12 * d * d + 3.5610 * sin(e1) + .1208 * sin(e2) - .0642 * sin(e3) + .0158 * sin(e4) + .0252 * sin(e5) - .0066 * sin(e6) - .0047 * sin(e7) - .0046 * sin(e8) + .0028 * sin(e9) + .0052 * sin(e10) + .0040 * sin(e11) + .0019 * sin(e12) - .0044 * sin(e13), 360));
        const dvec3 z{cos(de) * cos(ra), cos(de) * sin(ra), sin(de)}, node{-sin(ra), cos(ra), 0}, side = cross(z, node); ax[0] = node * cos(w) + side * sin(w); ax[1] = cross(z, ax[0]); ax[2] = z;
        const double p = radians(1.396971 * T), o = slope(); for (auto& a : ax) { const double y = a.y * cos(o) + a.z * sin(o), h = -a.y * sin(o) + a.z * cos(o), x2 = a.x * cos(p) - y * sin(p), y2 = a.x * sin(p) + y * cos(p); a = {x2, y2 * cos(o) - h * sin(o), y2 * sin(o) + h * cos(o)}; }
    }
    dvec3 ofDate(dvec3 a) const { const double p = radians(1.396971 * days / 36525), o = slope(), y = a.y * std::cos(o) + a.z * std::sin(o), h = -a.y * std::sin(o) + a.z * std::cos(o), x2 = a.x * std::cos(p) - y * std::sin(p), y2 = a.x * std::sin(p) + y * std::cos(p); return {x2, y2 * std::cos(o) - h * std::sin(o), y2 * std::sin(o) + h * std::cos(o)}; } // z osi epoki 2000 do bieżących
    // Elementy orbity według JPL (Standish), dokładność ok. minuty kątowej: a, e, I, L, długość peryhelium, węzeł i ich zmiany na stulecie. Wynik od środka Ziemi, m.
    struct Orbit { double a, da, e, de, i, di, l, dl, p, dp, n, dn; };
    dvec3 orbit(const Orbit& o) const {
        const double T = days / 36525, a = o.a + o.da * T, e = o.e + o.de * T, I = radians(o.i + o.di * T), L = o.l + o.dl * T, P = o.p + o.dp * T, N = radians(o.n + o.dn * T);
        const double M = radians(std::remainder(L - P, 360.)), w = radians(P) - N; double E = M; for (int k = 0; k < 12; k++) E -= (E - e * std::sin(E) - M) / (1 - e * std::cos(E)); const double x = a * (std::cos(E) - e), y = a * std::sqrt(1 - e * e) * std::sin(E), c = std::cos(w), s = std::sin(w), X = x * c - y * s, Y = x * s + y * c;
        const double lx = X * std::cos(N) - Y * std::cos(I) * std::sin(N), ly = X * std::sin(N) + Y * std::cos(I) * std::cos(N), lz = Y * std::sin(I), t = radians(23.43928); return ofDate(dvec3{lx, ly * std::cos(t) - lz * std::sin(t), ly * std::sin(t) + lz * std::cos(t)} * 149'597'870'700.) + sunStars();
    }
    dvec3 marsStars() const { return orbit({1.52371034, .00001847, .09339410, .00007882, 1.84969142, -.00813131, -4.55343205, 19140.30268499, -23.94362959, .44441088, 49.55953891, -.29257343}); }
    dvec3 jupiterStars() const { return orbit({5.20288700, -.00011607, .04838624, -.00013253, 1.30439695, -.00183714, 34.39644051, 3034.74612775, 14.72847983, .21252668, 100.47390909, .20469106}); }
    dvec3 saturnStars() const { return orbit({9.53667594, -.00125060, .05386179, -.00050991, 2.48599187, .00193609, 49.95424423, 1222.49362201, 92.59887831, -.41897216, 113.66242448, -.28867794}); }
    dvec3 mercuryStars() const { return orbit({.38709927, .00000037, .20563593, .00001906, 7.00497902, -.00594749, 252.25032350, 149472.67411175, 77.45779628, .16047689, 48.33076593, -.12534081}); }
    dvec3 venusStars() const { return orbit({.72333566, .00000390, .00677672, -.00004107, 3.39467605, -.00078890, 181.97909950, 58517.81538729, 131.60246718, .00268329, 76.67984255, -.27769418}); }
    dvec3 uranusStars() const { return orbit({19.18916464, -.00196176, .04725744, -.00004397, .77263783, -.00242939, 313.23810451, 428.48202785, 170.95427630, .40805281, 74.01692503, .04240589}); }
    dvec3 neptuneStars() const { return orbit({30.06992276, .00026291, .00859048, .00005105, 1.77004347, .00035372, -55.12002969, 218.45945325, 44.96476227, -.32241464, 131.78422574, -.00508664}); }
    dvec3 ceresStars() const { return orbit({2.76818858, 0, .08027291, 0, 10.58026040, 0, 120.33866099 - 9900 * .213952992504, 36525 * .213952992504, 152.99984948, 0, 80.22870847, 0}); } // dopasowane do efemeryd JPL z lat 2026-2028; Jowisz zaburza tę orbitę, więc dalej w czasie będzie się rozjeżdżać
    dvec3 plutoStars() const { return orbit({39.48211675, -.00031596, .24882730, .00005170, 17.14001206, .00004818, 238.92903833, 145.20780515, 224.06891629, -.04062942, 110.30393684, -.01183482}); }
    // Pluton i Charon krążą wokół wspólnego środka masy, który leży nad powierzchnią Plutona, i pokazują sobie zawsze te same strony: orbita to okrąg o promieniu 19 596 km.
    dvec3 charonStars() const { dvec3 ax[3]; axes(PLUTO, ax); const double a = radians(1.51); return plutoStars() + (ax[0] * std::cos(a) + ax[1] * std::sin(a)) * 19'596e3; } // 1,51 stopnia: o tyle umowny południk zerowy mija się z efemerydami JPL z lat 2026-2027
    static void poleAxes(double ra, double de, double w, dvec3 (&ax)[3]) { const dvec3 z{std::cos(de) * std::cos(ra), std::cos(de) * std::sin(ra), std::sin(de)}, node{-std::sin(ra), std::cos(ra), 0}, side = cross(z, node); ax[0] = node * std::cos(w) + side * std::sin(w); ax[1] = cross(z, ax[0]); ax[2] = z; }
    // Obrót według IAU 2015: rektascensja i deklinacja bieguna ze zmianą na stulecie, południk zerowy i obrót na dobę, w stopniach.
    struct Spin { int id; double ra, dra, de, dde, w, dw; };
    static constexpr Spin SPINS[] = {{9, 40.589, -.036, 83.537, -.004, 38.90, 810.7939024}, {10, 318.16, -3.949, 75.03, -1.143, 355.2, 4.5379572}, {11, 132.993, 0, -6.163, 0, 302.695, 56.3625225}, {12, 132.993, 0, -6.163, 0, 122.695, 56.3625225},
        {13, 281.0103, -.0328, 61.4155, -.0049, 329.5988, 6.1385108}, {14, 291.418, 0, 66.764, 0, 170.650, 952.1532}, {15, 40.66, -.036, 83.52, -.004, 6.32, 262.7318996},
        {16, 272.76, 0, 67.16, 0, 160.20, -1.4813688}, {17, 39.4827, 0, 83.4279, 0, 186.5855, 22.5769768}, {18, 257.311, 0, -15.175, 0, 203.81, -501.1600928}};
    // Księżyce zwrócone do planety zawsze jedną stroną. Orbita jest lekko eliptyczna, więc planeta kołysze się na ich niebie: długość jej środka to off + amp * sin(faza). Dopasowane do efemeryd JPL Horizons z lat 2026-2027.
    struct Tide { int id; double off, amp, phase, rate, r, e, phase2, tilt, node; }; // tilt, node: nachylenie orbity do równika księżyca i jego faza
    static constexpr Tide TIDES[] = {{10, -2.69334, -3.30301, 25.97, 4.5379572, 3'562'334e3, -.0287983, 25.97, 0, 0}, {15, -4.5075, -.533, 98.513, 262.7318996, 238'037e3, .00464, 278.456, 0, 0}, {17, 2.0704, 3.291, 149.3383, 22.5769768, 1'222'366e3, .0287, 149.341, .35337, 140.913}, {20, 2.745, 0, 0, 0, 354'759e3, 0, 0, 0, 0}};
    dvec3 tideStars(const Planet& e) const { for (auto& q : TIDES) if (q.id == e.id) { dvec3 ax[3]; axes(e, ax); const auto at = [&](double p) { return radians(std::fmod(p + q.rate * days, 360)); }; const double a = radians(q.off + q.amp * std::sin(at(q.phase))); return place(hostOf(e)) - (ax[0] * std::cos(a) + ax[1] * std::sin(a)) * (q.r * (1 - q.e * std::cos(at(q.phase2)))) + ax[2] * (q.r * radians(q.tilt) * std::sin(at(q.node))); } return {}; }
    void axes(const Planet& e, dvec3 (&ax)[3]) const {
        if (e.id == 0) { ax[0] = toStars(dvec3{1, 0, 0}); ax[1] = toStars(dvec3{0, 1, 0}); ax[2] = {0, 0, 1}; } else if (e.id == 1) moonAxes(ax);
        else if (e.id == 3) { const double T = days / 36525; poleAxes(radians(268.056595 - .006499 * T), radians(64.495303 + .002413 * T), radians(std::fmod(284.95 + 870.536 * days, 360)), ax); for (auto& a : ax) a = ofDate(a); } // System III: obrót pola magnetycznego, 9 h 55 min
        else if (e.star()) { poleAxes(radians(286.13), radians(63.87), radians(std::fmod(84.176 + 14.1844 * days, 360)), ax); for (auto& a : ax) a = ofDate(a); } // IAU: obrót na szerokości plam, ok. 25 dni
        else if (e.id >= 19) { // Neptun i Tryton: orbita Trytona jest nachylona i biegnie pod prąd, więc oba bieguny zataczają koła co 688 lat
            const double T = days / 36525, N = radians((e.id == 19 ? 357.85 : 177.85) + 52.316 * T); const auto s = [&](int k) { return std::sin(k * N); }; const auto c = [&](int k) { return std::cos(k * N); };
            if (e.id == 19) poleAxes(radians(299.36 + .70 * s(1)), radians(43.46 - .51 * c(1)), radians(std::fmod(249.978 + 541.1397757 * days, 360) - .48 * s(1)), ax);
            else poleAxes(radians(299.36 - 32.35 * s(1) - 6.28 * s(2) - 2.08 * s(3) - .74 * s(4) - .28 * s(5) - .11 * s(6)), radians(41.17 + 22.55 * c(1) + 2.10 * c(2) + .55 * c(3) + .16 * c(4) + .05 * c(5)), radians(std::fmod(296.53 - 61.2572637 * days, 360) + 22.25 * s(1) + 6.73 * s(2) + 2.05 * s(3) + .74 * s(4) + .28 * s(5) + .11 * s(6)), ax);
            for (auto& a : ax) a = ofDate(a); }
        else if (e.id >= 9) { const double T = days / 36525; for (auto& q : SPINS) if (q.id == e.id) poleAxes(radians(q.ra + q.dra * T), radians(q.de + q.dde * T), radians(std::fmod(q.w + q.dw * days, 360)), ax); for (auto& a : ax) a = ofDate(a); }
        else if (e.id >= 4) jovianAxes(e.id, ax);
        else { const double T = days / 36525; poleAxes(radians(317.68143 - .1061 * T), radians(52.88650 - .0609 * T), radians(std::fmod(176.630 + 350.89198226 * days, 360)), ax); for (auto& a : ax) a = ofDate(a); } // IAU 2000
    }
    // Księżyce Galileusza są zwrócone do Jowisza zawsze tą samą stroną, więc z obrotu (wzory IAU) wynika też położenie: Jowisz leży na osi x księżyca. Orbity to okręgi, błąd do ok. 1 stopnia.
    static constexpr double ORBITS[4]{421'800e3, 671'100e3, 1'070'400e3, 1'882'700e3}; // Io, Europa, Ganimedes, Kallisto
    void jovianAxes(int id, dvec3 (&ax)[3]) const {
        static constexpr double A[4][6]{{268.05, -.009, 64.50, .003, 200.39, 203.4889538}, {268.08, -.009, 64.51, .003, 36.022, 101.3747235}, {268.20, -.009, 64.57, .003, 44.064, 50.3176081}, {268.72, -.009, 64.83, .003, 259.51, 21.5710715}}; // biegun, obrót: stopnie i zmiany na stulecie albo dobę
        const double T = days / 36525; const auto& a = A[id - 4]; poleAxes(radians(a[0] + a[1] * T), radians(a[2] + a[3] * T), radians(std::fmod(a[4] + a[5] * days, 360)), ax); for (auto& v : ax) v = ofDate(v); }
    // Południk zerowy wyznaczają kratery, a orbity są lekko eliptyczne i nawzajem się zaburzają, więc Jowisz leży do 2,4 stopnia od osi x. Długości według Meeusa, rozdz. 44.
    dvec3 jovianStars(int id) const {
        dvec3 ax[3]; jovianAxes(id, ax); const double t = days + 8544.5, l1 = radians(std::fmod(106.07719 + 203.488955790 * t, 360)), l2 = radians(std::fmod(175.73161 + 101.374724735 * t, 360)), l3 = radians(std::fmod(120.55883 + 50.317609207 * t, 360)), l4 = radians(std::fmod(84.44459 + 21.571071177 * t, 360)), p3 = radians(188.1840 + .00712734 * t), p4 = radians(335.2868 + .00184 * t);
        const double off = id == 4 ? -.478 + .47259 * std::sin(2 * (l1 - l2)) : id == 5 ? -1.530 + 1.06476 * std::sin(2 * (l2 - l3)) : id == 6 ? -2.377 + .16490 * std::sin(l3 - p3) + .09081 * std::sin(l3 - l4) - .06907 * std::sin(l2 - l3) : .799 + .84287 * std::sin(l4 - p4), a = radians(off);
        return jupiterStars() - (ax[0] * std::cos(a) + ax[1] * std::sin(a)) * ORBITS[id - 4]; }
    dvec3 place(const Planet& e) const { if (e.id == 9) return saturnStars(); if (e.id == 11) return plutoStars(); if (e.id == 12) return charonStars(); if (e.id == 13) return mercuryStars(); if (e.id == 14) return ceresStars(); if (e.id == 16) return venusStars(); if (e.id == 18) return uranusStars(); if (e.id == 19) return neptuneStars(); if (e.id >= 10) return tideStars(e); return e.id == 0 ? dvec3{} : e.id == 1 ? moonStars() : e.id == 2 ? marsStars() : e.id == 3 ? jupiterStars() : e.star() ? sunStars() : jovianStars(e.id); } // środek ciała w osiach nieba, od środka Ziemi
    // To samo dla dowolnego świata: wektor z jego osi do osi nieba i z powrotem, kierunek Słońca, położenie jednego świata względem drugiego.
    dvec3 toStars(dvec3 v, const Planet& e) const { dvec3 a[3]; axes(e, a); return a[0] * v.x + a[1] * v.y + a[2] * v.z; }
    dvec3 fromStars(dvec3 v, const Planet& e) const { dvec3 a[3]; axes(e, a); return {dot(v, a[0]), dot(v, a[1]), dot(v, a[2])}; }
    dvec3 sun(const Planet& e) const { if (e.star()) return {0, 0, 1}; return normalize(fromStars(sunStars() - place(e), e)); }
    dvec3 other(const Planet& e, const Planet& o) const { return fromStars(place(o) - place(e), e); } // środek ciała o w osiach ciała e
    // Punkt przy przejściu z układu jednego ciała do drugiego.
    dvec3 carry(dvec3 p, const Planet& from, const Planet& to) const { return fromStars(toStars(p, from) + (place(from) - place(to)), to); }
    dvec3 sun() const { // kierunek z Ziemi, dokładność ok. 0,01 stopnia
        double g = radians(357.528 + .9856003 * days), l = radians(280.460 + .9856474 * days) + radians(1.915) * std::sin(g) + radians(.020) * std::sin(2 * g), e = radians(23.439 - 4e-7 * days);
        return fromStars({std::cos(l), std::cos(e) * std::sin(l), std::sin(e) * std::sin(l)});
    }
};
