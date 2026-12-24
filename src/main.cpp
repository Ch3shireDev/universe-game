// Wszechświat: planeta 1:1 z powietrzem, prawdziwe niebo, swobodny lot. Tu jest tylko wczytanie danych i wybór trybu. Opcje i klawisze w README.
#define STB_TRUETYPE_IMPLEMENTATION
#include "options.hpp"
#include "game.hpp"
#include "offscreen.hpp"
#include "selftest.hpp"

int main(int argc, char** argv) {
    Options o; if (const int code = readOptions(argc, argv, o); code >= 0) return code; if (o.selftest) return selftest();
    const std::string root = std::filesystem::weakly_canonical("/proc/self/exe").parent_path().parent_path();
    o.root = root;
    if (!o.wav.empty() && o.poses.empty()) return soundOfLaunch(o);
    Terrain terrain;
    if (!terrain.load(root + "/assets/earth/relief.bin")) { std::fprintf(stderr, "Brak mapy wysokości. Pobierz ją: python3 -P tools/fetch_relief.py\n"); return 1; }
    EARTH.terrain = &terrain;
    std::vector<uint32_t> cover(terrain.map.size());
    if (std::ifstream f(root + "/assets/earth/cover.bin", std::ios::binary); !f.read(reinterpret_cast<char*>(cover.data()), std::streamsize(cover.size() * 4))) { std::fprintf(stderr, "Brak mapy pokrycia terenu. Pobierz ją: python3 -P tools/fetch_cover.py\n"); return 1; }
    auto brush = std::async(std::launch::async, paintWorlds); // rozpakowuje się razem z miastami
    glsl::coverData = cover.data(); remodel = oldtown::build; loadCities(root + "/assets/earth"); suburbs(cover, cities); surroundings(cover, cities, root + "/assets/earth"); glsl::coverData = cover.data();   // miasta biorą wysokości gruntu, więc po mapie pokrycia
    brush.wait(); for (const Planet* p : WORLDS) loadWorld(*p); if (IAPETUS.terrain) aimMonolith(); EARTH.terrain->use();
    if (!o.wav.empty()) return soundOfPlace(o);
    const AirTables air(EARTH.radius, EARTH_AIR); Text text(FONT); Renderer r; const AirTables red(MARS.radius, MARS_AIR); if (MARS.terrain) r.marsTables = &red;
    if (o.world && o.world->open()) HERE = o.world;
    if (o.bench || o.launch || (o.pilot && o.demo == 0) || !o.shots.empty()) { // bez okna
        r.init(false, o.W ? o.W : 1920, o.H ? o.H : 1080, root, &air, terrain, cover);
        return offscreen(r, air, text, o);
    }
    Display* dpy = XOpenDisplay(nullptr);
    if (!dpy) { std::fprintf(stderr, "Brak serwera X (DISPLAY)\n"); return 1; }
    int scr = DefaultScreen(dpy); bool full = !o.window && !o.W;
    if (full) { o.W = DisplayWidth(dpy, scr); o.H = DisplayHeight(dpy, scr); }
    r.init(true, o.W ? o.W : 1920, o.H ? o.H : 1080, root, &air, terrain, cover);
    return play(r, air, text, dpy, scr, full, o, root);
}
