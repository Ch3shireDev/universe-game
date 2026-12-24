#pragma once
// Nagranie lotu: położenie kamery, czas gry i pomiary w każdej klatce. Tylko lokalny plik w logs/, bez obrazu i klawiszy.
// Odtworzone służy do powtarzania błędów i pomiarów dokładnie na trasie gracza.
#include <algorithm>
#include <cmath>
#include <numbers>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <string>
#include <vector>
#include "flight.hpp"
#include "sky.hpp"

struct Sample {
    double t; dvec3 pos, heading; double pitch, days; dvec3 blown, blown2; double exposure, scale, gpuMs, frameMs, flags; // flags: 1 chmury, 2 drzewa, 4 zaznaczony błąd; część ułamkowa to przechył kamery (obroty)
    static constexpr double CLOUDS = 1, TREES = 2, MARK = 4, ON_MOON = 64, ON_MARS = 128, ON_JUPITER = 256, ON_IO = 512, ON_EUROPA = 1024, ON_GANYMEDE = 2048, ON_CALLISTO = 4096, ON_SUN = 8192, ON_SATURN = 16384, ON_IAPETUS = 32768, ON_PLUTO = 65536, ON_CHARON = 131072;
    const Planet* planet() const { return has(ON_MOON) && MOON.terrain ? &MOON : has(ON_MARS) && MARS.terrain ? &MARS : has(ON_JUPITER) ? &JUPITER : has(ON_IO) && IO.terrain ? &IO : has(ON_EUROPA) && EUROPA.terrain ? &EUROPA : has(ON_GANYMEDE) && GANYMEDE.terrain ? &GANYMEDE : has(ON_CALLISTO) && CALLISTO.terrain ? &CALLISTO : has(ON_SUN) ? &SUN : has(ON_SATURN) ? &SATURN : has(ON_IAPETUS) && IAPETUS.terrain ? &IAPETUS : has(ON_PLUTO) && PLUTO.terrain ? &PLUTO : has(ON_CHARON) && CHARON.terrain ? &CHARON : &EARTH; }
    bool has(double f) const { return int(flags) & int(f); }
    Flight flight() const { Flight f; f.pos = pos; f.heading = heading; f.pitch = pitch; f.roll = (flags - std::floor(flags)) * 2 * std::numbers::pi; return f; }
    Sky sky() const { return {days, blown, blown2}; }
};
static_assert(sizeof(Sample) == 20 * sizeof(double));

struct Recorder {
    static constexpr size_t KEEP = 10, LIMIT = 60 * 60 * 120; // ostatnie 10 lotów, każdy do 2 godzin (ok. 70 MB)
    FILE* f = nullptr; size_t n = 0; std::string path;
    void open(const std::string& dir) {
        namespace fs = std::filesystem; std::error_code e; fs::create_directories(dir, e);
        auto old = list(dir); for (size_t i = 0; i + KEEP - 1 < old.size(); i++) fs::remove(old[i], e);
        char b[64]; std::time_t t = std::time(nullptr); std::strftime(b, sizeof b, "/lot-%Y%m%d-%H%M%S.bin", std::localtime(&t)); path = dir + b; f = std::fopen(path.c_str(), "wb");
    }
    void add(const Sample& s) { if (f && n++ < LIMIT) { std::fwrite(&s, sizeof s, 1, f); if (n % 120 == 0) std::fflush(f); } }
    ~Recorder() { if (f) std::fclose(f); }
    static std::vector<std::string> list(const std::string& dir) {
        std::vector<std::string> v; std::error_code e;
        for (auto& x : std::filesystem::directory_iterator(dir, e)) if (x.path().filename().string().starts_with("lot-")) v.push_back(x.path().string());
        std::sort(v.begin(), v.end()); return v;
    }
    static std::vector<Sample> load(std::string file, const std::string& dir) {
        if (file == "ostatni") { auto v = list(dir); if (v.empty()) return {}; file = v.back(); }
        std::vector<Sample> s; FILE* f = std::fopen(file.c_str(), "rb"); if (!f) return s;
        Sample x; while (std::fread(&x, sizeof x, 1, f) == 1) s.push_back(x);
        std::fclose(f); std::printf("Nagranie %s: %zu klatek\n", file.c_str(), s.size()); return s;
    }
};
