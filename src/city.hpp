#pragma once
// Miasta z OpenStreetMap: bryły budynków i mapa gruntu, przygotowane przez tools/fetch_city.py.
#include <cstring>
#include <filesystem>
#include <memory>
#include <thread>
#include <utility>
#include "terrain.hpp"

char* inflateZlib(const char* data, int size, int expected, int* got); // starmap.cpp (stb_image)

struct CityVertex { float x, y, z, u; uint32_t id; };                  // id: numer budynku, w 4 najwyższych bitach rodzaj powierzchni
struct Building { float base, height, low, area; uint32_t seed; float eave, x, y; }; // base: grunt pod budynkiem (m n.p.m.); układ jak w buildings.glsl
struct Prop { float x, y, z, ax, ay, sx, sy, sz; uint32_t kind, seed; };   // miarki: kominy, klimatyzatory, samochody, latarnie; układ jak w props.glsl
struct Bush { float x, y, z, size; uint32_t city; };                    // krzaki w donicach: miejsce w osiach miasta, wysokość n.p.m.; układ jak w trees.comp
inline std::vector<Bush> cityBushes;
struct City;
inline void (*remodel)(City&) = nullptr;                                // przebudowa wybranych miejsc według zdjęć, ustawia ją main (oldtown.hpp)
struct City {
    struct Gate { double x, y, dx, dy, half; }; std::vector<Gate> gates; // wloty tuneli: miejsce, kierunek w głąb, połowa szerokości
    std::vector<std::array<double, 3>> clear;                          // place bez aut, latarni i drzew: x, y, promień
    static constexpr int GRID = 16; static constexpr double CHUNK = 768;
    std::string name; double lat, lon, half, cell; int side = 0; uint32_t vertexBase = 0, indexBase = 0, idBase = 0;
    uint32_t first[GRID * GRID + 1]{}, tall[GRID * GRID]{}; float top[GRID * GRID]{};
    std::vector<uint8_t> ground; std::vector<Building> info; std::vector<CityVertex> verts; std::vector<uint32_t> index;
    std::vector<Prop> props; uint32_t firstProp[GRID * GRID + 1]{}, propBase = 0; static constexpr int FINE = 128; std::vector<uint32_t> firstSmall; // drobiazgi (rodzaj od 4) w kratkach 96 m: rysujemy tylko najbliższe
    dvec3 origin; std::unique_ptr<Frame> axes; std::vector<uint16_t> relief; int cells = 0; // grunt i poziom wody co 8 m, z tools/fetch_heights.py

    dvec3 at(double x, double y, double h) const { const double R = EARTH.radius; return normalize(origin + axes->east * x + axes->north * y - axes->up * ((x * x + y * y) / (R + std::sqrt(R * R - x * x - y * y)))) * (R + h); }
    bool contains(dvec3 p) const { dvec3 q = axes->local(normalize(p) * EARTH.radius - origin); return q.z > -1e5 && std::abs(q.x) < half && std::abs(q.y) < half; }
    bool load(const std::string& path) {
        FILE* f = std::fopen(path.c_str(), "rb"); if (!f) return false;
        char magic[4]; uint32_t version = 0, n = 0, count[3]{}; uint64_t packed = 0; double head[4];
        auto get = [&](void* p, size_t s) { return std::fread(p, 1, s, f) == s; };
        bool ok = get(magic, 4) && !std::memcmp(magic, "MIAS", 4) && get(&version, 4) && version == 1 && get(head, 32) && get(&n, 4) && get(count, 12) && get(&packed, 8);
        if (!ok) { std::fclose(f); return false; }
        lat = head[0]; lon = head[1]; half = head[2]; cell = head[3]; side = int(n); std::vector<float> rows(size_t(count[0]) * 6); std::vector<uint32_t> seeds(count[0]); std::vector<char> z(packed);
        info.resize(count[0]); verts.resize(count[1]); index.resize(count[2]);
        ok = get(first, sizeof first) && get(top, sizeof top) && get(rows.data(), rows.size() * 4) && get(seeds.data(), seeds.size() * 4) && get(verts.data(), verts.size() * sizeof(CityVertex)) && get(index.data(), index.size() * 4) && get(z.data(), z.size());
        std::fclose(f); if (!ok) return false;
        int got = 0; char* g = inflateZlib(z.data(), int(z.size()), side * side * 4, &got); if (!g || got != side * side * 4) return false;
        ground.assign(g, g + got); std::free(g);
        origin = EARTH.point(lat, lon); axes = std::make_unique<Frame>(origin);
        if (FILE* w = std::fopen((path.substr(0, path.rfind('/')) + "/wysokosc-" + name.substr(7) + ".bin").c_str(), "rb")) {
            struct { char magic[4]; uint32_t version, n; float cell; uint64_t packed; } hd{}; if (std::fread(&hd, 1, 24, w) == 24 && !std::memcmp(hd.magic, "WYSO", 4) && hd.version == 1 && hd.n < 8192) {
                std::vector<char> c(hd.packed); int m = 0; const int want = int(hd.n * hd.n * 4); if (std::fread(c.data(), 1, c.size(), w) == c.size()) if (char* u = inflateZlib(c.data(), int(c.size()), want, &m)) { if (m == want) { relief.resize(size_t(hd.n) * hd.n * 2); std::memcpy(relief.data(), u, size_t(want)); cells = int(hd.n); } std::free(u); } }
            std::fclose(w);
        } else std::printf("Brak dokładnych wysokości miasta. Pobierz je: python3 -P tools/fetch_heights.py\n");
        std::vector<std::thread> th; const size_t T = 8;
        for (size_t t = 0; t < T; t++) th.emplace_back([&, t] { for (size_t i = t; i < info.size(); i += T) { const float* r = &rows[i * 6]; info[i] = {float(height(r[0], r[1]) + (cells && edge(r[0], r[1], 1) > 0 ? 1.8 : 0)), r[2], r[3], r[4], seeds[i], 0, r[0], r[1]}; } });
        for (auto& t : th) t.join();
        for (int k = 0; k < 12 && support(true); k++) {} // zmiana jednej bryły odbiera oparcie innej
        for (auto& v : verts) if (v.id >> 28 == 0) { float& e = info[v.id & 0xFFFFFFF].eave; e = std::max(e, v.z); }
        if (remodel) remodel(*this);
        fray();
        for (auto& v : verts) if (v.id >> 28 < 4) { // domy na styk mają ściany w tym samym miejscu; każdy cofa się o parę innych centymetrów, inaczej przeświecałyby przez siebie
            const Building& b = info[v.id & 0xFFFFFFF]; const float k = .14f * float((b.seed * 2654435761u) >> 24) / 255; v.x -= k * std::clamp((v.x - b.x) / 3, -1.f, 1.f); v.y -= k * std::clamp((v.y - b.y) / 3, -1.f, 1.f); }
        for (int c = 0; c < GRID * GRID; c++) { // wieżowce na początku: z daleka rysujemy tylko je
            std::vector<uint32_t> a, b; for (uint32_t i = first[c]; i < first[c + 1]; i += 3) { auto& v = info[verts[index[i]].id & 0xFFFFFFF].height > 45 ? a : b; v.insert(v.end(), &index[i], &index[i] + 3); }
            tall[c] = uint32_t(a.size()); std::copy(a.begin(), a.end(), index.begin() + first[c]); std::copy(b.begin(), b.end(), index.begin() + first[c] + tall[c]);
        }
        placeProps(); sink(); return true;
    }
    // OpenStreetMap podaje części budynków z dolną krawędzią nad ziemią, a często brakuje tego, co jest pod spodem: połówki ścian wisiały w powietrzu.
    // Bryłę bez oparcia przedłużamy do gruntu albo do dachu poniżej, a tę wiszącą w całości nad jezdnią usuwamy. Zwraca, ile ich było.
    int support(bool fix) {
        std::vector<uint32_t> from(info.size(), 0), to(info.size(), 0), order; for (uint32_t i = 0; i < index.size(); i += 3) { const uint32_t id = verts[index[i]].id & 0xFFFFFFF; if (id >= info.size()) continue; if (!to[id]) from[id] = i; to[id] = i + 3; }
        for (uint32_t i = 0; i < info.size(); i++) if (to[i]) order.push_back(i);
        std::stable_sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) { return info[a].low < info[b].low; }); std::vector<uint16_t> top(size_t(side) * size_t(side)); std::vector<uint32_t> in; std::vector<float> under; int count = 0;
        for (uint32_t id : order) {
            in.clear(); bool solid = false; Building& b = info[id]; for (uint32_t i = from[id]; i < to[id]; i += 3) {
                const CityVertex &p = verts[index[i]], &q = verts[index[i + 1]], &r = verts[index[i + 2]]; if ((p.id & 0xFFFFFFF) != id || (p.id >> 28 != 1 && p.id >> 28 != 2)) continue; auto cellOf = [&](double v) { return std::clamp(int((v + half) / cell), 0, side - 1); };
                const double area = (q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x); if (std::abs(area) < 1e-6) continue; solid = true;
                for (int j = cellOf(std::min({p.y, q.y, r.y})); j <= cellOf(std::max({p.y, q.y, r.y})); j++) for (int k = cellOf(std::min({p.x, q.x, r.x})); k <= cellOf(std::max({p.x, q.x, r.x})); k++) {
                    const double x = (k + .5) * cell - half, y = (j + .5) * cell - half, u = ((x - p.x) * (r.y - p.y) - (y - p.y) * (r.x - p.x)) / area, v = ((q.x - p.x) * (y - p.y) - (q.y - p.y) * (x - p.x)) / area; if (u >= 0 && v >= 0 && u + v <= 1) in.push_back(uint32_t(j * side + k)); } }
            if (!solid) continue;
            if (in.empty()) in.push_back(uint32_t(std::clamp(int((b.y + half) / cell), 0, side - 1) * side + std::clamp(int((b.x + half) / cell), 0, side - 1)));
            if (b.low > .05f) {
                under.clear(); double held = 0, street = 0; for (uint32_t k : in) { under.push_back(top[k] * .1f); held += under.back() >= b.low - 1.6f; street += ground[size_t(k) * 4] > 128; } held /= double(in.size()); street /= double(in.size());
                std::nth_element(under.begin(), under.begin() + long(under.size() / 2), under.end()); float low = b.low; if (held < .6 && b.low <= 5.5f && street < .25) low = 0; else if (held < .25) low = std::min(low, under[under.size() / 2]); const bool gone = low < .05f && b.low > .05f && held < .25 && street > .5;
                if (low < b.low - 1.6f || gone || (low < b.low && low == 0)) { count += fix || in.size() > 7; // przy sprawdzaniu iglice cieńsze niż oczko siatki dają przypadkowy wynik
                    if (fix && gone) for (uint32_t i = from[id]; i < to[id]; i += 3) { if ((verts[index[i]].id & 0xFFFFFFF) == id) index[i + 1] = index[i + 2] = index[i]; }
                    else if (fix) { for (uint32_t i = from[id]; i < to[id]; i++) { CityVertex& v = verts[index[i]]; if (v.id == id && std::abs(v.z - b.low) < .01f) v.z = low; } b.low = low; if (low == 0) for (uint32_t k : in) { uint8_t* g = &ground[size_t(k) * 4]; g[0] = std::min<uint8_t>(g[0], 118); g[2] = std::min<uint8_t>(g[2], 118); g[3] = std::max<uint8_t>(g[3], 148); } }
                    if (gone) continue; }
            }
            for (uint32_t k : in) top[k] = std::max(top[k], uint16_t(std::min(b.height * 10, 65000.f)));
        }
        return count;
    }
    // Dom stoi na wysokości gruntu w swoim środku; na skarpie dolna krawędź ściany musi zejść niżej niż zwykłe 5 m.
    void sink() {
        if (!cells) return; std::vector<std::thread> th; const size_t T = 16;
        for (size_t t = 0; t < T; t++) th.emplace_back([&, t] { for (size_t i = t; i < verts.size(); i += T) { CityVertex& v = verts[i]; if (v.z < .01f) v.z = std::min(-5.f, float(height(v.x, v.y)) - info[v.id & 0xFFFFFFF].base - 1.f); } }); for (auto& t : th) t.join();
    }
    static double fractal(double x, double y, uint32_t key) { double s = 0, a = .5, n = 0; for (double l = 1500; l > 60; l *= .45, a *= .55) { const double u = x / l + 500, v = y / l + 500; const int i = int(u), j = int(v); double f = u - i, g = v - j; f = f * f * (3 - 2 * f); g = g * g * (3 - 2 * g); auto h = [&](int p, int q) { uint32_t k = uint32_t(p) * 0x9E3779B1u ^ uint32_t(q) * 0x85EBCA77u ^ key; k ^= k >> 15; k *= 0x2C1B3C6Du; k ^= k >> 12; k *= 0x297A2D39u; k ^= k >> 15; return (k >> 8) / 16777216.; }; s += a * ((h(i, j) * (1 - f) + h(i + 1, j) * f) * (1 - g) + (h(i, j + 1) * (1 - f) + h(i + 1, j + 1) * f) * g); n += a; } return s / n; }
    bool given(double x, double y) const { const double e = std::max(std::abs(x), std::abs(y)) / half; return e > .70 && e > .985 - .23 * std::clamp((fractal(x, y, 77) - .28) / .44, 0., 1.); } // miejsce oddane przedmieściom
    double steep(double x, double y, double* sx = nullptr, double* sy = nullptr) const { // nachylenie gruntu
        if (!cells) return 0; const int i = std::clamp(int((x + half) / (2 * half) * cells), 1, cells - 2), j = std::clamp(int((y + half) / (2 * half) * cells), 1, cells - 2); auto h = [&](int p, int q) { return relief[(size_t(q) * size_t(cells) + size_t(p)) * 2] * .02; };
        const double k = cells / (4 * half), u = (h(i + 1, j) - h(i - 1, j)) * k, v = (h(i, j + 1) - h(i, j - 1)) * k; if (sx) *sx = u, *sy = v; return std::hypot(u, v);
    }
    // Mapa ma kształt kwadratu, a miasto nie: brzeg strzępimy na zatoki do 1,4 km, w które wchodzi zabudowa wymyślona. Do tego podwórza i nieużytki
    // z dala od jezdni i ścian zarastają, bo na mapie to puste miejsca, a szary beton po horyzont zdradzał, gdzie się kończy.
    void fray() {
        std::vector<uint8_t> lane; if (cells > 2000) { lane.resize(size_t(side) * size_t(side)); for (size_t i = 0; i < lane.size(); i++) lane[i] = ground[i * 4]; } auto plan = [&](int i, int j) { return double(lane[size_t(std::clamp(j, 0, side - 1)) * size_t(side) + size_t(std::clamp(i, 0, side - 1))]); }; // kopia, bo wątki zmieniają mapę
        std::vector<std::thread> th; const int T = 16; for (int t = 0; t < T; t++) th.emplace_back([&, t] { for (int j = t; j < side; j += T) for (int i = 0; i < side; i++) {
            uint8_t* g = &ground[(size_t(j) * size_t(side) + size_t(i)) * 4]; const double x = (i + .5) * cell - half, y = (j + .5) * cell - half; if (std::max(std::abs(x), std::abs(y)) > half * .69 && given(x, y)) { g[0] = g[2] = g[3] = 0; continue; }
            bool old = false; for (auto& q : clear) old |= std::hypot(x - q[0], y - q[1]) < 340;
            if (cells > 2000 && g[0] > 100) { // szerokość jezdni jest przybliżona: brzeg, który wchodzi bokiem na skarpę, odcinamy
                const double nx = plan(i + 2, j) - plan(i - 2, j), ny = plan(i, j + 2) - plan(i, j - 2), l = std::hypot(nx, ny); double sx, sy; steep(x, y, &sx, &sy); const double across = l > 30 ? std::abs(sx * nx + sy * ny) / l : 0; bool mouth = false; for (auto& q : gates) mouth |= std::hypot(x - q.x, y - q.y) < 13;
                if (across > .16 && !mouth) g[0] = uint8_t(std::clamp(std::min(double(g[0]), 128 + (.20 - across) * 250), 0., 255.)); }
            const double r = (g[0] - 128) / 10., b = (g[3] - 128) / 10., w = (g[1] - 128) / 10., n = fractal(x * 9, y * 9, 5);
            if (!old && w < -1) { const double yard = std::min({-r - 5.5, -b - 3.2, -w - 1}) + (n - .5) * 9 - 1; g[2] = uint8_t(std::clamp(std::max(double(g[2]), std::min(128 + yard * 10, 160.)), 0., 255.)); }
            if (steep(x, y) > .30 && r < -1 && b < -1.5 && w < -1) g[2] = uint8_t(std::clamp(std::max(double(g[2]), 128 + std::min({-r - 1, -b - 1.5, (steep(x, y) - .30) * 25, 3.}) * 10), 0., 255.)); // skarpa zarasta trawą, bruku na niej nie ma
            for (auto& q : gates) { const double u = (x - q.x) * q.dx + (y - q.y) * q.dy; if (u > 0 && u < 20 && std::abs((y - q.y) * q.dx - (x - q.x) * q.dy) < 28) g[2] = std::min<uint8_t>(g[2], 90); } // nad wlotem tunelu bez drzew: przebijały mur
            for (int k : {0, 2, 3}) g[k] = std::max<uint8_t>(g[k], 1); } }); for (auto& t : th) t.join();
        std::vector<uint8_t> gone(info.size()); for (size_t i = 0; i < info.size(); i++) gone[i] = given(info[i].x, info[i].y); std::vector<uint32_t> keep; keep.reserve(index.size()); uint32_t from = 0;
        for (int c = 0; c < GRID * GRID; c++) { const uint32_t to = first[c + 1], at = uint32_t(keep.size()); for (uint32_t i = from; i < to; i += 3) if (!gone[verts[index[i]].id & 0xFFFFFFF]) keep.insert(keep.end(), &index[i], &index[i] + 3); from = to; first[c] = at; } first[GRID * GRID] = uint32_t(keep.size()); index = std::move(keep);
    }
    // Mapa gruntu gładką krzywą, jak cityPlan w cityground.glsl.
    double smooth(double x, double y, int channel) const {
        const double u = (x + half) / (2 * half) * side - .5, v = (y + half) / (2 * half) * side - .5; const int i = int(std::floor(u)), j = int(std::floor(v)); double p[4], q[4], s = 0;
        auto spline = [](double f, double* w) { w[0] = (1 - f) * (1 - f) * (1 - f) / 6; w[1] = (4 - 6 * f * f + 3 * f * f * f) / 6; w[3] = f * f * f / 6; w[2] = 1 - w[0] - w[1] - w[3]; }; spline(u - i, p); spline(v - j, q);
        for (int m = 0; m < 4; m++) for (int k = 0; k < 4; k++) s += p[k] * q[m] * (ground[(size_t(std::clamp(j + m - 1, 0, side - 1)) * size_t(side) + size_t(std::clamp(i + k - 1, 0, side - 1))) * 4 + size_t(channel)] - 128) / 10.; return s;
    }
    // Trawnik wyżej, jezdnia niżej od chodnika; jak cityStep w cityground.glsl.
    double step(double x, double y) const {
        auto rise = [](double d) { const double t = 1 - std::clamp(d / .45, 0., 1.); return 1 - t * t; }; const double g = rise(edge(x, y, 2) > -2 ? smooth(x, y, 2) : -1), r = !clear.empty() && std::hypot(x - clear[0][0], y - clear[0][1]) < 330 ? 0 : rise(edge(x, y, 0) > -2 ? smooth(x, y, 0) : -1); if (g + r == 0) return 0;
        const double t = std::clamp((-1.5 - smooth(x, y, 1)) / 1.5, 0., 1.); return (.14 * g - .12 * r * (1 - g)) * t * t * (3 - 2 * t);
    }
    // Dokładny grunt; ten sam rachunek co cityGround w shaders/cityground.glsl. x, y: metry od środka miasta.
    double level(double x, double y, double coarse) const {
        if (!cells) return coarse; const double e = std::max(std::abs(x), std::abs(y)) / half; if (e > .997) return coarse;
        auto at2 = [&](int i, int j, int c) { return relief[(size_t(std::clamp(j, 0, cells - 1)) * size_t(cells) + size_t(std::clamp(i, 0, cells - 1))) * 2 + size_t(c)] * .02 - 100; };
        const double u = (x + half) / (2 * half) * cells - .5, v = (y + half) / (2 * half) * cells - .5; const int i = int(std::floor(u)), j = int(std::floor(v)); const double a = u - i, b = v - j;
        auto spline = [](double f, double* w) { w[0] = (1 - f) * (1 - f) * (1 - f) / 6; w[1] = (4 - 6 * f * f + 3 * f * f * f) / 6; w[3] = f * f * f / 6; w[2] = 1 - w[0] - w[1] - w[3]; }; double p[4], q[4]; spline(a, p); spline(b, q);
        double land = 0; for (int m = 0; m < 4; m++) for (int k = 0; k < 4; k++) land += p[k] * q[m] * at2(i + k - 1, j + m - 1, 0);
        const double water = (at2(i, j, 1) * (1 - a) + at2(i + 1, j, 1) * a) * (1 - b) + (at2(i, j + 1, 1) * (1 - a) + at2(i + 1, j + 1, 1) * a) * b;
        auto smooth = [](double lo, double hi, double t) { t = std::clamp((t - lo) / (hi - lo), 0., 1.); return t * t * (3 - 2 * t); }; const double wet = smooth(-3.2, .2, edge(x, y, 1)), w = 1 - smooth(.90, .985, e);
        return coarse + (std::max(land + (water - land) * wet, 0.) + step(x, y) - coarse) * w;
    }
    bool place(dvec3 p, double& x, double& y) const { const dvec3 q = axes->local(normalize(p) * EARTH.radius - origin); x = q.x; y = q.y; return q.z > -1e5 && std::max(std::abs(x), std::abs(y)) < half * .997; }
    double height(double x, double y) const { return level(x, y, std::max(0., EARTH.terrain ? EARTH.terrain->height(normalize(at(x, y, 0))) : 0.)); }
    float road(double x, double y) const { return edge(x, y, 0); }
    // Odległość w głąb jezdni (0), wody (1), zieleni (2) albo budynku (3) w metrach, ujemna na zewnątrz.
    float edge(double x, double y, int channel) const {
        const double u = (x + half) / (2 * half) * side - .5, v = (y + half) / (2 * half) * side - .5; const int i = std::clamp(int(u), 0, side - 2), j = std::clamp(int(v), 0, side - 2); const float a = float(u - i), b = float(v - j);
        auto g = [&](int p, int q) { return float(ground[(size_t(q) * size_t(side) + size_t(p)) * 4 + size_t(channel)] - 128) / 10.f; };
        return (g(i, j) * (1 - a) + g(i + 1, j) * a) * (1 - b) + (g(i, j + 1) * (1 - a) + g(i + 1, j + 1) * a) * b;
    }
    void placeProps() {
        auto rnd = [](uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return float(x >> 8) / 16777216.f; };
        std::vector<Prop> part[GRID * GRID]; std::vector<std::thread> th; const int T = 8;
        for (int t = 0; t < T; t++) th.emplace_back([&, t] { for (int c = t; c < GRID * GRID; c += T) {
            auto& out = part[c]; uint32_t last = ~0u; double area = 0; int count = 0;
            for (uint32_t i = first[c]; i < first[c + 1]; i += 3) { // kominy i klimatyzatory: losowe miejsca na trójkątach dachu, więc wysokość zgadza się sama
                const CityVertex &a = verts[index[i]], &b = verts[index[i + 1]], &d = verts[index[i + 2]]; const uint32_t kind = a.id >> 28, id = a.id & 0xFFFFFFF; if (kind != 1 && kind != 2) continue;
                const Building& h = info[id]; if (h.height > 150 || h.low > 1) continue;
                if (id != last) { last = id; area = 0; count = 0; }
                area += std::abs((b.x - a.x) * (d.y - a.y) - (d.x - a.x) * (b.y - a.y)) / 2; const uint32_t key = h.seed + uint32_t(count) * 977;
                if (area < (count ? 70 : 22) * (.6 + rnd(key)) || count > 9) continue;
                area = 0; count++;
                const float r1 = .2f + .6f * rnd(key + 1), r2 = (1 - r1) * (.2f + .6f * rnd(key + 2)), r3 = 1 - r1 - r2, x = a.x * r1 + b.x * r2 + d.x * r3, y = a.y * r1 + b.y * r2 + d.y * r3, z = a.z * r1 + b.z * r2 + d.z * r3;
                const float ex = b.x - a.x, ey = b.y - a.y, l = std::hypot(ex, ey); if (l < .5f || (kind == 2 && h.height - z > 2.6f)) continue;
                const bool vent = kind == 1 && (count > 1 || h.height > 30); const float up = kind == 2 ? std::max(1.1f, h.height - z + .8f) : 1.4f;
                out.push_back({x, y, h.base + z - (vent ? 0 : .5f), ex / l, ey / l, vent ? .95f : .46f, vent ? .6f : .3f, vent ? 1.2f : up + .5f, vent ? 1u : 0u, key});
            }
            // Co wystaje ze ścian: każda ściana w pliku to cztery wierzchołki po kolei (lewy dół, prawy dół, prawa góra, lewa góra).
            for (uint32_t i = first[c]; i + 5 < first[c + 1]; i += 6) {
                const uint32_t q0 = index[i]; if (index[i + 1] != q0 + 1 || index[i + 2] != q0 + 2) { i -= 3; continue; } const CityVertex &a = verts[q0], &b = verts[q0 + 1], &t2 = verts[q0 + 2]; const uint32_t kind = a.id >> 28, id = a.id & 0xFFFFFFF; if (kind != 0 && kind != 12 && kind != 13) { i -= 3; continue; }
                const Building& h = info[id]; const float ex = b.x - a.x, ey = b.y - a.y, l = std::hypot(ex, ey), top = t2.z; if (l < 2.2f || top - a.z < 4 || a.z > 1) continue; const uint32_t key = h.seed * 31u + uint32_t(a.x * 7) * 977u + uint32_t(a.y * 7) * 131u; float nx = ey / l, ny = -ex / l, mx = (a.x + b.x) / 2, my = (a.y + b.y) / 2;
                if (edge(mx + nx * .9, my + ny * .9, 3) > edge(mx - nx * .9, my - ny * .9, 3)) nx = -nx, ny = -ny; if (edge(mx + nx * 1.6, my + ny * 1.6, 3) > -.6f) continue; // ściana w głębi zabudowy
                auto stick = [&](float s, float z, float sx, float sy, float sz, uint32_t what, uint32_t sd) { out.push_back({a.x + ex * s, a.y + ey * s, h.base + z, nx, ny, sx, sy, sz, what, sd}); }; const bool tower = h.height > 60, old = kind >= 12; const float street = road(mx + nx * 6, my + ny * 6);
                if (!tower && !old && top < 40) { if (l > 5) stick(.12f / l + .01f, 0, .1f, .1f, top - .1f, 4u, h.seed); for (int k = 1; k < int(l / 13); k++) stick(float(k) * 13 / l, 0, .1f, .1f, top - .1f, 4u, h.seed); }
                if (!old && !tower && h.height > 8) { // miejsca okien z tego samego podziału co facade()
                    const int n2 = std::max(1, int(std::lround(l / 3.2f))); const bool block = h.height > 19; const float st = block ? 2.9f : 3.5f, wallTop = std::max(h.eave, 3.f); const int fl = std::max(1, int(std::lround(wallTop / st))); const float each = wallTop / float(fl); const float love = rnd(h.seed + 91), cool = rnd(h.seed + 92); const int col = int(rnd(h.seed + 93) * 3);
                    for (int x = 0; x < n2; x++) for (int f = 1; f < fl && f < 14; f++) { const uint32_t k = key + uint32_t(x) * 7919u + uint32_t(f) * 104729u; const float s = (float(x) + .5f) / float(n2), pick = rnd(k); if (love < .42f && !block && (x + col) % 3 == 0 && l > 6) stick(s, float(f) * each + .10f, .95f + .3f * love, .75f + .5f * rnd(h.seed + 94), 1, 5u, (h.seed & ~1u) + (love < .14f ? 1u : 0u) + (k & 0xFFF0u));
                        else if (pick < .05f * cool + .012f) stick(s + .25f / float(n2), float(f) * each + .10f, .42f, .40f, .58f, 6u, k); else if (pick > .985f) stick(s + .34f / float(n2), float(f) * each + 1.5f, .36f, .4f, .7f, 7u, k); }
                }
                if (rnd(key + 7) < .5f && l > 5) stick(.2f + .6f * rnd(key + 8), .5f, .22f + .15f * rnd(key + 9), .14f, .55f, 9u, key); if (rnd(key + 11) < .35f && l > 6) stick(.15f + .7f * rnd(key + 12), 2.7f, .10f, .22f, .16f, 9u, key + 3);
                if (street > 1 && rnd(key + 13) < .30f && top > 7) { // przewód przez ulicę do przeciwległej ściany
                    const float s = .2f + .6f * rnd(key + 14), z = 5.5f + 1.5f * rnd(key + 15), px = a.x + ex * s, py = a.y + ey * s; float d = 7; while (d < 34 && edge(px + nx * d, py + ny * d, 3) < -.1f) d += .5f; if (d < 33) out.push_back({px, py, h.base + z, nx, ny, d, .35f + d * .02f, (rnd(key + 16) - .5f) * 1.2f, 8u, key}); }
            }
            const double x0 = (c % GRID) * CHUNK - half, y0 = (c / GRID) * CHUNK - half, step = 6.4; std::vector<Prop> cars; const int n = int(CHUNK / step);
            for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) {
                const uint32_t key = uint32_t(c) * 65537u + uint32_t(j * n + i) * 31u; const bool lamp = i % 4 == 0 && j % 4 == 0; const float luck = rnd(key); const bool thing = !lamp && luck > .55f && luck < .68f; if (!lamp && !thing && luck > .55f) continue;
                double x = x0 + (i + .5) * step, y = y0 + (j + .5) * step; if (std::max(std::abs(x), std::abs(y)) > half - 30) continue;
                bool empty = false; for (auto& q : clear) empty |= std::hypot(x - q[0], y - q[1]) < q[2]; if (empty) continue;
                float d = road(x, y), gx = 0, gy = 0; if (std::abs(d) > (lamp ? 11 : thing ? 6 : 4)) continue;
                const float want = lamp ? -.75f : thing ? -.62f : 1.05f; bool ok = true;
                for (int k = 0; k < 4 && ok; k++) { // dosunięcie do krawężnika
                    gx = road(x + 1.5, y) - road(x - 1.5, y); gy = road(x, y + 1.5) - road(x, y - 1.5); const float l = std::hypot(gx, gy); if (l < 1.2f) { ok = false; break; }
                    gx /= l; gy /= l; x += gx * (want - d); y += gy * (want - d); d = road(x, y); }
                if (!ok || std::abs(d - want) > .25f || edge(x, y, 1) > -2.5f) continue; // nad wodą są mosty, których jeszcze nie ma
                if (thing) { // to, co stoi między jezdnią a ścianą; na rogach sygnalizatory
                    const float p = rnd(key + 21), turn = std::abs(road(x - gy * 3.2, y + gx * 3.2) - road(x + gy * 3.2, y - gx * 3.2)); if (edge(x, y, 2) > -.4f || edge(x, y, 3) > -.7f) continue; const float room = edge(x - gx * 1.2, y - gy * 1.2, 3); uint32_t what = 22; float sx = .3f, sy = .2f, sz = 1;
                    if (turn > 1.6f && p < .55f) what = 27; else if (p < .24f) what = 20; else if (p < .34f && room < -1.6f) { what = 21; gx = -gx; gy = -gy; } else if (p < .52f) what = 26; else if (p < .62f) what = 23, sx = .28f + .3f * rnd(key + 22), sy = .16f, sz = .9f + .5f * rnd(key + 23); else if (p < .66f && room < -3) what = 24; else if (p < .70f && room < -2.4f) what = 25; else if (p < .75f && room < -1.6f) what = 28; else if (p < .79f) { for (int m = 0; m < 4; m++) out.push_back({float(x + gx * (1.9 + .3 * m) - gy * (m - 1.5) * 1.3), float(y + gy * (1.9 + .3 * m) + gx * (m - 1.5) * 1.3), 0, gx, gy, .2f, .2f, .7f, 29u, key + uint32_t(m)}); continue; }
                    else { for (int m = -2; m < 3; m++) { const double qx = x - gy * m * 1.35, qy = y + gx * m * 1.35; if (std::abs(road(qx, qy) - want) < .35f) out.push_back({float(qx), float(qy), 0, gx, gy, .06f, .06f, .9f, 22u, key}); } continue; }
                    if (what == 24 || what == 25 || what == 28) x -= gx * (what == 24 ? 1.0 : .8), y -= gy * (what == 24 ? 1.0 : .8); out.push_back({float(x), float(y), 0, gx, gy, sx, sy, sz, what, key}); continue; }
                if (lamp) { out.push_back({float(x), float(y), 0, gx, gy, .7f, .1f, 7.5f, 3u, key}); continue; }
                if (road(x + gx * 2.6, y + gy * 2.6) < 2.6f || std::abs(road(x - gy * 2.2, y + gx * 2.2) - want) > .4f || std::abs(road(x + gy * 2.2, y - gx * 2.2) - want) > .4f) continue; // za wąsko albo zakręt
                bool free = true; for (auto& q : cars) if (std::hypot(q.x - x, q.y - y) < 5.2) { free = false; break; }
                if (free) cars.push_back({float(x), float(y), 0, -gy, gx, 2.f + .25f * rnd(key + 3), .88f, rnd(key + 4) > .7f ? 1.7f : 1.44f, 2u, key});
            }
            out.insert(out.end(), cars.begin(), cars.end()); for (auto& q : out) if (q.kind == 2 || q.kind == 3 || q.kind >= 20) q.z = float(height(q.x, q.y));
        } });
        for (auto& t : th) t.join();
        for (int c = 0; c < GRID * GRID; c++) { firstProp[c] = uint32_t(props.size()); props.insert(props.end(), part[c].begin(), part[c].end()); }
        firstProp[GRID * GRID] = uint32_t(props.size()); const double cell2 = 2 * half / FINE; std::vector<std::vector<Prop>> small(size_t(FINE) * FINE); std::vector<Prop> big; uint32_t at = 0;
        for (int k = 0; k < GRID * GRID; k++) { const uint32_t from = std::exchange(firstProp[k], at); for (uint32_t i = from; i < firstProp[k + 1]; i++) { const Prop& q = props[i]; if (q.kind < 4) big.push_back(q), at++; else small[size_t(std::clamp(int((q.y + half) / cell2), 0, FINE - 1)) * FINE + size_t(std::clamp(int((q.x + half) / cell2), 0, FINE - 1))].push_back(q); } }
        firstProp[GRID * GRID] = at; props = std::move(big); for (auto& s : small) { firstSmall.push_back(uint32_t(props.size())); props.insert(props.end(), s.begin(), s.end()); } firstSmall.push_back(uint32_t(props.size()));
    }
};
// Satelita widzi na przedmieściach korony drzew w ogrodach, więc mapa pokrycia robiła z nich las, a miasto kończyło się jak nożem uciął.
// Gdzie jest trochę zabudowy, oddajemy jej część lasu; wokół miast z mapy dokładamy pas przedmieść, który rzednie nierówno.
inline void suburbs(std::vector<uint32_t>& cover, const std::vector<City>& all) {
    const size_t N = glsl::SIDE; std::vector<std::thread> th; const auto grow = [](uint32_t v, float town) {
        float q[8]; for (int i = 0; i < 8; i++) q[i] = float(v >> (4 * i) & 15); const float free = q[0] + q[1] + q[2] + q[3], add = std::clamp(town * 15 - q[4], 0.f, free * .94f); if (add < .5f) return v;
        q[4] += add; for (int i = 0; i < 4; i++) q[i] *= 1 - add / free; uint32_t o = 0; for (int i = 0; i < 8; i++) o |= uint32_t(std::clamp(int(q[i] + (i == 4 ? .5f : .3f)), 0, 15)) << (4 * i); return o; };
    for (size_t f = 0; f < 6; f++) th.emplace_back([&, f] { for (size_t i = f * N * N; i < (f + 1) * N * N; i++) { const uint32_t v = cover[i]; const float t = float(v >> 16 & 15) / 15; if (t > .1f && t < .9f) cover[i] = grow(v, t + .38f * std::min((t - .06f) / .2f, 1.f) * (1 - t)); } }); for (auto& t : th) t.join();
    for (const City& c : all) { const int R = int(c.half * 3.2 / (glsl::FACE_M / 4096)) + 1; const glsl::Spot s = Terrain::spot(normalize(c.origin)); const glsl::Spot m = glsl::toLevel(s, glsl::MAP_G);
        for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { const int x = int(m.x) + i, y = int(m.y) + j; if (x < 0 || y < 0 || x > 4095 || y > 4095) continue;
            const double d = std::hypot(i - m.fx, j - m.fy) * (glsl::FACE_M / 4096) / c.half, wob = .35 * glsl::noise({m.face, 11u, uint32_t(x) >> 1, uint32_t(y) >> 1, .5f * float(x & 1) + .2f, .5f * float(y & 1) + .3f}).x + .18 * glsl::node(m.face, 12u, uint32_t(x), uint32_t(y)), t = std::clamp((2.7 + wob * 1.6 - d) / 1.5, 0., 1.);
            uint32_t& v = cover[size_t(m.face) * N * N + size_t(y + 1) * N + size_t(x + 1)]; if (t > 0) v = grow(v, float((.18 + .54 * t) * t * (3 - 2 * t) * (.85 + wob * .5))); } }
}
// Rzeki i główne drogi wokół miast (tools/fetch_around.py): dopisane na końcu mapy pokrycia, czyta je around() w cover.glsl.
inline void surroundings(std::vector<uint32_t>& cover, const std::vector<City>& all, const std::string& dir) {
    const size_t head = cover.size(); cover.push_back(0);
    for (const City& c : all) { FILE* f = std::fopen((dir + "/okolica-" + c.name.substr(7) + ".bin").c_str(), "rb"); if (!f) { std::printf("Bez rzek i dróg za miastem. Pobierz je: python3 -P tools/fetch_around.py\n"); continue; }
        struct { char id[4]; uint32_t version, face; int32_t x, y; uint32_t n, packed; } h{}; if (std::fread(&h, sizeof h, 1, f) == 1 && !std::memcmp(h.id, "OKOL", 4) && h.version == 1 && h.n <= 8192 && h.packed < 1u << 28) {
            std::vector<char> z(h.packed); const int want = int(h.n * h.n * 2); int got = 0; if (std::fread(z.data(), 1, z.size(), f) == z.size()) if (char* u = inflateZlib(z.data(), int(z.size()), want, &got)) { if (got == want) { cover[head]++; cover.insert(cover.end(), {h.face, uint32_t(h.x), uint32_t(h.y), h.n}); const size_t at = cover.size(); cover.resize(at + size_t(want) / 4); std::memcpy(&cover[at], u, size_t(want)); } std::free(u); } }
        std::fclose(f); }
}
inline std::vector<City> cities;
inline const City* cityAt(dvec3 p) { if (HERE != &EARTH) return nullptr; for (auto& c : cities) if (c.contains(p)) return &c; return nullptr; }

inline void loadCities(const std::string& dir) {
    std::error_code e; std::vector<std::string> files;
    for (auto& x : std::filesystem::directory_iterator(dir, e)) { auto n = x.path().filename().string(); if (n.starts_with("miasto-") && n.ends_with(".bin")) files.push_back(x.path().string()); }
    std::sort(files.begin(), files.end()); if (files.size() > 4) files.resize(4);
    uint32_t v = 0, i = 0, b = 0, p = 0;
    for (auto& f : files) {
        City c; c.name = std::filesystem::path(f).stem().string(); if (!c.load(f)) { std::fprintf(stderr, "Pomijam uszkodzony plik %s\n", f.c_str()); continue; }
        c.vertexBase = v; c.indexBase = i; c.idBase = b; for (auto& x : c.verts) x.id += b; v += uint32_t(c.verts.size()); i += uint32_t(c.index.size()); b += uint32_t(c.info.size()); for (auto& x : c.props) x.kind |= uint32_t(cities.size()) << 8; c.propBase = p; p += uint32_t(c.props.size()); cities.push_back(std::move(c));
    }
    cityHeight = [](dvec3 p, double coarse) { for (const City& c : cities) { double x, y; if (c.cells && c.place(p, x, y)) return c.level(x, y, coarse); } return coarse; };
    if (cities.empty()) std::printf("Bez miast z OpenStreetMap. Pobierz je: python3 -P tools/fetch_city.py\n");
}
