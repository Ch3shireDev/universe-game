#pragma once
// Warszawska Starówka według zdjęć: kamienice Rynku po kolei, z prawdziwych obrysów, oraz pomniki i zabytki.
// Obrysy i miejsca pochodzą z OpenStreetMap; barwy, osie, piętra, portale i dachy spisane ze zdjęć (źródła w README).
#include <functional>
#include <map>
#include <set>
#include "city.hpp"

namespace oldtown {
using P2 = std::array<double, 2>;
struct Rgb8 { int r, g, b; };                                   // barwa jak na zdjęciu, 0-255
enum Trim { SMOOTH, BANDS, SGRAFFITO, FLOWERS, PILASTERS, PEDIMENTS, QUOINS, PANELS };
enum Top { EAVE, PARAPET, GABLE, TWIN };
// Parter: na każdą oś jeden znak: o okno, P portal, S witryna, . ściana.
struct House { int id; double from, to; Rgb8 wall, base; int axes, floors; bool attic; Trim trim; bool darkFrames; int dormers; bool lantern; Top top; const char* ground; Rgb8 tower; };
inline constexpr Rgb8 CREAM{236, 220, 186};
// Kolejność od lewej, patrząc ze środka Rynku. from, to: część frontu obrysu, gdy jeden obrys to dwie kamienice.
inline const House HOUSES[] = {
    // strona Dekerta (północna)
    {44224, 0, 1, {106, 112, 120}, {112, 118, 126}, 3, 3, false, QUOINS, true, 0, false, TWIN, "oP.", CREAM},
    {44222, 0, 1, {232, 215, 182}, {226, 206, 172}, 3, 4, false, FLOWERS, true, 2, false, EAVE, "PoP", CREAM},
    {44223, 0, 1, {178, 182, 190}, {170, 172, 178}, 4, 4, false, BANDS, true, 2, false, EAVE, "P.oS", CREAM},
    {44427, 0, 1, {214, 180, 112}, {190, 160, 110}, 3, 4, false, QUOINS, true, 0, true, EAVE, "Poo", {226, 186, 104}},
    {44221, 0, 1, {206, 150, 142}, {202, 148, 138}, 3, 3, false, BANDS, true, 0, false, GABLE, "oPo", CREAM},
    {44220, 0, 1, {142, 148, 126}, {134, 138, 118}, 4, 3, true, SMOOTH, true, 0, false, PARAPET, "S.Po", CREAM},
    {44218, 0, 1, {218, 134, 118}, {212, 128, 112}, 3, 3, false, PANELS, true, 3, true, EAVE, "S.P", {228, 198, 130}},
    {44219, 0, 1, {222, 228, 214}, {216, 220, 206}, 3, 3, true, BANDS, true, 0, false, PARAPET, "P.S", CREAM},
    // strona Barssa (wschodnia)
    {44110, 0, 1, {226, 178, 158}, {150, 116, 104}, 4, 3, false, SMOOTH, false, 0, false, EAVE, "PSSo", CREAM},
    {44067, 0, .5, {190, 168, 122}, {184, 158, 112}, 3, 4, false, SMOOTH, false, 2, true, EAVE, "oPo", {222, 200, 156}},
    {44067, .5, 1, {196, 144, 84}, {200, 164, 112}, 3, 3, false, SGRAFFITO, false, 2, false, EAVE, "SoP", CREAM},
    {44065, 0, 1, {210, 104, 82}, {214, 120, 96}, 3, 4, false, SMOOTH, true, 2, true, EAVE, "SPo", {224, 178, 158}},
    {44063, 0, 1, {232, 218, 180}, {228, 212, 176}, 4, 3, false, FLOWERS, false, 0, true, GABLE, "PSoP", {228, 190, 176}},
    {44069, 0, 1, {178, 132, 98}, {196, 152, 116}, 3, 3, false, BANDS, false, 1, false, EAVE, "SP.", CREAM},
    {44060, 0, .5, {168, 126, 120}, {176, 126, 116}, 2, 4, false, BANDS, false, 2, true, EAVE, "PS", {220, 170, 158}},
    {44060, .5, 1, {218, 162, 118}, {214, 166, 126}, 3, 3, false, FLOWERS, false, 3, true, EAVE, "oPo", {226, 184, 90}},
    {44064, 0, 1, {232, 232, 228}, {226, 224, 216}, 3, 4, false, PEDIMENTS, false, 1, false, EAVE, "PPo", CREAM},
    {44062, 0, 1, {222, 180, 108}, {218, 176, 110}, 3, 3, true, BANDS, false, 2, false, EAVE, "PoP", CREAM},
    {44268, 0, .5, {150, 166, 192}, {224, 188, 176}, 2, 3, false, PILASTERS, false, 1, true, EAVE, "SP", {190, 170, 160}},
    {44268, .5, 1, {160, 142, 122}, {190, 150, 132}, 3, 3, true, SGRAFFITO, false, 2, false, EAVE, "SPo", CREAM},
    {44174, 0, 1, {226, 194, 98}, {222, 190, 100}, 3, 3, true, SMOOTH, true, 2, false, EAVE, "oPo", CREAM},
    // strona Zakrzewskiego (południowa)
    {44232, 0, 1, {112, 112, 62}, {116, 112, 66}, 3, 3, false, PILASTERS, false, 0, false, EAVE, "ooP", CREAM},
    {44225, 0, 1, {198, 184, 160}, {232, 170, 124}, 3, 3, true, BANDS, true, 0, true, EAVE, "SPo", {240, 236, 224}},
    {44230, 0, 1, {238, 234, 222}, {146, 162, 182}, 3, 3, false, SGRAFFITO, true, 0, false, EAVE, ".SP", CREAM},
    {44231, 0, 1, {140, 154, 184}, {142, 156, 184}, 3, 3, true, PILASTERS, false, 3, false, EAVE, "PoP", CREAM},
    {44226, 0, 1, {134, 110, 90}, {136, 112, 92}, 3, 3, false, SMOOTH, true, 2, false, EAVE, ".PP", CREAM},
    {44229, 0, 1, {236, 188, 186}, {232, 184, 180}, 3, 3, false, FLOWERS, true, 2, false, EAVE, "S.P", CREAM},
    {44227, 0, 1, {180, 172, 166}, {176, 168, 162}, 3, 3, false, PEDIMENTS, false, 1, false, EAVE, "SPS", CREAM},
    {44228, 0, 1, {234, 192, 92}, {232, 186, 152}, 2, 3, false, FLOWERS, true, 0, false, GABLE, "PS", CREAM},
    // strona Kołłątaja (zachodnia)
    {44050, 0, 1, {150, 152, 128}, {146, 146, 124}, 3, 3, false, SMOOTH, false, 2, false, EAVE, "oPo", CREAM},
    {44051, 0, 1, {150, 84, 76}, {168, 120, 104}, 3, 3, false, BANDS, false, 2, false, EAVE, "SPo", CREAM},
    {44052, 0, 1, {214, 188, 146}, {204, 176, 136}, 3, 3, false, PILASTERS, false, 2, true, EAVE, "PoS", {214, 200, 170}},
    {44053, 0, .5, {172, 126, 112}, {150, 112, 104}, 3, 3, false, SGRAFFITO, true, 2, false, EAVE, "PoS", CREAM},
    {44053, .5, 1, {228, 206, 168}, {232, 172, 130}, 3, 3, false, SGRAFFITO, true, 3, true, EAVE, "oP.", {216, 198, 150}},
    {44054, 0, 1, {206, 118, 88}, {200, 104, 86}, 3, 4, false, SMOOTH, true, 0, true, EAVE, "oPo", {192, 120, 88}},
    {44055, 0, 1, {204, 154, 90}, {208, 158, 104}, 3, 4, false, PANELS, true, 1, true, EAVE, "SPS", {180, 150, 100}},
    {44056, 0, 1, {228, 196, 112}, {150, 74, 66}, 3, 3, false, PEDIMENTS, true, 3, true, EAVE, "PS.", {224, 190, 110}},
    {44057, 0, 1, {200, 190, 206}, {206, 200, 212}, 3, 3, false, PILASTERS, true, 0, true, EAVE, "SPS", {214, 204, 216}},
    {44048, 0, 1, {236, 238, 240}, {238, 238, 238}, 3, 3, true, BANDS, true, 0, false, EAVE, "PoS", CREAM},
};
inline constexpr P2 MIDDLE{-192.5, 1644};                       // Syrenka, w metrach od środka miasta
inline std::vector<std::array<double, 3>> seats;                 // krzesła w ogródkach: x, y, kierunek siedzącego
inline std::vector<std::array<double, 4>> gardens;               // ogródki w osiach Rynku: u0, u1, v0, v1

struct Maker {
    City& c; std::vector<std::vector<uint32_t>> tris{size_t(City::GRID * City::GRID)}; uint32_t now = 0; double baseZ = 0;
    static constexpr uint32_t ROOF = 0x42000000;                // jako liczba 32: placeProps nie stawia na takim dachu swoich kominów
    static uint32_t rgb(Rgb8 k) { auto f = [](int v) { return uint32_t(std::clamp(int(std::sqrt(std::pow(v / 255., 2.2)) * 31 + .5), 0, 31)); }; return f(k.r) | f(k.g) << 5 | f(k.b) << 10; } // pierwiastek z barwy liniowej, 5 bitów
    // Nowy „budynek”: jeden opis dla wielu ścian. low niesie bity opisu elewacji, area szerokość frontu.
    void begin(double x, double y, double base, double eave, double top, uint32_t seed, uint32_t extra = 0, double width = 0) {
        float bits; std::memcpy(&bits, &extra, 4); now = uint32_t(c.info.size()); baseZ = base; c.info.push_back({float(base), float(top), bits, float(width), seed, float(eave), float(x), float(y)});
    }
    std::vector<uint32_t>& bin(double x, double y) { auto k = [&](double v) { return std::clamp(int((v + c.half) / City::CHUNK), 0, City::GRID - 1); }; return tris[size_t(k(y) * City::GRID + k(x))]; }
    uint32_t vert(double x, double y, double z, double u, uint32_t kind) { c.verts.push_back({float(x), float(y), float(z), float(u), now | kind << 28}); return uint32_t(c.verts.size() - 1); }
    void quad(std::array<double, 3> a, std::array<double, 3> b, std::array<double, 3> d, std::array<double, 3> e, uint32_t kind, double u0, double u1) {
        const uint32_t i = vert(a[0], a[1], a[2], u0, kind); vert(b[0], b[1], b[2], u1, kind); vert(d[0], d[1], d[2], u1, kind); vert(e[0], e[1], e[2], u0, kind); auto& t = bin(c.info[now].x, c.info[now].y); for (uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u}) t.push_back(i + k);
    }
    void tri(std::array<double, 3> a, std::array<double, 3> b, std::array<double, 3> d, uint32_t kind, double u0 = 0, double u1 = 1) { const uint32_t i = vert(a[0], a[1], a[2], u0, kind); vert(b[0], b[1], b[2], u1, kind); vert(d[0], d[1], d[2], (u0 + u1) / 2, kind); auto& t = bin(c.info[now].x, c.info[now].y); for (uint32_t k = 0; k < 3; k++) t.push_back(i + k); }

    // Materiał bryły (rodzaj 15): barwa i wzór. 0 gładki, 1 cegła, 2 dachówka, 3 brąz, 4 płótno, 5 miedź na rąbek, 6 deski, 7 zegar, 8 okno, 9 lampa, 10 klapki dachu lukarny
    enum { STONE, BRICK, TILE, BRONZE, CANVAS, COPPER, WOOD, CLOCK, PANE, LAMP, LEAVES, PLAIN, TUNNEL };
    void solid(double x, double y, double base, Rgb8 k, uint32_t pattern) { begin(x, y, base, 9, 9, rgb(k) | pattern << 16); }
    static constexpr uint32_t K = 15;
    void box(P2 m, P2 ax, double hx, double hy, double z0, double z1, double taper = 1) {
        const P2 ay{-ax[1], ax[0]}; auto p = [&](double i, double j, double z, double s) { return std::array<double, 3>{m[0] + ax[0] * i * hx * s + ay[0] * j * hy * s, m[1] + ax[1] * i * hx * s + ay[1] * j * hy * s, z}; };
        const double q[4][2]{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}; double u = 0; const double thin = std::min({hx, hy, (z1 - z0) / 2}), c2 = taper == 1 && thin > .018 ? std::min(.018, thin * .30) : 0; // faza jak bevel w Blenderze: ścięta krawędź łapie światło, a ostra wygląda jak z papieru
        if (c2 == 0) { for (int k = 0; k < 4; k++) { const double *a = q[k], *b = q[(k + 1) % 4], l = 2 * (k & 1 ? hy : hx); quad(p(a[0], a[1], z0, 1), p(b[0], b[1], z0, 1), p(b[0], b[1], z1, taper), p(a[0], a[1], z1, taper), K, u, u + l); u += l; }
            quad(p(-1, -1, z1, taper), p(1, -1, z1, taper), p(1, 1, z1, taper), p(-1, 1, z1, taper), K, 0, 2 * hx); return; }
        const double cx = 1 - c2 / hx, cy = 1 - c2 / hy, zt = z1 - c2; auto at = [&](int k, int side, double z, bool in) { const double sx = q[k][0], sy = q[k][1]; return in ? p(sx * cx, sy * cy, z, 1) : side ? p(sx, sy * cy, z, 1) : p(sx * cx, sy, z, 1); }; // side 0: punkt na ścianie y, 1: na ścianie x
        for (int k = 0; k < 4; k++) { const int n = (k + 1) % 4, s0 = k & 1; const double l = 2 * (s0 ? hy : hx); quad(at(k, s0, z0, false), at(n, s0, z0, false), at(n, s0, zt, false), at(k, s0, zt, false), K, u, u + l); quad(at(k, s0, zt, false), at(n, s0, zt, false), at(n, s0, z1, true), at(k, s0, z1, true), K, u, u + l); u += l;
            quad(at(n, s0, z0, false), at(n, !s0, z0, false), at(n, !s0, zt, false), at(n, s0, zt, false), K, u, u + c2); tri(at(n, s0, zt, false), at(n, !s0, zt, false), at(n, 0, z1, true), K, u, u + c2); }
        quad(at(0, 0, z1, true), at(1, 0, z1, true), at(2, 0, z1, true), at(3, 0, z1, true), K, 0, 2 * hx);
    }
    // Bryła obrotowa: pary (promień, wysokość) od dołu.
    void lathe(P2 m, std::initializer_list<P2> shape, int n = 16, double turn = 0) {
        const P2* o = shape.begin(); for (size_t s = 1; s < shape.size(); s++) for (int k = 0; k < n; k++) {
            const double a = 2 * std::numbers::pi * k / n + turn, b = 2 * std::numbers::pi * (k + 1) / n + turn, r0 = o[s - 1][0], r1 = o[s][0], z0 = o[s - 1][1], z1 = o[s][1], w = std::max(r0, r1) * 2 * std::numbers::pi / n;
            quad({m[0] + r0 * std::cos(a), m[1] + r0 * std::sin(a), z0}, {m[0] + r0 * std::cos(b), m[1] + r0 * std::sin(b), z0}, {m[0] + r1 * std::cos(b), m[1] + r1 * std::sin(b), z1}, {m[0] + r1 * std::cos(a), m[1] + r1 * std::sin(a), z1}, K, k * w, (k + 1) * w); }
    }
    // Rura o zmiennej grubości przez kolejne punkty (x, y, z, promień): ręce, ogon, postać.
    void tube(P2 m, P2 ax, std::initializer_list<std::array<double, 4>> path, int n = 10) {
        const P2 ay{-ax[1], ax[0]}; std::vector<std::array<double, 4>> p(path); auto at = [&](size_t i, int k) {
            const auto &a = p[i ? i - 1 : 0], &b = p[std::min(i + 1, p.size() - 1)]; dvec3 d = normalize(dvec3{b[0] - a[0], b[1] - a[1], b[2] - a[2]}), e = normalize(cross(d, std::abs(d.z) > .9 ? dvec3{1, 0, 0} : dvec3{0, 0, 1})), f = cross(d, e);
            const double t = 2 * std::numbers::pi * k / n; const dvec3 q = dvec3{p[i][0], p[i][1], p[i][2]} + (e * std::cos(t) + f * std::sin(t)) * p[i][3]; return std::array<double, 3>{m[0] + ax[0] * q.x + ay[0] * q.y, m[1] + ax[1] * q.x + ay[1] * q.y, q.z}; };
        for (size_t i = 1; i < p.size(); i++) for (int k = 0; k < n; k++) quad(at(i - 1, k), at(i - 1, k + 1), at(i, k + 1), at(i, k), K, k * .1, k * .1 + .1);
    }

    static bool close0(double x, double y) { return std::hypot(x - MIDDLE[0], y - MIDDLE[1]) < 75; }
    static constexpr double GROUND = 4.0, FLOOR = 3.05, ATTIC = 1.9; // jak w shaders/oldtown.glsl
    // Kamienica: f0, f1 front od lewej (patrząc z zewnątrz), b0, b1 tył.
    void house(P2 f0, P2 f1, P2 b0, P2 b1, const House& h, uint32_t random) {
        const double W = std::hypot(f1[0] - f0[0], f1[1] - f0[1]), D = (std::hypot(b0[0] - f0[0], b0[1] - f0[1]) + std::hypot(b1[0] - f1[0], b1[1] - f1[1])) / 2, x = (f0[0] + b1[0]) / 2, y = (f0[1] + b1[1]) / 2, base = c.height((f0[0] + f1[0]) / 2, (f0[1] + f1[1]) / 2);
        const double E = GROUND + h.floors * FLOOR + (h.attic ? ATTIC : 0) + .45, ridge = std::min(D * .40, 6.4), rise = ridge * .98, H = E + rise; uint32_t open = 0; const std::string g = h.ground; for (size_t i = 0; i < g.size() && i < 4; i++) open |= uint32_t(g[i] == 'P' ? 1 : g[i] == 'S' ? 2 : g[i] == '.' ? 3 : 0) << (2 * i);
        const P2 ax{(f1[0] - f0[0]) / W, (f1[1] - f0[1]) / W}, in{((b0[0] + b1[0]) - (f0[0] + f1[0])) / (2 * D), ((b0[1] + b1[1]) - (f0[1] + f1[1])) / (2 * D)};
        auto lerp = [&](double s, double t, double z) { const double px = f0[0] + (f1[0] - f0[0]) * s, py = f0[1] + (f1[1] - f0[1]) * s, qx = b0[0] + (b1[0] - b0[0]) * s, qy = b0[1] + (b1[1] - b0[1]) * s; return std::array<double, 3>{px + (qx - px) * t, py + (qy - py) * t, z}; };
        const uint32_t seed = rgb(h.wall) | rgb(h.base) << 15 | 1u << 31, extra = uint32_t(h.axes) | uint32_t(h.floors) << 3 | uint32_t(h.attic) << 6 | uint32_t(h.trim) << 7 | uint32_t(h.darkFrames) << 11 | open << 12 | (random & 1023) << 20; const double r = ridge / D;
        begin(x, y, base, E, H, seed, extra, W);
        quad(lerp(0, 0, 0), lerp(1, 0, 0), lerp(1, 0, E), lerp(0, 0, E), 12, 0, W); quad(lerp(1, 1, 0), lerp(0, 1, 0), lerp(0, 1, E), lerp(1, 1, E), 13, 0, W);
        for (int s = 0; s < 2; s++) { quad(lerp(s, 0, 0), lerp(s, 1, 0), lerp(s, 1, E), lerp(s, 0, E), 13, 0, D); tri(lerp(s, 0, E), lerp(s, 1, E), lerp(s, r, H), 13, 0, D); }
        const double out = -.45 / D; const bool hidden = h.top == PARAPET; // za attyką dachu prawie nie widać
        begin(x, y, base, E, H, tileSeed(random), ROOF, W); const double low = E - (hidden ? 0 : .42);
        quad(lerp(-.005, hidden ? 0 : out, low), lerp(1.005, hidden ? 0 : out, low), lerp(1.005, r, H), lerp(-.005, r, H), 2, 0, W); quad(lerp(1.005, 1 - out, E - .3), lerp(-.005, 1 - out, E - .3), lerp(-.005, r, H), lerp(1.005, r, H), 2, 0, W);
        const Rgb8 stone{214, 200, 172}; const P2 mid{(f0[0] + f1[0]) / 2, (f0[1] + f1[1]) / 2}; auto deep = [&](double s, double t) { const auto q = lerp(s, t / D, 0); return P2{q[0], q[1]}; };
        solid(x, y, base, h.top == EAVE ? Rgb8{(h.wall.r * 2 + 214) / 3, (h.wall.g * 2 + 200) / 3, (h.wall.b * 2 + 172) / 3} : stone, STONE);
        box({mid[0] - in[0] * .10, mid[1] - in[1] * .10}, ax, W / 2 + .02, .22, E - .75, E - .42); box({mid[0] - in[0] * .05, mid[1] - in[1] * .05}, ax, W / 2, .16, GROUND - .12, GROUND + .10); // gzymsy
        {   // Rzeźba elewacji: parapety, opaski, gzymsy nad oknami i pasy między piętrami. Miejsca okien liczy tak samo oldFacade w oldtown.glsl.
            auto tint = [&](double k) { auto f = [&](int a, int b) { return int(std::clamp((a * .38 + b * .62) * k, 0., 255.)); }; return Rgb8{f(h.wall.r, 214), f(h.wall.g, 206), f(h.wall.b, 190)}; }; const double step1 = (W - .5) / h.axes, wide = std::min(1.12, step1 * .48); const bool rich = h.id > 0 && close0(x, y);
            auto slab2 = [&](double u, double hw, double z0, double z1, double out2, double taper = 1) { const P2 q = deep(u / W, -out2 / 2 + .01); box(q, ax, hw, out2 / 2 + .01, z0, z1, taper); };
            for (int fy = 0; fy < h.floors; fy++) { const double zf = GROUND + fy * FLOOR, tall = 1.82 - .10 * fy, sill = zf + .80;
                solid(x, y, base, tint(1.04), STONE); if (fy && h.trim % 3 != 0) slab2(W / 2, W / 2 - .01, zf - .03, zf + .07, .07);
                for (int k = 0; k < h.axes; k++) { const double u = .25 + (k + .5) * step1; slab2(u, wide / 2 + .23, sill - .22, sill - .09, .13);
                    if (h.trim == BANDS || h.trim % 2 || fy == 0) { slab2(u, wide / 2 + .20, sill + tall + .13, sill + tall + .20, .10); slab2(u, wide / 2 + .26, sill + tall + .20, sill + tall + .27, .17); }
                    if (rich) { slab2(u, wide / 2 + .14, sill + tall, sill + tall + .13, .045); for (int e = -1; e < 2; e += 2) slab2(u + e * (wide / 2 + .07), .07, sill - .09, sill + tall, .045); } } }
            solid(x, y, base, tint(.98), STONE); box({mid[0] - in[0] * .06, mid[1] - in[1] * .06}, ax, W / 2 + .01, .16, E - .92, E - .75); const int teeth = std::min(40, int(W / .42)); if (rich) for (int k = 0; k < teeth; k++) slab2((k + .5) * W / teeth, .07, E - .88, E - .75, .30); // ząbki pod gzymsem
        }
        if (h.top == PARAPET) {
            box(deep(.5, .12), ax, W / 2, .16, E - .42, E + .95); box(deep(.5, .10), ax, W / 2 + .04, .24, E + .95, E + 1.12);
            for (int k = 0; k < 7; k++) { const double s = (k + .5) / 7, tall = k == 3 ? 1.5 : k & 1 ? .55 : .95; lathe(deep(s, .12), {{.26, E + 1.12}, {.30, E + 1.12 + tall * .35}, {.12, E + 1.12 + tall * .65}, {.17, E + 1.12 + tall * .82}, {.01, E + 1.12 + tall}}, 8); }
        } else if (h.top == GABLE) {
            begin(x, y, base, E, H, rgb(h.wall) | STONE << 16); const double g2 = std::min(W * .34, 3.2); auto a = lerp(.02, -.02 / D, E - .42), b = lerp(.98, -.02 / D, E - .42), t = lerp(.5, -.02 / D, E + g2); tri(a, b, t, K, 0, W);
            solid(x, y, base, stone, STONE); for (int s = 0; s < 2; s++) { auto p = lerp(s ? .99 : .01, -.25 / D, E - .42), q = lerp(.5, -.25 / D, E + g2 + .05), p2 = lerp(s ? .99 : .01, .6 / D, E - .20), q2 = lerp(.5, .6 / D, E + g2 + .28), p3 = p, q3 = q; p3[2] += .28; q3[2] += .28; quad(p, q, q3, p3, K, 0, W / 2); quad(p3, q3, q2, p2, K, 0, W / 2); }
            lathe(deep(.5, -.02), {{.52, E + g2 * .32}, {.52, E + g2 * .32 + .01}}, 12);
        } else if (h.top == TWIN) {
            for (int s = 0; s < 2; s++) { begin(x, y, base, E, H, rgb(h.wall) | STONE << 16); auto a = lerp(s * .5 + .02, 0, E - .42), b = lerp(s * .5 + .48, 0, E - .42), t = lerp(s * .5 + .25, 0, E + 2.5), t2 = lerp(s * .5 + .25, 4.2 / D, E + 2.5); tri(a, b, t, K, 0, W / 2); solid(x, y, base, {120, 116, 114}, COPPER); quad(a, t, t2, lerp(s * .5 + .02, 1.2 / D, E - .2), K, 0, 3); quad(b, t, t2, lerp(s * .5 + .48, 1.2 / D, E - .2), K, 0, 3); }
        }
        const double slope = rise / ridge;
        for (int k = 0; k < h.dormers; k++) { // lukarny
            const double s = (k + .5) / h.dormers, t0 = 1.0, z0 = E - .42 + (t0 + .45) * slope * .97, wide = std::min(.62, W / h.dormers * .32), tall = 1.45, t1 = t0 + (tall + .35) / slope; solid(x, y, base, {78, 76, 76}, COPPER);
            const P2 a = deep(s, (t0 + t1) / 2); box(a, ax, wide + .13, (t1 - t0) / 2, z0 - .1, z0 + tall); auto l = [&](double o, double t, double z) { const P2 q = deep(s, t); return std::array<double, 3>{q[0] + ax[0] * o, q[1] + ax[1] * o, z}; };
            tri(l(-wide - .25, t0 - .08, z0 + tall), l(wide + .25, t0 - .08, z0 + tall), l(0, t0 - .08, z0 + tall + .5), K); quad(l(-wide - .25, t0 - .15, z0 + tall), l(0, t0 - .15, z0 + tall + .55), l(0, t1 + .7, z0 + tall + .55), l(-wide - .25, t1 + .2, z0 + tall), K, 0, 1); quad(l(wide + .25, t0 - .15, z0 + tall), l(0, t0 - .15, z0 + tall + .55), l(0, t1 + .7, z0 + tall + .55), l(wide + .25, t1 + .2, z0 + tall), K, 0, 1);
            begin(x, y, base, 1, 1, rgb({232, 232, 228}) | PANE << 16 | (random + uint32_t(k)) % 16 << 24, 0, 0); c.info[now].x = float(a[0]); c.info[now].y = float(a[1]); quad(l(-wide, t0 - .02, z0 + .12), l(wide, t0 - .02, z0 + .12), l(wide, t0 - .02, z0 + tall - .06), l(-wide, t0 - .02, z0 + tall - .06), K, -1, 1);
        }
        double crown = H;
        if (h.lantern) { // „latarnia”: nadbudówka doświetlająca klatkę schodową
            const double s0 = .5 - std::min(.36, 2.9 / W), s1 = 1 - s0, t0 = ridge - 1.2, t1 = std::min(ridge + 3.6, D - 1), top = H + 2.6; const double w = (s1 - s0) * W; begin(x, y, base, top, top, rgb(h.tower) | rgb(h.tower) << 15 | 1u << 31, random << 20 | 1u << 11, w); auto l = [&](double s, double t, double z) { return lerp(s, t / D, z); }; quad(l(s0, t0, H - 1.6), l(s1, t0, H - 1.6), l(s1, t0, top), l(s0, t0, top), 14, 0, w); quad(l(s1, t1, H - 3), l(s0, t1, H - 3), l(s0, t1, top), l(s1, t1, top), 13, .2, w); for (double s : {s0, s1}) { quad(l(s, t0, H - 1.6), l(s, t1, H - 3), l(s, t1, top), l(s, t0, top), 13, .2, .3); tri(l(s, t0, top), l(s, t1, top), l(s, (t0 + t1) / 2, top + 1.7), 13, .2, .3); }
            begin(x, y, base, top, top, tileSeed(random + 3), ROOF); const double e = .035; quad(l(s0 - e, t0 - .4, top - .15), l(s1 + e, t0 - .4, top - .15), l(s1 + e, (t0 + t1) / 2, top + 1.75), l(s0 - e, (t0 + t1) / 2, top + 1.75), 2, 0, w); quad(l(s1 + e, t1 + .4, top - .15), l(s0 - e, t1 + .4, top - .15), l(s0 - e, (t0 + t1) / 2, top + 1.75), l(s1 + e, (t0 + t1) / 2, top + 1.75), 2, 0, w); crown = top + 1.2;
        }
        solid(x, y, base, random & 4 ? Rgb8{226, 220, 208} : random & 2 ? Rgb8{190, 172, 146} : Rgb8{146, 84, 66}, random & 6 ? STONE : BRICK); // kominy na ścianach ogniowych
        for (int s = 0; s < 2; s++) if (random >> (4 + s) & 3) { const P2 q = deep(s ? 1 - .35 / W : .35 / W, ridge + (s ? 1.1 : -.6)); box(q, in, .85 + .25 * s, .32, E + 1, H + 1.5 + .7 * s); box(q, in, .95 + .25 * s, .42, H + 1.5 + .7 * s, H + 1.66 + .7 * s); }
        // Rynny na styku domów i anteny na dachach: drobiazgi, których brak najszybciej zdradza model.
        solid(x, y, base, random & 8 ? Rgb8{70, 58, 50} : Rgb8{120, 124, 122}, BRONZE); lathe(deep(.012, -.12), {{.062, .02}, {.062, E - .6}}, 6); { const P2 q = deep(.012, -.12); box(q, ax, .11, .09, E - .75, E - .5); }
        if (random % 5 < 3) { const P2 q = deep(.2 + .6 * ((random >> 3) % 8) / 8., ridge); solid(x, y, base, {60, 60, 62}, BRONZE); lathe(q, {{.022, H - .3}, {.018, H + 2.6}}, 5); for (int k = 0; k < 5; k++) box({q[0], q[1]}, (random >> 6) & 1 ? ax : in, .55 - .07 * k, .012, H + 1.7 + .17 * k, H + 1.72 + .17 * k); }
        if (h.id == 44064) { solid(x, y, base, {206, 200, 188}, STONE); const P2 q = deep(.5, -.55); box(q, ax, 2.7, .55, GROUND + .10, GROUND + .28); solid(x, y, base, {34, 34, 36}, BRONZE); for (int k = 0; k <= 26; k++) box({q[0] + ax[0] * (-2.65 + 5.3 * k / 26) - in[0] * .5, q[1] + ax[1] * (-2.65 + 5.3 * k / 26) - in[1] * .5}, ax, .014, .014, GROUND + .28, GROUND + 1.2); box({q[0] - in[0] * .5, q[1] - in[1] * .5}, ax, 2.7, .03, GROUND + 1.2, GROUND + 1.26); } // balkon białej kamienicy
        if (h.id > 0 && (random >> 9) % 5 < 2 && std::string(h.ground).find('S') != std::string::npos) { const size_t at = std::string(h.ground).find('S'); const double sx = (.25 + (double(at) + .5) * (W - .5) / h.axes) / W; auto l = [&](double o2, double t, double z) { const P2 q = deep(sx, t); return std::array<double, 3>{q[0] + ax[0] * o2, q[1] + ax[1] * o2, z}; }; const Rgb8 cloth[] = {{150, 48, 40}, {216, 206, 184}, {44, 72, 58}, {186, 120, 60}}; solid(x, y, base, cloth[(random >> 13) % 4], CANVAS); quad(l(-1.15, -1.25, 2.55), l(1.15, -1.25, 2.55), l(1.15, -.02, 3.35), l(-1.15, -.02, 3.35), K, 0, 2); quad(l(-1.15, -1.25, 2.33), l(1.15, -1.25, 2.33), l(1.15, -1.25, 2.55), l(-1.15, -1.25, 2.55), K, 0, 2); } // markiza
        (void)crown;
    }
    static uint32_t tileSeed(uint32_t n) { for (uint32_t k = (n * 977u + 11u) & 0xFFFFFFF;; k += 7919u) { uint32_t x = k + 3u; x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; if (float(x >> 8) / 16777216.f < .60f) return k; } } // numer, dla którego roof() wybiera ceramiczną dachówkę
};

inline void build(City& c) {
    if (c.name != "miasto-warszawa" || c.info.size() < 45000) return;
    using M = Maker; Maker m{c}; const size_t old = c.info.size(), oldVerts = c.verts.size(); std::map<uint32_t, std::vector<P2>> foot; std::set<uint32_t> gone;
    auto close = [&](uint32_t id, P2 p, double r) { return std::hypot(c.info[id].x - p[0], c.info[id].y - p[1]) < r; };
    // Obrysy budynków w promieniu 330 m od Rynku: dolne krawędzie ścian.
    std::vector<uint8_t> near(old); for (uint32_t i = 0; i < old; i++) near[i] = close(i, MIDDLE, 420);
    for (size_t i = 0; i + 3 < oldVerts; i++) { const auto& v = c.verts[i]; const uint32_t id = v.id & 0xFFFFFFF; if (v.id >> 28 == 0 && near[id]) { foot[id].push_back({v.x, v.y}); i += 3; } }
    // Rynek nie zgodzi się z inną wersją mapy: numery budynków są z konkretnego pliku, więc sprawdzamy miejsce.
    for (auto& h : HOUSES) if (!foot.count(uint32_t(h.id)) || !close(uint32_t(h.id), MIDDLE, 75)) { std::printf("Starówka: inny plik miasta, zostają zwykłe domy\n"); return; }

    // Front to krawędź najbliższa punktowi, przed którym jest wolne miejsce. Zwraca f0, f1, b0, b1 (od lewej, patrząc z zewnątrz).
    auto frame = [&](const std::vector<P2>& f, P2 toward, std::array<P2, 4>& o) {
        size_t best = 0; double score = -1e9; const size_t n = f.size(); double cx = 0, cy = 0; for (auto& p : f) cx += p[0] / double(n), cy += p[1] / double(n);
        for (size_t i = 0; i < n; i++) { const P2 a = f[i], b = f[(i + 1) % n]; const double l = std::hypot(b[0] - a[0], b[1] - a[1]); if (l < 3) continue; const double mx = (a[0] + b[0]) / 2, my = (a[1] + b[1]) / 2, tx = toward[0] - mx, ty = toward[1] - my, d = std::hypot(tx, ty); double nx = (b[1] - a[1]) / l, ny = -(b[0] - a[0]) / l; if (nx * (mx - cx) + ny * (my - cy) < 0) nx = -nx, ny = -ny; const double s = (nx * tx + ny * ty) / d * 3 + l * .02 - d * .01; if (s > score) score = s, best = i; }
        P2 a = f[best], b = f[(best + 1) % n]; const double l = std::hypot(b[0] - a[0], b[1] - a[1]); P2 ax{(b[0] - a[0]) / l, (b[1] - a[1]) / l}, in{-ax[1], ax[0]}; if ((cx - a[0]) * in[0] + (cy - a[1]) * in[1] < 0) in = {-in[0], -in[1]};
        double lo = 1e9, hi = -1e9, deep = 0; for (auto& p : f) { const double s = (p[0] - a[0]) * ax[0] + (p[1] - a[1]) * ax[1], t = (p[0] - a[0]) * in[0] + (p[1] - a[1]) * in[1]; lo = std::min(lo, s); hi = std::max(hi, s); deep = std::max(deep, t); } if (n > 4) lo = std::max(lo, -1.5), hi = std::min(hi, l + 2.5); else lo = 0, hi = l;
        P2 p{a[0] + ax[0] * lo, a[1] + ax[1] * lo}, q{a[0] + ax[0] * hi, a[1] + ax[1] * hi}; if (ax[0] * in[1] - ax[1] * in[0] < 0) std::swap(p, q); // lewy brzeg z punktu widzenia przechodnia
        o = {p, q, P2{p[0] + in[0] * deep, p[1] + in[1] * deep}, P2{q[0] + in[0] * deep, q[1] + in[1] * deep}}; return deep > 5 && std::hypot(q[0] - p[0], q[1] - p[1]) > 4;
    };
    c.clear = {{MIDDLE[0], MIDDLE[1], 62}, {-105, 1372, 48}, {-330, 1732, 30}}; uint32_t seed = 101;
    if (c.cells) { // Rynek jest równy, a pomiar z kosmosu nie: bez tego cokół Syrenki wisiał z jednej strony nad brukiem
        const double z = c.height(MIDDLE[0], MIDDLE[1]); for (int j = 0; j < c.cells; j++) for (int i = 0; i < c.cells; i++) { const double x = (i + .5) / c.cells * 2 * c.half - c.half, y = (j + .5) / c.cells * 2 * c.half - c.half, d = std::hypot(x - MIDDLE[0], y - MIDDLE[1]); if (d > 84) continue; auto& h = c.relief[(size_t(j) * size_t(c.cells) + size_t(i)) * 2]; double t = std::clamp((84 - d) / 26, 0., 1.); t = t * t * (3 - 2 * t); h = uint16_t(std::lround(h + ((z + 100) * 50 - h) * t)); }
    }
    if (c.cells) { // Trasa W-Z: tunel pod placem Zamkowym. Położenie z OpenStreetMap, wysokości z modelu terenu GUGiK.
        const P2 a{-261, 1279}, d{.9924, .1234}, side{-.1234, .9924}; auto on = [&](double s, double o) { return P2{a[0] + d[0] * s + side[0] * o, a[1] + d[1] * s + side[1] * o}; };
        struct Mouth { double face, in, left, right; }; // odległość lica od wylotu, kierunek w głąb, szerokość muru
        for (Mouth w : {Mouth{-3.2, 1, -25, 17}, Mouth{199., -1, -15, 19}}) {
            const P2 out = on(w.face - w.in * 7, 0), deep = on(w.face + w.in * 13, 0); const double road = c.height(out[0], out[1]), up = std::max(c.height(deep[0], deep[1]) - road, 7.2) + .05, hw = (w.right - w.left) / 2, mid = (w.right + w.left) / 2;
            const Rgb8 stone{196, 184, 160}; const P2 b = on(w.face + w.in * 6, mid), f = on(w.face, mid), lip = on(w.face - w.in * .10, 0); m.solid(b[0], b[1], road, stone, M::STONE); m.box(b, d, 6, hw, -1, up); m.box(on(w.face + w.in * .3, mid), d, .32, hw, up - .1, up + 1.0); m.box(on(w.face + w.in * .3, mid), d, .46, hw + .1, up + 1.0, up + 1.18); m.box(on(w.face, mid), d, .16, hw, up - .55, up - .25); (void)f;
            for (int k = -1; k < 2; k += 2) m.box(on(w.face, k * 8.6), d, .30, .6, -1, 6.5); m.box(on(w.face, 0), d, .30, 9.2, 5.6, 6.5); // obramienie wlotu
            m.solid(lip[0], lip[1], road, {40, 40, 40}, M::TUNNEL); auto p = [&](double o, double z) { const P2 q = on(w.face - w.in * .04, o * -w.in); return std::array<double, 3>{q[0], q[1], z}; }; m.quad(p(-8, .02), p(8, .02), p(8, 5.6), p(-8, 5.6), M::K, -8, 8);
            c.gates.push_back({on(w.face, 0)[0], on(w.face, 0)[1], d[0] * w.in, d[1] * w.in, 7.6});
        }
    }
    for (auto& h : HOUSES) {
        std::array<P2, 4> o; if (!frame(foot[uint32_t(h.id)], MIDDLE, o)) continue; auto mix2 = [](P2 a, P2 b, double t) { return P2{a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t}; };
        m.house(mix2(o[0], o[1], h.from), mix2(o[0], o[1], h.to), mix2(o[2], o[3], h.from), mix2(o[2], o[3], h.to), h, seed = seed * 1103515245u + 12345u); gone.insert(uint32_t(h.id));
    }
    // Pozostałe kamienice Starego Miasta: ten sam typ domu, barwy z tej samej palety, front od strony ulicy.
    const Rgb8 palette[] = {{222, 190, 140}, {206, 150, 118}, {196, 172, 130}, {228, 212, 176}, {178, 132, 98}, {214, 134, 108}, {164, 168, 140}, {226, 192, 110}, {186, 178, 170}, {208, 168, 150}, {232, 226, 210}, {190, 146, 92}}; const char* doors[] = {"oPo", "SPo", "PoS", "oPS", "Poo"};
    for (auto& [id, f] : foot) {
        if (gone.count(id) || f.size() != 4 || !close(id, {-195, 1590}, 285) || c.info[id].low > 1 || c.info[id].height < 9 || c.info[id].area > 420 || c.info[id].x > -75 || c.info[id].seed == 0) continue;
        P2 street{}; double open = 1e9; for (size_t i = 0; i < 4; i++) { const P2 a = f[i], b = f[(i + 1) % 4]; const double l = std::hypot(b[0] - a[0], b[1] - a[1]); if (l < 4) continue; double nx = (b[1] - a[1]) / l, ny = -(b[0] - a[0]) / l; const double mx = (a[0] + b[0]) / 2, my = (a[1] + b[1]) / 2; if (nx * (mx - c.info[id].x) + ny * (my - c.info[id].y) < 0) nx = -nx, ny = -ny; const double e = c.edge(mx + nx * 4.5, my + ny * 4.5, 3) + c.edge(mx + nx * 2.2, my + ny * 2.2, 3) + .15 * l; if (e < open) open = e, street = {mx + nx * 9, my + ny * 9}; }
        std::array<P2, 4> o; if (open > -1 || !frame(f, street, o)) continue; const double w = std::hypot(o[1][0] - o[0][0], o[1][1] - o[0][1]); if (w > 17) continue; seed = seed * 1103515245u + 12345u; const uint32_t r = seed >> 8;
        const Rgb8 wall = palette[r % 12], base = palette[(r >> 4) % 12]; House h{int(id), 0, 1, wall, r & 1024 ? base : wall, std::clamp(int(w / 2.7), 2, 5), 2 + int((r >> 12) % 3 > 0) + int((r >> 14) % 5 == 0), (r >> 17) % 4 == 0, Trim((r >> 19) % 8), bool(r >> 11 & 1), int((r >> 5) % 4), (r >> 7) % 6 == 0, (r >> 9) % 9 == 0 ? GABLE : EAVE, doors[(r >> 3) % 5], palette[(r >> 6) % 12]}; m.house(o[0], o[1], o[2], o[3], h, seed); gone.insert(id);
    }

    const P2 E1{1, 0}; auto ground = [&](P2 p) { return c.height(p[0], p[1]); }; const P2 S = MIDDLE; const double sz = ground(S);
    {   // Syrenka na cokole, wokół niej krąg z piaskowca
        m.solid(S[0], S[1], sz, {206, 156, 98}, M::STONE); m.lathe(S, {{5.2, -.3}, {5.2, .20}, {5.05, .25}, {2.6, .31}, {2.55, .27}, {2.3, .30}, {0, .34}}, 48); m.solid(S[0], S[1], sz, {70, 70, 72}, M::STONE); m.lathe(S, {{6.0, -.2}, {6.0, .015}, {5.2, .02}}, 48);
        const P2 ax{-.755, -.656}; m.solid(S[0], S[1], sz, {222, 210, 184}, M::STONE); m.box(S, ax, 1.20, 1.20, .28, 1.95); /* sama Syrenka: tools/make_statue.py, rysuje ją Renderer::pickCars */
        for (int k = 0; k < 46; k++) { // gołębie
            uint32_t r = uint32_t(k) * 2654435761u; r ^= r >> 13; const double t = (r % 6283) / 1000., d = 7 + (r >> 13) % 170 / 10.; const P2 p{S[0] + d * std::cos(t), S[1] + d * std::sin(t)}; if (c.edge(p[0], p[1], 3) > -3) continue; const double f = (r >> 7) % 628 / 100.; const P2 e{std::cos(f), std::sin(f)}; const Rgb8 grey = k % 7 == 0 ? Rgb8{196, 192, 188} : k % 3 ? Rgb8{98, 102, 112} : Rgb8{66, 68, 78}; m.solid(p[0], p[1], ground(p), grey, M::STONE);
            const double peck = k % 3 == 0 ? .10 : 0; m.tube(p, e, {{-.19, 0, .085, .012}, {-.10, 0, .10, .045}, {.0, 0, .115, .062}, {.075, 0, .135 - peck * .3, .045}, {.11, 0, .185 - peck, .024}, {.135, 0, .205 - peck * 1.2, .024}, {.175, 0, .195 - peck * 1.3, .004}}, 6); m.solid(p[0], p[1], ground(p), {150, 70, 60}, M::STONE); m.box(p, e, .008, .025, .0, .07);
        }
    }
    auto lamp = [&](P2 p) { // latarnia z dwoma kloszami
        const double z = ground(p); m.solid(p[0], p[1], z, {38, 40, 40}, M::BRONZE); m.lathe(p, {{.20, 0}, {.16, .7}, {.07, .95}, {.055, 3.7}, {.09, 3.8}, {.02, 4.5}}, 16); m.tube(p, E1, {{-.55, 0, 3.75, .02}, {-.3, 0, 3.9, .025}, {0, 0, 3.7, .03}, {.3, 0, 3.9, .025}, {.55, 0, 3.75, .02}}, 6);
        for (double s : {-.55, .55}) { m.solid(p[0], p[1], z, {38, 40, 40}, M::BRONZE); m.lathe({p[0] + s, p[1]}, {{.06, 4.28}, {.24, 4.2}, {.03, 4.45}}, 6); m.solid(p[0], p[1], z, {255, 236, 190}, M::LAMP); m.lathe({p[0] + s, p[1]}, {{.10, 3.78}, {.20, 4.2}}, 6); }
    };
    const P2 a1{.755, .656}, a2{-.656, .755}; // osie Rynku: wzdłuż strony Zakrzewskiego i ku stronie Dekerta
    auto on = [&](double u, double v) { return P2{S[0] + a1[0] * u + a2[0] * v, S[1] + a1[1] * u + a2[1] * v}; };
    for (P2 q : {P2{-24, 27}, {24, 27}, {-24, -29}, {24, -29}}) lamp(on(q[0], q[1]));
    // Ogródki kawiarniane: rzędy białych parasoli za drewnianym płotkiem, przy trzech stronach Rynku.
    auto garden = [&](double u0, double u1, double v0, double v1) {
        gardens.push_back({u0, u1, v0, v1});
        for (double u = u0 + 2; u < u1 - 1; u += 4.1) for (double v = v0 + 2; v < v1 - 1; v += 4.1) { const P2 p = on(u, v); const double z = ground(p); m.solid(p[0], p[1], z, {120, 116, 110}, M::STONE); m.lathe(p, {{.035, 0}, {.035, 2.5}}, 6); m.solid(p[0], p[1], z, {244, 241, 232}, M::CANVAS); m.box(p, a1, 1.92, 1.92, 2.22, 2.40); m.box(p, a1, 1.92, 1.92, 2.40, 3.10, .03); m.solid(p[0], p[1], z, {96, 62, 42}, M::WOOD); for (int k = 0; k < 2; k++) { const P2 t{p[0] + a1[0] * (k ? .95 : -.95), p[1] + a1[1] * (k ? .95 : -.95)}; m.lathe(t, {{.05, 0}, {.05, .72}, {.44, .735}, {.45, .745}, {.45, .765}, {.44, .775}, {0, .775}}, 28); for (int s = -1; s < 2; s += 2) { const P2 e{t[0] + a2[0] * s * .8, t[1] + a2[1] * s * .8}; seats.push_back({e[0], e[1], std::atan2(t[1] - e[1], t[0] - e[0])}); m.box(e, a1, .21, .21, .41, .46); for (int q = 0; q < 4; q++) m.box({e[0] + a1[0] * (q & 1 ? .18 : -.18) + a2[0] * (q & 2 ? .18 : -.18), e[1] + a1[1] * (q & 1 ? .18 : -.18) + a2[1] * (q & 2 ? .18 : -.18)}, a1, .02, .02, 0, .41); m.box({e[0] + a2[0] * s * .2, e[1] + a2[1] * s * .2}, a1, .22, .03, .46, .92); } } }
        auto rail = [&](double ua, double va, double ub, double vb) { const double l = std::hypot(ub - ua, vb - va); const int n = std::max(1, int(l / 2)); for (int k = 0; k < n; k++) { const double t = (k + .5) / n; const P2 p = on(ua + (ub - ua) * t, va + (vb - va) * t), d{(a1[0] * (ub - ua) + a2[0] * (vb - va)) / l, (a1[1] * (ub - ua) + a2[1] * (vb - va)) / l}; const double z = ground(p); m.solid(p[0], p[1], z, {104, 66, 44}, M::WOOD); m.box(p, d, l / n * .5, .16, 0, .52); if ((k * 7 + int(ua)) % 3) for (int j = -1; j < 2; j++) cityBushes.push_back({float(p[0] + d[0] * j * .5), float(p[1] + d[1] * j * .5), float(z + .47), .27f + .05f * float((k * 5 + j * 3 + 9) % 4) / 3, uint32_t(cities.size())}); } };
        rail(u0, v0, u1, v0); rail(u0, v1, u1, v1); rail(u0, v0, u0, v1); rail(u1, v0, u1, v1);
    };
    auto board = [&](double u, double v, Rgb8 k) { const P2 p = on(u, v); const double z = ground(p); m.solid(p[0], p[1], z, {92, 60, 38}, M::WOOD); m.box(p, a1, .34, .06, .02, 1.12); m.solid(p[0], p[1], z, k, M::STONE); m.box({p[0] - a2[0] * .02, p[1] - a2[1] * .02}, a1, .29, .055, .16, 1.04); };
    for (double u : {-15.5, -3., 9.}) board(u, -16.2, {38, 40, 40}); for (double u : {-6., 13.5}) board(u, -16.3, {176, 60, 44}); board(-17.6, 6, {38, 40, 40}); board(17.4, -6, {38, 40, 40});
    garden(-17, 17, -26, -17); garden(-27.5, -18.5, -9, 14); garden(18.5, 27.5, -14, 9);
    for (P2 q : {P2{-9, 12}, {9, 12}, {0, 20}}) { const P2 p = on(q[0], q[1]); m.solid(p[0], p[1], ground(p), {96, 58, 40}, M::WOOD); m.box(p, a1, .95, .22, .40, .46); m.box({p[0] - a2[0] * .24, p[1] - a2[1] * .24}, a1, .95, .03, .46, .88); m.solid(p[0], p[1], ground(p), {36, 36, 36}, M::BRONZE); for (int s = -1; s < 2; s += 2) m.box({p[0] + a1[0] * s * .75, p[1] + a1[1] * s * .75}, a1, .04, .22, 0, .42); } // ławki
    for (P2 q : {P2{-14, -14}, {15, 14}}) { const P2 p = on(q[0], q[1]); m.solid(p[0], p[1], ground(p), {34, 38, 38}, M::BRONZE); m.lathe(p, {{.75, 0}, {.75, .07}, {.73, .09}, {.36, .1}, {.33, .14}, {.32, .3}, {.27, .37}, {.24, .42}, {.24, 1.35}, {.27, 1.37}, {.30, 1.42}, {.27, 1.50}, {.20, 1.6}, {.10, 1.75}, {.05, 1.95}, {.01, 2.05}}, 28); } // zdroje uliczne

    {   // Kolumna Zygmunta: 22 m razem z figurą króla
        const P2 q{-112.5, 1362.5}; const double z = ground(q); const P2 ax{.94, .34}; m.solid(q[0], q[1], z, {128, 124, 120}, M::STONE); for (int k = 0; k < 5; k++) m.box(q, ax, 4.2 - .5 * k, 4.2 - .5 * k, k ? .28 * k : -.4, .28 * (k + 1));
        m.solid(q[0], q[1], z, {84, 82, 82}, M::STONE); m.box(q, ax, 1.55, 1.55, 1.4, 3.0); m.solid(q[0], q[1], z, {150, 146, 140}, M::STONE); m.box(q, ax, 1.15, 1.15, 3.0, 6.2); m.box(q, ax, 1.4, 1.4, 6.2, 6.6); m.solid(q[0], q[1], z, {186, 176, 168}, M::STONE); m.lathe(q, {{.95, 6.6}, {.80, 7.0}, {.76, 7.2}, {.62, 15.6}, {.70, 15.7}}, 20);
        m.solid(q[0], q[1], z, {74, 78, 72}, M::BRONZE); m.lathe(q, {{.66, 15.7}, {.80, 16.2}, {1.05, 16.8}}, 12); m.solid(q[0], q[1], z, {132, 128, 124}, M::STONE); m.box(q, ax, 1.25, 1.25, 16.8, 17.3, 1.25); m.box(q, ax, .62, .62, 17.3, 18.9);
        m.solid(q[0], q[1], z, {64, 74, 68}, M::BRONZE); m.tube(q, ax, {{0, 0, 18.9, .42}, {0, 0, 19.6, .40}, {0, .03, 20.2, .30}, {0, 0, 20.8, .36}, {0, 0, 21.15, .14}, {0, 0, 21.25, .17}, {0, 0, 21.5, .16}, {0, 0, 21.62, .02}}, 12); m.tube(q, ax, {{-.2, -.25, 19.0, .35}, {-.25, -.32, 20.2, .28}, {-.1, -.1, 20.9, .2}}, 8); // król w płaszczu
        m.tube(q, ax, {{.25, 0, 20.75, .1}, {.6, .1, 20.4, .08}, {.72, .12, 20.7, .06}}, 6); m.tube(q, ax, {{.72, .12, 19.0, .055}, {.72, .12, 22.9, .055}}, 6); m.tube(q, ax, {{.38, .12, 22.2, .05}, {1.06, .12, 22.2, .05}}, 6); m.tube(q, ax, {{-.25, 0, 20.7, .1}, {-.6, .1, 20.3, .07}, {-.7, .3, 20.1, .06}, {-.95, .6, 20.9, .02}}, 6); // krzyż i szabla
    }
    // Zamek Królewski: czerwone mury, jasne obramienia, dachówka; w skrzydle od placu Wieża Zygmuntowska z zegarem.
    auto inCastle = [&](uint32_t id) { const double x = c.info[id].x, y = c.info[id].y; return x > -68 && x < 36 && y > 1366 && y < 1476; };
    const uint32_t red = Maker::rgb({206, 122, 98}) | Maker::rgb({206, 122, 98}) << 15 | 1u << 31, castleBits = 3u | 3u << 3 | uint32_t(SMOOTH) << 7 | 255u << 12; // same jedynki w parterze: równe rzędy okien z obramieniami
    std::set<uint32_t> castle, brick; for (auto& [id, f] : foot) { if (gone.count(id)) continue; if (inCastle(id) && c.info[id].height > 7) castle.insert(id); if (close(id, {-330, 1732}, 34)) brick.insert(id); }
    const uint32_t cathedral = 40414; const bool church = foot.count(cathedral) && close(cathedral, {-98, 1535}, 30); if (church) gone.insert(cathedral);
    for (uint32_t id : castle) gone.insert(id); // w mapie to kilkadziesiąt nachodzących kawałków dachu; bryłę składamy z pięciu narożników
    for (size_t i = 0; i < oldVerts; i++) { auto& v = c.verts[i]; if (brick.count(v.id & 0xFFFFFFF) && v.id >> 28 == 0) v.id = (v.id & 0xFFFFFFF) | 15u << 28, v.u *= 3.2f; }
    auto helmet = [&](P2 p, double base, double z, double r, double s) { // barokowy hełm z zielonej miedzi
        m.solid(p[0], p[1], base, {104, 150, 128}, M::COPPER); m.lathe(p, {{r * 1.15, z}, {r * 1.10, z + .3 * s}, {r * .72, z + 1.4 * s}, {r * .80, z + 2.4 * s}, {r * .92, z + 3.4 * s}, {r * .78, z + 4.6 * s}, {r * .36, z + 5.6 * s}, {r * .34, z + 7.4 * s}, {r * .46, z + 7.6 * s}, {r * .40, z + 8.6 * s}, {r * .14, z + 9.6 * s}, {r * .07, z + 13.5 * s}, {.02, z + 15.5 * s}}, 16); m.solid(p[0], p[1], base, {214, 176, 84}, M::BRONZE); m.lathe(p, {{.02, z + 15.3 * s}, {.30 * s, z + 15.7 * s}, {.02, z + 16.1 * s}, {.03, z + 17.2 * s}}, 8); };
    if (castle.size() > 8) {
        const P2 out[5]{{-63.9, 1371.3}, {-58.2, 1465.7}, {10.5, 1459}, {31, 1424}, {19.5, 1373}}, in[5]{{-46.4, 1385.6}, {-44.6, 1447.3}, {-.2, 1447}, {14, 1416}, {6.6, 1385}}; const double z = ground({-70, 1417}), E = 13.2, H = 19.4;
        const uint32_t cream = Maker::rgb({232, 224, 206}) | Maker::rgb({232, 224, 206}) << 15 | 1u << 31;
        for (int k = 0; k < 5; k++) {
            const int n = (k + 1) % 5; const P2 a = out[k], b = out[n], a2 = in[k], b2 = in[n], ra{(a[0] + a2[0]) / 2, (a[1] + a2[1]) / 2}, rb{(b[0] + b2[0]) / 2, (b[1] + b2[1]) / 2}; const double l = std::hypot(b[0] - a[0], b[1] - a[1]), l2 = std::hypot(b2[0] - a2[0], b2[1] - a2[1]); auto p = [](P2 v, double h) { return std::array<double, 3>{v[0], v[1], h}; }; const P2 mid{(ra[0] + rb[0]) / 2, (ra[1] + rb[1]) / 2};
            m.begin(mid[0], mid[1], z, E, H, k == 2 || k == 3 ? cream : red, castleBits, l); m.quad(p(a, 0), p(b, 0), p(b, E), p(a, E), 13, 0, l); m.quad(p(b2, 0), p(a2, 0), p(a2, E), p(b2, E), 13, 0, l2);
            m.solid(mid[0], mid[1], z, {226, 214, 188}, M::STONE); const P2 d{(b[0] - a[0]) / l, (b[1] - a[1]) / l}; m.box({(a[0] + b[0]) / 2, (a[1] + b[1]) / 2}, d, l / 2, .28, E - .5, E + .02); m.box({(a[0] + b[0]) / 2, (a[1] + b[1]) / 2}, d, l / 2, .12, 4.6, 4.9);
            m.begin(mid[0], mid[1], z, E, H, Maker::tileSeed(uint32_t(k) + 77), Maker::ROOF, l); m.quad(p(a, E - .05), p(b, E - .05), p(rb, H), p(ra, H), 2, 0, l); m.quad(p(b2, E - .05), p(a2, E - .05), p(ra, H), p(rb, H), 2, 0, l2);
        }
        const P2 dome{25, 1441}; m.solid(dome[0], dome[1], z, {104, 150, 128}, M::COPPER); m.lathe(dome, {{6.2, 15}, {6.0, 17.5}, {4.8, 20.5}, {2.4, 22.6}, {.8, 23.2}, {.7, 24.6}, {.02, 25.6}}, 20);
    }
    {
        const P2 q{-57.5, 1417}; const double z = ground(q); const P2 ax{.998, .06}; m.begin(q[0], q[1], z, 31, 31, red, castleBits, 9); auto wall = [&](double h, double z0, double z1) { const P2 ay{-ax[1], ax[0]}; const double k2[4][2]{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}; for (int k = 0; k < 4; k++) { const double *a = k2[k], *b = k2[(k + 1) % 4]; auto p = [&](const double* e, double t) { return std::array<double, 3>{q[0] + (ax[0] * e[0] + ay[0] * e[1]) * h, q[1] + (ax[1] * e[0] + ay[1] * e[1]) * h, t}; }; m.quad(p(a, z0), p(b, z0), p(b, z1), p(a, z1), 13, 0, 2 * h); } };
        wall(4.6, 0, 31); m.solid(q[0], q[1], z, {220, 208, 182}, M::STONE); for (double t : {19.5, 25., 31.}) m.box(q, ax, 4.85, 4.85, t, t + .5); m.box(q, ax, 4.3, 4.3, 31.5, 37.2); m.solid(q[0], q[1], z, {206, 122, 98}, M::STONE); m.box(q, ax, 4.34, 4.34, 31.9, 36.8);
        const P2 ay{-ax[1], ax[0]}; for (int k = 0; k < 4; k++) { const P2 n = k == 0 ? ax : k == 1 ? ay : k == 2 ? P2{-ax[0], -ax[1]} : P2{-ay[0], -ay[1]}, t{-n[1], n[0]}; const P2 o{q[0] + n[0] * 4.42, q[1] + n[1] * 4.42}; m.begin(o[0], o[1], z, 1, 1, Maker::rgb({30, 32, 36}) | M::CLOCK << 16); auto p = [&](double u, double h) { return std::array<double, 3>{o[0] + t[0] * u, o[1] + t[1] * u, 34.3 + h}; }; m.quad(p(-1.9, -1.9), p(1.9, -1.9), p(1.9, 1.9), p(-1.9, 1.9), M::K, -1, 1); }
        m.solid(q[0], q[1], z, {220, 208, 182}, M::STONE); m.box(q, ax, 4.8, 4.8, 37.2, 37.8); helmet(q, z, 37.8, 3.9, 1.28); for (int i = -1; i < 2; i += 2) for (int j = -1; j < 2; j += 2) { const P2 t{q[0] + ax[0] * i * 4.3 + ay[0] * j * 4.3, q[1] + ax[1] * i * 4.3 + ay[1] * j * 4.3}; m.solid(t[0], t[1], z, {104, 150, 128}, M::COPPER); m.lathe(t, {{.42, 37.8}, {.36, 38.6}, {.05, 40.2}, {.01, 40.8}}, 8); }
        for (P2 t : {P2{-56.5, 1463.5}, {-62, 1373.5}}) { const double g = ground(t); m.solid(t[0], t[1], g, {206, 122, 98}, M::STONE); m.lathe(t, {{3.0, 10}, {3.0, 17.5}}, 8, .39); helmet(t, g, 17.5, 2.7, .62); }
    }
    if (church) {   // katedra św. Jana: ceglana, ze schodkowym szczytem i stromym dachem z miedzi
        const auto& f = foot[cathedral]; std::array<P2, 4> o; const P2 inside{c.info[cathedral].x, c.info[cathedral].y}; frame(f, {inside[0] - 40, inside[1] - 24}, o); const double base = std::min(ground(o[0]), ground(o[1])), W = std::hypot(o[1][0] - o[0][0], o[1][1] - o[0][1]), D = std::hypot(o[2][0] - o[0][0], o[2][1] - o[0][1]), E = 19, H = 37;
        auto q = [&](double s, double t, double z) { return std::array<double, 3>{o[0][0] + (o[1][0] - o[0][0]) * s + (o[2][0] - o[0][0]) * t, o[0][1] + (o[1][1] - o[0][1]) * s + (o[2][1] - o[0][1]) * t, z}; }; const P2 ax{(o[1][0] - o[0][0]) / W, (o[1][1] - o[0][1]) / W}, in{(o[2][0] - o[0][0]) / D, (o[2][1] - o[0][1]) / D};
        m.solid(inside[0], inside[1], base, {176, 98, 72}, M::BRICK); m.quad(q(0, 0, 0), q(1, 0, 0), q(1, 0, E), q(0, 0, E), M::K, 0, W); m.quad(q(1, 1, 0), q(0, 1, 0), q(0, 1, E), q(1, 1, E), M::K, 0, W); m.quad(q(0, 0, 0), q(0, 1, 0), q(0, 1, E), q(0, 0, E), M::K, 0, D); m.quad(q(1, 0, 0), q(1, 1, 0), q(1, 1, E), q(1, 0, E), M::K, 0, D); m.tri(q(0, 1, E), q(1, 1, E), q(.5, 1, H), M::K, 0, W);
        const int n = 9; for (int k = 0; k < n; k++) { const double s = (k + .5) / n, up2 = E + (H - E) * (1 - std::abs(s - .5) * 2) + 2.6; const P2 p{q(s, 0, 0)[0], q(s, 0, 0)[1]}; m.box(p, ax, W / n * .5, .55, E - .5, up2 - 1.4); m.box(p, ax, W / n * .22, .62, up2 - 1.4, up2 + 1.6); m.box(p, ax, W / n * .12, .5, up2 + 1.6, up2 + 3.2, .2); } // schodkowy szczyt ze sterczynami
        for (int k = 0; k < 6; k++) for (int s = 0; s < 2; s++) { const auto p = q(s, (k + .5) / 6, 0); m.box({p[0], p[1]}, in, .7, 1.1, 0, E - 3, .8); } for (double s : {.27, .5, .73}) { const auto p = q(s, 0, 0); m.box({p[0], p[1]}, ax, .55, .85, 0, E + 5, .7); }
        m.solid(inside[0], inside[1], base, {40, 44, 52}, M::STONE); for (double s : {.38, .62}) { const auto p = q(s, 0, 0); m.box({p[0] - in[0] * .1, p[1] - in[1] * .1}, ax, .95, .12, 7, 17, .8); } { const auto p = q(.5, 0, 0); m.box({p[0] - in[0] * .5, p[1] - in[1] * .5}, ax, 1.5, .5, 0, 4.6, .8); }
        m.solid(inside[0], inside[1], base, {116, 158, 138}, M::COPPER); m.quad(q(-.02, 0, E - .3), q(-.02, 1, E - .3), q(.5, 1, H), q(.5, 0, H), M::K, 0, D); m.quad(q(1.02, 1, E - .3), q(1.02, 0, E - .3), q(.5, 0, H), q(.5, 1, H), M::K, 0, D);
        // Obok wieża kościoła jezuitów, różowa, najwyższa na Starym Mieście.
        const P2 j{q(-.42, .12, 0)[0], q(-.42, .12, 0)[1]}; const double g = ground(j); m.solid(j[0], j[1], g, {222, 150, 146}, M::STONE); m.box(j, ax, 3.6, 3.6, 0, 36); m.solid(j[0], j[1], g, {240, 230, 216}, M::STONE); for (double t : {12., 22., 30., 36.}) m.box(j, ax, 3.9, 3.9, t, t + .5); m.solid(j[0], j[1], g, {222, 150, 146}, M::STONE); m.box(j, ax, 3.0, 3.0, 36.5, 45); m.solid(j[0], j[1], g, {44, 44, 50}, M::STONE); for (double t : {25., 38.5}) { m.box(j, ax, t > 30 ? 3.06 : 3.66, .8, t, t + 4, .9); m.box(j, ax, .8, t > 30 ? 3.06 : 3.66, t, t + 4, .9); } helmet(j, g, 45, 2.9, .95);
    }
    // Barbakan: ceglane mury z mapy dostają blanki, a cztery baszty stożkowe hełmy.
    for (uint32_t id : brick) {
        const auto& f = foot[id]; const double z = c.info[id].height, base = c.info[id].base; double cx = 0, cy = 0; for (auto& p : f) cx += p[0] / double(f.size()), cy += p[1] / double(f.size()); double r = 0; for (auto& p : f) r = std::max(r, std::hypot(p[0] - cx, p[1] - cy));
        if (r < 4.6 && r > 1.6 && f.size() > 5) { m.solid(cx, cy, base, {188, 112, 76}, M::BRICK); m.lathe({cx, cy}, {{2.7, 0}, {2.7, z + 4.5}, {3.0, z + 4.7}, {3.0, z + 5.2}}, 16); m.solid(cx, cy, base, {206, 98, 58}, M::TILE); m.lathe({cx, cy}, {{3.3, z + 5.0}, {1.6, z + 8.2}, {.05, z + 11.4}}, 16); m.solid(cx, cy, base, {40, 40, 40}, M::BRONZE); m.lathe({cx, cy}, {{.05, z + 11.2}, {.02, z + 13.2}}, 6); continue; }
        m.solid(cx, cy, base, {188, 112, 76}, M::BRICK); for (size_t i = 0; i < f.size(); i++) { const P2 a = f[i], b = f[(i + 1) % f.size()]; const double l = std::hypot(b[0] - a[0], b[1] - a[1]); if (l < .4 || l > 60) continue; const P2 ax{(b[0] - a[0]) / l, (b[1] - a[1]) / l}; const int n = std::max(1, int(l / 1.7)); for (int k = 0; k < n; k++) m.box({a[0] + ax[0] * l * (k + .5) / n, a[1] + ax[1] * l * (k + .5) / n}, ax, std::min(.48, l / n * .3), .28, z - .3, z + 1.1); }
    }
    for (uint32_t id : brick) { c.info[id].low = 0; c.info[id].seed = Maker::rgb({188, 112, 76}) | M::BRICK << 16; }

    // Nowe trójkąty wchodzą do swoich kwartałów, a dawne bryły tych domów znikają.
    std::vector<uint32_t> index; index.reserve(c.index.size() + 400000); uint32_t first[City::GRID * City::GRID + 1]{};
    for (int q = 0; q < City::GRID * City::GRID; q++) { first[q] = uint32_t(index.size()); for (uint32_t i = c.first[q]; i < c.first[q + 1]; i += 3) if (!gone.count(c.verts[c.index[i]].id & 0xFFFFFFF)) index.insert(index.end(), &c.index[i], &c.index[i] + 3); auto& t = m.tris[size_t(q)]; index.insert(index.end(), t.begin(), t.end()); if (!t.empty()) c.top[q] = std::max(c.top[q], 65.f); }
    first[City::GRID * City::GRID] = uint32_t(index.size()); std::memcpy(c.first, first, sizeof first); c.index = std::move(index);
}
}
