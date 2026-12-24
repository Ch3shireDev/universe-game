#pragma once
// Teren: mapa wysokości, wysokość pod stopami i wybór kawałków siatki do narysowania.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include "world.hpp"

// shaders/height.glsl jako C++: te same wzory po obu stronach, więc kolizje zgadzają się z obrazem.
namespace glsl {
using uint = uint32_t; using std::floor; using std::min; using std::max; using std::clamp; using std::cos; using std::sin; using std::tan; using std::sqrt;
struct vec2 { float x, y; }; struct vec3 { float x, y, z; };
inline float length(vec2 a) { return std::hypot(a.x, a.y); }
inline float pow(double a, float b) { return std::pow(float(a), b); }
inline double min(double a, double b) { return a < b ? a : b; }
inline double max(double a, double b) { return a > b ? a : b; }
inline float clamp(float v, double a, double b) { return std::clamp(v, float(a), float(b)); }
inline thread_local const int16_t* mapData = nullptr; inline thread_local int world = 0; // mapa świata, o który ktoś właśnie pyta (ustawia Terrain)
#define WORLD world
struct PlotData { uint face; int x, y, low; uint level; float unit; std::vector<int16_t> h; }; inline std::vector<PlotData> plots; inline int plotFrom[WORLD_COUNT]{}, plotMany[WORLD_COUNT]{}; // dokładne kwadraty z moon.hpp; dla każdego świata: pierwszy i ile ich jest
inline int plotCount() { return plotMany[world]; } inline const PlotData& plotOf(int i) { return plots[size_t(plotFrom[world] + i)]; } inline uint plotLevel(int i) { return plotOf(i).level; } inline uint plotFace(int i) { return plotOf(i).face; } inline int plotX(int i) { return plotOf(i).x; } inline int plotY(int i) { return plotOf(i).y; }
inline float plotCell(int i, int x, int y) { const auto& p = plotOf(i); return float(p.h[size_t(y) * 2048 + size_t(x)]) * p.unit + float(p.low); }
inline constexpr int SIDE = 4099; // 4097 próbek i ramka
inline float mapAt(uint face, int i, int j) { return mapData[size_t(face) * SIDE * SIDE + size_t(std::clamp(j + 1, 0, SIDE - 1)) * SIDE + size_t(std::clamp(i + 1, 0, SIDE - 1))]; }
inline const uint32_t* coverData = nullptr;
inline float woodAt(uint face, int i, int j) { if (!coverData || world) return 0; const uint32_t v = coverData[size_t(face) * SIDE * SIDE + size_t(std::clamp(j + 1, 0, SIDE - 1)) * SIDE + size_t(std::clamp(i + 1, 0, SIDE - 1))]; return float(v & 15) / 15 * (1 - float(v >> 16 & 15) / 15); }
#include "../shaders/height.glsl"
}

// Mapa wysokości leży w pliku odwzorowanym w pamięci: system czyta z dysku tylko te kawałki, o które ktoś zapytał, więc kilkanaście światów po 200 MB nic nie kosztuje, dopóki się do nich nie poleci.
struct MapFile {
    const int16_t* p = nullptr; size_t n = 0; MapFile() = default; MapFile(const MapFile&) = delete; MapFile& operator=(const MapFile&) = delete; ~MapFile() { close(); }
    bool open(const std::string& path, size_t want) { close(); const int f = ::open(path.c_str(), O_RDONLY); struct stat s{}; if (f < 0) return false; if (fstat(f, &s) == 0 && size_t(s.st_size) == want * 2) if (void* q = mmap(nullptr, want * 2, PROT_READ, MAP_PRIVATE, f, 0); q != MAP_FAILED) p = static_cast<const int16_t*>(q), n = want; ::close(f); return p; }
    void close() { if (p) munmap(const_cast<int16_t*>(p), n * 2); p = nullptr; n = 0; }
    const int16_t* data() const { return p; } size_t size() const { return n; } bool empty() const { return !n; } const int16_t& operator[](size_t i) const { return p[i]; }
};
struct Terrain {
    MapFile map; int world = 0;
    void use() const { glsl::mapData = map.data(); glsl::world = world; }

    bool load(const std::string& path) {
        if (!map.open(path, size_t(6) * glsl::SIDE * glsl::SIDE)) return false; use(); return true;
    }
    static dvec3 direction(uint32_t face, double u, double v) { // u, v: 0..1 na ścianie; tangens wyrównuje wielkość kratek
        double c[3]; uint32_t a = face >> 1; auto warp = [](double t) { return std::tan(std::numbers::pi / 4 * (2 * t - 1)); };
        c[a] = face & 1 ? 1 : -1; c[(a + 1) % 3] = warp(u); c[(a + 2) % 3] = warp(v);
        return normalize({c[0], c[1], c[2]});
    }
    static glsl::Spot spot(dvec3 d) {
        double c[3]{d.x, d.y, d.z}; uint32_t a = std::abs(c[0]) > std::abs(c[1]) ? (std::abs(c[0]) > std::abs(c[2]) ? 0 : 2) : (std::abs(c[1]) > std::abs(c[2]) ? 1 : 2);
        double m = std::abs(c[a]), n = double(1u << 30);
        auto pos = [&](double t) { return std::clamp((std::atan(t / m) * 4 / std::numbers::pi + 1) / 2, 0., 1.) * n; };
        double x = pos(c[(a + 1) % 3]), y = pos(c[(a + 2) % 3]);
        return {a << 1 | (c[a] > 0 ? 1u : 0u), 30, uint32_t(x), uint32_t(y), float(x - std::floor(x)), float(y - std::floor(y))};
    }
    double height(dvec3 direction, double finest = 0) const { if (map.empty()) return 0; use(); return glsl::terrain(spot(direction), float(finest)).h; } // dno morza ujemne
    double rough(uint32_t face, double u, double v) const { use(); glsl::Spot c = glsl::toLevel({face, 30, uint32_t(u * (1u << 30)), uint32_t(v * (1u << 30)), 0, 0}, 12); return std::max(0.f, glsl::relief(glsl::loadCell(c), c.fx, c.fy).h); }
    // Najwyższy punkt okolicy (siatka 64x64 na ścianę, razem z sąsiadami, czyli ponad 150 km wokół): dalej nie ma sensu szukać cienia.
    std::vector<int16_t> peaks() const {
        constexpr int N = 64, B = 64; std::vector<int16_t> own(6 * N * N), out(6 * N * N);
        for (int f = 0; f < 6; f++) for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
            int16_t m = 0; const int16_t* p = &map[size_t(f) * glsl::SIDE * glsl::SIDE];
            for (int j = 0; j <= B; j++) for (int i = 0; i <= B; i++) m = std::max(m, p[size_t(y * B + j + 1) * glsl::SIDE + x * B + i + 1]);
            own[size_t(f * N + y) * N + x] = m;
        }
        for (int f = 0; f < 6; f++) for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
            int m = 0;
            for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
                glsl::Spot s = glsl::toLevel(spot(direction(uint32_t(f), (x + .5 + i) / N, (y + .5 + j) / N)), 6);
                m = std::max<int>(m, own[size_t(s.face * N + std::min(s.y, 63u)) * N + std::min(s.x, 63u)]);
            }
            out[size_t(f * N + y) * N + x] = int16_t(m + m / 12 + 25); // zapas na szum dodany do mapy
        }
        return out;
    }
};
inline double Planet::ground(dvec3 p) const { if (!terrain) return floor; const double h = std::max(0., terrain->height(normalize(p))); return cityHeight && this == &EARTH ? cityHeight(p, h) : h; }

// Kawałek siatki 64x64. Układ jak Patch w shaders/ground.glsl.
struct Patch { uint32_t face, level, x, y; float ctrl[9][3]; float pad; };
static_assert(sizeof(Patch) == 128);

struct PatchPicker {
    static constexpr double SPLIT = 2; static constexpr uint32_t MAX_LEVEL = 19; // na końcu trójkąty mają 0,3 m, bo inaczej stopień przy krawężniku byłby pochylnią; SPLIT jak w terrain.vert
    static constexpr size_t LIMIT = 4096;
    std::vector<Patch> out;
    std::vector<std::pair<double, Patch>> found;

    // planes: normalne czterech ścian ostrosłupa widzenia
    void pick(const Planet& e, dvec3 cam, const dvec3 (&planes)[4]) {
        if (E != &e) heights.clear(); found.clear(); E = &e; C = cam; P = planes; const double r = length(cam);
        up = cam * (1 / r); groundH = e.ground(cam); horizon = std::acos(std::min(1., e.radius / r));
        for (uint32_t f = 0; f < 6; f++) visit(f, 0, 0, 0);
        std::sort(found.begin(), found.end(), [](auto& a, auto& b) { return a.first < b.first; }); // od najbliższych: mniej liczenia zasłoniętych
        if (found.size() > LIMIT) found.resize(LIMIT);
        out.clear(); for (auto& p : found) out.push_back(p.second);
    }
private:
    const Planet* E = nullptr; dvec3 C, up; const dvec3* P; double groundH, horizon;
    // Wysokość środka kawałka nigdy się nie zmienia, a liczona co klatkę zabierała ok. 0,7 ms, których na granicy budżetu brakowało do 60 kl/s.
    std::unordered_map<uint64_t, float> heights;
    double middle(uint32_t f, uint32_t level, uint32_t x, uint32_t y, dvec3 mid, double size) {
        const uint64_t key = uint64_t(f) << 60 | uint64_t(level) << 54 | uint64_t(x) << 27 | y;
        if (auto i = heights.find(key); i != heights.end()) return i->second;
        if (heights.size() > 300'000) heights.clear();
        double h = level > 11 ? (cityHeight && E == &EARTH ? cityHeight(mid, std::max(0., E->terrain->height(mid, size / 4))) : std::max(0., E->terrain->height(mid, size / 4))) : E->terrain->rough(f, (x + .5) / (1u << level), (y + .5) / (1u << level));
        heights.emplace(key, float(h)); return h;
    }
    void visit(uint32_t f, uint32_t level, uint32_t x, uint32_t y) {
        const double n = double(1u << level), size = glsl::FACE_M / n * (E->radius / EARTH_RADIUS), R = E->radius;
        dvec3 mid = Terrain::direction(f, (x + .5) / n, (y + .5) / n); double rad = 0;
        for (int i = 0; i < 4; i++) rad = std::max(rad, length(Terrain::direction(f, (x + (i & 1)) / n, (y + (i >> 1)) / n) - mid) * R);
        // Wysokość środka z mapy, a zapas na góry wokół proporcjonalny do rozmiaru kawałka.
        // Szum dodaje w górach setki metrów do mapy: małe kawałki liczą prawdziwą wysokość, inaczej grunt pod nogami znikał.
        const double tall = E->id == 4 || E->id >= 10 ? 23000 : 9000; double h = 0, spare = tall; // góry na Io sięgają 17,5 km
        if (level > 5) { h = E->terrain ? middle(f, level, x, y, mid, size) : 0; spare = level > 11 ? size * 1.3 + 40 : std::min(tall, size * (E->id == 4 || E->id >= 10 ? 1.3 : .8) + 1000); }
        dvec3 c = mid * (R + h) - C; double bound = rad * (1 + h / R) + spare;
        for (int i = 0; i < 4; i++) if (dot(c, P[i]) < -bound) return;
        double angle = std::acos(std::clamp(dot(mid, up), -1., 1.)) - rad / R * 1.1;
        if (angle > horizon + std::acos(R / (R + h + spare))) return;
        double dist = length(mid * (R + groundH) - C) - rad * (1 + groundH / R);
        if (level < MAX_LEVEL && dist < SPLIT * size) {
            for (uint32_t i = 0; i < 4; i++) visit(f, level + 1, x * 2 + (i & 1), y * 2 + (i >> 1));
            return;
        }
        Patch p{f, level, x * 64, y * 64, {}, 0}; const Frame fr(C);
        for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) {
            dvec3 q = fr.local(Terrain::direction(f, (x + i * .5) / n, (y + j * .5) / n) * R - C);
            float* o = p.ctrl[j * 3 + i]; o[0] = float(q.x); o[1] = float(q.y); o[2] = float(q.z);
        }
        found.push_back({dist, p});
    }
    static constexpr double EARTH_RADIUS = 6'371'008.8;
};
