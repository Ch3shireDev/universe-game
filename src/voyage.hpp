#pragma once
// Podróż między Ziemią a Księżycem: autopilot, zmiana układu odniesienia i patrzenie na cel. Oba światy się obracają, a Księżyc krąży,
// więc tor liczymy w osiach nieba, a dopiero wynik zamieniamy na położenie w układzie bliższego ciała.
#include "ride.hpp"
#include "sky.hpp"

// Przejście do układu drugiego ciała: obraz się nie zmienia, zmieniają się tylko liczby.
inline void rebase(Flight& f, dvec3* vel, const Sky& sky, const Planet& to) {
    const Planet& from = *HERE; if (&from == &to) return; auto turn = [&](dvec3 v) { return sky.fromStars(sky.toStars(v, from), to); };
    const dvec3 look = turn(f.forward()), side = turn(f.right()); if (vel) *vel = turn(*vel); f.pos = sky.carry(f.pos, from, to); f.pose(look, side); HERE = &to; // prędkość liczy się względem ośrodka (Drift), a ten po obu stronach granicy jest ten sam
}
// Ośrodek, w którym się leci. Współrzędne są przyklejone do obracającej się planety, co przy ziemi jest wygodne, ale 319 mln km dalej Mars uciekał w nich w bok
// z prędkością 22 tys. km/s i nie dało się do niego dolecieć ręcznie. Dlatego z wysokością statek przestaje kręcić się z planetą, a im bliżej innego ciała, tym bardziej płynie razem z nim.
struct Drift {
    const Planet* e = HERE; Sky was, now; double k = 0, spin = 0; dvec3 shift; // spin: przy pierścieniach statek krąży razem z bryłami, inaczej mijałyby go z prędkością 18 km/s
    Drift(dvec3 pos, const Sky& a, const Sky& b) : was(a), now(b) {
        const double h = e->gas() ? std::clamp((e->altitude(pos) / e->radius - .6) / 1.6, 0., 1.) : std::clamp((e->altitude(pos) / e->radius - .05) / .95, 0., 1.); // nad Jowiszem dłużej kręci się razem z nim, żeby zawis nad Plamą trzymał miejsce
        k = h * h * (3 - 2 * h); if (const double ring = ringNear(*e, pos); ring > 0) { k = std::max(k, ring); spin = ring * ringTurn(std::hypot(pos.x, pos.y)) * (b.days - a.days) * 86400; } if (k <= 0) return; const double own = length(pos); double least = 1e30; const Planet* o = nullptr;
        for (const Planet* p : WORLDS) if (p != e) if (const double d = length(pos - was.other(*e, *p)); d < least) least = d, o = p;
        double w = std::clamp((own / (own + least) - .5) / .3, 0., 1.); w = w * w * (3 - 2 * w); shift = now.fromStars((now.place(*o) - now.place(*e)) - (was.place(*o) - was.place(*e)), *e) * (w * (1 - ringNear(*e, pos))); // w pierścieniach rządzą pierścienie, a nie Enceladus obok
    }
    dvec3 turn(dvec3 v) const { v = v + (now.fromStars(was.toStars(v, *e), *e) - v) * k; if (spin == 0) return v; const double c = std::cos(spin), s = std::sin(spin); return {v.x * c - v.y * s, v.x * s + v.y * c, v.z}; }
    dvec3 point(dvec3 p) const { return turn(p) + shift * k; }
    void carry(Flight& f, dvec3* vel, bool loose = true) const { double core = e->gas() ? std::clamp((e->radius * .154 - length(f.pos)) / (e->radius * .098), 0., 1.) : 0; core = core * core * (3 - 2 * core); f.free = loose ? std::max(k, core) : 0; if (k <= 0) return; // przy środku planety nie ma „dołu”, więc kamera jest wolna jak w kosmosie
        const dvec3 look = turn(f.forward()), side = turn(f.right()); f.pos = point(f.pos); if (vel) *vel = turn(*vel); f.pose(look, side); }
};
// Wywołuj po każdym ruchu. Kto wleci w zasięg Księżyca albo Marsa, przechodzi do jego układu; zapas 10% chroni przed przeskakiwaniem tam i z powrotem.
// Zasięgi się zagnieżdżają (Io leży w zasięgu Jowisza), więc wygrywa ciało o najmniejszym.
inline bool settle(Flight& f, dvec3* vel, const Sky& sky) {
    const Planet* best = &EARTH; for (const Planet* p : WORLDS) if (p != &EARTH && p->open() && reachOf(*p) < reachOf(*best)) if ((p == HERE ? length(f.pos) : length(f.pos - sky.other(*HERE, *p))) < reachOf(*p) * (p == HERE ? 1.1 : 1)) best = p;
    if (best == HERE) return false; rebase(f, vel, sky, *best); return true;
}

struct Voyage {
    // Wysokość nad startem i nad celem w czasie. Start: stały ciąg, a z dala od ciała prędkość rośnie z odległością, jak w Ride. Lądowanie to to samo od końca, łagodniej.
    static constexpr double DT = .05; bool on = false; double t = 0, half = 0, total = 0, idle = 9; std::vector<double> rise, fall; const Planet *a = nullptr, *b = nullptr; Flight goal; dvec3 da, db; double ha = 0, hb = 0, dist = 0; const char* name = "";
    static std::vector<double> climb(double push, double air, double top) {
        std::vector<double> h{0}; double v = .3, x = 0; while (x < top && h.size() < 90000) { const double k = std::clamp((x - 6e4) / (air > 0 ? 3e6 : 9e5), 0., 1.); double limit = 1e30; if (air > 0 && x < 2e5) limit = 260 / std::sqrt(std::max(std::exp(-x / 7800), 1e-12)); v = std::min(v + (std::min(push, 1.2 + x * .12) + k * v / 24) * DT, limit); x += v * DT; h.push_back(x); }
        return h;
    }
    double at(const std::vector<double>& h, double s) const { s = std::clamp(s / DT, 0., double(h.size() - 1.001)); const size_t i = size_t(s); return h[i] + (h[i + 1] - h[i]) * (s - double(i)); }
    void start(const Planet& to, const Flight& f, const Placeholder& p, const Sky& sky) {
        *this = {}; name = p.name; a = HERE; b = &to; goal.visit(p); da = f.up(); db = goal.up(); ha = length(f.pos); hb = length(goal.pos); dist = length(sky.place(*a) - sky.place(*b)); rise = climb(13, a->air && !a->gas() ? 1 : 0, dist * .5); fall = climb(12, b->air && !b->gas() ? 1 : 0, dist * .5);
        half = double(rise.size() - 1) * DT; total = half + double(fall.size() - 1) * DT; on = true;
    }
    static dvec3 lean(dvec3 from, dvec3 to, double h) { double k = std::clamp(std::log(std::max(h, 1.) / 4e5) / std::log(4e7 / 4e5), 0., 1.); k = k * k * (3 - 2 * k); const double w = std::acos(std::clamp(dot(from, to), -1., 1.)); if (w < 1e-6) return to; if (w > 3.14) from = normalize(from + dvec3{.01, .02, .015}); return normalize(from * (std::sin(w * (1 - k)) / std::sin(w)) + to * (std::sin(w * k) / std::sin(w))); } // od pionu nad startem ku drugiemu ciału; poniżej 400 km pionowo
    // Położenie w osiach nieba, od środka Ziemi.
    dvec3 star(double s, const Sky& sky) const {
        const dvec3 ca = sky.place(*a), cb = sky.place(*b), way = normalize(cb - ca); const double h0 = at(rise, s), h1 = at(fall, total - s); double u = std::clamp((s - half + 45) / 90, 0., 1.); u = u * u * u * (u * (u * 6 - 15) + 10);
        const dvec3 A = ca + lean(sky.toStars(da, *a), way, h0) * (ha + h0), B = cb + lean(sky.toStars(db, *b), way * -1, h1) * (hb + h1); dvec3 p = A * (1 - u) + B * u;
        for (const Planet* m : {a, b}) if (const Planet& J = hostOf(*m); m->moonlet() && J.gas() && a != &J && b != &J) { const dvec3 q = p - sky.place(J); const double d = length(q), R = J.radius; double w = std::clamp((3.2e8 - d) / 1.8e8, 0., 1.); w = w * w * (3 - 2 * w); p = p + (d > 1 ? q * (1 / d) : dvec3{0, 0, 1}) * (w * (std::hypot(d, (J.id == 9 ? 2.5 : 1.7) * R) - d)); if (a->moonlet() && b->moonlet() && hostOf(*a).id == hostOf(*b).id) break; } // Jowisz albo Saturn z pierścieniami bywa na drodze: tor go omija
        return p;
    }
    // Zwraca, czy w tej klatce zmienił się świat.
    bool step(Flight& f, Ride& r, const Sky& sky, const FlightInput& in, double dt, double haste) {
        const dvec3 was = f.pos; const double old = length(r.vel); f.free = 0; f.roll *= std::exp(-dt / 1.2); t = std::min(t + dt * haste, total); const dvec3 p = star(t, sky); f.pos = sky.fromStars(p - sky.place(*HERE), *HERE); if (HERE->clearance(f.pos) < Flight::EYE) f.pos = f.up() * (HERE->level(f.pos) + HERE->ground(f.pos) + Flight::EYE); f.step(*HERE, {.yaw = in.yaw, .pitch = in.pitch}, 0); idle = std::abs(in.yaw) + std::abs(in.pitch) > 1e-5 ? 0 : idle + dt;
        r.vel = (f.pos - was) * (1 / dt); const bool moved = settle(f, &r.vel, sky); const Planet& e = *HERE; r.air = e.air ? e.air->density(std::max(e.altitude(f.pos), 0.)) : 0; r.grounded = false; r.hit = 0;
        // Wzrok: przy starcie na odchodzącą ziemię i horyzont, potem na cel, na końcu na miejsce lądowania.
        const double h = e.altitude(f.pos), left = total - t, ending = std::clamp(1 - left / 16, 0., 1.), k = (1 - std::exp(-dt / 1.4)) * std::clamp((idle - 2) / 1.5, 0., 1.); const dvec3 up = f.up(); const bool there = HERE == b; dvec3 aim;
        if (there) { const dvec3 c = goal.pos - f.pos; aim = length(c) > 1 ? normalize(c) : goal.forward(); } else { const dvec3 c = normalize(sky.other(e, *b) - f.pos); const double q = std::clamp((t - 8) / 70, 0., 1.), m = std::clamp(std::log(std::max(h, 1.) / 2e5) / 4., 0., 1.); dvec3 flat = c - up * dot(c, up); flat = length(flat) > .1 ? normalize(flat) : f.heading; aim = normalize(normalize(flat - up * (.10 + .30 * q + std::acos(e.radius / (e.radius + std::max(h, 0.))) * .8)) * (1 - m) + c * m); }
        if (there && left < 60) { const double q = std::clamp(1 - left / 60, 0., 1.); aim = normalize(aim * (1 - q * .7) + (goal.heading - up * .35) * q * .7); }
        dvec3 flat = aim - up * dot(aim, up); double pitch = std::asin(std::clamp(dot(aim, up), -1., 1.)); if (length(flat) > .05) flat = normalize(flat) * (1 - ending) + goal.heading * ending; else flat = there ? goal.heading : f.heading; flat = flat - up * dot(flat, up);
        if (length(flat) > 1e-3) { dvec3 n = f.heading + (normalize(flat) - f.heading) * k; n = n - up * dot(n, up); if (length(n) > 1e-3) f.heading = normalize(n); } f.pitch = std::clamp(f.pitch + (pitch * (1 - ending) + goal.pitch * ending - f.pitch) * k, -Flight::MAX_PITCH, Flight::MAX_PITCH);
        if (there && goal.roll != 0) f.roll = goal.roll * ending * ending * (3 - 2 * ending); r.nose = 1; r.feel(e, f, (length(r.vel) - old) / dt * 1.2, dt); if (moved) r.push = 0; if (t >= total) { on = false; f.pos = goal.pos; r.stop(); r.grounded = e.clearance(f.pos) < Flight::EYE + .5; } return moved;
    }
};
