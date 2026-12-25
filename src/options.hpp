#pragma once
// Opcje wiersza poleceń i spis miejsc.
#include <array>
#include <string>
#include <vector>
#include "moon.hpp"

struct Options { int W = 0, H = 0; double rain = -1, gust = -1; bool flash = false; const Planet* world = nullptr; bool list = false, window = false, bench = false, selftest = false, help = false, clouds = true, trees = true, houses = true, automatic = false; float scale = 0; double demo = 0; std::string shots, replay, scenario; double every = 1, tail = 0, span = 4; bool still = false, pure = false; float mist = 1, wet = .7f, grime = 1; bool rays = true; bool taa = true, labels = true, sound = true, launch = false, people = true; double crowd = 1; int lineup = -1; int pilot = 0; int look = -1; std::array<float, 3> rush{}; std::string wav; std::string root; std::vector<std::array<double, 7>> poses; };
// Które z kolei miejsce danego świata: numer w PLACEHOLDERS albo -1.
static int spotOf(const Planet& p, int nth) { for (size_t i = 0; i < std::size(PLACEHOLDERS); i++) if (PLACEHOLDERS[i].planet == &p && nth-- == 0) return int(i); return -1; }
// Wypełnia o. Zwraca -1, gdy program ma ruszyć, albo od razu kod wyjścia (--help, zła opcja).
static int readOptions(int argc, char** argv, Options& o) {
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i]; auto next = [&] { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--selftest") o.selftest = true;
        else if (a == "--bench") o.bench = true;
        else if (a == "--shots") o.shots = next();
        else if (a == "--pose") { std::array<double, 7> p{}; if (std::sscanf(next(), "%lf,%lf,%lf,%lf,%lf,%lf,%lf", &p[0], &p[1], &p[2], &p[3], &p[4], &p[5], &p[6]) < 3) { std::fprintf(stderr, "--pose szer,dł,m n.p.m.[,kierunek,pochylenie,minuty od 11:30,przechył]\n"); return 1; } o.poses.push_back(p); }
        else if (a == "--look") o.look = std::clamp(std::atoi(next()), 0, 3);
        else if (a == "--rush") std::sscanf(next(), "%f,%f,%f", &o.rush[0], &o.rush[1], &o.rush[2]);
        else if (a == "--rain") o.rain = std::atof(next());
        else if (a == "--gust") o.gust = std::atof(next());
        else if (a == "--sun") o.world = &SUN;
        else if (std::any_of(std::begin(WORLD_FILES), std::end(WORLD_FILES), [&](auto& f) { if (a != std::string("--") + f.dir) return false; o.world = f.planet; return true; })) {}
        else if (a == "--flash") o.flash = true;
        else if (a == "--scenario") o.scenario = next();
        else if (a == "--list") o.list = true;
        else if (a == "--pilot") o.pilot = std::clamp(std::atoi(next()), 1, int(std::size(PLACEHOLDERS)));
        else if (a == "--lineup") o.lineup = std::atoi(next());
        else if (a == "--crowd") o.crowd = std::clamp(std::atof(next()), 0., 8.);
        else if (a == "--no-people") o.people = false;
        else if (a == "--launch") o.launch = true;
        else if (a == "--no-sound") o.sound = false;
        else if (a == "--sound") o.wav = next();
        else if (a == "--no-labels") o.labels = false;
        else if (a == "--no-taa") o.taa = false;
        else if (a == "--mist") o.mist = std::clamp(float(std::atof(next())), 0.f, 4.f);
        else if (a == "--no-rt") o.rays = false;
        else if (a == "--wet") o.wet = std::clamp(float(std::atof(next())), 0.f, 1.f);
        else if (a == "--grime") o.grime = std::clamp(float(std::atof(next())), 0.f, 2.f);
        else if (a == "--no-clouds") o.clouds = false;
        else if (a == "--no-trees") o.trees = false;
        else if (a == "--replay") o.replay = next();
        else if (a == "--tail") o.tail = std::atof(next());
        else if (a == "--pure") o.pure = true;
        else if (a == "--still") o.still = true;
        else if (a == "--span") o.span = std::atof(next());
        else if (a == "--every") o.every = std::max(.02, std::atof(next()));
        else if (a == "--no-houses") o.houses = false;
        else if (a == "--auto") o.automatic = true;
        else if (a == "--scale") o.scale = std::clamp(float(std::atof(next())), .5f, 1.f);
        else if (a == "--window") o.window = true;
        else if (a == "--demo") o.demo = std::max(1., std::atof(next()));
        else if (a == "--size") { if (std::sscanf(next(), "%dx%d", &o.W, &o.H) != 2 || o.W < 64 || o.H < 64) { std::fprintf(stderr, "--size SZERxWYS\n"); return 1; } }
        else {
            std::puts("Użycie: wszechswiat [opcje]\n  --window           okno 1920x1080 zamiast pełnego ekranu\n  --size 2560x720    okno albo obraz o podanym rozmiarze\n"
                      "  --demo 25          automatyczny przelot trasą pomiarową (sekundy), na końcu wynik FPS\n  --bench            czasy GPU bez okna\n  --shots KATALOG    klatki kontrolne bez okna\n  --pose sz,dł,m,k,p,min  własne ujęcie dla --shots (można powtarzać)\n  --moon, --mars, --jupiter, --io, --europa, --ganymede, --callisto, --sun, --saturn, --iapetus, --pluto, --charon, --mercury, --ceres, --enceladus, --venus, --titan, --uranus, --neptune, --triton  ujęcia --pose są na tym świecie\n  --scenario winda   włącza moduły z katalogu scenariusze/ (kilka po przecinku; w grze: klawisz J)\n  --flash            błyskawice na ujęciach z Jowisza\n  --rain 4 --gust 15 wymuszony opad (mm/h) i wiatr (m/s) do prób\n  --list             na zdjęciach lista miejsc spod klawisza Tab\n  --mist 1           mgła i rozmycie dali: 0 brak, 1 zwykłe, 2.2 mocne (w grze: klawisz M)\n  --wet 0.7          kałuże i wilgoć: 0 sucho, 1 po ulewie (w grze: klawisz O)\n  --grime 1          brud, błoto i sadza: 0 brak, 2 dużo\n  --look 0           obiektyw: 0 zwykła kamera, 1 nasobna (domyślna w grze), 2 zdjęcie makiety, 3 bez obiektywu (w grze: klawisz K)\n  --launch           bez okna: start na 400 km i swobodny spadek; z --shots i --every zapisuje klatki\n  --pilot 3          bez okna: lot autopilota z Rynku do miejsca 1-5; z --shots zapisuje 12 klatek, z --demo leci w oknie w podanym czasie\n  --lineup 5         zamiast tłumu rząd wszystkich sylwetek: 0 chód, 1 stoją, 2 siedzą, 3 zdjęcie, 4 rozmowa, 5 mieszane\n  --crowd 1          gęstość tłumu na Starówce, 0-8\n  --no-people        bez ludzi (w grze: klawisz L)\n  --no-sound         bez dźwięku (w grze: klawisz V)\n  --sound PLIK.wav   zapisuje dźwięk startu z ulicy na orbitę, a razem z --pose 40 s odgłosów tego miejsca\n  --rush 1,0,0       wymusza na zdjęciach smugi, żar i obłok przy barierze dźwięku (0-1)\n  --no-labels        bez napisów (w grze: klawisz H)\n  --no-taa           bez uśredniania klatek (do porównań)\n  --no-clouds        bez chmur (w grze: klawisz C)\n  --no-trees         bez drzew (w grze: klawisz T)\n  --no-houses        bez budynków (w grze: klawisz B)\n  --scale 0.75       stała rozdzielczość wewnętrzna zamiast automatycznej\n  --auto             automat rozdzielczości także w --bench\n  --replay PLIK      odtwarza nagrany lot (ostatni = najnowszy); z --bench mierzy, z --shots zapisuje klatki\n  --every 1          co ile sekund klatka z --replay --shots\n  --selftest         testy bez GPU");
            return a == "--help" ? 0 : 1;
        }
    }
    return -1;
}
