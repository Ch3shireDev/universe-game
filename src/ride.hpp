#pragma once
// Lot z masą: na maszynę działają tylko ciąg, opór powietrza i ciążenie. Nic nie ogranicza prędkości wprost: robi to powietrze,
// a przy barierze dźwięku opór rośnie ponad trzy razy. Bez ciągu w górę spada się naprawdę.
// Sam Flight zostaje bez zmian i służy do szybkiego podglądu (klawisz G), testów i odtwarzania nagrań.
#include "flight.hpp"
#include "jupiter.hpp"

struct Ride {
    static constexpr double THRUST = 22, BURN = 38;           // ciąg i dopalacz, m/s2
    static constexpr double SLICK = 2.75e-4, LOOSE = 3.24e-3;  // opór maszyny lecącej dziobem naprzód i spadającej bezwładnie (jak skoczek: 55 m/s przy ziemi)
    static constexpr double WALK = 5.5, RUN = 12;
    dvec3 vel; bool grounded = false, hover = false;            // hover: silnik sam równoważy ciążenie i zatrzymuje w miejscu (klawisz F)
    double push = 0, press = 0, heat = 0, mach = 0, air = 0, buffet = 0, hit = 0; // -1..1 hamowanie i ciąg; 0..1 napór, żar; liczba Macha; gęstość względem morza; 0..1 trzęsienie przy barierze; prędkość uderzenia w tej klatce
    double nose = 0, wing = 0, spool = 0;                     // 0..1: na ile maszyna ustawiła się do lotu z ciągiem; to samo tylko dla lotu naprzód; rozkręcenie silnika

    double haste = 1; // ile razy szybciej płynie czas statku w głębi Jowisza
    double beyond = 1e30;                                     // odległość do powierzchni drugiego ciała: blisko Księżyca nie wolno lecieć jak w pustce
    void stop() { const bool h = hover; const double b = beyond; *this = {}; hover = h; beyond = b; }
    // W wodorze Jowisza dźwięk biegnie ok. 950 m/s, stąd mnożnik 2,8 w step i feel.
    static double sound(double alt) { return alt < 11e3 ? 340 - 45 * alt / 11e3 : 295; }
    static double wall(double m) { const double x = std::clamp((m - .80) / .25, 0., 1.), up = x * x * (3 - 2 * x); return m < 1.05 ? 1 + 2.2 * up : 1 + 2.2 / (1 + (m - 1.05) * 1.2); } // opór falowy: ściana tuż przed Mach 1, za nią lżej
    static double thin(double rho) { return std::clamp(1 - rho / .004, 0., 1.); }
    static double engine(double v, double alt, bool burn) { return (burn ? BURN : THRUST) + std::clamp((alt - 1e6) / 3e6, 0., 1.) * v / (burn ? 14 : 25); } // dopiero daleko od planety ciąg rośnie z prędkością: bliżej wyrzucałby na zawsze, zamiast dać spaść
    static double most(double h) { return 900 + .10 * std::max(h, 0.); }

    // throttle: przepustnica z kółka myszy 0..1, burn: dopalacz.
    void step(Flight& f, const Planet& e, const FlightInput& in, double dt, double throttle, bool burn) {
        f.step(e, {.yaw = in.yaw, .pitch = in.pitch}, dt); hit = 0;
        const double alt = e.gas() ? e.column(f.pos) : std::max(e.altitude(f.pos), 0.), clear = std::min(e.clearance(f.pos), beyond); air = e.air ? e.air->density(alt) : 0;
        const dvec3 up = f.up(), flat = f.heading, side = f.right(), look = f.forward(); const double before = length(vel); haste = e.gas() ? gasHaste(e, alt, dot(vel, up) > 50) : 1; const double calm = dt; dt *= haste;
        if (clear > Flight::EYE + .6 || in.up > .05) grounded = false;
        if (grounded) {   // po ziemi się chodzi; startuje się Spacją, żeby spojrzenie w górę nie wystrzeliło spacerowicza
            const dvec3 want = flat * in.forward + side * in.right; const double k = 1 - std::exp(-dt / (before > 15 ? .8 : .15)); vel = vel - up * dot(vel, up); vel = vel + (want * ((burn ? RUN : WALK) * throttle / std::max(length(want), 1.)) - vel) * k;
            f.pos = f.pos + vel * dt; const double g = e.ground(f.pos); if (e.altitude(f.pos) - g < Flight::EYE + .6) f.pos = f.up() * (e.level(f.pos) + g + Flight::EYE); else grounded = false;
            nose = wing = spool = 0; f.step(e, {}, dt); feel(e, f, 0, dt); return;
        }
        // Przy środku Jowisza nie ma „góry”, więc Spacja pcha ku górze kadru.
        const dvec3 lift = f.free > .5 ? cross(side, look) : up; dvec3 want = f.forward() * in.forward + side * in.right + lift * in.up; double gas = std::min(length(want), 1.); if (length(want) > 1) want = normalize(want);
        spool += (gas - spool) * (1 - std::exp(-dt / (gas > spool ? .9 : .35))); nose += (gas - nose) * (1 - std::exp(-dt / 1.5)); wing += (std::max(in.forward, 0.) * gas - wing) * (1 - std::exp(-dt / 1.5));
        const double r = length(f.pos), g = e.pull(r) * (1 - ringNear(e, f.pos)), force = (engine(before, alt, burn) + (e.star() ? std::max(g - 20, 0.) : e.gas() && alt < 0 ? std::max(g - e.gravity, 0.) : 0)) * throttle; // w głębi silnik nadąża za rosnącym ciążeniem
        dvec3 pull = want * (gas > 1e-6 ? force * spool / std::max(gas, .3) * std::min(gas / .3, 1.) : 0);
        if (before > most(clear) && before > 1) { const dvec3 d = vel * (1 / before); const double more = dot(pull, d); if (more > 0) pull = pull - d * more; }
        dvec3 acc = pull - up * g; const double own = before > 1 ? dot(pull, vel) / before : length(pull);
        if (hover) { const double hold = std::min(force + g, e.star() ? 1e4 : 60.); dvec3 fix = up * g; if (gas < .05) { dvec3 b = vel * -1.2; if (length(b) > hold) b = normalize(b) * hold; fix = fix + b; } acc = acc + fix; }
        vel = vel + acc * dt;
        if (air < 1e-9 && clear > 1e5 && length(vel) > most(clear)) vel = vel * (1 - (1 - most(clear) / length(vel)) * (1 - std::exp(-dt * 1.5))); // silnik hamuje sam, gdy zbliżamy się do celu szybciej, niż da się potem wyhamować
        if (const double field = e.star() ? gasShield(e, alt) : 0; field > 0) { // przy Słońcu ciąg i opór nic by nie znaczyły: statek niesie pole, które samo dobiera tempo opadania
            const double pace = gasFall(e, alt); const dvec3 way = (gas > .02 ? want * 1.3 : hover ? dvec3{} : up * -1.) * pace; vel = vel + (way - vel) * ((1 - std::exp(-calm / 1.1)) * field); f.pos = f.pos + vel * dt; if (length(f.pos) < 1) f.pos = {1, 0, 0};
            f.heading = normalize(f.heading - f.up() * dot(f.heading, f.up())); f.hold(look, side); feel(e, f, own, calm); return; }
        // Opór liczony tak, żeby nawet przy uderzeniu w atmosferę z prędkością kosmiczną rachunek był stabilny.
        double v = length(vel); mach = air > 1e-7 ? v / (sound(alt) * (e.gas() ? 2.8 : 1)) : 0; double thick = air * wall(mach);
        if (const double field = e.gas() ? gasShield(e, alt) : 0; field > 0) { const double pace = gasFall(e, alt); thick = std::exp(std::log(thick) * (1 - field) + std::log(e.gravity / (LOOSE * pace * pace)) * field); }
        const double k = (LOOSE + (SLICK - LOOSE) * (e.gas() && alt < -6e4 ? 0 : nose)) * thick, slow = 1 / (1 + k * v * dt); const double drag = v * (1 - slow) / dt; vel = vel * slow;
        // Dziób ustawia się z wiatrem: w powietrzu tor skręca za wzrokiem, a kadłub daje trochę siły nośnej.
        if (wing > .01 && v > 1) { const dvec3 d = f.forward(), across = vel - d * dot(vel, d); vel = vel - across * (1 - std::exp(-dt * .0032 * air * v * wing)); }
        f.pos = f.pos + vel * dt; const double ground = e.ground(f.pos);
        if (e.gas()) { if (length(f.pos) < 1) f.pos = {1, 0, 0}; } else if (e.altitude(f.pos) < ground + Flight::EYE) {   // ziemia: im prędzej się w nią wpadnie, tym mocniejszy wstrząs
            const dvec3 u = f.up(); const double sink = -dot(vel, u), rise = (ground - e.ground(f.pos - vel * dt)) / dt; hit = std::max(sink + std::max(rise, 0.), 0.); f.pos = u * (e.level(f.pos) + ground + Flight::EYE); vel = vel + u * sink; if (in.up <= .05) grounded = true;
            vel = vel * std::clamp(1 - hit / 120, .15, 1.);
        }
        f.heading = normalize(f.heading - f.up() * dot(f.heading, f.up())); f.hold(look, side); feel(e, f, own - drag, calm);
    }
    void feel(const Planet& e, const Flight& f, double thrust, double dt) {
        const double alt = e.gas() ? e.column(f.pos) : std::max(e.altitude(f.pos), 0.), v = length(vel); mach = air > 1e-7 ? v / (sound(alt) * (e.gas() ? 2.8 : 1)) : 0;
        push += (std::clamp(thrust / 26, -1., 1.) * std::min(v / 25, 1.) - push) * (1 - std::exp(-dt / .5));
        press = std::sqrt(std::clamp(air * v * v / (270. * 270), 0., 1.)); const double x = (mach - .97) / (mach < .97 ? .10 : .055); buffet = std::exp(-x * x) * std::clamp(air * 4, 0., 1.);
        const double bare = e.gas() ? 1 - gasShield(e, alt) : 1; if (e.star()) { press = heat = buffet = 0; return; } press *= .25 + .75 * bare; buffet *= bare; const double flux = bare * std::sqrt(air) * v * v * v, y = std::clamp((std::log10(std::max(flux, 1.)) - 9.15) / .75, 0., 1.); heat += (y * y * (3 - 2 * y) - heat) * (1 - std::exp(-dt / .5)); // jak przy wejściu w atmosferę: gęstość i sześcian prędkości
    }
};

// Autopilot: łuk nad ziemią do wybranego miejsca. Trasa jest gładką krzywą, a czas na niej wynika z tych samych sił, co w locie ręcznym:
// w gęstym powietrzu pod barierą dźwięku, wyżej coraz szybciej, z hamowaniem przed celem.
struct Pilot {
    static constexpr int N = 12000;
    bool on = false; double t = 0, total = 0; Flight goal; dvec3 a, b; double angle = 0, h0 = 0, h1 = 0, arc = 0, idle = 9; std::vector<double> when, fast; const char* name = "";

    static double ease(double q) { return q * q * (3 - 2 * q); }        // gęściej przy ziemi, gdzie liczą się metry
    dvec3 at(double q, double radius) const {
        const double w = ease(std::clamp(q, 0., 1.)), u = (1 - std::cos(std::numbers::pi * w)) / 2, s = std::sin(std::numbers::pi * w);
        const dvec3 d = angle < 1e-9 ? a : normalize(a * (std::sin(angle * (1 - u)) / std::sin(angle)) + b * (std::sin(angle * u) / std::sin(angle)));
        return d * (radius + h0 + (h1 - h0) * u + arc * std::pow(std::max(s, 0.), 1.2));
    }
    void start(const Planet& e, const Flight& f, const Placeholder& p, dvec3 vel) {
        *this = {}; name = p.name; goal.visit(p); a = f.up(); b = goal.up(); h0 = length(f.pos) - e.radius; h1 = length(goal.pos) - e.radius; // od wspólnej kuli, bo spłaszczona planeta ma pod każdą szerokością inny poziom zera
         angle = std::acos(std::clamp(dot(a, b), -1., 1.)); if (angle < 1e-5) angle = length(b - a);
        const double far = angle * e.radius; arc = std::clamp(60 + .13 * far, 60., 400e3); if (length(f.pos - goal.pos) < 30) arc = 0;
        for (int k = 0; k < 24; k++) { bool low = false; for (int i = N / 40; i < N - N / 40 && !low; i += N / 200) { const dvec3 q = at(double(i) / N, e.radius); const double u = (1 - std::cos(std::numbers::pi * ease(double(i) / N))) / 2; low = e.clearance(q) < std::min(120., .5 * far * std::min(u, 1 - u)); } if (!low) break; arc = arc * 1.25 + 40; } // nad górami, nie przez nie
        std::vector<dvec3> p3(N + 1); std::vector<double> ds(N + 1), v(N + 1), acc(N + 1); for (int i = 0; i <= N; i++) p3[i] = at(double(i) / N, e.radius);
        for (int i = 0; i <= N; i++) {
            const double alt = e.gas() ? e.column(p3[i]) : std::max(e.altitude(p3[i]), 0.), rho = e.air ? e.air->density(alt) : 0, clear = std::max(e.clearance(p3[i]), 0.); if (i) ds[i] = length(p3[i] - p3[i - 1]);
            double top = std::min(6 + .5 * clear, Ride::most(clear)); if (e.star() && alt < 3e6) top = gasFall(e, alt); else if (e.gas() && alt < 0) top = std::min(top, std::max(gasFall(e, alt) * gasShield(e, alt), std::min(700., length(p3[i]) / 20 + .5))); else if (rho > 1e-9) top = std::min(top, rho > .16 ? .86 * Ride::sound(alt) : 270 / std::sqrt(rho)); // gęste powietrze: lot tuż pod barierą
            if (i && i < N) { const dvec3 x = p3[i] - p3[i - 1], y = p3[i + 1] - p3[i]; const double lx = length(x), ly = length(y); if (lx > 1e-6 && ly > 1e-6) { const double bend = length(normalize(y) - normalize(x)) / ((lx + ly) / 2); if (bend > 1e-12) { const double R = 1 / bend, z = R / 25 * Ride::thin(rho); top = std::min(top, (z + std::sqrt(z * z + 4 * 30 * R)) / 2); } } }
            v[i] = top; acc[i] = rho;
        }
        const dvec3 way = p3[1] - p3[0]; v[0] = std::max(length(way) > 1e-9 ? dot(vel, normalize(way)) : 0, .5); v[N] = .5;
        auto gain = [&](double s, double rho) { return e.star() && s > 0 && rho > 1e-7 ? 1.5e5 : (e.gas() && rho > .3 ? 30 : 13) + Ride::thin(rho) * s / 20; }; // w głąb Jowisza pomaga ciążenie
        for (int i = 1; i <= N; i++) v[i] = std::min(v[i], std::sqrt(v[i - 1] * v[i - 1] + 2 * gain(v[i - 1], acc[i]) * ds[i]));
        for (int i = N - 1; i >= 0; i--) v[i] = std::min(v[i], std::sqrt(v[i + 1] * v[i + 1] + 2 * (e.gas() && acc[i] > 20 ? 150 : gain(v[i + 1], acc[i])) * ds[i + 1])); // w gęstym wnętrzu hamuje samo pole
        when.assign(N + 1, 0); for (int i = 1; i <= N; i++) when[i] = when[i - 1] + ds[i] / ((v[i] + v[i - 1]) / 2) / (e.gas() ? gasHaste(e, e.column(p3[i]), h1 > h0) : 1); total = when[N]; fast = v; on = true;
    }
    // haste: ile razy szybciej płynie czas lotu (Shift).
    void step(Flight& f, Ride& r, const Planet& e, const FlightInput& in, double dt, double haste) {
        t = std::min(t + dt * haste, total); const int i = std::clamp(int(std::upper_bound(when.begin(), when.end(), t) - when.begin()), 1, N); const double span = when[i] - when[i - 1];
        const dvec3 was = f.pos; const double old = length(r.vel); const double x = span > 0 ? (t - when[i - 1]) / span : 1, part = x * (2 * fast[i - 1] + (fast[i] - fast[i - 1]) * x) / (fast[i] + fast[i - 1]); f.pos = at((i - 1 + part) / N, e.radius); if (e.clearance(f.pos) < Flight::EYE) f.pos = f.up() * (e.level(f.pos) + e.ground(f.pos) + Flight::EYE);
        r.haste = e.gas() ? gasHaste(e, e.column(f.pos), h1 > h0) : 1; r.vel = (f.pos - was) * (1 / dt / r.haste); r.air = e.air ? e.air->density(e.gas() ? e.column(f.pos) : std::max(e.altitude(f.pos), 0.)) : 0; r.grounded = false; r.hit = 0; const double v = length(r.vel);
        f.step(e, {.yaw = in.yaw, .pitch = in.pitch}, dt); idle = std::abs(in.yaw) + std::abs(in.pitch) > 1e-5 ? 0 : idle + dt;
        // Wzrok idzie za torem, a na końcu na cel. Ruch myszy przerywa to na dwie sekundy.
        const double left = total - t, ending = std::clamp(1 - left / 14, 0., 1.), k = (1 - std::exp(-dt / 1.6)) * std::clamp((idle - 2) / 1.5, 0., 1.); const dvec3 up = f.up();
        if (v > .5 || ending > 0) {
            const dvec3 d = v > .5 ? r.vel * (1 / v) : f.forward(), aim = b - a * dot(a, b); dvec3 h = d - up * dot(d, up); if (length(h) < .15) h = length(aim) > 1e-9 ? b - up * dot(b, up) : goal.heading; if (length(h) < 1e-9) h = f.heading;
            const double high = std::max(e.altitude(f.pos), 0.), tilt = e.gas() && e.altitude(f.pos) < 0 ? -.35 : .30 * std::asin(std::clamp(dot(d, up), -1., 1.)) - .06 - std::acos(e.radius / (e.radius + high)); // horyzont w kadrze: to oddalająca się ziemia daje skalę
            dvec3 to = normalize(h) * (1 - ending) + goal.heading * ending; to = to - up * dot(to, up); if (length(to) > 1e-6) { dvec3 n = f.heading + (normalize(to) - f.heading) * k; n = n - up * dot(n, up); if (length(n) > 1e-3) f.heading = normalize(n); }
            f.pitch += (tilt * (1 - ending) + goal.pitch * ending - f.pitch) * k;
        }
        if (goal.roll != 0) f.roll = goal.roll * ending * ending * (3 - 2 * ending); r.nose = 1; r.feel(e, f, (v - old) / dt * 1.4, dt); if (t >= total) { on = false; r.stop(); r.grounded = e.clearance(f.pos) < Flight::EYE + .5; }
    }
};

// Kamienie milowe wysokości: liczba nic nie mówi, porównanie tak.
struct Milestone { double h; const char* text; };
inline constexpr Milestone MILESTONES[] = {{828, "828 m. Najwyższy budynek świata zostaje pod Tobą"}, {2499, "2499 m. Tu kończą się polskie Tatry"}, {8849, "8849 m. Wyżej nie stanął nikt na własnych nogach"},
    {11'000, "11 km. Tędy latają samoloty pasażerskie"}, {19'000, "19 km. Woda wrze tu w temperaturze ciała"}, {39'000, "39 km. Stąd skoczył Felix Baumgartner"}, {50'000, "50 km. 99,9% powietrza jest już pod Tobą"},
    {100'000, "100 km. Umowna granica kosmosu"}, {408'000, "408 km. Tu krąży stacja kosmiczna"}, {20'200'000, "20 200 km. Satelity GPS"}, {35'786'000, "35 786 km. Satelity telewizyjne wiszą tu w miejscu"}, {384'400'000, "384 400 km. Tak daleko jest Księżyc"}};
