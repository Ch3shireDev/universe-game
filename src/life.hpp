#pragma once
// Ruch uliczny w miastach z mapy. Zasada z gier z otwartym światem: auta istnieją tylko wokół gracza, pojawiają się tam, gdzie ich nie widać,
// i znikają, gdy odjadą. Drogi nie mają grafu: kierowca trzyma się prawej krawędzi jezdni, którą zna z mapy odległości, i patrzy przed siebie.
#include "city.hpp"

struct Traffic {
    struct Car { double x, y, dir, speed = 0, want = 11, stuck = 0, bend = 0; uint32_t seed = 0; float z = 0; bool old = false; };
    std::vector<Car> cars; const City* c = nullptr; double ex = 0, ey = 0, look = 0; uint32_t rng = 0x9e3779b9u; static constexpr double NEAR = 330; static constexpr size_t MOST = 90;
    double rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (rng >> 8) / 16777216.; }
    static double turn(double a) { while (a > std::numbers::pi) a -= 2 * std::numbers::pi; while (a < -std::numbers::pi) a += 2 * std::numbers::pi; return a; }
    bool closed(double x, double y) const { for (auto& q : c->clear) if (std::hypot(x - q[0], y - q[1]) < 330) return true; return false; } // Starówka jest dla pieszych
    double half(double x, double y) const { for (auto& g : c->gates) { const double u = (x - g.x) * g.dx + (y - g.y) * g.dy, v = std::abs((y - g.y) * g.dx - (x - g.x) * g.dy); if (u > -4 && u < 60 && v < g.half) return std::min(g.half - v, 5.); } return c->edge(x, y, 0); } // jezdnia ciągnie się w głąb tunelu
    bool inside(double x, double y) const { for (auto& g : c->gates) { const double u = (x - g.x) * g.dx + (y - g.y) * g.dy; if (u > 5 && u < 60 && std::abs((y - g.y) * g.dx - (x - g.x) * g.dy) < g.half) return true; } return false; }
    // Kierunek wzdłuż jezdni tak, żeby prawa krawędź była po prawej; false, gdy to nie jest ulica.
    bool along(double x, double y, double& dir) const { const double gx = half(x + 1.5, y) - half(x - 1.5, y), gy = half(x, y + 1.5) - half(x, y - 1.5); if (std::hypot(gx, gy) < 1.4) return false; dir = std::atan2(-gx, gy); return true; }
    bool spawn(bool anywhere) {
        for (int k = 0; k < 30; k++) {
            const double r = anywhere ? 12 + (NEAR - 40) * std::sqrt(rnd()) : NEAR * (.55 + .4 * rnd()), a = rnd() * 6.2832, x = ex + r * std::cos(a), y = ey + r * std::sin(a), h = half(x, y); if (h < 2.6 || h > 4.4 || std::max(std::abs(x), std::abs(y)) > c->half - 40 || c->edge(x, y, 1) > -2 || closed(x, y) || inside(x, y)) continue;
            if (!anywhere && r < 230 && std::abs(turn(a - look)) < 1.1) continue; double d; if (!along(x, y, d)) continue; bool free = true; for (auto& q : cars) free &= std::hypot(q.x - x, q.y - y) > 9; if (!free) continue;
            Car n{x, y, d}; n.want = 8 + 6 * rnd(); n.speed = n.want * .8; n.seed = rng; cars.push_back(n); return true;
        }
        return false;
    }
    // px, py: kamera w osiach miasta, dir: dokąd patrzy, share: ilu ludzi jeździ o tej porze.
    void step(const City* city, double px, double py, double dir, double dt, double share) {
        const bool jump = city != c || std::hypot(px - ex, py - ey) > 60; if (city != c) cars.clear(); c = city; ex = px; ey = py; look = dir; if (!c) return; const size_t want = size_t(double(MOST) * share);
        std::erase_if(cars, [&](const Car& q) { return std::hypot(q.x - ex, q.y - ey) > NEAR * 1.08 || q.stuck > 9 || inside(q.x, q.y); }); if (cars.size() > want + 6) cars.pop_back();
        for (int k = 0; k < (jump ? int(MOST) : 2) && cars.size() < want; k++) spawn(jump);
        for (size_t i = 0; i < cars.size(); i++) {
            Car& a = cars[i]; const double fx = std::cos(a.dir), fy = std::sin(a.dir);
            // Wachlarz spojrzeń: najlepszy kierunek to najgłębsza jezdnia przy najmniejszym skręcie. Szeroko patrzy tylko ten, przed kim kończy się droga.
            double best = -1e9, go = 0; const double ahead = 7 + a.speed * .9; for (int s = -7; s <= 7; s++) { const double t = s * .16, hx = std::cos(a.dir + t), hy = std::sin(a.dir + t); double sum = 0; for (int m = 1; m <= 3; m++) { const double l = ahead * m / 3, h = half(a.x + hx * l, a.y + hy * l); sum += std::min(h, 3.1) - (h < 1.6 ? 4 : 0); } sum -= std::abs(t) * 1.5; if (sum > best) best = sum, go = t; }
            const double h = half(a.x, a.y), rx = half(a.x + fy * 1.5, a.y - fx * 1.5), left = half(a.x - fy * 1.5, a.y + fx * 1.5); double side = 0; // prawa strona: głębokość ma rosnąć w lewo
            if (left > rx + .4) side = std::clamp((h - 3.0) * .06, -.12, .12) * -1; else if (h > 3.4) side = -.10;
            double brake = best < 3 ? .35 : 1; if (std::abs(go) > .3) brake = std::min(brake, .55);
            for (size_t j = 0; j < cars.size(); j++) if (j != i) { const double dx = cars[j].x - a.x, dy = cars[j].y - a.y, f = dx * fx + dy * fy, s = std::abs(-dx * fy + dy * fx); if (f > 0 && f < 7 + a.speed * 1.3 && s < 1.9 && (std::cos(cars[j].dir - a.dir) > -.3 || f < 6)) { if (std::cos(cars[j].dir - a.dir) < .3 && i < j) continue; brake = std::min(brake, std::clamp((f - 5.6) / (4 + a.speed), 0., 1.)); } }
            if (std::hypot(px - a.x, py - a.y) < 30) { const double dx = px - a.x, dy = py - a.y, f = dx * fx + dy * fy, s = std::abs(-dx * fy + dy * fx); if (low && f > 0 && f < 6 + a.speed * 1.4 && s < 1.8) brake = std::min(brake, std::clamp((f - 4.5) / 9, 0., 1.)); } // nikt nie rozjeżdża gracza
            const double target = a.want * brake; a.speed += std::clamp(target - a.speed, -7 * dt, 2.4 * dt); a.stuck = a.speed < .4 ? a.stuck + dt : 0; a.bend += ((go * .55 + side) - a.bend) * (1 - std::exp(-dt * 3.5)); a.dir = turn(a.dir + std::clamp(a.bend * a.speed * .16, -.9, .9) * dt * 1.6); a.x += std::cos(a.dir) * a.speed * dt; a.y += std::sin(a.dir) * a.speed * dt; if (half(a.x, a.y) < .3) a.stuck += dt * 4;
            float z = float(c->height(a.x, a.y)); for (auto& g : c->gates) if (const double u = (a.x - g.x) * g.dx + (a.y - g.y) * g.dy; u > -6 && u < 60 && std::abs((a.y - g.y) * g.dx - (a.x - g.x) * g.dy) < g.half) z = float(c->height(a.x - g.dx * (u + 6), a.y - g.dy * (u + 6))); a.z = a.old ? a.z + (z - a.z) * float(1 - std::exp(-dt * 14)) : z; a.old = true;
        }
    }
    bool low = false; // gracz stoi na jezdni
};
