#pragma once
// Księżyc, Mars, Io i Europa z map NASA i USGS (tools/fetch_moon.py, fetch_mars.py, fetch_galilean.py): wysokości, barwa i dokładne kwadraty terenu.
#include <fstream>
#include "terrain.hpp"
#include "apollo.hpp"

struct WorldData {
    Terrain relief; std::vector<uint8_t> skin; int sw = 0, sh = 0; // skin: Księżyc jasność i ciepło barwy, Mars RGBA; mapa prostokątna
    bool load(const std::string& dir, Planet& p, int id) {
        relief.world = id; if (!relief.load(dir + "/wysokosc.bin")) { std::printf("%s: brak danych. Pobierz: python3 -P tools/fetch_%s.py\n", p.name, id == 1 ? "moon" : id == 2 ? "mars" : id == 10 ? "saturn" : id > 10 ? "pluto" : "galilean"); return false; }
        if (std::ifstream f(dir + "/barwa.bin", std::ios::binary); f) { struct { char id[4]; uint32_t w, h; } q{}; f.read(reinterpret_cast<char*>(&q), sizeof q); if (!std::memcmp(q.id, id == 1 ? "KSBA" : id == 2 ? "MABA" : id == 4 ? "IOBA" : id == 5 ? "EUBA" : id == 6 ? "GABA" : id == 10 ? "JABA" : id == 11 ? "PLBA" : id == 12 ? "CHBA" : "KABA", 4) && q.w <= 16384 && q.h <= 8192) { std::vector<char> z(std::istreambuf_iterator<char>(f), {}); int got = 0; const int ch = id == 1 || id == 5 || id == 7 || id == 10 ? 2 : id == 4 || id == 6 || id > 10 ? 4 : 3, want = int(q.w * q.h) * ch; if (char* c = inflateZlib(z.data(), int(z.size()), want, &got)) { if (got == want) { sw = int(q.w); sh = int(q.h); if (ch != 3) skin.assign(c, c + got); else { skin.resize(size_t(sw) * sh * 4, 255); for (size_t k = 0; k < size_t(sw) * sh; k++) std::memcpy(&skin[k * 4], c + k * 3, 3); } } std::free(c); } } }
        glsl::plotFrom[id] = int(glsl::plots.size()); if (id > 3) { p.terrain = &relief; return true; } if (std::ifstream f(dir + (id == 1 ? "/apollo.bin" : "/tereny.bin"), std::ios::binary); f) { struct { char id[4]; uint32_t version, n; } q{}; f.read(reinterpret_cast<char*>(&q), sizeof q); if (!std::memcmp(q.id, id == 1 ? "APOL" : "TERE", 4) && q.version == 1) for (uint32_t i = 0; i < q.n && i < 8; i++) {
            struct { uint32_t face; int32_t x, y; uint32_t a; int32_t low; float unit; } s{}; f.read(reinterpret_cast<char*>(&s), sizeof s); if (!f || (id == 2 && (s.a < 12 || s.a > 24))) break; std::vector<int16_t> h(size_t(glsl::PLOT_N) * glsl::PLOT_N); f.read(reinterpret_cast<char*>(h.data()), std::streamsize(h.size() * 2)); if (f) glsl::plots.push_back({s.face, s.x, s.y, s.low, id == 1 ? 20u : s.a, id == 1 ? .05f : s.unit, std::move(h)}); } }
        glsl::plotMany[id] = int(glsl::plots.size()) - glsl::plotFrom[id]; p.terrain = &relief;
        if (std::ifstream f(dir + "/laziki.txt"); id == 2 && f) { std::string n; double la, lo, yaw, sol, h; while (f >> n >> la >> lo >> yaw >> sol >> h) for (auto& q : PLACEHOLDERS) if (q.planet == &MARS && std::string(q.name).starts_with(n == "curiosity" ? "Curiosity" : "Perseverance")) q.lat = la, q.lon = lo, (n == "curiosity" ? roverYaw[0] : roverYaw[1]) = yaw; }
        return true;
    }
};
inline WorldData moonData, marsData, jupiterData, ioData, europaData, ganymedeData, callistoData, saturnData, iapetusData, ringData, plutoData, charonData;
// Saturn: mapa barw; pierścienie: jeden wiersz, barwa i krycie co 8 km.
inline bool loadSaturn(const std::string& dir) {
    auto read = [&](const char* file, const char* magic, int ch, WorldData& o) { std::ifstream f(dir + file, std::ios::binary); struct { char id[4]; uint32_t w, h; } q{}; f.read(reinterpret_cast<char*>(&q), sizeof q); if (!f || std::memcmp(q.id, magic, 4) || q.w > 16384 || q.h > 8192) return false;
        std::vector<char> z(std::istreambuf_iterator<char>(f), {}); int got = 0; const int want = int(q.w * q.h) * ch; char* c = inflateZlib(z.data(), int(z.size()), want, &got); const bool ok = c && got == want; if (ok) { o.sw = int(q.w); o.sh = int(q.h); o.skin.resize(size_t(want / ch) * 4, 255); for (size_t k = 0; k < size_t(want / ch); k++) std::memcpy(&o.skin[k * 4], c + k * size_t(ch), size_t(ch)); } std::free(c); return ok; };
    const bool ok = read("/barwa.bin", "SABA", 3, saturnData) && read("/pierscienie.bin", "SARI", 4, ringData); if (!ok) std::printf("Saturn: brak danych. Pobierz: python3 -P tools/fetch_saturn.py\n"); return ok; }
// Jowisz nie ma wysokości, tylko barwę.
inline bool loadJupiter(const std::string& dir) {
    std::ifstream f(dir + "/barwa.bin", std::ios::binary); struct { char id[4]; uint32_t w, h; } q{}; f.read(reinterpret_cast<char*>(&q), sizeof q); if (!f || std::memcmp(q.id, "JOBA", 4) || q.w > 16384 || q.h > 8192) { std::printf("Jowisz: brak danych. Pobierz: python3 -P tools/fetch_jupiter.py\n"); return false; }
    std::vector<char> z(std::istreambuf_iterator<char>(f), {}); int got = 0; const int want = int(q.w * q.h) * 3; char* c = inflateZlib(z.data(), int(z.size()), want, &got); if (c && got == want) { WorldData& j = jupiterData; j.sw = int(q.w); j.sh = int(q.h); j.skin.resize(size_t(want) / 3 * 4, 255); for (size_t k = 0; k < size_t(want) / 3; k++) std::memcpy(&j.skin[k * 4], c + k * 3, 3); } std::free(c); return got == want;
}
// Ziemia taka, jaką widać z Księżyca: barwa z mapy pokrycia, pierwiastki po 8 bitów. Chmury dokłada scene.comp z mapy pogody.
inline std::vector<uint8_t> earthFromAfar(const Terrain& t, const std::vector<uint32_t>& cover) {
    std::vector<uint8_t> o(1024 * 512 * 4); const float P[9][3]{{.040f, .065f, .025f}, {.14f, .13f, .07f}, {.10f, .13f, .05f}, {.14f, .14f, .065f}, {.17f, .16f, .15f}, {.012f, .035f, .085f}, {.75f, .78f, .82f}, {.11f, .11f, .07f}, {.38f, .28f, .17f}};
    for (int y = 0; y < 512; y++) for (int x = 0; x < 1024; x++) {
        const dvec3 d = normalize(EARTH.point(90 - (y + .5) * 180 / 512, (x + .5) * 360 / 1024 - 180)); const glsl::Spot s = glsl::toLevel(Terrain::spot(d), 12); const size_t at = size_t(s.face) * glsl::SIDE * glsl::SIDE + size_t(s.y + 1) * glsl::SIDE + size_t(s.x + 1); const uint32_t v = cover[at]; float c[3]{}, left = 1;
        for (int k = 0; k < 8; k++) { const float w = float(v >> (4 * k) & 15) / 15; left -= w; for (int i = 0; i < 3; i++) c[i] += w * P[k][i]; } left = std::max(left, 0.f); const bool sea = t.map[at] < 0; for (int i = 0; i < 3; i++) o[(size_t(y) * 1024 + size_t(x)) * 4 + size_t(i)] = uint8_t(std::sqrt(std::clamp(std::abs(d.z) > .93 ? P[6][i] : sea ? P[5][i] : c[i] + left * P[8][i], 0.f, 1.f)) * 255); }
    return o;
}
