#pragma once
// Światy z map NASA i USGS (skrypty tools/fetch_*.py): wysokości, barwa i dokładne kwadraty terenu.
#include <cstring>
#include <filesystem>
#include <fstream>
#include <future>
#include "starmap.hpp"
#include "terrain.hpp"
#include "apollo.hpp"

inline std::string assets(const std::string& rest = "") { return std::filesystem::weakly_canonical("/proc/self/exe").parent_path().parent_path().string() + "/assets" + rest; }
// Dokłada do obrazu coraz mniejsze kopie (średnia z czterech pikseli), każda od adresu podzielnego przez 16. Liczone przy wczytywaniu, w kilku wątkach.
inline void shrinkInto(std::vector<uint8_t>& all, int w, int h, int ch) {
    size_t from = 0; while (w > 1 || h > 1) { const int nw = std::max(w / 2, 1), nh = std::max(h / 2, 1); const size_t at = (all.size() + 15) & ~size_t(15); all.resize(at + size_t(nw) * nh * ch);
        for (int y = 0; y < nh; y++) for (int x = 0; x < nw; x++) for (int c = 0; c < ch; c++) { auto g = [&](int i, int j) { return int(all[from + (size_t(std::min(j, h - 1)) * w + size_t(std::min(i, w - 1))) * ch + c]); }; all[at + (size_t(y) * nw + size_t(x)) * ch + c] = uint8_t((g(2 * x, 2 * y) + g(2 * x + 1, 2 * y) + g(2 * x, 2 * y + 1) + g(2 * x + 1, 2 * y + 1) + 2) / 4); }
        from = at; w = nw; h = nh; }
}
struct WorldFile;
struct WorldData {
    Terrain relief; std::vector<uint8_t> skin; int sw = 0, sh = 0; // skin: mapa prostokątna po 2 albo 4 bajty na piksel, a za nią coraz mniejsze kopie
    // Mapa barw: znacznik, szerokość, wysokość i piksele po ch bajtów, spakowane zlibem. Trzy bajty karta czyta wolno, więc dostają czwarty.
    bool paint(const std::string& path, const char* magic, int ch) {
        std::ifstream f(path, std::ios::binary); struct { char id[4]; uint32_t w, h; } q{}; f.read(reinterpret_cast<char*>(&q), sizeof q); if (!f || std::memcmp(q.id, magic, 4) || q.w > 16384 || q.h > 8192) return false;
        std::vector<char> z(std::istreambuf_iterator<char>(f), {}); int got = 0; const size_t many = size_t(q.w) * q.h; const int want = int(many) * ch; char* c = inflateZlib(z.data(), int(z.size()), want, &got); const bool ok = c && got == want;
        if (ok) { sw = int(q.w); sh = int(q.h); if (ch != 3) skin.assign(c, c + got); else { skin.resize(many * 4, 255); for (size_t k = 0; k < many; k++) std::memcpy(&skin[k * 4], c + k * 3, 3); } }
        if (ok) shrinkInto(skin, sw, sh, ch == 3 ? 4 : ch);
        std::free(c); return ok;
    }
    bool load(const std::string& dir, Planet& p, const WorldFile& file);
};
inline WorldData moonData, marsData, jupiterData, ioData, europaData, ganymedeData, callistoData, saturnData, iapetusData, ringData, plutoData, charonData, mercuryData, ceresData, enceladusData, venusData, titanData, uranusData, neptuneData, tritonData, uranusRings, neptuneRings;
// Pliki każdego świata: katalog w assets (i nazwa opcji --moon itd.), znacznik i liczba bajtów mapy barw, skrypt, który ją pobiera, numer w bodies[] w shaderach i barwa zastępcza, gdy danych nie ma.
struct WorldFile { Planet* planet; WorldData* data; const char *dir, *magic; int ch; const char* script; int globe; uint8_t plain[4]; };
inline const WorldFile WORLD_FILES[] = {
    {&MOON, &moonData, "moon", "KSBA", 2, "moon", 0, {150, 130}}, {&MARS, &marsData, "mars", "MABA", 3, "mars", 2, {150, 100, 70, 255}}, {&JUPITER, &jupiterData, "jupiter", "JOBA", 3, "jupiter", 3, {150, 100, 70, 255}},
    {&IO, &ioData, "io", "IOBA", 4, "galilean", 4, {200, 180, 110, 0}}, {&EUROPA, &europaData, "europa", "EUBA", 2, "galilean", 5, {170, 60}}, {&GANYMEDE, &ganymedeData, "ganymede", "GABA", 4, "galilean", 6, {150, 100, 70, 255}}, {&CALLISTO, &callistoData, "callisto", "KABA", 2, "galilean", 7, {170, 60}},
    {&SATURN, &saturnData, "saturn", "SABA", 3, "saturn", 8, {215, 190, 140, 255}}, {&IAPETUS, &iapetusData, "iapetus", "JABA", 2, "saturn", 9, {170, 60}}, {&PLUTO, &plutoData, "pluto", "PLBA", 4, "pluto", 11, {215, 190, 140, 255}}, {&CHARON, &charonData, "charon", "CHBA", 4, "pluto", 12, {150, 100, 70, 255}},
    {&MERCURY, &mercuryData, "mercury", "MEBA", 4, "planets", 13, {110, 105, 100, 0}}, {&CERES, &ceresData, "ceres", "CEBA", 4, "planets", 14, {92, 90, 88, 0}}, {&ENCELADUS, &enceladusData, "enceladus", "ENBA", 2, "planets", 15, {240, 0}},
    {&VENUS, &venusData, "venus", "VEBA", 2, "planets", 16, {120, 0}}, {&TITAN, &titanData, "titan", "TIBA", 4, "planets", 17, {120, 0, 0, 0}},
    {&URANUS, &uranusData, "uranus", "URBA", 3, "planets", 18, {160, 209, 214, 255}}, {&NEPTUNE, &neptuneData, "neptune", "NEBA", 3, "planets", 19, {133, 189, 214, 255}}, {&TRITON, &tritonData, "triton", "TRBA", 4, "planets", 20, {184, 171, 164, 120}}};
inline bool WorldData::load(const std::string& dir, Planet& p, const WorldFile& file) {
    const int id = p.id; const bool seen = sw || paint(dir + "/barwa.bin", file.magic, file.ch); relief.world = id;
    if (p.gas() ? !seen : !relief.load(dir + "/wysokosc.bin")) { std::printf("%s: brak danych. Pobierz: python3 -P tools/fetch_%s.py\n", p.name, file.script); return false; } if (p.gas()) return true;
    glsl::plotFrom[id] = int(glsl::plots.size()); if (id > 3) { p.terrain = &relief; return true; } if (std::ifstream f(dir + (id == 1 ? "/apollo.bin" : "/tereny.bin"), std::ios::binary); f) { struct { char id[4]; uint32_t version, n; } q{}; f.read(reinterpret_cast<char*>(&q), sizeof q); if (!std::memcmp(q.id, id == 1 ? "APOL" : "TERE", 4) && q.version == 1) for (uint32_t i = 0; i < q.n && i < 8; i++) {
        struct { uint32_t face; int32_t x, y; uint32_t a; int32_t low; float unit; } s{}; f.read(reinterpret_cast<char*>(&s), sizeof s); if (!f || (id == 2 && (s.a < 12 || s.a > 24))) break; std::vector<int16_t> h(size_t(glsl::PLOT_N) * glsl::PLOT_N); f.read(reinterpret_cast<char*>(h.data()), std::streamsize(h.size() * 2)); if (f) glsl::plots.push_back({s.face, s.x, s.y, s.low, id == 1 ? 20u : s.a, id == 1 ? .05f : s.unit, std::move(h)}); } }
    glsl::plotMany[id] = int(glsl::plots.size()) - glsl::plotFrom[id]; p.terrain = &relief;
    if (std::ifstream f(dir + "/laziki.txt"); id == 2 && f) { std::string n; double la, lo, yaw, sol, h; while (f >> n >> la >> lo >> yaw >> sol >> h) for (auto& q : PLACEHOLDERS) if (q.planet == &MARS && std::string(q.name).starts_with(n == "curiosity" ? "Curiosity" : "Perseverance")) q.lat = la, q.lon = lo, (n == "curiosity" ? roverYaw[0] : roverYaw[1]) = yaw; }
    return true;
}
inline bool loadWorld(const Planet& p) { for (auto& f : WORLD_FILES) if (f.planet == &p) { WorldData* rings = p.id == 9 ? &ringData : p.id == 18 ? &uranusRings : p.id == 19 ? &neptuneRings : nullptr; return f.data->load(assets("/") + f.dir, *f.planet, f) && (!rings || rings->sw || rings->paint(assets("/") + f.dir + "/pierscienie.bin", p.id == 9 ? "SARI" : p.id == 18 ? "URRI" : "NERI", 4)); } return true; } // pierścienie: jeden wiersz, barwa i krycie co 8 km
// Barwy wszystkich światów naraz, każda w swoim wątku. loadWorld nie czyta ich potem drugi raz.
inline void paintWorlds() { std::vector<std::future<bool>> all; for (auto& f : WORLD_FILES) all.push_back(std::async(std::launch::async, [&f] { return f.data->paint(assets("/") + f.dir + "/barwa.bin", f.magic, f.ch); })); for (auto& a : all) a.wait(); }
// Ziemia taka, jaką widać z Księżyca: barwa z mapy pokrycia, pierwiastki po 8 bitów. Chmury dokłada scene.comp z mapy pogody.
inline std::vector<uint8_t> earthFromAfar(const Terrain& t, const std::vector<uint32_t>& cover) {
    std::vector<uint8_t> o(1024 * 512 * 4); const float P[9][3]{{.040f, .065f, .025f}, {.14f, .13f, .07f}, {.10f, .13f, .05f}, {.14f, .14f, .065f}, {.17f, .16f, .15f}, {.012f, .035f, .085f}, {.75f, .78f, .82f}, {.11f, .11f, .07f}, {.38f, .28f, .17f}};
    for (int y = 0; y < 512; y++) for (int x = 0; x < 1024; x++) {
        const dvec3 d = normalize(EARTH.point(90 - (y + .5) * 180 / 512, (x + .5) * 360 / 1024 - 180)); const glsl::Spot s = glsl::toLevel(Terrain::spot(d), 12); const size_t at = size_t(s.face) * glsl::SIDE * glsl::SIDE + size_t(s.y + 1) * glsl::SIDE + size_t(s.x + 1); const uint32_t v = cover[at]; float c[3]{}, left = 1;
        for (int k = 0; k < 8; k++) { const float w = float(v >> (4 * k) & 15) / 15; left -= w; for (int i = 0; i < 3; i++) c[i] += w * P[k][i]; } left = std::max(left, 0.f); const bool sea = t.map[at] < 0; for (int i = 0; i < 3; i++) o[(size_t(y) * 1024 + size_t(x)) * 4 + size_t(i)] = uint8_t(std::sqrt(std::clamp(std::abs(d.z) > .93 ? P[6][i] : sea ? P[5][i] : c[i] + left * P[8][i], 0.f, 1.f)) * 255); }
    return o;
}
