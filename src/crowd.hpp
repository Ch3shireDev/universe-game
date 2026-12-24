#pragma once
// Ludzie na Starówce: spacerują, stoją w grupkach, siedzą w ogródkach i fotografują Syrenkę. Tu tylko dokąd idą i co robią;
// ciała i nagrane ruchy są w body.hpp. Wszystko w osiach miasta, w metrach.
#include "oldtown.hpp"
#include "render.hpp"
#include <unordered_map>

struct PersonGpu { float x, y, z, ax, ay, size; uint32_t kind, seed; }; // układ jak w person.vert; ax, ay: kierunek przodu
struct PersonBatch { uint32_t first, count, kind; int lod; bool seen; };  // ludzie o tej samej sylwetce i dokładności rysowani jednym poleceniem
// Zasady wzięte z tłumów w Hitmanie (Fauerby, GDC 2012): prosta symulacja dla wszystkich, siatka komórek zamiast porównywania każdego
// z każdym, własna poza tylko dla widocznych, zwalnianie zamiast skręcania i drobne różnice wzrostu i barw.
struct Crowd {
    enum Pose : uint32_t { WALK, STAND, SIT, PHOTO, CHAT };
    struct Agent { double x, y, dir, tx = 0, ty = 0, speed = 0, want = 0, phase = 0, wait = 0; Pose pose = STAND; int lead = -1; double side = 0; uint32_t seed = 0; bool plaza = true; int kind = -1; };
    static constexpr size_t MOST = 2000, SHOWN = 900; std::vector<Agent> all; const City* c = nullptr; uint32_t rng = 7; std::vector<PersonGpu> out; std::vector<body::Mat34> bones; std::vector<PersonBatch> batches; double clock = 0, density = 1; bool streets = false; double ex = 0, ey = 0, look = 0;
    static constexpr double CELL = 2; std::unordered_map<uint64_t, std::vector<uint32_t>> cells; static uint64_t key(double x, double y) { return uint64_t(uint32_t(int(std::floor(x / CELL)))) << 32 | uint32_t(int(std::floor(y / CELL))); }
    double rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (rng >> 8) / 16777216.; }
    static double turn(double a) { while (a > std::numbers::pi) a -= 2 * std::numbers::pi; while (a < -std::numbers::pi) a += 2 * std::numbers::pi; return a; }

    bool free(double x, double y, double margin = .8) const { // ani ściana, ani cokół, ani ogródek
        if (c->edge(x, y, 3) > -margin) return false; if (streets) { const double r = c->edge(x, y, 0); return r < -.5 && r > -7 && c->edge(x, y, 2) < -.1 && c->edge(x, y, 1) < -2; } // chodnik
        const double dx = x - oldtown::MIDDLE[0], dy = y - oldtown::MIDDLE[1]; if (dx * dx + dy * dy < 6.3 * 6.3) return false;
        const double u = dx * .755 + dy * .656, v = -dx * .656 + dy * .755; for (auto& g : oldtown::gardens) if (u > g[0] - .6 && u < g[1] + .6 && v > g[2] - .6 && v < g[3] + .6) return false;
        return true;
    }
    bool clear(double x, double y, double tx, double ty) const { const double l = std::hypot(tx - x, ty - y); for (double t = 0; t < l; t += 1.2) if (!free(x + (tx - x) * t / l, y + (ty - y) * t / l, .6)) return false; return true; }
    bool pickTarget(Agent& a) {
        if (streets) { for (int k = 0; k < 26; k++) { const double t = a.dir + (rnd() - .5) * (.3 + k * .24), r = 9 + 22 * rnd() * (1 - k / 40.), x = a.x + r * std::cos(t), y = a.y + r * std::sin(t); if (free(x, y) && clear(a.x, a.y, x, y)) { a.tx = x; a.ty = y; return true; } } return false; }
        for (int k = 0; k < 24; k++) {
            const double r = a.plaza ? 44 : 60, x = a.plaza && rnd() < .55 ? oldtown::MIDDLE[0] + (rnd() - .5) * 78 : a.x + (rnd() - .5) * 2 * r, y = a.plaza && rnd() < .55 ? oldtown::MIDDLE[1] + (rnd() - .5) * 78 : a.y + (rnd() - .5) * 2 * r;
            if (std::hypot(x - a.x, y - a.y) > 9 && free(x, y) && clear(a.x, a.y, x, y)) { a.tx = x; a.ty = y; return true; }
        }
        return false;
    }
    void start(const City& city) {
        c = &city; if (oldtown::seats.empty()) return; const P2 M = oldtown::MIDDLE;
        auto spot = [&](double cx, double cy, double r, double& x, double& y) { for (int k = 0; k < 200; k++) { x = cx + (rnd() - .5) * 2 * r; y = cy + (rnd() - .5) * 2 * r; if (free(x, y, 1)) return true; } return false; };
        for (auto& s : oldtown::seats) if (rnd() < .62) all.push_back({.x = s[0], .y = s[1], .dir = s[2], .pose = SIT, .seed = rng});
        for (int g = 0; g < int(30 * density); g++) { double x, y; const bool far2 = g % 3 == 2; if (!spot(far2 ? -112 : M[0], far2 ? 1385 : M[1], far2 ? 28 : 34, x, y)) continue; const int n = 2 + int(rnd() * 3.4); const double t0 = rnd() * 6.28, r = .45 + .13 * n; for (int k = 0; k < n; k++) { const double t = t0 + 6.2832 * k / n + rnd() * .3; all.push_back({.x = x + r * std::cos(t), .y = y + r * std::sin(t), .dir = t + std::numbers::pi + (rnd() - .5) * .5, .pose = rnd() < .75 ? CHAT : STAND, .seed = rng}); } }
        for (int k = 0; k < 11; k++) { const double t = rnd() * 6.2832, r = 8.5 + 7 * rnd(), x = M[0] + r * std::cos(t), y = M[1] + r * std::sin(t); if (free(x, y)) all.push_back({.x = x, .y = y, .dir = t + std::numbers::pi, .pose = k % 3 ? PHOTO : STAND, .seed = rng}); }
        for (int k = 0; k < int(270 * density); k++) { // spacerowicze, często parami
            double x, y; const bool plaza = k % 20 < 9, castle = k % 20 >= 9 && k % 20 < 13; if (!(plaza ? spot(M[0], M[1], 42, x, y) : castle ? spot(-112, 1390, 40, x, y) : spot(-200, 1560, 130, x, y))) continue;
            Agent a{.x = x, .y = y, .dir = rnd() * 6.28, .want = 1.0 + .5 * rnd(), .phase = rnd() * 6.28, .pose = WALK, .seed = rng, .plaza = plaza}; if (!pickTarget(a)) continue; all.push_back(a); const int lead = int(all.size()) - 1;
            for (int m = 0; m < 2 && rnd() < (m ? .25 : .55); m++) { Agent b = a; b.lead = lead; b.side = m ? -.68 : .68; b.x += b.side; b.phase = rnd() * 6.28; b.seed = rng ^ 0x5bd1e995u; all.push_back(b); }
        }
        const double sx = M[0] + std::sin(radians(41)) * 15.5, sy = M[1] - std::cos(radians(41)) * 15.5; for (auto& a : all) if (const double d = std::hypot(a.x - sx, a.y - sy); a.pose != SIT && d < 5.5) { a.x += (a.x - sx) / (d + .1) * 6; a.y += std::abs(a.y - sy) / (d + .1) * 6 + 2; } // wolny kadr na starcie
        if (all.size() > MOST) all.resize(MOST);
    }
    // Przechodnie na zwykłych ulicach: tylko wokół gracza, jak auta w life.hpp.
    void wander(const City* city, double x0, double y0, double dir, double share) {
        constexpr double R = 95; streets = true; const bool jump = city != c || std::hypot(x0 - ex, y0 - ey) > 25; if (city != c) all.clear(); c = city; ex = x0; ey = y0; look = dir; if (!c) return; const size_t want = size_t(130 * share * density);
        if (jump || std::any_of(all.begin(), all.end(), [&](auto& a) { return std::hypot(a.x - ex, a.y - ey) > R * 1.15; })) { std::vector<int> to(all.size(), -1); std::vector<Agent> keep; for (size_t i = 0; i < all.size(); i++) if (std::hypot(all[i].x - ex, all[i].y - ey) < R * 1.15) { to[i] = int(keep.size()); keep.push_back(all[i]); } for (auto& a : keep) if (a.lead >= 0) a.lead = to[size_t(a.lead)]; all = std::move(keep); }
        for (int k = 0; k < (jump ? 900 : 6) && all.size() < want; k++) { const double r = jump ? 3 + R * std::sqrt(rnd()) : R * (.6 + .4 * rnd()), t = rnd() * 6.2832, x = ex + r * std::cos(t), y = ey + r * std::sin(t); if (!jump && r < 75 && std::abs(turn(t - look)) < 1.2) continue; if (!free(x, y, 1)) continue; bool old = false; for (auto& q : c->clear) old |= std::hypot(x - q[0], y - q[1]) < 260; if (old) continue; // na Starówce ludzie już są
            Agent a{.x = x, .y = y, .dir = rnd() * 6.28, .want = 1.0 + .6 * rnd(), .phase = rnd() * 6.28, .pose = rnd() < .88 ? WALK : STAND, .seed = rng}; if (a.pose == WALK && !pickTarget(a)) continue; if (a.pose == WALK) a.dir = std::atan2(a.ty - a.y, a.tx - a.x), a.speed = a.want; all.push_back(a); const int lead = int(all.size()) - 1; if (a.pose == WALK && rnd() < .28) { Agent b = a; b.lead = lead; b.side = .68; b.phase = rnd() * 6.28; b.seed = rng ^ 0x5bd1e995u; all.push_back(b); } }
    }
    // Dokłada ludzi z drugiej grupy do listy dla karty.
    void append(const Crowd& o) { const uint32_t n = uint32_t(out.size()), b = uint32_t(bones.size()); for (auto q : o.out) if (out.size() < SHOWN) { q.kind += b << 12; out.push_back(q); } bones.insert(bones.end(), o.bones.begin(), o.bones.end()); for (auto q : o.batches) if (q.first + n < SHOWN) { q.first += n; q.count = std::min(q.count, uint32_t(SHOWN) - q.first); batches.push_back(q); } }
    double px = 1e9, py = 0; // gracz stojący na ziemi: ludzie go omijają
    // Rząd wszystkich sylwetek do oglądania z bliska: --lineup.
    void lineup(double x, double y, double dir, int pose) { all.clear(); const int page = pose / 10; pose %= 10; for (int i = 0; i < 10; i++) { const double o = (i - 4.5) * .82; all.push_back({.x = x - std::sin(dir) * o, .y = y + std::cos(dir) * o, .dir = dir, .speed = pose == 0 ? 1.3 : 0, .phase = i * .2, .pose = pose == 5 ? Pose(i % 5) : Pose(pose), .seed = 5000u + uint32_t(i) * 7, .kind = page * 10 + i}); } }
    // Która postać: dzieci tylko w towarzystwie, bo same na Rynku wyglądałyby na zgubione.
    static int kindOf(const Agent& a) { const auto& L = body::lib; if (a.kind >= 0) return a.kind % int(L.avatars.size()); const bool kid = a.lead >= 0 && !L.kids.empty() && body::hash(a.seed + 76) < .22f; const auto& l = kid ? L.kids : L.grown; return l[size_t(body::hash(a.seed + 77) * .9999f * float(l.size()))]; }
    void step(double dt) {
        clock += dt; for (auto& q : cells) q.second.clear(); if (cells.size() > 20000) cells.clear(); for (size_t i = 0; i < all.size(); i++) cells[key(all[i].x, all[i].y)].push_back(uint32_t(i));
        for (size_t i = 0; i < all.size(); i++) {
            Agent& a = all[i]; if (a.pose != WALK) continue; double gx = a.tx, gy = a.ty;
            if (a.lead >= 0) { const Agent& l = all[size_t(a.lead)]; gx = l.x - std::sin(l.dir) * a.side + std::cos(l.dir) * .5; gy = l.y + std::cos(l.dir) * a.side + std::sin(l.dir) * .5; }
            else if (std::hypot(gx - a.x, gy - a.y) < .8) { if (a.wait <= 0) a.wait = rnd() < .35 ? 2 + 7 * rnd() : .01; a.wait -= dt; if (a.wait <= 0 && !pickTarget(a)) a.wait = 1; a.speed += (0 - a.speed) * (1 - std::exp(-dt * 4)); if (a.wait > 0) continue; }
            double dx = gx - a.x, dy = gy - a.y; const double d = std::hypot(dx, dy) + 1e-9; dx /= d; dy /= d;
            // Najgroźniejszy sąsiad: ten, z którym najprędzej się zderzymy. Człowiek najpierw zwalnia, a dopiero potem ustępuje bokiem.
            double calm = 1; const double fx = std::cos(a.dir), fy = std::sin(a.dir); for (int gx2 = -1; gx2 < 2; gx2++) for (int gy2 = -1; gy2 < 2; gy2++) { const auto it = cells.find(key(a.x + gx2 * CELL, a.y + gy2 * CELL)); if (it == cells.end()) continue;
                for (uint32_t k : it->second) { if (k == i || all[k].lead == int(i) || a.lead == int(k)) continue; const Agent& b = all[k]; const double ex = b.x - a.x, ey = b.y - a.y, e = std::hypot(ex, ey); if (e > 2.4 || e < 1e-4) continue; const double ahead = (ex * fx + ey * fy) / e;
                    if (e < .62) { dx -= ex / e * (.62 - e) * 5; dy -= ey / e * (.62 - e) * 5; } if (ahead < .35) continue; const double away = b.pose == WALK ? std::cos(b.dir) * fx * b.speed + std::sin(b.dir) * fy * b.speed : 0, closing = a.speed - away; if (closing < .1 && e > .8) { calm = std::min(calm, .9); continue; }
                    const double sway = ahead * (2.4 - e) / 1.8, turn2 = ex * fy - ey * fx > .02 ? -1 : 1; dx += -fy * sway * turn2 * -.9; dy += fx * sway * turn2 * -.9; if (e < 1.5) calm = std::min(calm, std::clamp((e - .45) / 1.05, .15, 1.)); } }
            if (const double ex = a.x - px, ey = a.y - py, e = std::hypot(ex, ey); e < 2.2 && e > .01) { dx += ex / e * (2.2 - e) * 1.6 - ey / e * .5; dy += ey / e * (2.2 - e) * 1.6 + ex / e * .5; }
            const double go = a.lead >= 0 ? std::clamp(all[size_t(a.lead)].speed + (d - .5) * .8, 0., 1.9) : a.want * calm; a.speed += (go - a.speed) * (1 - std::exp(-dt * 3)); a.dir += turn(std::atan2(dy, dx) - a.dir) * (1 - std::exp(-dt * 4.5));
            const double nx = a.x + std::cos(a.dir) * a.speed * dt, ny = a.y + std::sin(a.dir) * a.speed * dt; if (c->edge(nx, ny, 3) > -.45) { if (a.lead < 0) pickTarget(a); else { const Agent& l = all[size_t(a.lead)]; const double k = dt * std::min(1., 1.9 / (std::hypot(l.x - a.x, l.y - a.y) + 1e-9)); a.x += (l.x - a.x) * k; a.y += (l.y - a.y) * k; } } else { a.x = nx; a.y = ny; }
            a.phase += a.speed * dt; // metry: z nich wynika faza kroku, więc stopy nie ślizgają się po bruku
        }
    }
    // Lista dla karty, pogrupowana po sylwetce i dokładności. share: ilu ludzi jest o tej porze.
    static inline bool chilly = false; // poniżej 12 stopni i w deszczu nikt nie siedzi w ogródku
    void collect(const Uniforms& u, const Flight& f, double share) {
        out.clear(); batches.clear(); bones.clear(); if (!c || !body::lib.ok() || u.h - u.groundH > 900) return; const Frame fr(f.pos); px = 1e9; { double x, y; if (u.h - u.groundH < 4 && c->place(f.pos, x, y)) px = x, py = y; }
        const F3 east = f3(fr.local(c->axes->east)), north = f3(fr.local(c->axes->north)); if (!streets && length(c->at(oldtown::MIDDLE[0], oldtown::MIDDLE[1], 110) - f.pos) > 1100) return; struct Item { float d; uint32_t i, group; F3 p; }; std::vector<Item> list; const float zoom = .5206f / u.ty;
        for (size_t i = 0; i < all.size(); i++) {
            const Agent& a = all[i]; if ((a.seed >> 5) % 1000 >= share * 1000 || (chilly && a.pose == SIT)) continue; const F3 p = f3(fr.local(c->at(a.x, a.y, c->height(a.x, a.y)) - f.pos)); const float d = std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z); if (d > 600 || d < .9f) continue; // nikt nie stoi w obiektywie
            const float w = p.x * u.fwd.x + p.y * u.fwd.y + p.z * u.fwd.z, side = std::abs(p.x * u.right.x + p.y * u.right.y + p.z * u.right.z), high = std::abs(p.x * u.up.x + p.y * u.up.y + (p.z + 1) * u.up.z); const bool seen = w > -1.5f && side < std::max(w, 0.f) * u.tx + 1.6f && high < std::max(w, 0.f) * u.ty + 2.2f; if (!seen && d > 45) continue;
            const float near = d / zoom; const int lod = near < 5 ? 0 : near < 14 ? 1 : near < 42 ? 2 : 3; const uint32_t kind = uint32_t(kindOf(a)); list.push_back({d, uint32_t(i), (seen ? 0u : 1000u) + uint32_t(lod) * 100 + kind, p});
        }
        if (list.size() > SHOWN) { std::nth_element(list.begin(), list.begin() + SHOWN, list.end(), [](auto& a, auto& b) { return a.d < b.d; }); list.resize(SHOWN); } std::sort(list.begin(), list.end(), [](auto& a, auto& b) { return a.group < b.group; });
        bones.resize(list.size() * body::BONES); out.resize(list.size()); size_t used = 0;
        for (size_t n = 0; n < list.size(); n++) {
            const Item& q = list[n]; const Agent& a = all[q.i]; const uint32_t kind = q.group % 100; const float cs = float(std::cos(a.dir)), sn = float(std::sin(a.dir)); const bool moving = a.pose == WALK && a.speed > .06; const body::Avatar& who = body::lib.avatars[kind]; const float size = .96f + .08f * body::hash(a.seed + 78); const int count = q.group % 1000 / 100 < 2 ? body::BONES : body::FAR_BONES;
            out[n] = {q.p.x, q.p.y, q.p.z, east.x * cs + north.x * sn, east.y * cs + north.y * sn, size, kind, a.seed};
            const body::Group act2[]{body::IDLE, body::IDLE, body::SITTING, body::PICTURE, body::TALKING}; const float w = a.pose == WALK ? float(std::clamp(a.speed / .7, 0., 1.)) : 0;
            body::Act act{.group = act2[a.pose], .walk = moving ? w * w * (3 - 2 * w) : 0, .walked = a.phase, .time = clock, .seed = a.seed};
            auto look = [&](double x, double y, double dz) { const double ex = x - a.x, ey = y - a.y, e = std::hypot(ex, ey), t = turn(std::atan2(ey, ex) - a.dir); if (std::abs(t) < 1.4) act.lookYaw = float(std::clamp(t, -.9, .9)), act.lookPitch = float(std::atan2(dz, e)) * .7f; };
            if ((a.pose != SIT && a.pose != CHAT && a.pose != PHOTO && a.seed % 5 == 0 && std::hypot(a.x - oldtown::MIDDLE[0], a.y - oldtown::MIDDLE[1]) < 26)) look(oldtown::MIDDLE[0], oldtown::MIDDLE[1], 2.2); // spojrzenie na Syrenkę
            if (const double e = std::hypot(px - a.x, py - a.y); a.pose != PHOTO && e < 6 && a.seed % 3 == 0 && std::sin(clock * .5 + a.seed % 17) > -.2) look(px, py, .1); // ktoś zerka na przechodzącego gracza
            body::animate(act, who, size, count, &bones[used]); out[n].kind |= uint32_t(act.item) << 8 | uint32_t(used) << 12; used += size_t(count);
            if (batches.empty() || batches.back().seen != (q.group < 1000) || batches.back().kind != kind || batches.back().lod != int(q.group % 1000 / 100)) batches.push_back({uint32_t(n), 0, kind, int(q.group % 1000 / 100), q.group < 1000}); batches.back().count++;
        }
        bones.resize(used);
    }
    using P2 = oldtown::P2;
};
