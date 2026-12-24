#pragma once
// Ciała ludzi: gotowe modele i nagrane ruchy z Microsoft Rocketbox (MIT), spakowane przez tools/fetch_people.py.
// Tu tylko wczytanie pliku i składanie pozy: ruch z nagrania, długości kości z postaci.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
namespace body {
constexpr int LODS = 4, BONES = 52, FAR_BONES = 22, HEAD = 5, HAND_R = 13; // 22 kości ciała, potem palce; układ z people_blender.py
struct V { float x = 0, y = 0, z = 0; }; struct Q { float x = 0, y = 0, z = 0, w = 1; }; struct Mat34 { float m[12]; };
struct Vertex { float p[3]; uint8_t n[4]; uint16_t uv[2]; uint8_t b[4], w[4]; }; static_assert(sizeof(Vertex) == 28); // jak w person.vert; n[3]: 0 ciało, 1 głowa, 2 włosy, 3 telefon
struct Mesh { uint32_t first, count, base; };
inline float hash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return float(x >> 8) / 16777216.f; }
inline Q operator*(Q a, Q b) { return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z}; }
inline Q conj(Q q) { return {-q.x, -q.y, -q.z, q.w}; }
inline V rot(Q q, V v) { const V t{2 * (q.y * v.z - q.z * v.y), 2 * (q.z * v.x - q.x * v.z), 2 * (q.x * v.y - q.y * v.x)}; return {v.x + q.w * t.x + q.y * t.z - q.z * t.y, v.y + q.w * t.y + q.z * t.x - q.x * t.z, v.z + q.w * t.z + q.x * t.y - q.y * t.x}; }
inline V add(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V lerp(V a, V b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t}; }
inline Q nlerp(Q a, Q b, float t) { const float s = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 ? -t : t, r = 1 - t; Q q{a.x * r + b.x * s, a.y * r + b.y * s, a.z * r + b.z * s, a.w * r + b.w * s}; const float l = 1 / std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); return {q.x * l, q.y * l, q.z * l, q.w * l}; }
inline Q quat(const float* m) { // obrót z macierzy 3x4 zapisanej wierszami
    const float t = m[0] + m[5] + m[10]; Q q; if (t > 0) { const float s = std::sqrt(t + 1) * 2; q = {(m[9] - m[6]) / s, (m[2] - m[8]) / s, (m[4] - m[1]) / s, s / 4}; }
    else if (m[0] > m[5] && m[0] > m[10]) { const float s = std::sqrt(1 + m[0] - m[5] - m[10]) * 2; q = {s / 4, (m[1] + m[4]) / s, (m[2] + m[8]) / s, (m[9] - m[6]) / s}; }
    else if (m[5] > m[10]) { const float s = std::sqrt(1 + m[5] - m[0] - m[10]) * 2; q = {(m[1] + m[4]) / s, s / 4, (m[6] + m[9]) / s, (m[2] - m[8]) / s}; }
    else { const float s = std::sqrt(1 + m[10] - m[0] - m[5]) * 2; q = {(m[2] + m[8]) / s, (m[6] + m[9]) / s, s / 4, (m[4] - m[1]) / s}; } return q;
}
enum Group : uint32_t { WALKING, IDLE, SITTING, PICTURE, TALKING, LISTENING, GROUPS };
struct Avatar { char name[33]{}; uint32_t sex = 0; float height = 0, legs = 1; Mesh mesh[LODS]{}; std::array<V, BONES> offset, place; std::array<Q, BONES> rest; bool child() const { return sex > 1; } }; // sex: 0 mężczyzna, 1 kobieta, 2 chłopiec, 3 dziewczynka
struct Clip { char name[33]{}; uint32_t sex, group, frames; float fps, distance, seconds; uint32_t at; };
struct Library {
    std::vector<Avatar> avatars; std::vector<Clip> clips; std::vector<Vertex> verts; std::vector<uint32_t> index; std::vector<Q> quats; std::vector<V> roots; std::array<int32_t, BONES> parent{}; std::vector<int> byGroup[2][GROUPS], grown, kids;
    uint32_t colorSize = 4, normalSize = 4, colors = 1, normals = 1, colorMips = 1, normalMips = 1; std::vector<char> pixels; // najpierw barwy, potem wypukłości; każdy stopień pomniejszenia ze wszystkimi warstwami
    bool ok() const { return !avatars.empty(); }
};
inline Library lib;
inline Library load(const std::string& path) {
    Library L; L.pixels.assign(32, 0); std::ifstream f(path, std::ios::binary); auto get = [&](void* p, size_t n) { f.read(static_cast<char*>(p), std::streamsize(n)); }; struct { char id[4]; uint32_t version, people, clips, bones, cs, ns, colors, normals, cm, nm, verts, index; } h{}; get(&h, sizeof h);
    if (!f || std::memcmp(h.id, "LUDZ", 4) || h.version != 1 || h.bones != BONES) { std::fprintf(stderr, "Brak ludzi: uruchom python3 -P tools/fetch_people.py\n"); return L; }
    get(L.parent.data(), BONES * 4); std::vector<Avatar> people(h.people);
    for (Avatar& a : people) { get(a.name, 32); get(&a.sex, 4); get(&a.height, 4); float m[BONES][12]; get(m, sizeof m); uint32_t l[12]; get(l, sizeof l); for (int i = 0; i < LODS; i++) a.mesh[i] = {l[i * 3], l[i * 3 + 1], l[i * 3 + 2]};
        for (int b = 0; b < BONES; b++) { a.rest[b] = quat(m[b]); a.place[b] = {m[b][3], m[b][7], m[b][11]}; const int p = L.parent[b]; a.offset[b] = p < 0 ? V{} : rot(conj(a.rest[p]), {a.place[b].x - a.place[p].x, a.place[b].y - a.place[p].y, a.place[b].z - a.place[p].z}); } }
    L.clips.resize(h.clips); uint32_t frames = 0; for (Clip& c : L.clips) { get(c.name, 32); get(&c.sex, 28); frames += c.frames; }
    L.verts.resize(h.verts); get(L.verts.data(), h.verts * sizeof(Vertex)); L.index.resize(h.index); get(L.index.data(), h.index * 4ull);
    std::vector<int16_t> q(size_t(frames) * BONES * 4); get(q.data(), q.size() * 2); L.quats.resize(q.size() / 4); for (size_t i = 0; i < L.quats.size(); i++) L.quats[i] = {q[i * 4] / 32767.f, q[i * 4 + 1] / 32767.f, q[i * 4 + 2] / 32767.f, q[i * 4 + 3] / 32767.f}; L.roots.resize(frames); get(L.roots.data(), frames * sizeof(V));
    const auto at = f.tellg(); f.seekg(0, std::ios::end); L.pixels.resize(size_t(f.tellg() - at)); f.seekg(at); get(L.pixels.data(), L.pixels.size()); if (!f) { std::fprintf(stderr, "Plik z ludźmi jest uszkodzony: uruchom ponownie tools/fetch_people.py\n"); Library none; none.pixels.assign(32, 0); return none; }
    L.colorSize = h.cs; L.normalSize = h.ns; L.colors = h.colors; L.normals = h.normals; L.colorMips = h.cm; L.normalMips = h.nm;
    float base[2]{}; for (Avatar& a : people) if (a.sex < 2 && !base[a.sex]) base[a.sex] = a.place[0].z; // ruchy nagrano na pierwszej kobiecie i pierwszym mężczyźnie
    for (size_t i = 0; i < people.size(); i++) { Avatar& a = people[i]; a.legs = a.place[0].z / base[a.sex & 1]; (a.child() ? L.kids : L.grown).push_back(int(i));
        V eye; for (uint32_t k = 0; k < a.mesh[0].count; k++) { const Vertex& v = L.verts[a.mesh[0].base + L.index[a.mesh[0].first + k]]; if (v.n[3] == 1 && v.p[2] > a.place[HEAD].z && v.p[2] < a.place[HEAD].z + .11f && std::abs(v.p[0]) < .02f && v.p[1] > eye.y) eye = {0, v.p[1], v.p[2]}; } // czubek nosa
        for (int l = 0; l < 3; l++) { // telefon w prawej dłoni i aparat przy oku; shader chowa je tym, którzy ich nie trzymają
            Mesh& m = a.mesh[l]; const uint32_t first = uint32_t(L.index.size()); for (uint32_t k = 0; k < m.count; k++) L.index.push_back(L.index[m.first + k]);
            auto box = [&](int bone, V at, Q turn, V half, uint8_t mat) { const uint32_t n0 = uint32_t(L.verts.size()) - m.base; for (int face = 0; face < 6; face++) { const int ax = face / 2; const float s = float(face % 2 * 2 - 1); for (int c = 0; c < 4; c++) { float d[3], nn[3]{}; d[ax] = nn[ax] = s; d[(ax + 1) % 3] = c & 1 ? 1.f : -1.f; d[(ax + 2) % 3] = c & 2 ? 1.f : -1.f; const V p = add(at, rot(turn, {d[0] * half.x, d[1] * half.y, d[2] * half.z})), n = rot(turn, {nn[0], nn[1], nn[2]});
                L.verts.push_back({{p.x, p.y, p.z}, {uint8_t(127.5f + n.x * 127), uint8_t(127.5f + n.y * 127), uint8_t(127.5f + n.z * 127), mat}, {0, 0}, {uint8_t(bone), 0, 0, 0}, {255, 0, 0, 0}}); }
                for (uint32_t k : {0u, 1u, 2u, 1u, 3u, 2u}) L.index.push_back(n0 + uint32_t(face) * 4 + k); } m.count += 36; };
            box(HAND_R, add(a.place[HAND_R], rot(a.rest[HAND_R], {.095f, .030f, 0})), a.rest[HAND_R], {.072f, .0045f, .035f}, 3); const V cam = add(eye, {0, .022f, .040f}); box(HEAD, cam, {}, {.056f, .017f, .032f}, 4); box(HEAD, add(cam, {0, 0, .038f}), {}, {.017f, .014f, .008f}, 4); for (int k = 0; k < 4; k++) box(HEAD, add(cam, {0, .040f, -.003f}), {0, std::sin(k * .3927f), 0, std::cos(k * .3927f)}, {.0245f, .028f, .0102f}, 4); // obiektyw: ośmiokąt z czterech pudełek
            m.first = first; } }
    for (size_t i = 0; i < L.clips.size(); i++) L.byGroup[L.clips[i].sex & 1][L.clips[i].group].push_back(int(i));
    L.avatars = std::move(people); return L;
}

struct Act { Group group = IDLE; float walk = 0; double walked = 0, time = 0; uint32_t seed = 0; float lookYaw = 0, lookPitch = 0; int item = 0; }; // walk 0..1: ile w pozie chodu; walked: przebyte metry
struct Pose { Q q[BONES]; V root; };
inline void sample(const Clip& c, double t, int count, Pose& o) { const double k = std::clamp(t * c.fps, 0., double(c.frames - 1)); const uint32_t a = std::min(uint32_t(k), c.frames - 2); const float w = float(k - a); const Q* q = &lib.quats[size_t(c.at + a) * BONES]; for (int i = 0; i < count; i++) o.q[i] = nlerp(q[i], q[i + BONES], w); o.root = lerp(lib.roots[c.at + a], lib.roots[c.at + a + 1], w); }
inline void mix(Pose& a, const Pose& b, float w, int count) { for (int i = 0; i < count; i++) a.q[i] = nlerp(a.q[i], b.q[i], w); a.root = lerp(a.root, b.root, w); }
// Nagrania nie są zapętlone, więc biegną tam i z powrotem; co kilkanaście sekund człowiek płynnie przechodzi do innego.
inline const Clip& idle(const Act& a, uint32_t sex, int64_t slot, double t, int count, Pose& o) {
    const uint32_t s = a.seed * 31u + uint32_t(slot) * 7919u; Group g = a.group; if (g == TALKING) g = hash(s + 5) < .45f ? TALKING : LISTENING; const auto& l = lib.byGroup[sex][g]; const Clip& c = lib.clips[size_t(l[size_t(hash(s) * .9999f * float(l.size()))])];
    double u = std::fmod(t + hash(s + 1) * 2 * c.seconds, 2. * c.seconds); if (u > c.seconds) u = 2 * c.seconds - u; sample(c, u, count, o); return c;
}
inline int holds(const Clip& c) { return c.group == PICTURE ? 2 : std::strstr(c.name, "phone") ? 1 : 0; } // 1 telefon, 2 aparat
inline void animate(Act& a, const Avatar& who, float size, int count, Mat34* out) {
    const uint32_t sex = who.sex & 1; Pose p, r; a.item = 0;
    if (a.walk < 1) { constexpr double SLOT = 15, FADE = .8; const double t = a.time + hash(a.seed + 3) * SLOT, k = std::floor(t / SLOT), in = t - k * SLOT; const Clip& c = idle(a, sex, int64_t(k), in, count, p); a.item = holds(c); if (in > SLOT - FADE) { const double w = (in - SLOT + FADE) / FADE; const Clip& d = idle(a, sex, int64_t(k) + 1, in - SLOT, count, r); mix(p, r, float(w * w * (3 - 2 * w)), count); if (w > .5) a.item = holds(d); } }
    if (a.walk > 0) { const auto& l = lib.byGroup[sex][WALKING]; const Clip& c = lib.clips[size_t(l[size_t(hash(a.seed + 2) * .9999f * float(l.size()))])]; const double u = a.walked / (c.distance * who.legs * size) + hash(a.seed + 4); sample(c, (u - std::floor(u)) * c.seconds, count, r); if (a.walk < 1) mix(p, r, a.walk, count); else p = r; if (a.walk > .5f) a.item = 0; }
    Q W[BONES]; V T[BONES]; const float z = who.legs; const Q yaw{0, 0, std::sin(a.lookYaw * .5f), std::cos(a.lookYaw * .5f)}, nod{std::sin(a.lookPitch * .5f), 0, 0, std::cos(a.lookPitch * .5f)};
    for (int i = 0; i < count; i++) {
        const int up = lib.parent[i]; if (up < 0) { W[i] = p.q[i]; T[i] = {p.root.x * z, p.root.y * z, p.root.z * z}; } else { W[i] = W[up] * p.q[i]; T[i] = add(T[up], rot(W[up], who.offset[i])); if (i == HEAD) W[i] = yaw * (nod * W[i]); }
        const Q q = W[i] * conj(who.rest[i]); const V m = rot(q, who.place[i]); const float x2 = q.x * 2, y2 = q.y * 2, z2 = q.z * 2;
        out[i] = {{1 - y2 * q.y - z2 * q.z, x2 * q.y - z2 * q.w, x2 * q.z + y2 * q.w, T[i].x - m.x, x2 * q.y + z2 * q.w, 1 - x2 * q.x - z2 * q.z, y2 * q.z - x2 * q.w, T[i].y - m.y, x2 * q.z - y2 * q.w, y2 * q.z + x2 * q.w, 1 - x2 * q.x - y2 * q.y, T[i].z - m.z}};
    }
}
}
