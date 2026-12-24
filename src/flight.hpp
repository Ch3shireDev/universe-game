#pragma once
// Lot swobodny: horyzont zawsze poziomo, prędkość rośnie z wysokością.
#include <algorithm>
#include "terrain.hpp"

struct FlightInput { double forward = 0, right = 0, up = 0, yaw = 0, pitch = 0; }; // osie -1..1, kąty w radianach

struct Flight {
    static constexpr double EYE = 1.8, MIN_SPEED = 5, MAX_PITCH = 1.5695;
    dvec3 pos, heading;            // heading: kierunek poziomy, prostopadły do pionu
    double pitch = 0, boost = 1, roll = 0;   // roll: przechył samej kamery, lot o nim nie wie; boost: mnożnik prędkości z kółka myszy
    double free = 0;               // 0 przy ziemi, 1 w kosmosie: kamera obraca się wokół własnych osi i nie wie, gdzie jest poziom

    dvec3 up() const { return normalize(pos); }
    dvec3 forward() const { return heading * std::cos(pitch) + up() * std::sin(pitch); }
    dvec3 right() const { dvec3 r = cross(heading, up()); return roll == 0 ? r : r * std::cos(roll) + cross(r, forward()) * std::sin(roll); }

    // Ustawia kamerę według kierunku patrzenia i prawej strony kadru; działa też dokładnie w zenicie, gdzie samo pochylenie nie wystarcza.
    void pose(dvec3 look, dvec3 side) {
        const dvec3 u = up(); look = normalize(look); const double z = dot(look, u); dvec3 h = look - u * z; const double l = length(h); h = l < 1e-9 ? cross(u, side) : h; heading = length(h) > 1e-12 ? normalize(h) : heading; pitch = std::atan2(z, l);
        const dvec3 r = cross(heading, u); roll = std::atan2(dot(side, cross(r, forward())), dot(side, r)); if (std::abs(roll) < 1e-9) roll = 0;
    }
    void turn(double yaw, double nod) { const dvec3 w = forward(), r = right(), v = cross(r, w), w1 = w * std::cos(yaw) + r * std::sin(yaw), r1 = r * std::cos(yaw) - w * std::sin(yaw); pose(w1 * std::cos(nod) + v * std::sin(nod), r1); }

    void place(const Planet& e, double lat, double lon, double height) { // wysokość nad gruntem
        pos = e.point(lat, lon, 0); pos = up() * (e.level(pos) + (e.gas() ? 0 : e.ground(pos)) + (e.gas() && height < 0 ? height * e.level(pos) / e.radius : height)); // na gazowym olbrzymie wysokość liczy się od chmur
        double o = radians(lon);
        heading = cross(up(), {-std::sin(o), std::cos(o), 0}); // północ
        pitch = 0;
    }
    // Punkt widokowy: na południe od atrapy, z całą bryłą w kadrze.
    void visit(const Placeholder& p) {
        if (p.planet->gas()) { place(*p.planet, p.lat, p.lon, p.width); const Frame a(pos); const double o = radians(p.look); heading = a.north * std::cos(o) + a.east * std::sin(o); pitch = radians(p.away); roll = radians(p.height); return; }
        if (p.height < 0) { place(*p.planet, p.lat, p.lon, p.width); const Frame a(pos); const double o = radians(p.look); heading = a.north * std::cos(o) + a.east * std::sin(o); pitch = radians(p.away); return; }
        double dist = std::max(5.0, 2 * p.height + p.width), height = EYE + p.height * 0.1;
        if (p.height == 0) { dist = 45'000; height = 2500; } // góra
        else if (p.height < 10) height = EYE;
        double south = dist / p.planet->radius * 180 / std::numbers::pi;
        place(*p.planet, p.lat - south, p.lon, height);
        if (p.away > 0) { // punkt widokowy na placu: oczy przechodnia
            const dvec3 c = p.planet->point(p.lat, p.lon), u = normalize(c); const Frame a(c); const double o = radians(p.look); const dvec3 d = a.north * std::cos(o) + a.east * std::sin(o); pos = u * p.planet->radius - d * p.away; pos = up() * (p.planet->radius + p.planet->ground(pos) + EYE);
            heading = normalize(d - up() * dot(d, up())); pitch = p.height == 0 ? -.12 : .10; return;
        }
        double target = p.planet->ground(p.planet->point(p.lat, p.lon)) + p.height * 0.5;
        pitch = std::atan((target - p.planet->altitude(pos)) / dist);
    }
    // Przy ziemi wzrok trzyma się horyzontu, w kosmosie gwiazd. Wywołuj po zmianie miejsca, z kierunkami sprzed ruchu.
    void hold(dvec3 look, dvec3 side) { if (free > 0) pose(forward() * (1 - free) + look * free, right() * (1 - free) + side * free); }
    // Metr na sekundę na każdy metr nad gruntem: z orbity na ulicę schodzi się w kilkanaście sekund.
    double speed(const Planet& e) const { return std::max(MIN_SPEED, e.clearance(pos)) * boost; }

    void step(const Planet& e, const FlightInput& in, double dt) {
        if (free > 0) { if (in.yaw != 0 || in.pitch != 0) turn(in.yaw, in.pitch); }
        else { heading = heading * std::cos(in.yaw) + cross(heading, up()) * std::sin(in.yaw); pitch = std::clamp(pitch + in.pitch, -MAX_PITCH, MAX_PITCH); }
        roll *= std::exp(-dt * 1.5 * (1 - free)); const dvec3 look = forward(), side = right();   // przy planecie kadr sam wraca do poziomu
        dvec3 move = forward() * in.forward + right() * in.right + up() * in.up;
        if (double l = length(move); l > 1) move = move * (1 / l);
        pos = pos + move * (speed(e) * dt);
        if (double g = e.ground(pos); !e.gas() && e.altitude(pos) < g + EYE) pos = up() * (e.level(pos) + g + EYE);
        // Pion zmienił się wraz z miejscem na kuli, więc kierunek wraca do nowego poziomu.
        heading = normalize(heading - up() * dot(heading, up())); hold(look, side);
    }
};
