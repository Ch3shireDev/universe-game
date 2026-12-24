#pragma once
// Hodowla drzew przy starcie. Liściaste i sosny: kolonizacja przestrzeni (Runions, Lane, Prusinkiewicz 2007): koronę wypełniają punkty
// wolnego miejsca, każdy przyciąga najbliższą gałązkę i znika, gdy ona do niego dorośnie. Grubość: rn = r1n + r2n (model rurowy).
// Świerk: okółki gałęzi z gałązkami po bokach, jak w modelu Webera i Penna (1995). Liście siedzą na prawdziwych gałązkach.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <future>
#include <vector>
namespace growth {
struct P { float x = 0, y = 0, z = 0; };
inline P operator+(P a, P b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline P operator-(P a, P b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline P operator*(P a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float dot(P a, P b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline P cross(P a, P b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(P a) { return std::sqrt(dot(a, a)); }
inline P norm(P a) { const float l = len(a); return l > 1e-9f ? a * (1 / l) : P{0, 0, 1}; }

struct Vertex { float p[3]; int8_t n[3]; uint8_t ao; int16_t u, v; uint8_t part, random, sway, species; }; // układ jak w tree.vert; u, v razy 1/4096
static_assert(sizeof(Vertex) == 24);
constexpr int VARIANTS = 20, NEAR = 3600 * 6, FAR = 170 * 6; // liczby powtarzają się w trees.glsl i plantTrees
enum Part : uint8_t { CLUMP = 0, NEEDLES = 1, BARK = 2, TWIG = 6 };
struct Shape { float H, R, bare; int points, roots; float reach, kill, lift, droop, card; Part part; uint8_t species; std::function<float(float)> crown; float trunk; }; // crown: promień korony (0..1) na jej wysokości (0..1)

struct Random { uint32_t s; float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return float(s >> 8) / 16777216.f; } P ball() { for (;;) { const P p{(*this)() * 2 - 1, (*this)() * 2 - 1, (*this)() * 2 - 1}; if (dot(p, p) < 1) return p; } } };
struct Node { P p; int up; float r = 0; int main = -1; P dir; };
struct Leaf { P at, axis, face; float size; };

struct Mesh {
    std::vector<Vertex> v; float H, R; P middle; std::vector<float> filled; static constexpr int G = 24; // filled: ile liści w kostkach korony, do zasłonięcia
    void put(P p, P n, float ao, float u, float w, Part part, float random, float sway, uint8_t species) { const P m = norm(n); v.push_back({{p.x, p.y, p.z}, {int8_t(m.x * 127), int8_t(m.y * 127), int8_t(m.z * 127)}, uint8_t(std::clamp(ao, 0.f, 1.f) * 255), int16_t(std::clamp(u * 4096, -32767.f, 32767.f)), int16_t(std::clamp(w * 4096, -32767.f, 32767.f)), part, uint8_t(random * 255), uint8_t(std::clamp(sway, 0.f, 1.f) * 255), species}); }
    float& cell(P p) { static thread_local float out = 0; const int i = int((p.x / (R * 1.3f) * .5f + .5f) * G), j = int((p.y / (R * 1.3f) * .5f + .5f) * G), k = int(p.z / (H * 1.1f) * G); if (i < 0 || j < 0 || k < 0 || i >= G || j >= G || k >= G) return out = 0; return filled[size_t(k * G + j) * G + size_t(i)]; }
    void fill(const std::vector<Leaf>& l) { filled.assign(G * G * G, 0); for (auto& q : l) cell(q.at + q.axis * (q.size * .5f)) += 1; const float mean = float(l.size()) / (G * G * G) * 3; for (auto& f : filled) f /= mean + 1e-3f; }
    float shade(P p) { float sum = 0; const P d[5]{{0, 0, 1}, {.75f, 0, .66f}, {-.75f, 0, .66f}, {0, .75f, .66f}, {0, -.75f, .66f}}; const float step = H * 1.1f / G * 1.1f; for (auto& q : d) { float t = 0; for (int i = 1; i < 9; i++) t += cell(p + q * (step * float(i))); sum += std::exp(-t * .115f); } return sum / 5; }
    // Rura wzdłuż punktów o malejącej grubości.
    void tube(const std::vector<P>& p, const std::vector<float>& r, int sides, uint8_t species) {
        P a = norm(cross(norm(p[1] - p[0]), std::abs(norm(p[1] - p[0]).z) > .9f ? P{1, 0, 0} : P{0, 0, 1})); std::vector<P> ring[2]; float along = 0;
        for (size_t i = 0; i < p.size(); i++) {
            const P d = norm(p[std::min(i + 1, p.size() - 1)] - p[i ? i - 1 : 0]); a = norm(a - d * dot(a, d)); const P b = cross(d, a); ring[i & 1].clear(); for (int k = 0; k <= sides; k++) { const float t = 6.28318f * float(k) / float(sides); ring[i & 1].push_back(a * std::cos(t) + b * std::sin(t)); }
            if (i) { const float l = len(p[i] - p[i - 1]); auto &o = ring[(i & 1) ^ 1], &n = ring[i & 1]; for (int k = 0; k < sides; k++) { auto at = [&](int side, int c) { const auto& q = side ? n : o; const size_t m = i - 1 + size_t(side); const P w = p[m] + q[size_t(c)] * r[m]; put(w, q[size_t(c)], .30f + .70f * shade(w), float(c) / float(sides) * std::max(1.f, std::round(r[0] * 9)), std::fmod(along, 4.f) + (side ? l : 0), BARK, 0, w.z / H * .3f, species); }; at(0, k); at(0, k + 1); at(1, k + 1); at(0, k); at(1, k + 1); at(1, k); } along += l; }
        }
    }
    void card(P base, P axis, P face, float length, float half, Part part, float random, float light, uint8_t species, bool round = false) {
        face = norm(face - axis * dot(face, axis)); const P side = cross(axis, face), out = P{(base.x - middle.x) / R, (base.y - middle.y) / R, (base.z - middle.z) / (H * .4f)}; const P n = part == NEEDLES ? norm(out * .5f + face * .7f + P{0, 0, .25f}) : norm(out * .75f + face * (round ? .25f : .55f) + P{0, 0, .25f});
        const float ao = light * shade(base + axis * (length * .5f)) * (part == NEEDLES ? 1.f : std::clamp(.62f + .45f * len(out), 0.f, 1.f)); const float q[6][2]{{-1, 0}, {1, 0}, {1, 1}, {-1, 0}, {1, 1}, {-1, 1}};
        for (auto& e : q) { const P p = base + side * (e[0] * half) + axis * (length * e[1]); put(p, n, .20f + .80f * ao * (part == NEEDLES ? .6f + .4f * e[1] : 1), e[0], round || part == NEEDLES ? e[1] * 2 - 1 : e[1], part, random, p.z / H * (.5f + .5f * e[1]), species); }
    }
};

inline std::vector<Node> colonize(const Shape& s, Random& rnd) {
    std::vector<Node> n; std::vector<P> free; const float D = s.H * .021f, base = s.H * s.bare, tall = s.H - base; const float di = s.reach * D, dk = s.kill * D;
    for (int tries = 0; int(free.size()) < s.points && tries < s.points * 60; tries++) { const float z = rnd(), a = rnd() * 6.28318f, q = std::sqrt(rnd()); const float w = s.crown(z); if (rnd() > w * w + .03f) continue; const float lump = 1 + .16f * std::sin(a * 3 + z * 9 + float(s.points)) + .10f * std::sin(a * 5 - z * 14); free.push_back({std::cos(a) * q * w * s.R * lump, std::sin(a) * q * w * s.R * lump, base + z * tall}); }
    for (int k = 0; k < s.roots; k++) { const float a = 6.28318f * float(k) / float(s.roots); P p{s.roots > 1 ? std::cos(a) * .05f * s.R : 0, s.roots > 1 ? std::sin(a) * .05f * s.R : 0, 0}, d = norm({(rnd() - .5f) * .05f + p.x * 4, (rnd() - .5f) * .05f + p.y * 4, 1}); int up = -1; const float stop = base + tall * (s.roots > 1 ? .05f : .16f); while (p.z < stop) { n.push_back({p, up, 0, -1, d}); up = int(n.size()) - 1; d = norm(d + P{rnd() - .5f, rnd() - .5f, .25f} * .10f); p = p + d * D; } }
    std::vector<int> best(free.size()); std::vector<float> far(free.size(), 1e9f); std::vector<char> dead(free.size()); size_t seen = 0; std::vector<P> pull; std::vector<int> count; std::vector<std::array<P, 2>> kids;
    for (int round = 0; round < 260 && n.size() < 9000; round++) {
        for (size_t i = 0; i < free.size(); i++) if (!dead[i]) for (size_t k = seen; k < n.size(); k++) { const P d = free[i] - n[k].p; const float l = dot(d, d); if (l < far[i]) { far[i] = l; best[i] = int(k); if (l < dk * dk) { dead[i] = 1; break; } } }
        seen = n.size(); pull.assign(n.size(), {}); count.assign(n.size(), 0); kids.resize(n.size(), {P{1e9f, 0, 0}, P{1e9f, 0, 0}});
        for (size_t i = 0; i < free.size(); i++) if (!dead[i] && far[i] < di * di) { pull[size_t(best[i])] = pull[size_t(best[i])] + norm(free[i] - n[size_t(best[i])].p); count[size_t(best[i])]++; }
        bool any = false; for (size_t k = 0; k < seen; k++) if (count[k]) { const P d = norm(norm(pull[k]) + n[k].dir * .30f + P{0, 0, s.lift} + rnd.ball() * .10f), p = n[k].p + d * D; if (len(p - kids[k][0]) < D * .45f || len(p - kids[k][1]) < D * .45f) continue; kids[k][1] = kids[k][0]; kids[k][0] = p; n.push_back({p, int(k), 0, -1, d}); any = true; } if (!any) break;
    }
    // Zwis pod własnym ciężarem rośnie z odległością od pnia; potem wygładzenie, bo z siatki kroków wychodzą zygzaki.
    for (auto& q : n) { const float o = std::hypot(q.p.x, q.p.y) / s.R; q.p.z -= s.droop * s.R * o * o * .5f; } for (int k = 0; k < 2; k++) for (size_t i = n.size(); i-- > 1;) if (n[i].up > 0 && n[size_t(n[i].up)].up >= 0) { Node& u = n[size_t(n[i].up)]; u.p = u.p * .7f + (n[i].p + n[size_t(u.up)].p) * .15f; }
    std::vector<float> area(n.size()); const float e = 2.35f, tip = s.H * .00055f; for (size_t i = n.size(); i-- > 0;) { if (area[i] == 0) area[i] = std::pow(tip, e); n[i].r = std::pow(area[i], 1 / e); if (n[i].up >= 0) { Node& u = n[size_t(n[i].up)]; area[size_t(n[i].up)] += area[i]; if (u.main < 0 || n[size_t(u.main)].r < n[i].r) u.main = int(i); } }
    {   // Sama suma przekrojów daje pień zbyt cienki, bo gałązek jest mniej niż w naturze: rozciągamy skalę do prawdziwej grubości.
        float root = 0; for (auto& q : n) root = std::max(root, q.r); const float power = std::log(s.H * s.trunk / tip) / std::log(root / tip); for (auto& q : n) q.r = tip * std::pow(q.r / tip, power); }
    for (auto& q : n) q.r *= 1 + .7f * std::exp(-q.p.z / (s.H * .025f)); for (size_t i = 1; i < n.size(); i++) if (n[i].up >= 0) n[i].dir = norm(n[i].p - n[size_t(n[i].up)].p); return n;
}
struct Pair { std::vector<Vertex> near, far; };
inline void pad(std::vector<Vertex>& v, int n) { v.resize(size_t(n), Vertex{}); }

inline Pair broad(const Shape& s, uint32_t seed) {
    Random rnd{seed * 2654435761u | 1u}; const auto n = colonize(s, rnd); Mesh a{{}, s.H, s.R, {0, 0, s.H * (s.bare + (1 - s.bare) * .42f)}, {}}, b = a; std::vector<Leaf> leaves; std::vector<int> twigs; const float thin = s.H * .0021f;
    for (size_t i = 1; i < n.size(); i++) if (n[i].r < thin && n[i].up >= 0) twigs.push_back(int(i)); for (size_t i = twigs.size(); i > 1; i--) std::swap(twigs[i - 1], twigs[size_t(rnd() * .9999f * float(i))]);
    const int want = 2280; for (int k = 0; k < want && !twigs.empty(); k++) { const Node& q = n[size_t(twigs[size_t(k) % twigs.size()])]; const float t = float(k) * 2.39996f; const P e = norm(cross(q.dir, std::abs(q.dir.z) > .9f ? P{1, 0, 0} : P{0, 0, 1})), f = cross(q.dir, e); const bool end = q.main < 0; leaves.push_back({q.p, norm(q.dir * (end ? 1.f : .55f) + (e * std::cos(t) + f * std::sin(t)) * (end ? .35f : .85f) + P{0, 0, .10f - s.droop * .9f}), norm(P{0, 0, 1} + rnd.ball() * .75f), s.card * (.70f + .60f * rnd())}); }
    a.fill(leaves); b.filled = a.filled;
    // Gałęzie od najgrubszych: każda to łańcuch najgrubszych dzieci.
    struct Path { std::vector<P> p; std::vector<float> r; }; std::vector<Path> paths; std::vector<int> start; for (size_t i = 0; i < n.size(); i++) if (n[i].up < 0 || n[size_t(n[i].up)].main != int(i)) start.push_back(int(i));
    for (int i : start) { Path w; if (n[size_t(i)].up >= 0) { w.p.push_back(n[size_t(n[size_t(i)].up)].p); w.r.push_back(n[size_t(i)].r * 1.15f); } for (int k = i; k >= 0; k = n[size_t(k)].main) { w.p.push_back(n[size_t(k)].p); w.r.push_back(n[size_t(k)].r); } if (w.p.size() > 1) paths.push_back(std::move(w)); }
    std::sort(paths.begin(), paths.end(), [](auto& x, auto& y) { return x.r[0] * std::sqrt(float(x.p.size())) > y.r[0] * std::sqrt(float(y.p.size())); });
    auto wood = [&](Mesh& m, size_t budget, int skip, bool fine) { for (auto& w : paths) { const int step = std::min<int>(w.r[0] > s.H * .006f ? skip : skip * 2, std::max<int>(1, int(w.p.size()) - 1)); std::vector<P> p; std::vector<float> r; for (size_t i = 0; i < w.p.size(); i += size_t(step)) p.push_back(w.p[i]), r.push_back(w.r[i]); if ((w.p.size() - 1) % size_t(step)) p.push_back(w.p.back()), r.push_back(w.r.back()); const int sides = !fine ? 3 : w.r[0] > s.H * .008f ? 9 : w.r[0] > s.H * .0035f ? 5 : 3; if (m.v.size() / 6 + (p.size() - 1) * size_t(sides) > budget) continue; m.tube(p, r, sides, s.species); } };
    wood(a, 1310, 2, true); for (auto& l : leaves) a.card(l.at, l.axis, l.face, l.size, l.size * (s.part == NEEDLES ? .42f : .42f), s.part, rnd(), 1, s.species);
    wood(b, 50, 7, false); std::vector<P> chosen; for (int k = 0; k < 120 && !leaves.empty(); k++) { const Leaf* best = nullptr; float score = -1; for (int t = 0; t < 10; t++) { const Leaf& l = leaves[size_t(rnd() * .9999f * float(leaves.size()))]; float d = 1e9f; for (auto& c : chosen) d = std::min(d, len(c - l.at)); if (d > score) score = d, best = &l; } chosen.push_back(best->at); const float size = s.R * .27f * (.75f + .5f * rnd()); const P w = norm(P{(best->at.x) / s.R, best->at.y / s.R, .4f} + rnd.ball() * .9f), ax = norm(cross(w, rnd.ball())); b.card(best->at - ax * size, ax, w, size * 2, size, CLUMP, rnd(), 1, s.species, true); }
    pad(a.v, NEAR); pad(b.v, FAR); return {std::move(a.v), std::move(b.v)};
}

inline Pair spruce(uint32_t seed) {
    constexpr float H = 19, R = 3.75f; Random rnd{seed * 2654435761u | 1u}; Mesh a{{}, H, R, {0, 0, H * .35f}, {}}, b = a; struct Bough { P root, out; float L, rise, sag, y; }; std::vector<Bough> boughs; std::vector<Leaf> leaves; float turn = rnd() * 6;
    for (float z = H * .045f; z < H * .975f; z += .62f - .32f * z / H) { const float y = z / H; const int k = 5 + int(rnd() * 2) - (y > .9f); for (int i = 0; i < k; i++) { const float t = turn + 6.28318f * float(i) / float(k) + (rnd() - .5f) * .5f; const float L = R * (std::pow(1 - y, .78f) * (.72f + .42f * rnd()) + .045f); boughs.push_back({{0, 0, z + (rnd() - .5f) * .12f}, {std::cos(t), std::sin(t), 0}, L, -.12f + .72f * y * y + .16f * (rnd() - .5f), .55f - .42f * y, y}); } turn += 1.9f; }
    auto at = [](const Bough& q, float t) { return q.root + q.out * (q.L * t) + P{0, 0, q.L * (q.rise * t - q.sag * t * t + .32f * t * t * t * t)}; };
    for (auto& q : boughs) { leaves.push_back({at(q, .45f), norm(at(q, 1) - at(q, .45f)), {0, 0, 1}, q.L * .62f}); const int m = std::max(1, int(q.L / .235f)); const P side{-q.out.y, q.out.x, 0}; for (int i = 0; i < m; i++) { const float t = .10f + .84f * (float(i) + .5f) / float(m); const P d = norm(at(q, t + .04f) - at(q, t)); const float s = i & 1 ? 1.f : -1.f, l = (.20f + .46f * q.L * std::pow(1 - t, .7f)) * (.75f + .5f * rnd()); leaves.push_back({at(q, t), norm(d * .62f + side * s * .80f + P{0, 0, -.34f + .30f * q.y}), norm(P{0, 0, 1} + rnd.ball() * .35f), l}); } }
    a.fill(leaves); b.filled = a.filled; std::vector<P> tp; std::vector<float> tr; for (int i = 0; i <= 9; i++) { const float y = float(i) / 9; tp.push_back({std::sin(y * 5 + float(seed)) * .05f, 0, y * H}); tr.push_back(H * .0125f * (1 - .97f * y) + .10f * std::exp(-y * 40)); } a.tube(tp, tr, 8, 3); { std::vector<P> p{tp[0], tp[4], tp[9]}; std::vector<float> r{tr[0], tr[4], tr[9]}; b.tube(p, r, 3, 3); }
    std::vector<const Bough*> big; for (auto& q : boughs) big.push_back(&q); std::sort(big.begin(), big.end(), [](auto x, auto y) { return x->L > y->L; }); for (auto q : big) if (a.v.size() / 6 + 6 <= 1000) a.tube({q->root, at(*q, .4f), at(*q, .92f)}, {.012f * q->L + .008f, .007f * q->L + .005f, .003f}, 3, 3);
    for (auto& l : leaves) if (a.v.size() + 6 <= NEAR) a.card(l.at, l.axis, l.face, l.size, .22f * l.size + .055f, NEEDLES, rnd(), 1, 3);
    for (int k = 0; k < 76; k++) { const Bough& q = boughs[size_t((float(k) + rnd() * .8f) / 76 * float(boughs.size() - 1))]; const P r = at(q, .06f), tip = at(q, 1.02f); const float l = len(tip - r); b.card(r, norm(tip - r), {0, 0, 1}, l, .44f * l + .12f, NEEDLES, rnd(), 1, 3); const P h = at(q, .12f), ax = norm(at(q, .95f) - h); b.card(h - P{0, 0, .10f * q.L + .08f}, ax, norm(P{-q.out.y, q.out.x, 0} + rnd.ball() * .3f), len(at(q, .95f) - h), .17f * q.L + .14f, NEEDLES, rnd(), .85f, 3); }
    pad(a.v, NEAR); pad(b.v, FAR); return {std::move(a.v), std::move(b.v)};
}

inline std::vector<Vertex> build() { // najpierw wszystkie dokładne, potem wszystkie dalekie
    auto dome = [](float z) { return std::sqrt(std::max(0.f, 1 - std::pow(std::abs(z - .38f) / (z < .38f ? .46f : .64f), 2.2f))); }; auto egg = [](float z) { return std::sin(std::pow(z, .72f) * 3.0f + .10f) * .96f; }; auto slim = [](float z) { return .30f + .70f * std::sin(std::pow(z, .62f) * 2.9f + .2f); }; auto tuft = [](float z) { return (.40f + .60f * std::sin(z * 2.7f + .35f)) * (.62f + .38f * std::abs(std::sin(z * 8.5f))); }; auto flat = [](float z) { return .35f + .65f * z; }; auto bush = [](float z) { return std::sqrt(std::max(0.f, 1.02f - z * z)) * (.72f + .28f * std::min(1.f, z * 3)); };
    // species: 0 dąb, 1 lipa, 2 brzoza, 3 świerk, 4 sosna, 5 dżungla, 6 akacja, 7 krzak
    const Shape shapes[]{{15, 5.4f, .17f, 1900, 1, 11, 2.0f, .02f, .10f, .80f, TWIG, 0, dome, .021f}, {17, 4.7f, .15f, 2000, 1, 9, 1.9f, .10f, .04f, .74f, TWIG, 1, egg, .016f}, {18, 4.0f, .20f, 1800, 1, 9, 1.8f, .16f, .34f, .72f, TWIG, 2, slim, .0095f}, {21, 3.7f, .54f, 1900, 1, 9, 1.35f, .10f, .02f, .50f, NEEDLES, 4, tuft, .0105f}, {30, 6.8f, .55f, 1500, 1, 11, 2.2f, .12f, .02f, 1.25f, TWIG, 5, dome, .014f}, {7.5f, 4.1f, .62f, 1300, 1, 14, 2.2f, -.10f, .0f, .55f, TWIG, 6, flat, .020f}, {1.6f, 1.1f, .06f, 1200, 6, 13, 2.2f, .12f, .10f, .17f, TWIG, 7, bush, .013f}};
    struct Job { int shape; uint32_t seed; }; const Job jobs[VARIANTS]{{0, 3}, {0, 17}, {0, 29}, {1, 5}, {1, 23}, {1, 41}, {2, 7}, {2, 31}, {2, 53}, {-1, 11}, {-1, 37}, {-1, 61}, {3, 13}, {3, 43}, {4, 19}, {4, 47}, {5, 2}, {5, 59}, {6, 71}, {6, 83}};
    std::vector<std::future<Pair>> work; for (auto& j : jobs) work.push_back(std::async(std::launch::async, [&shapes, j] { return j.shape < 0 ? spruce(j.seed) : broad(shapes[j.shape], j.seed); })); std::vector<Vertex> near, far; for (auto& w : work) { const Pair p = w.get(); near.insert(near.end(), p.near.begin(), p.near.end()); far.insert(far.end(), p.far.begin(), p.far.end()); } near.insert(near.end(), far.begin(), far.end()); return near;
}
}
